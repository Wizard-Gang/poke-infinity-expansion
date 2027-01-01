// Plaza NPCs in the real client: walk up, bump, press A, challenge, then watch from a second
// trainer through the NPC. Needs a dev server: npm run dev, then
//   WG_ORIGIN=http://localhost:8800 node scripts/check-npcs.js [part] [screenshot directory]
// Parts, with the number of trainers each one uses:
//   npcs (2)     the walk described above
//   gate (1)     checks in at the center gate
//   crowd (1)    shows one game more trainers than it can draw
//   court (1)    watches the Agents of a server started with dev -- --battles to the end. AgentG takes a place there too
//   vendor (2)   both go to the vendors' map, and one stays visible and solid while their desk is open
//   people (2)   solid, never in one tile, one makes way when pushed, A addresses them, and the panel teleports
//   towns (3)    leaves through the Plaza's door, then teleports between Littleroot Town and the Plaza lobby
//   battles (4)  battles against the NPCs, four at a time. Needs WG_ELF. WG_ONLY names the runs
//   link (2)     two players in one battle. Needs WG_ELF. WG_ONLY names the runs, and "agent" is one of them, against an Agent.
//                WG_NAMES=AgentLA,AgentLB logs in as two trainers of a dev server by name, instead of with a stored save,
//                and WG_TEAMS=3,0 picks from the gate's list
// At most four of these trainers can play at once on one server. Run parts together only when their numbers add up to
// four or less, so run towns only beside gate or crowd, and battles alone.
// WG_ELF is the ELF of the game that the server runs.
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { chromium } from 'playwright-core';
import { answerInvite, setSpeed } from '../npc/page.js';
import { pack } from '../web/save-check.js';
import { healths, linkPlayer, seeded } from './link-player.js';
import { trainerSave } from './trainers.js';

const origin = process.env.WG_ORIGIN, [part = 'npcs', shots] = process.argv.slice(2);
assert.equal(new URL(origin).hostname, 'localhost');
const browser = await chromium.launch({ channel: 'chrome', args: ['--mute-audio',
  '--disable-background-timer-throttling', '--disable-renderer-backgrounding', '--disable-backgrounding-occluded-windows'] });
// "battles" reads and changes the running game through the symbols of the ELF it was built from.
const elf = ['battles', 'link'].includes(part) && process.env.WG_ELF;
const names = elf && execFileSync('arm-none-eabi-nm', [elf], { encoding: 'utf8', maxBuffer: 1 << 28 })
  .split('\n').map(line => line.split(' ')).map(([address, , name]) => [name, parseInt(address, 16)]);
const symbols = elf && Object.fromEntries(names);
const INTR_VBLANK = 4;
const DIRS = { ArrowRight: [1, 0, 4], ArrowLeft: [-1, 0, 3], ArrowUp: [0, -1, 2], ArrowDown: [0, 1, 1] };

async function trainer(n, injects) {
  const context = await browser.newContext({ deviceScaleFactor: 2 }), page = await context.newPage();
  const t = { __proto__: proto, page, peers: new Map(), sent: [], got: [], state: null, errors: [] };
  page.on('pageerror', e => t.errors.push(e.message));
  if (elf) await page.addInitScript(() => {
    const Memory = WebAssembly.Memory;
    WebAssembly.Memory = function (options) { return window.gameMemory = new Memory(options); };
    WebAssembly.Memory.prototype = Memory.prototype;
  });
  // Two linked games never run faster than 1x for a player. Here the emulator itself does.
  if (part === 'link') await page.route('**/bridge.js*', async r => {
    const response = await r.fetch();
    await r.fulfill({ response, body: (await response.text()).replace('  return core;\n}', '  return window.core = core;\n}') });
  });
  if (injects) await page.addInitScript(() => {
    window.WebSocket = class extends WebSocket { constructor(...args) { super(...args); window.worldSocket = this; } };
  });
  t.inject = m => page.evaluate(data => window.worldSocket.dispatchEvent(new MessageEvent('message', { data })), JSON.stringify(m));
  page.on('websocket', ws => {
    ws.on('framereceived', ({ payload }) => {
      if (typeof payload !== 'string') return;
      const m = JSON.parse(payload);
      if (m.type === 'hello') { t.id = m.id; t.peers = new Map(m.players.map(p => [p.id, p])); }
      else if (m.type === 'player') t.peers.set(m.player.id, m.player);
      else if (m.type === 'left') t.peers.delete(m.id);
      if (m.type !== 'player') t.got.push(m);
    });
    ws.on('framesent', ({ payload }) => {
      if (typeof payload !== 'string') return;
      const m = JSON.parse(payload);
      if (m.type === 'state') t.state = m; else t.sent.push(m);
    });
  });
  page.setDefaultTimeout(10000);
  const keys = async (until, label) => {
    for (let i = 0; i < 120; i++) {
      if (await until()) return;
      await page.keyboard.press(i % 10 ? 'KeyZ' : 'Enter', { delay: 60 });
      await page.waitForTimeout(100);
    }
    throw Error(label + ' ' + t.errors + ' ' + await page.locator('#loading').textContent());
  };
  const called = process.env.WG_NAMES?.split(',')[n - 1];
  t.signIn = async () => {
    t.state = null;
    await page.goto(origin);
    // A page that has signed in before goes on without asking for the name.
    const name = page.locator('#nameInput'), loading = page.locator('#loading');
    await name.or(loading).filter({ visible: true }).first().waitFor();
    if (await name.isVisible() || await name.waitFor({ timeout: 3000 }).then(() => true, () => false)) {
      await name.fill(called);
      await name.press('Enter');
    }
    await loading.waitFor({ state: 'hidden', timeout: 120000 });
    await keys(() => t.state?.ready, 'the field');
  };
  if (called) {
    await t.signIn();
    return t;
  }
  const build = await (await page.request.get(origin + '/build.json')).json();
  await page.goto(origin + '/?agent=1');
  await page.locator('#loading').waitFor({ state: 'hidden' });
  const url = origin + '/api/v1/', headers = { Origin: origin, 'X-Game': 'wizardgang-v1', 'X-Profile': 'local' };
  const { account } = await (await page.request.get(url + 'session', { headers })).json();
  const flash = await trainerSave(n);
  const data = Buffer.from(await pack(build, 'Lobby', flash, new Uint8Array()).arrayBuffer());
  assert((await page.request.put(url + 'slots/' + build.saveId, { data, headers: { ...headers, 'X-Profile': account,
    'X-Revision': '0', 'Content-Type': 'application/octet-stream' } })).ok());
  await page.reload();
  await page.locator('#loading').waitFor({ state: 'hidden' });
  await keys(() => page.locator('#worldButton').isVisible(), 'field');
  await t.until(() => t.state?.ready, 'ready');
  return t;
}
const proto = {
  // Through the world panel. Landing loads the map again: a trainer saved on an older Plaza map
  // sees its people where they stood then until that happens.
  async teleport(other) {
    const { x, y } = this.state;
    if (await this.page.locator('#worldPanel').isHidden()) await this.page.locator('#worldButton').click();
    // Test trainers share names. The panel lists its rows in the order of the World's messages.
    const row = [...this.peers.values()].filter(p => p.name === other.name).findIndex(p => p.id === other.id);
    await this.page.locator('.trainer').filter({ hasText: other.name }).nth(row).getByRole('button', { name: 'Teleport' }).click();
    await this.until(() => this.state.ready && (this.state.x !== x || this.state.y !== y), 'teleport', 10000);
    await this.page.locator('#worldButton').click();
    await this.page.waitForTimeout(800);
  },
  // Walk to a tile of the open floor, around whoever is in the way.
  async goto(x, y) {
    for (let i = 0; i < 150; i++) {
      const dx = x - this.state.x, dy = y - this.state.y;
      if (!dx && !dy) return;
      const wide = dx && (dx > 0 ? 'ArrowRight' : 'ArrowLeft'), tall = dy && (dy > 0 ? 'ArrowDown' : 'ArrowUp');
      const order = i % 2 ? [wide, tall] : [tall, wide];
      if (!(order[0] && await this.step(order[0])) && !(order[1] && await this.step(order[1]))) await this.step(Object.keys(DIRS)[i % 4]);
    }
    throw Error('Never reached ' + [x, y] + ' from ' + [this.state.x, this.state.y]);
  },
  async until(test, label, ms = 8000) {
    for (const end = Date.now() + ms; Date.now() < end; await this.page.waitForTimeout(40)) if (await test()) return;
    throw Error('Timed out: ' + label + ' ' + JSON.stringify({ state: { ...this.state, rentals: undefined }, got: this.got.slice(-4),
      toast: await this.page.locator('#toast').textContent(), errors: this.errors }));
  },
  npcs() { return [...this.peers.values()].filter(p => p.npc); },
  async shot(name) { if (shots) await this.page.locator('#screen').screenshot({ path: shots + '/' + name + '.png' }); },
  // The shared world panel over the whole page, on a desktop and on a phone.
  async panel(name) {
    if (await this.page.locator('#worldPanel').isHidden()) await this.page.locator('#worldButton').click();
    if (!shots) return;
    await this.page.screenshot({ path: shots + '/' + name + '.png' });
    await this.page.setViewportSize({ width: 390, height: 844 });
    await this.page.waitForTimeout(300);
    await this.page.screenshot({ path: shots + '/' + name + '-phone.png' });
    await this.page.setViewportSize({ width: 1280, height: 720 });
  },
  // One tile, or false if something is in the way.
  async step(key) {
    const { x, y } = this.state;
    await this.page.keyboard.down(key);
    const end = Date.now() + 500;
    while (Date.now() < end && this.state.x === x && this.state.y === y) await this.page.waitForTimeout(20);
    await this.page.keyboard.up(key);
    await this.page.waitForTimeout(200);
    return this.state.x !== x || this.state.y !== y;
  },
  // Walk next to an NPC and face it. It stops for a trainer who comes close.
  async approach(pick) {
    for (let i = 0; i < 160; i++) {
      const s = this.state, p = pick();
      if (!p) { await this.page.waitForTimeout(100); continue; }
      const dx = p.x - s.x, dy = p.y - s.y;
      if (Math.abs(dx) + Math.abs(dy) === 1) {
        const [key, [, , facing]] = Object.entries(DIRS).find(([, [x, y]]) => x === dx && y === dy);
        const moved = await this.step(key);
        if (!moved && this.state.facing === facing) return { p, key, from: [this.state.x, this.state.y] };
        continue;
      }
      const wide = Object.keys(DIRS).find(k => DIRS[k][0] === Math.sign(dx) && !DIRS[k][1] && dx);
      const tall = Object.keys(DIRS).find(k => DIRS[k][1] === Math.sign(dy) && !DIRS[k][0] && dy);
      const order = Math.abs(dx) > Math.abs(dy) ? [wide, tall] : [tall, wide];
      if (!(order[0] && await this.step(order[0])) && !(order[1] && await this.step(order[1]))) await this.step(Object.keys(DIRS)[i % 4]);
    }
    throw Error('Never reached an NPC');
  },
};

