// Isolated local runs (scripts/local.js): the locks, port pool and run records they share.
// Every run writes a record of what it started (process ids with their start times), so a later
// run can tear it down without touching any process it did not start.
//   home   /tmp/wizardgang-<uid>/   (WG_RUN_HOME): machine-wide, shared by every checkout
//     ports/<port>.json             a claimed port pair: http on <port>, inspector on <port>+1
//     <run id>/run.json, state/, tmp/  a run's record and scratch Worker state
//   .runs/<lane>/                    in the checkout: the lane's record, build, config and logs
import { execFileSync } from 'node:child_process';
import { existsSync, linkSync, mkdirSync, readFileSync, readdirSync, renameSync, rmSync, statSync, unlinkSync, writeFileSync } from 'node:fs';
import { createServer } from 'node:net';
import { dirname, join } from 'node:path';

export const home = process.env.WG_RUN_HOME || '/tmp/wizardgang-' + process.getuid();
const portsDir = join(home, 'ports');
// 50 pairs from 8800: clear of the long-running 8787 and the hand-picked 8790-8799.
const base = Number(process.env.WG_PORT_BASE || 8800);
const pairs = 50;
export const sleep = (ms) => new Promise((resolve) => setTimeout(resolve, ms));

export function readJson(file) {
  try {
    return JSON.parse(readFileSync(file, 'utf8'));
  } catch {
    return null;
  }
}
export function writeJson(file, value) {
  const temp = file + '.' + process.pid + '.tmp';
  writeFileSync(temp, JSON.stringify(value, null, 1) + '\n');
  renameSync(temp, file);
}

// Every process: pid, parent, group, start time (which tells a reused pid apart) and command.
export function processes() {
  const out = execFileSync('ps', ['-Ao', 'pid=,ppid=,pgid=,lstart=,command=', '-ww'], { encoding: 'utf8', maxBuffer: 64e6 });
  const list = [];
  for (const line of out.split('\n')) {
    const m = line.match(/^\s*(\d+)\s+(\d+)\s+(\d+)\s+(\w{3}\s+\w{3}\s+\d+\s+[\d:]{8}\s+\d{4})\s(.*)$/);
    if (m) list.push({ pid: +m[1], ppid: +m[2], pgid: +m[3], start: m[4].replace(/\s+/g, ' '), command: m[5] });
  }
  return list;
}
export function startOf(pid, table = processes()) {
  return table.find((p) => p.pid === pid)?.start ?? null;
}
// The same process that a record names: alive, and started when the record says.
export const alive = (who, table = processes()) => !!who?.pid && startOf(who.pid, table) === who.start;
export const self = { pid: process.pid, start: startOf(process.pid) };

// Every process started under pid (by parent chain), without pid itself.
export function descendants(pid, table = processes()) {
  const found = [];
  const queue = [pid];
  while (queue.length) {
    const parent = queue.shift();
    for (const p of table) if (p.ppid === parent && p.pid !== pid) found.push(p) && queue.push(p.pid);
  }
  return found.map(({ pid, pgid, start, command }) => ({ pid, pgid, start, command: command.slice(0, 160) }));
}

// Signals the recorded processes that still run, and the groups led by recorded group leaders
// (a process group id is not reused while any member lives). Waits, then SIGKILLs what is left.
export async function kill(procs, groups = [], wait = 8000) {
  const targets = () => {
    const table = processes();
    // Never this process, nor the group it runs in (the shell or npm that started it).
    const own = table.find((p) => p.pid === process.pid)?.pgid;
    const hit = new Map();
    for (const p of procs) if (alive(p, table)) hit.set(p.pid, p);
    for (const g of groups) {
      const leader = table.find((p) => p.pid === g.pid);
      if (g.pid === own || (leader && leader.start !== g.start)) continue;
      for (const p of table) if (p.pgid === g.pid) hit.set(p.pid, p);
    }
    hit.delete(process.pid);
    return [...hit.values()];
  };
  const send = (signal) => {
    for (const p of targets())
      try {
        process.kill(p.pid, signal);
      } catch {}
  };
  send('SIGTERM');
  const deadline = Date.now() + wait;
  while (targets().length && Date.now() < deadline) await sleep(250);
  if (targets().length) send('SIGKILL');
}

// A lock file naming its holder. A holder that died (or a pid now used by another process) leaves
// a stale lock, which the next taker moves aside; only one taker wins that rename.
export function acquire(file, holder) {
  for (let tries = 0; tries < 3; tries++) {
    try {
      writeFileSync(file, JSON.stringify(holder), { flag: 'wx' });
      return true;
    } catch (err) {
      if (err.code !== 'EEXIST') throw err;
    }
    const current = readJson(file);
    // Just created and not yet written: held.
    if (!current) {
      if (Date.now() - (statSync(file, { throwIfNoEntry: false })?.mtimeMs ?? 0) < 5000) return false;
    } else if (alive(current)) return false;
    const grave = file + '.' + process.pid + '.stale';
    try {
      renameSync(file, grave);
    } catch {
      continue;
    }
    const moved = readJson(grave);
    if (current && moved?.id !== current.id) {
      // Another taker replaced it between the read and the rename: put theirs back.
      try {
        linkSync(grave, file);
      } catch {}
    }
    rmSync(grave, { force: true });
  }
  return false;
}
export function release(file, id) {
  if (readJson(file)?.id === id) rmSync(file, { force: true });
}

