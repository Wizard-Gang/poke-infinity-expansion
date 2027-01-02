// Isolated local runs, so parallel sessions in one checkout never fight over ports or dist/.
//   node scripts/local.js dev  [--owner name] [--battles] [--beside]
//                                                            serve until Ctrl-C; --battles keeps
//                                                            two Plaza agents battling (plaza-host)
//                                                            Any trainer name logs in, and saves
//                                                            stay in ~/.wizardgang/state/<port>.
//                                                            Stops every earlier dev server and
//                                                            agent runner of this project first;
//                                                            --beside leaves them running.
//   node scripts/local.js test [--owner name] <feature or file ...> [node --test args]
//   node scripts/local.js test [--owner name] --all          the full suite, on demand only
//   node scripts/local.js npcs [--owner name] [--origin URL] [profile ...]
// One run: (1) tears down the owner's earlier run in the same lane, and any run whose harness
// died; (2) claims a port pair from the pool (scripts/runs.js); (3) builds into .runs/<lane>/dist
// with a generated wrangler config that serves that build; (4) starts wrangler with scratch state
// (dev keeps its own) and waits until it serves this build; (5) runs the command with WG_ORIGIN,
// then stops all it started, on exit, Ctrl-C and failure. The owner is --owner, WG_OWNER or the Claude session; a
// run with none gets a lane of its own. npcs starts no server: it drives the owner's live dev
// lane, or --origin.
// WG_PACKAGE names a sealed package (tools/release/package.mjs). The run then skips (3) and serves
// exactly those files, service included. Only the checks that need no other build can use it.
import { spawn } from 'node:child_process';
import { closeSync, existsSync, mkdirSync, openSync, readFileSync, readdirSync } from 'node:fs';
import { randomBytes } from 'node:crypto';
import { homedir } from 'node:os';
import { join, resolve } from 'node:path';
import { trainerSave } from './trainers.js';
import { localConfig } from './wrangler-config.js';
import { acquire, alive, cleanLane, claimPorts, descendants, home, kill, processes, readJson, release, self, sleep, stopEarlier, stopRun, sweep, writeJson } from './runs.js';

const modes = ['dev', 'test', 'npcs', 'matches', 'login', 'story', 'cartridges'];
const [mode, ...args] = process.argv.slice(2);
const say = (text) => console.log('local: ' + text);
// The story check plays FireRed unless ROM_PROFILE names another cartridge, and the cartridges check needs a build of two or more.
if (mode === 'story') process.env.ROM_PROFILE ||= 'profiles/gen1-frlg.json';
if (mode === 'cartridges') process.env.ROM_PROFILE ||= 'profiles/emerald.json,profiles/gen1-frlg.json';
if (!modes.includes(mode)) {
  console.error('Usage: node scripts/local.js <' + modes.join('|') + '> [--owner name] [args]');
  process.exit(2);
}
const option = (flag) => {
  const at = args.indexOf(flag);
  return at >= 0 ? args.splice(at, 2)[1] : undefined;
};
const slug = (text) => String(text).toLowerCase().replace(/[^a-z0-9-]+/g, '-').slice(0, 40);
const owner = option('--owner') ?? process.env.WG_OWNER ?? process.env.CLAUDE_CODE_SESSION_ID ?? null;
// Tests are chosen by feature: `world` runs test/world.test.js. Checked before any teardown or build.
if (mode === 'test') {
  const features = readdirSync('test').filter((f) => f.endsWith('.test.js')).map((f) => f.slice(0, -'.test.js'.length));
  const all = args.indexOf('--all');
  if (all >= 0) args.splice(all, 1, ...features.map((f) => 'test/' + f + '.test.js'));
  else args.forEach((a, i) => features.includes(a) && (args[i] = 'test/' + a + '.test.js'));
  if (!args.some((a) => a.endsWith('.js'))) {
    console.error('Choose the features to test: npm test -- <' + features.join('|') + '> ...\nThe full suite runs on demand: npm test -- --all');
    process.exit(2);
  }
  // Node ignores options that follow a file, so files go last.
  const isFile = (a) => a.endsWith('.js');
  args.splice(0, args.length, ...args.filter((a) => !isFile(a)), ...args.filter(isFile));
}
const sealed = process.env.WG_PACKAGE && resolve(process.env.WG_PACKAGE);
if (sealed && !['test', 'cartridges'].includes(mode)) {
  console.error('A sealed package can only be served to test or cartridges.');
  process.exit(2);
}
const besideAt = args.indexOf('--beside');
if (besideAt >= 0) args.splice(besideAt, 1);
const checkout = process.cwd();
if (!existsSync(join(checkout, 'wrangler.jsonc'))) throw Error('Run this from the repo root.');
const lane = mode + '-' + slug(owner ?? 'pid' + process.pid);
const dir = resolve('.runs', lane);
const tail = (file, lines = 30) =>
  existsSync(file) ? readFileSync(file, 'utf8').trimEnd().split('\n').slice(-lines).join('\n') : '(no ' + file + ')';
const wrangler = resolve('node_modules/wrangler/bin/wrangler.js');