// Read or write a number in the running game's EWRAM or IWRAM.
async function memory(t, name, offset, size, value) {
  const address = symbols[name] + offset;
  assert(address, 'no symbol ' + name);
  return t.page.evaluate(async ({ address, size, value, mailbox, intr, vblankCallback, vblanks }) => {
    const heap = new DataView(window.gameMemory.buffer);
    // Of every copy, the live EWRAM is the one whose mailbox changes.
    if (!window.ewram) {
      const words = new Uint32Array(window.gameMemory.buffer), found = [];
      for (let i = words.indexOf(0x31485845); i >= 0; i = words.indexOf(0x31485845, i + 1))
        if (words[i + 1] === 1 && words[i + 4] === 1 && !words[i + 5]) found.push(i);
      const copy = i => words.slice(i, i + words[i + 2] / 4).join();
      const before = found.map(copy);
      await new Promise(done => setTimeout(done, 200));
      const live = found.filter((at, i) => copy(at) !== before[i]);
      if (live.length !== 1) throw Error(live.length + ' live EWRAM copies of ' + found.length);
      window.ewram = live[0] * 4 - (mailbox - 0x02000000);
    }
    // The live IWRAM is the copy whose vblank counter moves; emulator snapshots hold others.
    if (!window.iwram && address >= 0x03000000) {
      const words = new Uint32Array(window.gameMemory.buffer), found = [];
      for (let i = words.indexOf(intr); i >= 0; i = words.indexOf(intr, i + 1)) found.push(i * 4 - (vblankCallback - 0x03000000));
      const count = base => base >= 0 && base % 4 === 0 && base + 0x8000 <= heap.byteLength ? heap.getUint32(base + vblanks - 0x03000000, true) : 0;
      const before = found.map(count);
      await new Promise(done => setTimeout(done, 200));
      window.iwram = found.find((base, i) => count(base) > before[i] && count(base) < before[i] + 60);
      if (window.iwram === undefined) throw Error('No live IWRAM among ' + found.length);
    }
    const at = address >= 0x03000000 ? window.iwram + address - 0x03000000 : window.ewram + address - 0x02000000;
    if (value === undefined) return size === 2 ? heap.getUint16(at, true) : heap.getUint32(at, true);
    size === 2 ? heap.setUint16(at, value, true) : heap.setUint32(at, value, true);
  }, { address, size, value, mailbox: symbols.gHostMailbox,
    intr: symbols.VBlankIntr + 1, vblankCallback: symbols.gIntrTable + 4 * INTR_VBLANK, vblanks: symbols.gMain + 0x24 });
}
// A block of the running game's memory. mGBA keeps IWRAM right behind EWRAM.
async function block(t, name, offset, size) {
  const address = symbols[name] + offset;
  if (!await t.page.evaluate(() => window.ewram)) await memory(t, 'gHostMailbox', 0, 4);
  return Buffer.from(await t.page.evaluate(({ address, size }) => {
    const at = window.ewram + (address >= 0x03000000 ? 0x40000 + address - 0x03000000 : address - 0x02000000);
    return [...new Uint8Array(window.gameMemory.buffer, at, size)];
  }, { address, size }));
}
const CLOCK = { start: 4, turn: 8, total: 12, owed: 20 }, HP = 42, MOVES = 12, MON = 0x230 / 4;
const passed = (t, name, offset, seconds) => memory(t, 'gMain', 0x24, 4)
  .then(now => memory(t, name, offset, 4, (now - seconds * 60) >>> 0));