// Waits for a lock, saying once who holds it. Released on exit.
export async function lock(file, label, wait = 30 * 60000) {
  const id = process.pid + '-' + Date.now();
  const deadline = Date.now() + wait;
  let said = false;
  mkdirSync(dirname(file), { recursive: true });
  while (!acquire(file, { ...self, id })) {
    if (!said) console.error(label + ' is busy (held by pid ' + (readJson(file)?.pid ?? '?') + '); waiting.');
    said = true;
    if (Date.now() > deadline) throw Error(label + ' stayed busy for ' + wait / 60000 + ' minutes: ' + file);
    await sleep(500);
  }
  const free = () => release(file, id);
  process.on('exit', free);
  return () => {
    process.off('exit', free);
    free();
  };
}

function bindable(port, host) {
  return new Promise((resolve) => {
    const server = createServer();
    server.once('error', (err) => resolve(['EADDRNOTAVAIL', 'EAFNOSUPPORT'].includes(err.code)));
    server.listen({ port, host, exclusive: true }, () => server.close(() => resolve(true)));
  });
}
const free = async (port) => (await bindable(port, '127.0.0.1')) && (await bindable(port, '::1'));

// Claims a port pair for run (http on the port, the wrangler inspector on the next one), skipping
// pairs another run holds and ports something else listens on. A stale claim (its run died) is
// torn down first: only what that run recorded starting is stopped.
export async function claimPorts(run) {
  mkdirSync(portsDir, { recursive: true });
  for (let i = 0; i < pairs; i++) {
    const port = base + 2 * i;
    const file = join(portsDir, port + '.json');
    const holder = readJson(file);
    if (holder && !alive(holder)) await stopRun(readJson(join(home, holder.id, 'run.json')) ?? holder);
    if (!acquire(file, { id: run.id, pid: run.pid, start: run.start, checkout: run.checkout, lane: run.lane })) continue;
    if ((await free(port)) && (await free(port + 1))) return port;
    release(file, run.id);
  }
  throw Error('No free port pair in ' + base + '-' + (base + 2 * pairs - 1) + '.');
}
export function releasePorts(id) {
  for (const name of readdirSync(portsDir, { withFileTypes: true }).filter((e) => e.name.endsWith('.json')))
    release(join(portsDir, name.name), id);
}

// Tears down a run from its record: asks a live harness to stop (it cleans up after itself),
// stops whatever it recorded starting, and frees its ports and scratch state.
export async function stopRun(run) {
  if (!run?.id) return;
  if (run.pid !== process.pid && alive(run)) {
    process.kill(run.pid, 'SIGTERM');
    const deadline = Date.now() + 45000;
    while (alive(run) && Date.now() < deadline) await sleep(250);
  }
  if (run.pid !== process.pid && alive(run)) await kill([run]);
  await kill(run.procs ?? [], run.groups ?? []);
  try {
    releasePorts(run.id);
  } catch {}
  if (run.dir && readJson(join(run.dir, 'run.json'))?.id === run.id) cleanLane(run.dir);
  if (run.dir) release(run.dir + '.lock', run.id);
  if (/^[0-9a-f]{8}$/.test(run.id)) rmSync(join(home, run.id), { recursive: true, force: true });
}

// Stops the dev servers and agent runners that any worktree of this repository recorded. Tests and
// match checks end by themselves, so they are left alone.
export async function stopEarlier(checkout, report) {
  const trees = execFileSync('git', ['worktree', 'list', '--porcelain'], { cwd: checkout, encoding: 'utf8' })
    .split('\n').filter((l) => l.startsWith('worktree ')).map((l) => l.slice(9));
  const runs = readdirSync(home).map((name) => readJson(join(home, name, 'run.json')))
    .filter((r) => r && r.pid !== process.pid && ['dev', 'npcs'].includes(r.mode) && trees.includes(r.checkout) && alive(r));
  for (const r of runs) report(r);
  await Promise.all(runs.map(stopRun));
}

// Empties a lane directory but for its logs.
export function cleanLane(dir) {
  if (!existsSync(dir)) return;
  for (const name of readdirSync(dir))
    if (!name.endsWith('.log')) rmSync(join(dir, name), { recursive: true, force: true });
  if (!readdirSync(dir).length) rmSync(dir, { recursive: true, force: true });
}

// Tears down runs whose harness died without cleaning up, on any checkout.
export async function sweep() {
  mkdirSync(home, { recursive: true });
  for (const entry of readdirSync(home, { withFileTypes: true })) {
    if (!entry.isDirectory() || !/^[0-9a-f]{8}$/.test(entry.name)) continue;
    const run = readJson(join(home, entry.name, 'run.json'));
    if (run && alive(run)) continue;
    // A run that is still writing its first record is young; leave it.
    if (!run && Date.now() - statSync(join(home, entry.name)).mtimeMs < 60000) continue;
    await stopRun(run ?? { id: entry.name });
  }
}
