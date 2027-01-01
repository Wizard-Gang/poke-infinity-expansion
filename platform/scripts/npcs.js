// Runner NPCs: dumb NPCs on browser consoles, the real client and ROM in headless Chrome, driven
// by their fixed AI (npc/ai.js) through the same commands an MCP agent uses. No MCP connection.
//   npm run npcs -- [profile ...] [--origin https://wizardgang.ai]
// Without names it runs every enabled profile with runs: runner. Each profile's slot must already
// hold a trainer (make one once through the MCP, using the profile name). Ctrl-C closes the consoles, so their
// autosave runs. A profile with a synthetic save (plaza-host) needs no trainer: it starts from
// that save each time, on localhost only. A console that loses the game or the server starts again.
import { consoleFor, call, close, closeAll } from '../npc/browser.js';
import { drive } from '../npc/drive.js';
import { home, self, writeJson } from './runs.js';
import { randomBytes } from 'node:crypto';
import { mkdirSync, rmSync } from 'node:fs';
import { findProfile, loadProfiles } from '../npc/profiles.js';

const args = process.argv.slice(2);
const at = args.indexOf('--origin');
const origin = at >= 0 ? args.splice(at, 2)[1] : undefined;
const names = args.filter((a) => !a.startsWith('--'));
const profiles = names.length ? names.map(findProfile) : loadProfiles().filter((p) => p.runs === 'runner' && p.enabled);
if (!profiles.length) throw Error('No runner profiles to run.');
for (const p of profiles) if (p.runs !== 'runner') throw Error(p.file + ' runs on ' + p.runs + ', not the runner.');

// Started on its own, without scripts/local.js: record the run, so the next dev server stops it.
if (!process.env.WG_RUN) {
  const id = randomBytes(4).toString('hex');
  mkdirSync(home + '/' + id, { recursive: true });
  writeJson(home + '/' + id + '/run.json', { id, ...self, mode: 'npcs', origin, checkout: process.cwd() });
  process.on('exit', () => rmSync(home + '/' + id, { recursive: true, force: true }));
}

const time = () => new Date().toISOString().slice(11, 19);
const log = (p, name, args, error) =>
  console.log(time(), p.file, name, JSON.stringify(args), error ? 'ERROR ' + error : '');
const controller = new AbortController();
const sleep = (ms) => new Promise((resolve) => setTimeout(resolve, ms));

// From the title to the field: the page has signed in and joined the world, so Press Start and CONTINUE.
async function boot(p) {
  const slot = p.slot;
  let state = await call('open', { slot, ...(origin && { origin }) }, p);
  console.log(time(), p.file, 'open', state.origin, 'slot ' + slot);
  // A synthetic trainer is at the title with its save mounted, like any other.
  for (const button of p.boot ?? ['start', 'a', 'a']) {
    await call('press', { slot, buttons: [button] });
    await sleep(2000);
  }
  const deadline = Date.now() + 60000;
  while (!(state.field?.mode === 1 && state.me?.ready)) {
    if (Date.now() > deadline)
      throw Error(p.file + ': slot ' + slot + ' did not reach the field with a healthy lead (' + (state.notice || state.connection) + '). Give it a trainer through the MCP first.');
    if (p.save && state.field?.mode !== 1) await call('press', { slot, buttons: ['a'] });
    await sleep(1000);
    state = await call('state', { slot });
  }
  // A synthetic trainer in the lobby is below the gate: walk up, talk and take the first team offered. One on the court has a team.
  for (let i = 0; p.save && p.ai?.challenge?.mode === 'arena' && !(state.field?.arena && state.me?.ready); i++) {
    if (i === 60) throw Error(p.file + ': never checked in at the Plaza gate.');
    // On the court A would talk to the gate again and hand the team back.
    if (!state.field?.arena) await call('press', { slot, buttons: [i % 6 ? 'a' : 'up'] });
    await sleep(800);
    state = await call('state', { slot });
  }
  if (state.me.name !== p.name)
    throw Error(p.file + ': expected trainer ' + p.name + '. Use a fresh agent slot with the profile name.');
  console.log(time(), p.file, 'in the field', JSON.stringify(state.field), 'as', state.me.name);
}

async function stop() {
  controller.abort();
  await closeAll();
  process.exit(0);
}
process.on('SIGINT', stop);
process.on('SIGTERM', stop);

try {
  for (const p of profiles) await boot(p);
} catch (err) {
  console.error(err.message);
  await closeAll();
  process.exit(1);
}
await Promise.all(profiles.map(run));

// Plays until the console has shown neither a battle nor a ready trainer for 45 seconds (the server
// restarted, or the page is stuck), then opens a new one. Waits longer after each failure.
async function run(p) {
  for (let retry = 0; !controller.signal.aborted; ) {
    const round = new AbortController();
    const playing = drive(consoleFor(p.slot), p, AbortSignal.any([controller.signal, round.signal]), log);
    let result;
    for (let good = Date.now(); Date.now() - good < 45000; await sleep(3000)) {
      const s = await call('state', { slot: p.slot }).catch(() => null);
      if (s?.battle) result = null;
      else if (s?.lastResult && result !== s.lastResult.message) {
        result = s.lastResult.message;
        console.log(time(), p.file, 'battle over:', JSON.stringify(s.lastResult), s.toasts.slice(-2).join(' | '));
      }
      if (s && !s.notice && (s.battle || s.me?.ready)) {
        good = Date.now();
        retry = 0;
      }
    }
    round.abort();
    await playing;
    for (;;) {
      console.log(time(), p.file, 'starting again');
      await close(p.slot).catch(() => {});
      try {
        await boot(p);
        break;
      } catch (err) {
        console.log(time(), p.file, err.message.split('\n')[0]);
        await sleep(Math.min(60000, 5000 * 2 ** retry++));
      }
    }
  }
}