const inScene = async t => await memory(t, 'gMain', 4, 4) === symbols.BattleMainCB2 + 1;
const tap = async (t, key, ms = 250) => { await t.page.keyboard.press(key, { delay: 60 }); await t.page.waitForTimeout(ms); };
async function challenge(t) {
  t.sent.length = t.got.length = 0;
  for (let tries = 0; tries < 6 && !t.got.some(m => m.type === 'match'); tries++) {
    await t.approach(() => t.npcs().filter(v => v.mode === 1 && !v.match)
      .sort((m, n) => Math.abs(m.x - t.state.x) + Math.abs(m.y - t.state.y) - Math.abs(n.x - t.state.x) - Math.abs(n.y - t.state.y))[0]);
    for (let i = 0; i < 12 && !t.sent.some(m => m.type === 'invite'); i++) await tap(t, 'KeyZ', 700);
    await t.until(() => t.got.some(m => m.type === 'match'), 'match', 5000).catch(async () => {
      t.sent.length = 0;
      for (let i = 0; i < 4; i++) await tap(t, 'KeyX', 500); // a busy trainer says so, and the text holds the field
    });
  }
  await t.until(() => t.sent.some(m => m.type === 'native'), 'the game takes the match');
  await t.page.waitForTimeout(2500);
}
async function pickThree(t) {
  for (let i = 0; i < 3; i++) { await tap(t, 'KeyZ', 900); await tap(t, 'KeyZ', 900); if (i < 2) await tap(t, 'ArrowDown', 300); }
  await tap(t, 'KeyZ', 1500);
  await t.until(() => inScene(t), 'battle', 20000);
}
// Through the opening words, up to the player's choice: the clock is running.
async function turn(t) {
  for (let i = 0; i < 100; i++) {
    if (await memory(t, 'sClock', CLOCK.owed, 2) & 0xff) return void await t.page.waitForTimeout(400);
    await tap(t, 'KeyZ', 200);
  }
  throw Error('no choice came up');
}
// The match ends with this outcome, the party is the checked-in six again and the trainer can walk.
async function ended(t, name, outcome, ms = 60000) {
  await t.until(() => t.sent.some(m => m.type === 'leave'), name + ' ends', ms);
  // The last A may have reached the field and spoken to somebody.
  for (let i = 0; i < 12 && !t.state?.ready; i++) await tap(t, 'KeyX', 700);
  const got = t.sent.find(m => m.type === 'leave').outcome;
  await t.until(() => t.state?.ready && t.state.arena, name + ' returns', 10000);
  await t.page.waitForTimeout(1200);
  await t.shot(name + '-after');
  assert.equal(await memory(t, 'gPlazaExhibition', 0, 4) & 0xff, 0, 'the match is still held');
  assert(outcome.includes(got), name + ' outcome ' + got);
  let moved = false;
  for (const key of Object.keys(DIRS)) moved ||= await t.step(key);
  assert(moved, name + ': stuck');
  console.log(name, 'ended', got, JSON.stringify(await t.page.locator('#toast').textContent()));
}
// Wins with one hit each: the rival never has more than 1 HP, and one's own Pokémon is healed until it faints.
async function beat(t) {
  for (let i = 0, end = Date.now() + 300000; Date.now() < end && !t.sent.some(m => m.type === 'leave'); i++) {
    if (await memory(t, 'gBattleMons', MON + HP, 2) > 1) await memory(t, 'gBattleMons', MON + HP, 2, 1);
    const [hp, max] = await Promise.all([HP, HP + 4].map(at => memory(t, 'gBattleMons', at, 2)));
    if (hp && hp < max) await memory(t, 'gBattleMons', HP, 2, max);
    // Fake Out comes first for some and works only once: put the second move in its place.
    await memory(t, 'gBattleMons', MOVES, 2, await memory(t, 'gBattleMons', MOVES + 2, 2));
    if (await inScene(t)) await tap(t, 'KeyZ', 100);
    else { // a replacement: not the first slot, which fainted
      await t.shot('win-replace');
      await tap(t, i % 2 ? 'ArrowDown' : 'ArrowRight', 200); await tap(t, 'KeyZ', 300); await tap(t, 'KeyZ', 600);
    }
    if (i % 25 === 0) await t.shot('win-' + i);
  }
}
async function battles() {
  const name = t => t.name;
  assert(elf, 'WG_ELF is not set');
  const runs = {
    // Loses a Pokémon at once and sends the next.
    async faint(t, speed = '1') {
      await challenge(t); await pickThree(t);
      await turn(t);
      await setSpeed(t.page, speed);
      for (const end = Date.now() + 60000; Date.now() < end && await inScene(t);) {
        if (await memory(t, 'gBattleMons', HP, 2) > 1) await memory(t, 'gBattleMons', HP, 2, 1);
        await tap(t, 'KeyZ', 200);
      }
      await t.page.waitForTimeout(1500); await t.shot(name(t) + '-party');
      await tap(t, 'ArrowRight', 300); await tap(t, 'KeyZ', 500); await t.shot(name(t) + '-menu'); await tap(t, 'KeyZ', 6000);
      await t.shot(name(t) + '-sent');
      await t.until(() => inScene(t), name(t) + ' sends the next Pokémon');
      assert(await memory(t, 'gBattleMons', HP, 2) > 1, 'nobody was sent out');
    },
    fast: t => runs.faint(t, '8'),
    async win(t) {
      await challenge(t); await pickThree(t);
      await setSpeed(t.page, '8');
      await beat(t);
      await ended(t, 'win', [1]);
    },
    // Touches nothing: the preview clock picks, then an empty player clock makes every choice.
    async idle(t) {
      await challenge(t);
      await t.page.waitForTimeout(500);
      await t.shot('idle-preview');
      await passed(t, 'sPlazaPreview', 8, 88);
      await t.until(() => inScene(t), 'battle after the preview clock', 20000);
      await turn(t);
      await t.shot('idle-clock');
      await tap(t, 'ArrowDown'); await tap(t, 'KeyZ', 1800); // the party screen, when the turn runs out
      await t.shot('idle-party');
      await memory(t, 'sClock', CLOCK.turn, 4, 44 * 60);
      await t.page.waitForTimeout(3500);
      await t.shot('idle-forced');
      await setSpeed(t.page, '8');
      await memory(t, 'sClock', CLOCK.total, 4, 7 * 60 * 60);
      for (let i = 0; i < 400 && !t.sent.some(m => m.type === 'leave'); i++) {
        await t.page.waitForTimeout(700);
        if (i % 8 === 0) await t.shot('idle-' + String(i).padStart(3, '0'));
        await t.page.keyboard.press('KeyX', { delay: 40 }); // B only moves text along
      }
      await ended(t, 'idle', [1, 2]);
    },
    async time(t) {
      await challenge(t); await pickThree(t);
      await turn(t);
      await tap(t, 'KeyZ', 600); // the clock runs out over the move list
      await passed(t, 'sClock', CLOCK.start, 20 * 60 - 5);
      await t.page.waitForTimeout(1500);
      await t.shot('time-low');
      await t.page.waitForTimeout(6000);
      await t.shot('time-up');
      for (let i = 0; i < 20 && !t.sent.some(m => m.type === 'leave'); i++) { await tap(t, 'KeyZ', 500); if (i < 3) await t.shot('time-' + i); }
      await ended(t, 'time', [1, 2, 3]);
    },
    async quit(t) {
      await challenge(t);
      await tap(t, 'KeyS', 2000); await t.shot('quit-rival');
      await tap(t, 'KeyZ', 900); await tap(t, 'KeyZ', 2000); await t.shot('quit-summary');
      await tap(t, 'KeyX', 2500); await tap(t, 'KeyX', 600);
      await tap(t, 'KeyX', 2500); await t.shot('quit-own'); // B turns back to the own page
      await tap(t, 'KeyX', 1200); await t.shot('quit-cancel');
      for (let i = 0; i < 4 && !t.sent.some(m => m.type === 'leave'); i++) await tap(t, 'KeyZ', 1500);
      await ended(t, 'cancel', [2]);
      await challenge(t); await pickThree(t);
      await turn(t);
      await tap(t, 'ArrowDown'); await tap(t, 'ArrowRight'); await tap(t, 'KeyZ', 2500);
      await t.shot('quit-run');
      for (let i = 0; i < 8 && !t.sent.some(m => m.type === 'leave'); i++) { // NO is the default
        if (i === 2) await tap(t, 'ArrowUp', 300);
        await tap(t, 'KeyZ', 1500); await t.shot('quit-run-' + i);
      }
      await ended(t, 'run', [2]);
    },
  };
  const only = process.env.WG_ONLY?.split(',') ?? Object.keys(runs);
  const run = async (name, i) => {
    const t = await trainer(i + 1);
    t.name = name;
    try {
      await checkIn(t);
      await runs[name](t);
      assert.deepEqual(t.errors, []);
    } catch (error) { await t.shot(name + '-failed'); throw error; }
    finally { await t.page.context().close(); }
  };
  // Four at a time: there are no more places, and each one leaves its place when it is done.
  const results = [];
  for (let i = 0; i < only.length; i += 4) results.push(...await Promise.allSettled(only.slice(i, i + 4).map(run)));
  results.forEach((r, i) => r.reason && console.error(only[i], 'FAILED', r.reason.message));
  assert(results.every(r => !r.reason));
}
// Walk up to a trainer who battles, press A and watch.
async function watch(t, pick) {
  const { p } = await t.approach(pick);
  for (let i = 0; i < 12 && !t.sent.some(m => m.type === 'watch'); i++) {
    await tap(t, 'KeyZ', 700);
    if (i < 3) await t.shot('watch-' + i);
  }
  assert.equal(t.sent.find(m => m.type === 'watch')?.id, p.id);
  await t.until(() => t.page.evaluate(() => document.querySelector('#stream').naturalWidth > 0), 'stream');
}
// The match a server started with --battles keeps going: A on either Agent shows it, until it ends.
async function court() {
  const t = await trainer(1), rival = p => p.match && [...t.peers.values()].find(o => o.match === p.match && o.id !== p.id);
  await checkIn(t);
  const wanted = process.env.WG_ONLY ?? 'AgentB', agent = () => [...t.peers.values()].find(p => p.name === wanted);
  await t.until(() => agent()?.sharing, wanted + ' battles', 60000);
  const names = [wanted, rival(agent())?.name].join(' against ');
  await watch(t, agent);
  const from = Date.now();
  for (let i = 0; await t.page.locator('#stream').isVisible() && Date.now() - from < 20 * 60000; i++) {
    if (i % 5 === 0) await t.shot('court-' + String(i).padStart(4, '0'));
    await t.page.waitForTimeout(1000);
  }
  console.log('Watched', names, 'for', (Date.now() - from) / 1000 | 0, 's to its end', JSON.stringify(await t.page.locator('#toast').textContent()));
  assert(!agent().match, 'the battle goes on without its watcher');
  await t.until(() => t.state?.ready && t.state.arena, 'the watcher can walk', 10000);
  await t.shot('court-after');
  assert.deepEqual(t.errors, []);
}
async function npcs() {
  const [a, b] = await Promise.all([trainer(1), trainer(2)]);
  await Promise.all([a, b].map(t => checkIn(t)));
  assert.equal(a.npcs().length, 4);
  await a.shot('field');
  // Bump: holding toward an NPC never enters its tile, and A opens its dialog.
  let { p, key } = await a.approach(() => a.npcs().filter(v => v.mode === 1 && !v.match)
    .sort((m, n) => Math.abs(m.x - a.state.x) + Math.abs(m.y - a.state.y) - Math.abs(n.x - a.state.x) - Math.abs(n.y - a.state.y))[0]);
  const { x, y } = a.state;
  await a.page.keyboard.press(key, { delay: 400 });
  assert.deepEqual([a.state.x, a.state.y], [x, y], 'walked through an NPC');
  console.log('Blocked by', p.name, 'at', p.x, p.y, 'from', x, y);
  for (let i = 0; i < 12 && !a.sent.some(m => m.type === 'invite'); i++) {
    await a.page.keyboard.press('KeyZ', { delay: 60 });
    await a.page.waitForTimeout(700);
    if (i < 3) await a.shot('talk-' + i);
  }
  assert(a.sent.some(m => m.type === 'invite'), 'A never led to a challenge');
  // Walk off straight away: the invitation must survive it.
  await a.page.keyboard.press(Object.keys(DIRS).find(k => k !== key), { delay: 500 });
  await a.until(() => a.got.some(m => m.type === 'match'), 'match');
  const id = a.got.findLast(m => m.type === 'match').id;
  const npc = a.npcs().find(v => v.match === id);
  console.log('Challenged', npc.name, 'from the field');
  await a.until(() => a.sent.some(m => m.type === 'native'), 'the game takes the match');
  assert(await a.page.locator('#worldPanel').isHidden() && !await a.page.locator('#choices button').count(), 'browser battle buttons');
  await a.page.waitForTimeout(2500);
  await a.shot('pick');
  const press = async (key, ms = 900) => { await a.page.keyboard.press(key, { delay: 60 }); await a.page.waitForTimeout(ms); };
  // R turns to the rival's six and back.
  await press('KeyS', 2000);
  await a.shot('rival');
  await press('KeyS', 2000);
  for (let i = 0; i < 3; i++) { // each: open the menu, ENTER, next slot
    await press('KeyZ');
    if (!i) { await a.shot('pick-menu'); await press('ArrowDown', 300); await press('ArrowUp', 300); }
    await press('KeyZ');
    if (i < 2) await press('ArrowDown', 300);
  }
  await a.shot('picked');
  await press('KeyZ', 9000); // the cursor moved to CONFIRM
  await a.shot('battle');
  await b.until(() => b.peers.get(npc.id)?.sharing, 'NPC offers the stream');
  assert(await a.page.locator('#share').isHidden() && !a.sent.some(m => m.type === 'share'), 'shared by hand');
  await b.panel('court-panel');
  await b.page.locator('#worldButton').click();
  // The second trainer finds the same NPC still standing there and watches through it.
  await watch(b, () => b.peers.get(npc.id));
  await b.shot('stream');
  await b.page.keyboard.press('KeyX', { delay: 60 });
  await b.until(() => b.page.locator('#stream').isHidden(), 'B leaves the battle', 2000);
  assert(await a.page.evaluate(() => !document.querySelector('#battle').hidden), 'the battle ended with its spectator');
  console.log('Watched', npc.name, 'through its own dialog and left with B');
  await a.page.evaluate(() => document.getElementById('leave').click()); // out of sight in the Plaza
  await a.until(() => a.page.locator('#battle').isHidden(), 'battle over', 15000);
  await a.until(() => a.state?.ready, 'back in the field');
  await a.page.waitForTimeout(1000);
  await a.shot('after');
  assert.deepEqual([...a.errors, ...b.errors], []);
  console.log('Both trainers are back in the field.');
}
// From the court through the door at the top of the carpet, to the vendors' own map.
async function enterVendors(t) {
  const court = t.state.map;
  await t.goto(15, 2);
  for (let i = 0; i < 6 && t.state.map === court; i++) await t.step('ArrowUp');
  // Nobody can be challenged there, so the state is free and never ready.
  await t.until(() => t.state.map !== court && t.state.free, 'the vendors', 10000);
}
// (11,5) is the floor in front of the held item clerk.
async function vendor() {
  const [a, b] = await Promise.all([trainer(1), trainer(2)]);
  await Promise.all([checkIn(a), checkIn(b)]);
  await enterVendors(a);
  await a.goto(11, 5);
  await enterVendors(b);
  assert.equal(a.state.map, b.state.map);
  await b.goto(12, 5);
  await a.page.keyboard.press('ArrowUp', { delay: 60 });
  await a.page.waitForTimeout(500);
  await a.shot('vendor-a'); await b.shot('vendor-b');
  assert.deepEqual([a.state.x, a.state.y, b.state.x, b.state.y], [11, 5, 12, 5]);
  const seen = () => { const { mode, map, x, y } = b.peers.get(a.id); return [mode, map, x, y]; };
  assert.deepEqual(seen(), [1, a.state.map, 11, 5], 'the World hides the trainer at the counter');
  await b.panel('vendor-panel');
  if (await b.page.locator('#worldPanel').isVisible()) await b.page.locator('#worldButton').click();
  for (let i = 0; i < 4; i++) {
    await a.page.keyboard.press('KeyZ', { delay: 60 });
    await a.page.waitForTimeout(900);
  }
  await a.shot('vendor-open');
  assert(a.state.free === false, 'the clerk never answered');
  console.log('Desk open, state', JSON.stringify({ mode: a.state.mode, free: a.state.free }));
  // Everyone else still sees the trainer at the counter, and cannot walk through them.
  assert.deepEqual(seen(), [1, a.state.map, 11, 5], 'the trainer left the map');
  assert(!await b.step('ArrowLeft'), 'walked through the trainer at the counter');
  await b.shot('vendor-seen');
  for (let i = 0; i < 12 && !a.state.free; i++) {
    await a.page.keyboard.press('KeyX', { delay: 60 });
    await a.page.waitForTimeout(700);
  }
  await a.shot('vendor-closed');
  assert(a.state.free, 'the desk never closed');
  console.log('Seen at the counter throughout and free again once the desk is closed.');
  assert.deepEqual([...a.errors, ...b.errors], []);
}
// Check in at the center gate from below, taking the first team offered.
async function checkIn(t, team = 0) {
  if (t.state.arena) return;
  await t.goto(15, 18);
  for (let i = 0; i < 30 && !(t.state.arena && t.state.ready); i++) {
    await t.page.keyboard.press(i % 6 ? 'KeyZ' : 'ArrowUp', { delay: 60 });
    await t.page.waitForTimeout(800);
    if (!i) for (let n = 0; n < team; n++) await tap(t, 'ArrowDown');
    if (!i && team) await t.shot('team-' + team);
    if (part === 'gate') await t.shot('check-in-' + String(i).padStart(2, '0'));
  }
  assert(t.state.arena && t.state.ready, 'never checked in');
}
async function gate() {
  const a = await trainer(1);
  console.log('Loaded at', JSON.stringify({ ...a.state, rentals: undefined }));
  await a.shot('loaded');
  await checkIn(a);
  console.log('Checked in at', a.state.x, a.state.y);
}
// Through the door at the south end of the carpet, to Littleroot Town.
async function leavePlaza(t) {
  const plaza = t.state.map;
  await t.goto(15, 23);
  for (let i = 0; i < 6 && t.state.map === plaza; i++) await t.step('ArrowDown');
  await t.until(() => t.state.map !== plaza && t.state.ready, 'outside the Plaza', 10000);
  await t.page.waitForTimeout(1000);
  await t.step('ArrowDown');
}
// One trainer leaves the Plaza for Littleroot Town, another teleports there, and the first teleports back.
async function towns() {
  const [a, b, c] = await Promise.all([trainer(3), trainer(4), trainer(3)]); // c stays
  const beside = (m, n) => m.state.map === n.state.map && Math.abs(m.state.x - n.state.x) + Math.abs(m.state.y - n.state.y) === 1;
  const plaza = a.state.map;
  await c.goto(12, 21);
  // The game teleports only to a town the trainer has been to, so the first one goes there and back.
  await leavePlaza(a);
  await a.step('ArrowUp');
  for (let i = 0; i < 12 && a.state.map !== plaza; i++) await tap(a, 'KeyZ', 700); // the statue asks, and YES comes first
  await a.until(() => a.state.map === plaza && a.state.ready, 'back in the Plaza', 10000);
  await a.goto(18, 21); // off the carpet
  await leavePlaza(b);
  for (const [from, to, name] of [[a, b, 'to-town'], [b, c, 'to-plaza']]) {
    await from.teleport(from.peers.get(to.id));
    await from.until(() => beside(from, to) && from.state.ready, 'beside them', 10000);
    await from.shot(name);
    let moved = false;
    for (const key of Object.keys(DIRS)) moved ||= await from.step(key);
    assert(moved, 'cannot walk away');
    console.log(name, from.state.place, from.state.map, from.state.x, from.state.y);
  }
  assert.deepEqual([...a.errors, ...b.errors, ...c.errors], []);
}
// Made up trainers around one real one, told to its page only.
async function crowd() {
  const a = await trainer(1, true);
  await a.goto(16, 14);
  await a.teleport(a.npcs().find(p => Math.abs(p.x - 16) + Math.abs(p.y - 14) > 3));
  await a.goto(10, 11); // eight clerks in range: the fewest objects left
  await a.page.waitForTimeout(500);
  await a.shot('crowd-before');
  const look = a.npcs()[0], spots = [[10, 9], [11, 11], [9, 11], [10, 13], [12, 9], [13, 11], [8, 9], [12, 13]];
  spots.forEach(([x, y], i) => a.inject({ type: 'player', player: { ...look, id: 'crowd-' + i, name: 'Crowd' + i, x, y, facing: 1, npc: undefined } }));
  await a.page.waitForTimeout(2500);
  await a.shot('crowd');
  const drawn = [];
  for (const [x, y] of [[11, 11], [9, 11]]) {
    const from = [a.state.x, a.state.y];
    await a.step(x > from[0] ? 'ArrowRight' : 'ArrowLeft');
    drawn.push(a.state.x === from[0]);
    if (a.state.x !== from[0]) await a.goto(...from);
  }
  console.log('Neighbours that block:', drawn.join(', '));
  await a.shot('crowd-after');
  assert(a.state.ready, 'stuck in the crowd');
  assert.deepEqual(a.errors, []);
  assert(drawn.every(Boolean), 'the nearest trainers are not drawn');
}
async function people() {
  const [a, b] = await Promise.all([trainer(3), trainer(4)]);
  const other = () => a.peers.get(b.id);
  const apart = () => Math.abs(a.state.x - b.state.x) + Math.abs(a.state.y - b.state.y);
  console.log('At', a.state.place, a.state.map, a.state.x, a.state.y, 'and', b.state.map, b.state.x, b.state.y);
  assert.equal(a.state.map, b.state.map);
  // Walk apart, then teleport back through the panel.
  for (let i = 0; i < 24 && apart() < 5; i++) await b.step(['ArrowDown', 'ArrowRight', 'ArrowLeft'][i % 3]);
  console.log('Apart', apart());
  await a.panel('people-panel');
  await a.page.locator('.trainer').filter({ hasText: other().name }).getByRole('button', { name: 'Teleport' }).click();
  await a.until(() => apart() === 1 && a.state.ready, 'teleport', 10000);
  await a.page.waitForTimeout(700);
  await a.shot('people-teleported');
  console.log('Teleported beside', other().name);
  const { key } = await a.approach(other);
  const from = [a.state.x, a.state.y], to = [b.state.x, b.state.y];
  await a.page.keyboard.press(key, { delay: 400 });
  assert.deepEqual([a.state.x, a.state.y], from, 'walked through a trainer');
  // Every side of the other trainer, seen from both games.
  for (const [name, [dx, dy]] of Object.entries(DIRS)) {
    const at = () => a.state.x === to[0] + dx && a.state.y === to[1] + dy;
    for (let i = 0; i < 12 && !at(); i++) {
      const wantX = to[0] + dx - a.state.x, wantY = to[1] + dy - a.state.y;
      const moves = [wantX > 0 && 'ArrowRight', wantX < 0 && 'ArrowLeft', wantY > 0 && 'ArrowDown', wantY < 0 && 'ArrowUp',
        'ArrowUp', 'ArrowLeft', 'ArrowDown', 'ArrowRight'].filter(Boolean);
      for (const move of moves) if (await a.step(move)) break;
      assert(apart() > 0, 'two trainers in one tile');
    }
    await a.page.waitForTimeout(300);
    console.log(name, at() ? 'reached' : 'not reachable', a.state.x, a.state.y);
    if (at()) { await a.shot('people-a-' + name); await b.shot('people-b-' + name); }
  }
  const again = await a.approach(other);
  await a.page.keyboard.press('KeyZ', { delay: 60 });
  await a.page.waitForTimeout(900);
  await a.shot('people-talk');
  for (let i = 0; i < 8 && !b.got.some(m => m.type === 'invite'); i++) {
    await a.page.keyboard.press('KeyZ', { delay: 60 });
    await a.page.waitForTimeout(700);
  }
  await b.until(() => b.got.some(m => m.type === 'invite'), 'A on a trainer invites them');
  await b.shot('people-invite');
  await answerInvite(b.page, false);
  // The game says "declined." and holds the player until a button closes the box.
  await a.until(() => a.got.some(m => m.type === 'invite_result' && m.result === 'declined'), 'the answer');
  await a.page.waitForTimeout(1500);
  await a.shot('people-declined');
  await a.page.keyboard.press('KeyX', { delay: 60 });
  await a.page.waitForTimeout(500);
  // Hold on for longer than a second: the other trainer makes way.
  await a.page.keyboard.down(again.key);
  await a.until(() => a.state.x !== again.from[0] || a.state.y !== again.from[1], 'pushed past', 4000);
  await a.page.keyboard.up(again.key);
  await a.page.waitForTimeout(300);
  await a.shot('people-pushed');
  for (const move of Object.keys(DIRS)) if (await a.step(move)) break;
  await a.page.waitForTimeout(1500);
  await a.shot('people-after');
  // A duel from the panel, accepted in the game, starts in both. In the Plaza the page offers none,
  // so both leave through the door at the south end of the carpet first.
  assert.equal(await a.page.locator('.trainer').getByRole('button', { name: 'Duel' }).count(), 0, 'a duel offered in the Plaza');
  for (const t of [a, b]) await leavePlaza(t);
  console.log('Outside at', a.state.place, a.state.map, a.state.x, a.state.y, 'and', b.state.map, b.state.x, b.state.y);
  assert(apart() > 0, 'two trainers in one tile');
  // B asks this time: a No blocks the same trainer's next challenge for five minutes.
  await b.panel('people-duel');
  await b.page.locator('.trainer').filter({ hasText: b.peers.get(a.id).name }).getByRole('button', { name: 'Duel' }).first().click();
  await a.page.locator('#game[data-invite]').waitFor();
  await a.page.waitForTimeout(1500);
  await a.shot('people-question');
  await answerInvite(a.page, true);
  await Promise.all([a, b].map(t => t.until(() => t.got.some(m => m.type === 'match'), 'the duel')));
  await b.until(() => b.sent.some(m => m.type === 'native'), 'the game takes the duel');
  await b.page.waitForTimeout(3000);
  await b.shot('people-battle');
  console.log('A duel was accepted in the game');
  assert.deepEqual([...a.errors, ...b.errors], []);
}

