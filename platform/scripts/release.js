// Check the candidate without publishing. Logs are in .runs/release/.
import { spawn } from 'node:child_process';
import { closeSync, mkdirSync, openSync, readFileSync } from 'node:fs';
import { join } from 'node:path';
import { pathToFileURL } from 'node:url';
import WebSocket from 'ws';
import { releaseProfiles } from './candidate.js';
import { logged, sourceCommit, tail } from './game.js';
import { releasePlans } from './release-plan.js';
import { lock } from './runs.js';
import { stage } from './stage.js';

const prod = 'https://wizardgang.ai', logs = '.runs/release';
const say = text => console.log('release: ' + text);
async function liveBuild() {
  const response = await fetch(prod + '/build.json', { cache: 'no-store' });
  if (!response.ok) throw Error(prod + '/build.json answered ' + response.status);
  return response.json();
}

// Players (not agents) in prod's current world, from a brief agent visit.
// Joining wakes the World's own NPCs, even when the release probe is alone.
// Only the server can set npc. A missing NPC flag still counts as a player.
export function onlinePlayers({ players, id }) {
  return players.filter(p => p.id !== id && !p.agent && p.npc !== true).length;
}
export function online(address, { hash, code, protocol }) {
  return new Promise((resolve, reject) => {
    const ws = new WebSocket(address.replace('https:', 'wss:') + '/world', { origin: address });
    const timer = setTimeout(() => {
      ws.terminate();
      reject(Error('The prod world did not answer.'));
    }, 10000);
    ws.on('open', () => ws.send(JSON.stringify({ type: 'join', hash, code, protocol, name: 'Release', agent: true })));
    ws.on('message', (data, binary) => {
      const e = !binary && JSON.parse(data);
      if (e?.type !== 'hello') return;
      clearTimeout(timer);
      ws.close();
      resolve(onlinePlayers(e));
    });
    ws.on('close', (code, reason) => {
      clearTimeout(timer);
      reject(Error('The prod world closed the visit: ' + code + ' ' + reason));
    });
    ws.on('error', reject);
  });
}

// Each check builds and serves its own copy on its own ports (scripts/local.js), so they run together.
function check(name, args) {
  const log = join(logs, name + '.log'), out = openSync(log, 'w'), started = Date.now();
  const child = spawn(process.execPath, ['scripts/local.js', ...args], { stdio: ['ignore', out, out] });
  closeSync(out);
  return new Promise((resolve, reject) => child.once('exit', code => {
    if (code !== 0) return reject(Error(name + ' failed. Last lines of ' + log + ':\n' + tail(log)));
    say(name + ' passed in ' + Math.round((Date.now() - started) / 1000) + ' s');
    resolve();
  }));
}

async function checkRelease() {
  const profiles = releaseProfiles.map(file => JSON.parse(readFileSync(file)));
  mkdirSync(logs, { recursive: true });
  const revision = sourceCommit(), live = await liveBuild();
  for (const profile of profiles) await stage(profile, revision);
  const unlock = await lock('.runs/release.lock', 'A release');
  try {
    logged(join(logs, 'build.log'), process.execPath, ['scripts/build.js'],
      { env: { ...process.env, ROM_PROFILE: releaseProfiles.join(), WG_DIST: 'dist', WG_WORLD_GEN: 'npc/world.gen.json', WG_PLAZA_GEN: 'npc/plaza.gen.json' } });
    const built = JSON.parse(readFileSync('dist/build.json')), plans = releasePlans(live, built);
    for (const [c, plan] of plans) say(c.title + ' ' + c.handoff + ' ' + c.hash.slice(0, 12) + ', ' + ({
      new: 'new on the site', fresh: 'every trainer starts a new game on ' + c.saveId,
      compatible: 'saves carry over', current: 'already live' })[plan]);
    // Two at a time: each one runs a browser with the emulator in it.
    for (const pair of [[['login'], ['matches', 'duel', 'restore', 'pause']], [['cartridges'], ['story']]]) {
      const results = await Promise.allSettled(pair.map(args => check(args[0], args)));
      const failures = results.filter(r => r.reason).map(r => r.reason.message);
      if (failures.length) throw Error(failures.join('\n'));
    }
    const players = await online(prod, live);
    say('players online: ' + players);
    return 'checked, nothing published';
  } finally {
    unlock();
  }
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
  try {
    if (process.argv.length !== 2) throw Error('Expected no arguments. Platform publishing is retired.');
    say(await checkRelease());
  } catch (error) {
    console.error('release: ' + error.message);
    process.exitCode = 1;
  }
}
