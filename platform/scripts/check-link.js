// Two games in two browsers play one Plaza battle over the link cable, without a server: this
// process carries the commands between them. Local and disposable; no account, World or save.
//   node scripts/check-link.js [screenshot directory]
// It plays Emerald from this commit. WG_ROM_DIR names another folder, with pokeemerald-host.gba, .manifest.json and .elf from make HOST=1. WG_LAG adds milliseconds each way.
// WG_TEAMS=1/203451,3/012345 gives each player a fixed team, by number, and the order to bring it in: the first
// three play. WG_HP sets every Pokémon's HP (60; WG_FULL=1 leaves it), WG_SPEED the emulators' speed (8).
// WG_CLOCK=player: the second player never presses a button, and has ten of their seven minutes' seconds left.
// WG_CLOCK=game: the twenty minutes run out during the second turn.
// WG_AGENT=1: one game, whose player fights an agent of the World; the agent's end of the link is in that game.
// WG_AGENT=2: the same, and that game's own player is an agent too, so nobody presses a button.
// WG_RNG=1 (against an agent) seeds the battle, to compare the frames of two ROMs over the same turns.
// With a directory, seen-1.json and seen-2.json hold what each screen went through (link-probe.js).
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { readFileSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { gzipSync } from 'node:zlib';
import { gameBuild } from './game.js';
import { sha256 } from './host-input.js';
import { withHostPage } from './host-browser.js';
import { healths, linkPlayer, seeded } from './link-player.js';
import { trainerSave } from './trainers.js';

const dir = process.env.WG_ROM_DIR ?? gameBuild({ artifact: 'pokeemerald-host' }).dir, shots = process.argv[2], lag = Number(process.env.WG_LAG ?? 0);
const rom = readFileSync(join(dir, 'pokeemerald-host.gba'));
const manifest = JSON.parse(readFileSync(join(dir, 'pokeemerald-host.manifest.json')));
const build = { id: 'link', hash: sha256(rom), size: rom.length, revision: manifest.revision, hostProbe: manifest };
// Every address of a name: static functions of several controllers share theirs.
const symbols = new Map();
for (const line of execFileSync('arm-none-eabi-nm', [join(dir, 'pokeemerald-host.elf')], { encoding: 'utf8', maxBuffer: 1 << 28 }).split('\n')) {
  const [address, , name] = line.split(' ');
  symbols.set(name, [...symbols.get(name) ?? [], parseInt(address, 16)]);
}
const symbol = name => { assert(symbols.has(name), 'no symbol ' + name); return symbols.get(name)[0]; };
const words = (name, offset, size) => rom.subarray(symbol(name) - 0x08000000 + offset, symbol(name) - 0x08000000 + offset + size);
const plans = process.env.WG_TEAMS?.split(',').map(plan => plan.split('/')).map(([team, order]) => ({ team: Number(team), order: [...order].map(Number) }));
const sleep = ms => new Promise(resolve => setTimeout(resolve, ms));
const zipped = gzipSync(rom, { level: 1 });

async function game(n, run) {
  const extra = [['/match-probe.js', readFileSync('scripts/match-probe.js')], ['/link-probe.js', readFileSync('scripts/link-probe.js')],
    ['/trainer.sav', await trainerSave(n + 2)],
    ['/trainer.json', JSON.stringify({ trainer: 'Agent' })]];
  return withHostPage(zipped, async page => {
    await page.evaluate(async build => { const { start } = await import('/link-probe.js'); await start(build); }, build);
    const g = {
      n, page,
      call: (name, ...args) => page.evaluate(([name, args]) => window.game[name](...args), [name, args]),
      tap: (key, wait) => g.call('tap', key, wait),
      // Undefined while the game writes it.
      async session() { for (;;) { const s = await g.call('session'); if (s) return s; await sleep(5); } },
      async read(name, offset, size) { return Buffer.from(await g.call('read', symbol(name) + offset, size), 'base64'); },
      async shot(name) { if (shots) writeFileSync(join(shots, name + '-' + n + '.png'), Buffer.from(await g.call('shot'), 'base64')); },
      async until(test, label, ms = 30000) {
        for (const end = Date.now() + ms; Date.now() < end; await sleep(50)) if (await test()) return;
        await g.shot('stuck');
        throw Error('game ' + n + ' timed out: ' + label + ' ' + JSON.stringify(await g.session()));
      },
    };
    return run(g);
  }, extra);
}

async function twoGames(play) {
  // Both start at once; each stays open until the play is over.
  let over;
  const done = new Promise(resolve => { over = resolve; });
  const open = [], games = await Promise.all([1, 2].map(n => new Promise((resolve, reject) => {
    open.push(game(n, g => { resolve(g); return done; }).catch(reject));
  })));
  try {
    const teams = [];
    for (const g of games) {
      assert.equal(await g.page.evaluate(() => window.game.copies), 1, 'one live mailbox');
      const rows = [], plan = plans?.[games.indexOf(g)];
      if (plan) for (const slot of plan.order) rows.push([...words('gPlazaSets', 28 * words('gPlazaTeams', plan.team * 6 + slot, 1)[0], 28)]);
      else for (const first of [0, 3]) rows.push(...(await g.call('command', 'rentals', { first })).rows);
      // "AGENT1" in the game's charset, ended.
      teams.push([...rows.flat(), 0xbb, 0xc1, 0xbf, 0xc8, 0xce, 0xa1 + g.n, 0xff, 0xff, 0xff, 0xff, 0, 0]);
    }
    for (const [side, g] of games.entries()) {
      const reply = await g.call('command', 'match', { matchId: 7, mode: 1, localSide: side, look: side, rival: teams[side ^ 1] });
      assert.equal(reply.status, 0, 'MATCH');
      await g.call('plug');
    }
    // Each game built the other's team as its rival's: that is how a player gets a fixed one here.
    if (plans) {
      const built = await Promise.all(games.map(g => g.read('gParties', 600, 600)));
      for (const [side, g] of games.entries()) await g.call('write', symbol('gParties'), [...built[side ^ 1]]);
    }
    // Low on HP, so that a whole battle takes under a minute. The link carries it to the other game.
    const hp = Number(process.env.WG_HP ?? 60);
    if (!process.env.WG_FULL) for (const g of games) for (let i = 0; i < 6; i++) await g.call('write', symbol('gParties') + i * 100 + 86, [hp, 0]);
    for (const g of games) await g.call('record', { text: symbol('gDisplayedStringBattle'), tags: symbol('sSpritePaletteTags'), popup: 0xd720,
      mons: symbol('gBattleMons'), stride: 140, weather: symbol('gBattleWeather') });
    let running = true, carried = [0, 0];
    const wire = [[], []]; // to each game: [due, text]
    const cable = (async () => {
      while (running) {
        await Promise.all(games.map(async (g, i) => {
          let text = '';
          while (wire[i].length && wire[i][0][0] <= Date.now()) {
            const next = wire[i].shift()[1];
            text = text ? Buffer.concat([Buffer.from(text, 'base64'), Buffer.from(next, 'base64')]).toString('base64') : next;
          }
          const sent = await g.call('relay', text);
          if (sent) { carried[i] += sent.length * 3 / 4 | 0; wire[i ^ 1].push([Date.now() + lag, sent]); }
        }));
        await sleep(5);
      }
    })();
    let failed;
    cable.catch(error => { failed = error; });
    try { await play(games, carried); } finally { running = false; await cable.catch(() => {}); }
    if (failed) throw failed;
  } finally {
    over();
    await Promise.all(open);
  }
}

const pickThree = async g => {
  for (let i = 0; i < 3; i++) { await g.tap('a', 500); await g.tap('a', 500); if (i < 2) await g.tap('down', 200); }
  await g.tap('a', 1500);
};

// One game, played to the end against an agent. Prints each turn, with the frames since the last.
async function againstAgent(g, mode) {
  const rows = [];
  for (const first of [0, 3]) rows.push(...(await g.call('command', 'rentals', { first })).rows);
  const theirs = plans?.[1] ?? { team: 3, order: [0, 1, 2, 3, 4, 5] };
  const team = theirs.order.map(slot => [...words('gPlazaSets', 28 * words('gPlazaTeams', theirs.team * 6 + slot, 1)[0], 28)]);
  // The agents' picks, and then the battle: nothing else draws on the RNG in a link battle, so two ROMs play the same one.
  const seed = async () => process.env.WG_RNG && g.call('write', symbol('gRngValue'), [...new Uint8Array(new Uint32Array([Number(process.env.WG_RNG), 2, 3, 4]).buffer)]);
  await seed();
  // "AGENT2"
  const reply = await g.call('command', 'match', { matchId: 7, mode, localSide: 0, look: 1, rival: [...team.flat(), 0xbb, 0xc1, 0xbf, 0xc8, 0xce, 0xa3, 0xff, 0xff, 0xff, 0xff, 0, 0] });
  assert.equal(reply.status, 0, 'MATCH');
  assert.equal((await g.call('command', 'cable')).status, 3, 'there is no cable to carry');
  const hp = Number(process.env.WG_HP ?? 60);
  if (!process.env.WG_FULL) for (let i = 0; i < 12; i++) await g.call('write', symbol('gParties') + i * 100 + 86, [hp, 0]);
  await g.call('record', { text: symbol('gDisplayedStringBattle'), tags: symbol('sSpritePaletteTags'), popup: 0xd720,
    mons: symbol('gBattleMons'), stride: 140, weather: symbol('gBattleWeather') });
  const frames = async () => (await g.read('gMain', 0x24, 4)).readUInt32LE();
  if (mode === 3) { await g.until(async () => (await g.session()).exhibition, 'match'); await sleep(2000); await pickThree(g); }
  await sleep(1000);
  await g.shot('waiting');
  await g.until(async () => (await g.session()).inBattle, 'battle');
  await seed();
  await g.call('speed', Number(process.env.WG_SPEED ?? 8));
  const random = seeded(Number(process.env.WG_SEED ?? 1)), end = Date.now() + Number(process.env.WG_SECONDS ?? 60) * 1000;
  const outcome = async () => (await g.read('gBattleOutcome', 0, 1))[0];
  let turn = -1, since = await frames(), moved = Date.now();
  async function note() {
    const now = (await g.read('gBattleTurnCounter', 0, 1))[0];
    if (now === turn) return;
    const at = await frames();
    console.log('turn', turn = now, JSON.stringify(await healths(g.read, 0)), at - since, 'frames');
    since = at; moved = Date.now();
    if (process.env.WG_VERBOSE) console.log('  ms', moved);
    if (now === 2) await g.shot('turn');
  }
  const step = linkPlayer({ read: g.read, tap: g.tap, symbols, seat: 0, random, sleep });
  while ((await g.session()).inBattle) {
    if (Date.now() > end || Date.now() - moved > 20000) { await g.shot('stuck'); if (shots) writeFileSync(join(shots, 'seen-1.json'), JSON.stringify(await g.call('seen'))); throw Error('the battle stands still or takes too long, ' + (await frames() - since) + ' frames into the turn, outcome ' + await outcome()); }
    if (mode === 4) { await note(); await sleep(50); } else await step(note);
  }
  console.log('outcome', await outcome(), JSON.stringify(await healths(g.read, 0)), await frames() - since, 'frames');
  if (shots) writeFileSync(join(shots, 'seen-1.json'), JSON.stringify(await g.call('seen')));
  await g.until(async () => (await g.session()).outcome?.outcome, 'outcome', 10000);
  await sleep(500);
  await g.shot('after');
  const result = (await g.session()).outcome;
  console.log(JSON.stringify(result));
  assert.equal((await g.call('command', 'finish', { matchId: 7, outcome: result.outcome })).status, 0, 'FINISH');
}

if (process.env.WG_AGENT) await game(1, g => againstAgent(g, 2 + Number(process.env.WG_AGENT)));
else await twoGames(async (games, carried) => {
  const [a, b] = games;
  await Promise.all(games.map(g => g.until(async () => (await g.session()).exhibition, 'match')));
  await sleep(2000);
  if (shots) await a.shot('preview');
  await pickThree(a);
  await sleep(1500);
  await a.shot('waiting');
  await pickThree(b);
  for (const g of games) await g.until(async () => (await g.session()).inBattle, 'battle');
  console.log('both in battle', carried);
  for (const g of games) await g.call('speed', Number(process.env.WG_SPEED ?? 8));
  // The same choices every run: WG_SEED picks others.
  const random = seeded(Number(process.env.WG_SEED ?? 1));
  let turns = 0, differ = 0, last = '', moved = Date.now();
  const hp = g => healths(g.read, games.indexOf(g));
  const outcome = async g => (await g.read('gBattleOutcome', 0, 1))[0];
  // Both games stand at the same point when the first is asked for an action.
  async function compare() {
    const now = JSON.stringify(await hp(a));
    if (now === last) return;
    const other = JSON.stringify(await hp(b));
    console.log('turn', ++turns, now, now === other ? 'same' : other);
    // Species, stats and moves of both battlers, as each game has them.
    const all = await Promise.all(games.map(g => Promise.all([['gBattleMons', 280], ['gBattleWeather', 2], ['gFieldStatuses', 4], ['gBattlerPartyIndexes', 2]]
      .map(([name, size]) => g.read(name, 0, size)))));
    const same = all[0].map((part, i) => part.equals(all[1][i]));
    if (now !== other || same.includes(false)) differ++;
    console.log('  species', ...[0, 140].map(at => all[0][0].readUInt16LE(at)), 'weather', all[0][1].readUInt16LE(0), 'mons, weather, field, places', same.join(' '));
    last = now; moved = Date.now();
  }
  const clock = process.env.WG_CLOCK, word = n => new Uint8Array(new Uint32Array([n]).buffer);
  if (clock === 'player') {
    await b.until(async () => (await b.read('sClock', 12, 4)).readUInt32LE(), 'the clock', 60000);
    await b.call('write', symbol('sClock') + 12, [...word((7 * 60 - 10) * 60)]);
  }
  const play = async g => {
    if (clock === 'player' && g === b) { while ((await g.session()).inBattle) await sleep(200); return; }
    const step = linkPlayer({ read: g.read, tap: g.tap, symbols, seat: games.indexOf(g), random, sleep });
    while ((await g.session()).inBattle) {
      await step(g === a && compare);
      if (clock === 'game' && g === a && turns === 2) {
        const start = (await a.read('sClock', 4, 4)).readUInt32LE();
        await a.call('write', symbol('sClock') + 4, [...word(start - 20 * 60 * 60)]);
        turns++;
      }
    }
  };
  try {
    await Promise.race([Promise.all(games.map(play)), (async () => {
      for (const end = Date.now() + Number(process.env.WG_SECONDS ?? 60) * 1000; Date.now() < end && Date.now() - moved < 20000;) await sleep(500);
      if (!await outcome(a)) throw Error('the battle stands still, or runs over ' + (process.env.WG_SECONDS ?? 60) + ' seconds');
      await sleep(15000);
      throw Error('the battle never closes');
    })()]);
  } finally {
    if (shots) for (const g of games) writeFileSync(join(shots, 'seen-' + g.n + '.json'), JSON.stringify(await g.call('seen')));
    for (const g of games) console.log(g.n, 'outcome', await outcome(g), JSON.stringify(await hp(g)), JSON.stringify((await g.session()).outcome));
  }
  await Promise.all(games.map(async g => {
    await g.until(async () => (await g.session()).outcome, 'outcome', 10000);
    await sleep(500);
    if (shots) await g.shot('after');
  }));
  const ends = await Promise.all(games.map(async g => (await g.session()).outcome));
  console.log(JSON.stringify(ends));
  assert.equal(differ, 0, 'turns that differ');
  if (clock === 'game') assert(ends.every(e => e.endReason === 3), 'both games say that time ran out');
  assert(ends[0].outcome && ends[0].outcome === ends[1].outcome, 'both games name the same winner');
});