// Two players on the court, through the World: one walks up to the other and challenges them.
async function link() {
  assert(elf, 'WG_ELF is not set');
  const KEYS = { a: 'KeyZ', b: 'KeyX', start: 'Enter', select: 'ShiftRight', up: 'ArrowUp', down: 'ArrowDown', left: 'ArrowLeft', right: 'ArrowRight' };
  const all = new Map();
  for (const [name, address] of names) all.set(name, [...all.get(name) ?? [], address]);
  const pair = await Promise.all([trainer(1, true), trainer(2, true)]);
  for (const [i, t] of pair.entries()) Object.assign(t, { name: 'ab'[i], read: (...args) => block(t, ...args) });
  const teams = (process.env.WG_TEAMS ?? '0,0').split(',').map(Number);
  await Promise.all(pair.map((t, i) => checkIn(t, teams[i])));
  const seat = t => t.got.findLast(m => m.type === 'match').host ? 0 : 1;
  async function meet([a, b]) {
    for (const t of pair) t.sent.length = t.got.length = 0;
    for (let tries = 0; tries < 5 && !b.got.some(m => m.type === 'invite'); tries++) {
      await a.approach(() => a.peers.get(b.id));
      for (let i = 0; i < 6 && !b.got.some(m => m.type === 'invite'); i++) await tap(a, 'KeyZ', 700);
    }
    await answerInvite(b.page, true);
    await Promise.all(pair.map(t => t.until(() => t.sent.some(m => m.type === 'native'), 'the game takes the match', 15000)));
    await a.page.waitForTimeout(2500);
  }
  const enter = async () => {
    await Promise.all(pair.map(async t => {
      for (let i = 0; i < 3; i++) { await tap(t, 'KeyZ', 900); await tap(t, 'KeyZ', 900); if (i < 2) await tap(t, 'ArrowDown', 300); }
      await tap(t, 'KeyZ', 1500);
      await t.until(() => inScene(t), 'battle', 30000);
    }));
  };
  // Until both are back on the court. The outcomes are what each game told the World.
  async function over(label, expected) {
    await Promise.all(pair.map(async t => {
      for (let i = 0; i < 40 && !t.got.some(m => m.type === 'end'); i++) await tap(t, 'KeyX', 500);
      for (let i = 0; i < 12 && !t.state?.ready; i++) await tap(t, 'KeyX', 700);
      await t.until(() => t.state?.ready && t.state.arena, 'back on the court', 10000);
      await t.shot(label + '-after-' + t.name);
    }));
    const said = pair.map(t => t.sent.findLast(m => m.type === 'leave')?.outcome);
    console.log(label, 'outcomes', JSON.stringify(said), JSON.stringify(await Promise.all(pair.map(t => t.page.locator('#toast').textContent()))));
    if (expected) assert(expected(...said), label + ' outcomes');
  }
  const runs = {
    // To the end, and compared every turn. WG_HP is what each player's Pokémon start with, and 0 leaves it.
    async play(dropped) {
      await meet(pair);
      const start = (process.env.WG_HP ?? '60,60').split(',').map(Number), streaks = pair.map(t => t.state.streak);
      for (const [n, t] of pair.entries()) for (let i = 0; i < 6 && start[n]; i++) await memory(t, 'gParties', i * 100 + 86, 2, start[n]);
      await enter();
      const speed = Number(process.env.WG_SPEED ?? 6);
      for (const t of pair) await t.page.evaluate(n => window.core.setFastForwardMultiplier(n), speed);
      const random = seeded(Number(process.env.WG_SEED ?? 1)), first = pair.find(t => !seat(t)), began = Date.now();
      let turns = 0, differ = 0, last = '';
      const compare = async () => {
        const views = await Promise.all(pair.map(t => healths(t.read, seat(t)))), [now, other] = views.map(v => JSON.stringify(v));
        if (now === last) return;
        const [m, n] = await Promise.all(pair.map(t => t.read('gBattleMons', 0, 400)));
        console.log('turn', ++turns, (Date.now() - began) / 1000 | 0, 's', now, now === other ? 'same' : other, m.equals(n) ? 'same' : 'state differs');
        if (now !== other || !m.equals(n)) differ++;
        last = now;
        // The second one's connection is gone for twelve seconds, and their page finds the World again.
        if (dropped && turns === 2) await pair[1].page.evaluate(() => {
          const World = window.WebSocket;
          window.WebSocket = class { readyState = 3; constructor() { setTimeout(() => this.onclose?.({ code: 1006, reason: '' }), 50); } close() {} send() {} };
          setTimeout(() => { window.WebSocket = World; }, 12000);
          window.worldSocket.close();
        });
        for (const t of pair) await t.shot('turn-' + String(turns).padStart(2, '0') + '-' + t.name);
      };
      await Promise.all(pair.map(async t => {
        const step = linkPlayer({ read: t.read, tap: (key, wait) => tap(t, KEYS[key], wait), symbols: all, seat: seat(t), random,
          sleep: ms => t.page.waitForTimeout(ms) });
        const end = Date.now() + 25 * 60000;
        while (!t.sent.some(m => m.type === 'leave') && (await inScene(t) || await memory(t, 'gMain', 4, 4)) && Date.now() < end) {
          const did = await step(t === first && compare), left = await healths(t.read, seat(t));
          if (left.some(side => side.every(hp => !hp))) // the last words, for the pictures
            for (const v of pair) await v.page.evaluate(() => window.core.setFastForwardMultiplier(1));
          if (did !== 'over') continue;
          t.last = JSON.stringify(left);
          await film(t, 'play-end', 20);
          break;
        }
      }));
      const left = pair.map(t => t.last);
      console.log('battle of', turns, 'turns,', (Date.now() - began) / 1000 | 0, 's, ends', ...left);
      for (const t of pair) await t.page.evaluate(() => window.core.setFastForwardMultiplier(1));
      await over('play', (a, b) => a && a === b);
      const won = pair.map(t => t.sent.findLast(m => m.type === 'leave').outcome === seat(t) + 1);
      console.log('win streaks', ...streaks, 'then', ...pair.map(t => t.state.streak));
      assert.deepEqual(pair.map(t => t.state.streak), streaks.map((n, i) => won[i] ? n + 1 : 0), 'win streaks');
      assert.equal(left[0], left[1], 'the last blow');
      assert.equal(differ, 0, 'turns that differ');
      if (dropped) {
        const told = pair[0].got.filter(m => m.type === 'connection').map(m => m.until ? 'away' : 'back');
        console.log('the rival was', told.join(', '));
        assert.deepEqual(told, ['away', 'back']);
      }
    },
    drop() { return runs.play(true); },
    // Both reopen the page under their names (WG_NAMES): the streaks are still theirs. The page
    // saves every 15 seconds.
    async again() {
      const before = pair.map(t => t.state.streak);
      await pair[0].page.waitForTimeout(16000);
      await Promise.all(pair.map(t => t.signIn()));
      console.log('win streaks', ...before, 'and after logging in again', ...pair.map(t => t.state.streak));
      assert.deepEqual(pair.map(t => t.state.streak), before);
    },
    // Against an Agent, to the end at full HP. The clock makes the first choice, and the second one
    // presses A on the Agent and watches until it is over.
    async agent() {
      const [t, v] = pair, { streak } = t.state, random = seeded(Number(process.env.WG_SEED ?? 1));
      await challenge(t); await pickThree(t);
      const { id } = t.got.findLast(m => m.type === 'match'), npc = t.npcs().find(p => p.match === id);
      const clock = async () => {
        await menu(t); await t.shot('agent-clock');
        const from = Date.now();
        await t.until(async () => !await asks(t, 'HandleInputChooseAction'), 'the clock chooses', 70000);
        console.log('clock chose after', (Date.now() - from) / 1000 | 0, 's');
      };
      await Promise.all([clock(), watch(v, () => v.peers.get(npc.id))]);
      await t.page.evaluate(n => window.core.setFastForwardMultiplier(n), Number(process.env.WG_SPEED ?? 6));
      const began = Date.now(), frame = () => memory(t, 'gMain', 0x24, 4);
      let turns = 0, last = '', since = await frame();
      const step = linkPlayer({ read: t.read, tap: (key, wait) => tap(t, KEYS[key], wait), symbols: all, seat: seat(t), random,
        sleep: ms => t.page.waitForTimeout(ms) });
      while (!t.sent.some(m => m.type === 'leave') && Date.now() - began < 15 * 60000) await step(async () => {
        const now = JSON.stringify(await healths(t.read, seat(t)));
        if (now === last) return;
        const at = await frame();
        console.log('turn', ++turns, (Date.now() - began) / 1000 | 0, 's', at - since, 'frames', now);
        since = at; last = now;
        await Promise.all([t, v].map((x, i) => x.shot('agent-turn-' + String(turns).padStart(2, '0') + '-' + 'ab'[i])));
      });
      await t.page.evaluate(() => window.core.setFastForwardMultiplier(1));
      const { outcome } = t.sent.find(m => m.type === 'leave');
      console.log('battle of', turns, 'turns,', (Date.now() - began) / 1000 | 0, 's, ends', JSON.stringify(await healths(t.read, seat(t))));
      await v.until(() => v.page.locator('#stream').isHidden(), 'the watcher is back', 20000);
      await v.until(() => v.state?.ready && v.state.arena, 'the watcher can walk', 10000);
      await v.shot('agent-after-b');
      await ended(t, 'agent', [1, 2]);
      console.log('win streak', streak, 'then', t.state.streak);
      assert.equal(t.state.streak, outcome === 1 ? streak + 1 : 0, 'win streak');
    },
    // Beats one Agent, which counts, and gives up against the next, which ends the streak.
    async streak() {
      const [t] = pair, { streak } = t.state;
      await challenge(t); await pickThree(t);
      await t.page.evaluate(() => window.core.setFastForwardMultiplier(6));
      await beat(t);
      await t.page.evaluate(() => window.core.setFastForwardMultiplier(1));
      await ended(t, 'win', [1]);
      console.log('win streak', streak, 'then', t.state.streak);
      assert.equal(t.state.streak, streak + 1, 'a win counts');
      await challenge(t); await pickThree(t); await menu(t);
      await tap(t, 'ArrowDown'); await tap(t, 'ArrowRight'); await tap(t, 'KeyZ', 2500); await t.shot('streak-give-up');
      await tap(t, 'ArrowUp'); await tap(t, 'KeyZ', 1500);
      for (let i = 0; i < 40 && !t.sent.some(m => m.type === 'leave'); i++) await tap(t, 'KeyX', 500);
      await ended(t, 'give up', [2]);
      console.log('win streak', streak + 1, 'then', t.state.streak);
      assert.equal(t.state.streak, 0, 'giving up ends the streak');
    },
    // The second one's game stands still, as in a hidden tab: a minute later the first has won.
    async still() {
      await meet(pair); await enter();
      const [a, b] = pair, from = Date.now();
      await b.page.evaluate(() => window.core.pauseGame());
      await a.until(() => a.sent.some(m => m.type === 'leave'), 'the win', 100000);
      const { outcome } = a.sent.findLast(m => m.type === 'leave');
      console.log('still outcome', outcome, 'wins', seat(a) + 1, 'after', (Date.now() - from) / 1000 | 0, 's');
      assert.equal(outcome, seat(a) + 1);
      await b.page.waitForTimeout(1500);
      await b.shot('still-b');
      console.log('the one who stood still reads:', await b.page.locator('#toast').textContent());
    },
    // The first asks to give up, says no, and then yes. The second one's turn runs out over the move list.
    async forfeit() {
      await meet(pair); await enter();
      for (const t of pair) await menu(t);
      const [a, b] = pair;
      await tap(b, 'KeyZ', 1500); await b.shot('clock-b');
      await tap(a, 'ArrowDown'); await tap(a, 'ArrowRight'); await tap(a, 'KeyZ', 2500); await a.shot('forfeit-ask-a');
      await tap(a, 'KeyZ', 1000); await a.shot('forfeit-no-a');
      assert(await asks(a, 'HandleInputChooseAction'), 'No goes back to the menu');
      await tap(a, 'KeyZ', 2500); await tap(a, 'ArrowUp'); await tap(a, 'KeyZ', 600);
      const from = Date.now();
      await b.page.evaluate(() => window.core.setFastForwardMultiplier(6));
      await b.until(async () => !await asks(b, 'HandleInputChooseMove') && !await asks(b, 'HandleInputChooseAction'), 'the clock chooses', 60000);
      console.log('clock chose after', (Date.now() - from) / 1000 | 0, 's at 6x');
      await b.page.evaluate(() => window.core.setFastForwardMultiplier(1));
      for (const t of pair) film(t, 'forfeit-end');
      await over('forfeit', (x, y) => x === y && x === 2 - seat(a));
    },
    // The second one leaves the page: in the battle, or while the first waits on the court.
    async closed() { await meet(pair); await enter(); for (const t of pair) await menu(t); await left('closed'); },
    async waiting() {
      await meet(pair);
      const [a] = pair;
      for (let i = 0; i < 3; i++) { await tap(a, 'KeyZ', 900); await tap(a, 'KeyZ', 900); if (i < 2) await tap(a, 'ArrowDown', 300); }
      await tap(a, 'KeyZ', 4000); await a.shot('waiting-a');
      await left('waiting');
    },
    async preview() { await meet(pair); await left('preview'); },
  };
  const asks = async (t, name) => all.get(name).includes((await t.read('gBattlerControllerFuncs', 4 * seat(t), 4)).readUInt32LE() & ~1);
  const film = async (t, name, shots = 8) => { for (let i = 0; i < shots; i++) { await t.shot(name + '-' + i + '-' + t.name); await t.page.waitForTimeout(700); } };
  const menu = async t => { for (let i = 0; i < 60 && !await asks(t, 'HandleInputChooseAction'); i++) await tap(t, 'KeyX', 500); };
  async function left(label) {
    const [a, b] = pair, wins = seat(a) + 1;
    await b.page.goto('about:blank');
    await a.until(() => a.sent.some(m => m.type === 'leave'), label + ' ends', 20000);
    await a.page.waitForTimeout(1500);
    await a.shot(label + '-left-a');
    console.log(label, 'outcome', a.sent.findLast(m => m.type === 'leave').outcome, 'wins', wins);
    assert.equal(a.sent.findLast(m => m.type === 'leave').outcome, wins);
    for (let i = 0; i < 6 && !a.state?.ready; i++) await tap(a, 'KeyZ', 700);
    await a.until(() => a.state?.ready && a.state.arena, 'back on the court', 10000);
  }
  for (const name of process.env.WG_ONLY?.split(',') ?? ['play']) await runs[name]();
  assert.deepEqual(pair.flatMap(t => t.errors), []);
}

try {
  await { npcs, court, battles, link, people, vendor, crowd, towns, gate }[part]();
} catch (error) {
  // Closing the browser fails whatever the other trainer was doing, which would hide this.
  console.error(error);
  process.exit(1);
} finally {
  await browser.close();
}