// (1) Teardown: runs whose harness died anywhere, then this lane's earlier run. The lane lock,
// held for the whole run, makes the newest run of a lane the only one.
const id = randomBytes(4).toString('hex');
await sweep();
mkdirSync('.runs', { recursive: true });
const laneLock = resolve('.runs', lane + '.lock');
while (!acquire(laneLock, { ...self, id })) {
  const holder = readJson(laneLock);
  if (!holder) {
    await sleep(200);
    continue;
  }
  say('stopping the earlier ' + lane + ' run (pid ' + holder.pid + ')');
  await stopRun(readJson(join(home, holder.id, 'run.json')) ?? holder);
}
process.on('exit', () => release(laneLock, id));
if (mode === 'dev' && besideAt < 0)
  await stopEarlier(checkout, (r) => say('stopping the earlier ' + r.mode + ' run ' + (r.origin ?? '') + ' (pid ' + r.pid + ', ' + r.checkout + ')'));
cleanLane(dir);
mkdirSync(dir, { recursive: true });

const scratch = join(home, id);
mkdirSync(join(scratch, 'tmp'), { recursive: true });
const run = { id, ...self, lane, owner, mode, checkout, dir, scratch, procs: [], groups: [] };
const record = () => {
  writeJson(join(scratch, 'run.json'), run);
  writeJson(join(dir, 'run.json'), run);
};
record();

// Everything the run starts gets its own process group, recorded, so teardown reaches all of it.
const children = [];
function start(command, commandArgs, { log, env = {} } = {}) {
  const out = log ? openSync(join(dir, log), 'w') : 'inherit';
  const child = spawn(command, commandArgs, {
    detached: true,
    stdio: ['ignore', out, out],
    env: { ...process.env, TMPDIR: join(scratch, 'tmp'), WG_RUN: id, ...env },
  });
  if (log) closeSync(out);
  child.done = new Promise((done) => child.once('exit', (code, signal) => done(code ?? (signal ? 1 : 0))));
  run.groups.push({ pid: child.pid, start: processes().find((p) => p.pid === child.pid)?.start ?? null });
  children.push(child);
  record();
  return child;
}
// Keeps the record of every process under this harness current, for a teardown after a crash.
function snapshot() {
  const table = processes();
  const known = new Map(run.procs.filter((p) => alive(p, table)).map((p) => [p.pid, p]));
  for (const p of descendants(process.pid, table)) if (!/^ps /.test(p.command)) known.set(p.pid, p);
  run.procs = [...known.values()];
  record();
}
const watcher = setInterval(snapshot, 2000);

// (5) Cleanup, once: the command first (its consoles autosave), then wrangler, then anything left.
let finishing;
function finish(code) {
  finishing ??= (async () => {
    clearInterval(watcher);
    try {
      snapshot();
    } catch {}
    for (const child of [...children].reverse()) {
      if (child.exitCode !== null || child.signalCode) continue;
      try {
        process.kill(-child.pid, 'SIGTERM');
      } catch {}
      await Promise.race([child.done, sleep(20000)]);
    }
    await kill(run.procs, run.groups);
    await stopRun({ ...run, pid: process.pid });
    release(laneLock, id);
    process.exit(code);
  })();
  return finishing;
}
let signals = 0;
for (const signal of ['SIGINT', 'SIGTERM', 'SIGHUP'])
  process.on(signal, () => {
    if (++signals > 1) {
      // A second Ctrl-C: stop everything at once.
      for (const child of children)
        try {
          process.kill(-child.pid, 'SIGKILL');
        } catch {}
      process.exit(130);
    }
    say(signal + ': stopping ' + lane);
    finish(signal === 'SIGINT' ? 130 : 143);
  });
process.on('exit', () => {
  for (const child of children)
    try {
      if (child.exitCode === null) process.kill(-child.pid, 'SIGKILL');
    } catch {}
});
const fail = (message) => {
  if (!finishing) console.error('local: ' + message);
  return finish(1);
};

try {
  if (mode === 'npcs') await npcs();
  else await serve();
} catch (err) {
  await fail(err.stack || err.message);
}

async function npcs() {
  let origin = option('--origin');
  if (!origin && owner) {
    const dev = readJson(resolve('.runs', 'dev-' + slug(owner), 'run.json'));
    if (dev?.origin && alive(dev)) origin = dev.origin;
  }
  if (!origin) return fail('No server to drive. Start `npm run dev` (same owner) first, or pass --origin.');
  say('npcs on ' + origin + ' (lane ' + lane + ')');
  const child = start(process.execPath, ['scripts/npcs.js', ...args, '--origin', origin]);
  return finish(await child.done);
}

async function serve() {
  // (2) Ports.
  const port = await claimPorts(run);
  const origin = 'http://localhost:' + port;
  Object.assign(run, { port, origin });
  record();

  // (3) Build into the lane, and a wrangler config that serves this build and bundles its
  // build.json and World NPC leads (wrangler's alias matches server.js's exact import paths).
  const dist = sealed ? join(sealed, 'site') : join(dir, 'dist');
  const worldGen = join(dir, 'world.gen.json');
  const plazaGen = join(dir, 'plaza.gen.json');
  if (sealed) say('serving the sealed package ' + sealed);
  else {
    say('building (log: ' + join('.runs', lane, 'build.log') + ')');
    const build = start(process.execPath, ['scripts/build.js'], { log: 'build.log', env: { WG_DIST: dist, WG_WORLD_GEN: worldGen, WG_PLAZA_GEN: plazaGen } });
    if ((await build.done) !== 0) return fail('build failed. Last lines of .runs/' + lane + '/build.log:\n' + tail(join(dir, 'build.log')));
    for (const line of readFileSync(join(dir, 'build.log'), 'utf8').split('\n')) if (line.startsWith('Packaged')) say(line);
  }
  if (mode === 'matches') {
    process.env.WG_MATCH_BUILD ||= readJson('profiles/emerald.json').handoff;
    const { stageMatches } = await import('./match-build.js');
    await stageMatches(dist, worldGen, plazaGen);
  }
  const { hash, saveId, saveSchema, saveLayoutSha256, saveProfiles, plaza } = readJson(join(dist, 'build.json'));
  if (args.includes('--battles') && !plaza) return fail('--battles needs a cartridge with a Battle Plaza.');
  // Only the dev server logs people in by name (scripts/local-login.js) and keeps its state. A
  // port has one server at a time, and its login cookies carry the port too. A new name's trainer
  // stands in the Plaza lobby, so a cartridge without a Plaza has no login by name.
  const login = {};
  if (mode === 'dev' && plaza) {
    const save = (await trainerSave(3)).toString('base64');
    writeJson(join(dir, 'local-trainer.json'), { save, build: { saveId, saveSchema, saveLayoutSha256 }, profile: saveProfiles[saveId] });
    login['./local-login.js'] = resolve('scripts/local-login.js');
    login['./local-trainer.json'] = join(dir, 'local-trainer.json');
  }
  const state = mode === 'dev' ? join(homedir(), '.wizardgang', 'state', String(port)) : join(scratch, 'state');
  const config = localConfig();
  const { settings } = sealed ? readJson(join(sealed, 'package.json')).service : {};
  writeJson(join(dir, 'wrangler.json'), {
    ...config,
    ...(sealed ? { ...settings, main: join(sealed, 'service/server.js'), no_bundle: true } : {
      main: resolve(config.main),
      alias: { ...config.alias, ...login, './dist/build.json': join(dist, 'build.json'), './npc/world.gen.json': worldGen, './npc/plaza.gen.json': plazaGen },
    }),
    assets: { ...(settings ?? config).assets, directory: dist },
    dev: { ...config.dev, port, inspector_port: port + 1, host: 'localhost:' + port },
  });

  // (4) Wrangler with scratch state, until it serves this build.
  const server = start(
    process.execPath,
    [wrangler, 'dev', '--config', join(dir, 'wrangler.json'), '--persist-to', state, '--show-interactive-dev-session=false'],
    { log: 'wrangler.log' },
  );
  const deadline = Date.now() + 120000;
  for (;;) {
    if (server.exitCode !== null) return fail('wrangler dev exited. Last lines of .runs/' + lane + '/wrangler.log:\n' + tail(join(dir, 'wrangler.log')));
    const served = await fetch(origin + '/build.json', { cache: 'no-store' })
      .then((r) => (r.ok ? r.json() : null))
      .catch(() => null);
    if (served?.hash === hash) break;
    if (Date.now() > deadline) return fail('wrangler dev did not serve this build in 2 minutes. See .runs/' + lane + '/wrangler.log.');
    await sleep(500);
  }
  const env = { WG_ORIGIN: origin, WG_WRANGLER_CONFIG: join(dir, 'wrangler.json'), WG_WORLD_GEN: worldGen, WG_PLAZA_GEN: plazaGen };
  if (mode === 'matches') {
    say('checking native matches on ' + origin);
    return finish(await start(process.execPath, ['scripts/check-matches.js', ...args],
      { env: { ...env, WG_OWNER: lane, WG_MATCH_BUILD: process.env.WG_MATCH_BUILD } }).done);
  }
  if (mode === 'login') return finish(await start(process.execPath, ['scripts/check-login.js', ...args], { env }).done);
  if (mode === 'story' || mode === 'cartridges')
    return finish(await start(process.execPath, ['scripts/check-' + mode + '.js', ...args], { env }).done);
  if (mode === 'dev') {
    if (args.includes('--battles')) start(process.execPath, ['scripts/npcs.js', 'plaza-host', '--origin', origin], { log: 'battles.log' });
    say('serving ' + origin + ' (lane ' + lane + ', logs in .runs/' + lane + '/). Ctrl-C stops it.');
    return fail('wrangler dev exited (code ' + (await server.done) + '). Last lines of .runs/' + lane + '/wrangler.log:\n' + tail(join(dir, 'wrangler.log')));
  }
  say('testing against ' + origin);
  const tests = start(process.execPath, ['--test', ...args], { env });
  return finish(await tests.done);
}
