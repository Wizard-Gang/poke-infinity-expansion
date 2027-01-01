import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { chromium } from 'playwright-core';
import { setSpeed } from '../npc/page.js';
import { trainerSave } from './trainers.js';

const origin = process.env.WG_ORIGIN;
assert.equal(new URL(origin).hostname, 'localhost');
const catalog = JSON.parse(readFileSync(process.env.WG_PLAZA_GEN));
const browser = await chromium.launch({ channel: 'chrome', args: ['--mute-audio',
  '--disable-background-timer-throttling', '--disable-renderer-backgrounding', '--disable-backgrounding-occluded-windows'] });
const errors = [];
// Synthetic AgentG/AgentH saves (trainers.js).
// 1/2 are checked in at the court. 3/4 are outside with a single Treecko.
// Plaza battles against an Agent (battles) and between players (link) are in check-npcs.js.
async function player(n, fault, hasTouch = false) {
  const save = await trainerSave(n);
  const trainer = n % 2 ? 'AgentG' : 'AgentH';
  const rentals = n <= 2 ? catalog.teams[0].map(id => catalog.sets[id]) : undefined;
  const page = await browser.newPage({ hasTouch });
  page.on('pageerror', err => { console.error(err.message); errors.push(err.message); });
  page.on('websocket', ws => ws.on('framereceived', ({ payload }) => {
    if (typeof payload !== 'string') return;
    const msg = JSON.parse(payload);
    if (!['roster','player','players','peer','state','frame','tick'].includes(msg.type))
      console.log(trainer, msg.type, msg.reason || '');
  }));
  await page.route('**/trainer.json', r => r.fulfill({ json: { trainer, rentals, fault } }));
  await page.route('**/trainer.sav', r => r.fulfill({ body: save }));
  await page.addInitScript(() => {
    window.WebSocket = class extends WebSocket {
      constructor(...args) {
        super(...args);
        window.disconnect = () => this.close();
        this.addEventListener('message', event => {
          if (typeof event.data !== 'string') return;
          const msg = JSON.parse(event.data);
          if (msg.type === 'match') window.matchId = msg.id;
          if (msg.type === 'hello' && msg.resumed && msg.resumed === window.matchId) window.resumed = true;
          if (msg.type === 'forfeit') window.forfeit = true;
          if (msg.type === 'connection') window.waiting = Boolean(msg.until);
        });
      }
      // The page has no mailbox of its own for this trainer, so its game cannot ask and it
      // answers busy. Accept instead. check-npcs.js people covers the question itself.
      send(data) {
        const msg = typeof data === 'string' && JSON.parse(data);
        super.send(msg?.type === 'decline' && msg.busy ? JSON.stringify({ type: 'accept', id: msg.id }) : data);
      }
    };
  });
  await page.goto(origin + '/?agent=1');
  await page.waitForFunction(() => !!window.probe || /error|fail|refused|could not|timed out/i.test(document.querySelector('#loading').textContent))
    .catch(async error => { throw Error(trainer + ' did not start. ' + error.message + ' ' + JSON.stringify(await page.evaluate(() =>
      [document.querySelector('#loading').innerText, document.visibilityState, window.setupStage]))); });
  if (!await page.evaluate(() => !!window.probe)) throw Error(await page.locator('#loading').innerText());
  return page;
}
// The game holds the whole Plaza at 1x, and these trainers start in its lobby. Speeds need a trainer
// in Littleroot Town, through the door at the south end of the carpet.
async function leavePlaza(p) {
  // No session can be read while a map loads.
  const at = async () => (await p.waitForFunction(() => {
    const s = window.observe().session;
    return s && { map: s.mapGroup * 256 + s.mapNum, x: s.x, y: s.y };
  }, null, { timeout: 5000 })).jsonValue();
  const plaza = (await at()).map;
  for (let i = 0; i < 40; i++) {
    const { map, x } = await at();
    if (map !== plaza) {
      await p.waitForTimeout(1500);
      return console.log('Left the Plaza for map', map, JSON.stringify(await at()));
    }
    await p.keyboard.press(x > 15 ? 'ArrowLeft' : x < 15 ? 'ArrowRight' : 'ArrowDown', { delay: 250 });
    await p.waitForTimeout(150);
  }
  throw Error('Never left the Plaza ' + JSON.stringify(await at()));
}
async function checkPacing() {
  const p = await player(3, undefined, true);
  try {
    const sample = () => p.evaluate(() => window.probe());
    await p.locator('#worldButton').waitFor();
    await leavePlaza(p);
    await p.locator('#controlsButton[aria-pressed=false]').click({ timeout: 2000 }).catch(() => {});
    for (const speed of [1, 2, 4, 8, 1]) {
      await setSpeed(p, speed);
      await p.waitForFunction(n => {
        const pace = window.observe().pace;
        return pace?.ack && pace.requested === n && pace.applied === n && !pace.reason;
      }, speed, { timeout: 5000 });
      const before = await sample();
      await p.keyboard.down('KeyA');
      await p.focus('#speed');
      await p.keyboard.up('KeyA');
      await p.locator('[data-key=l]').tap();
      await p.waitForFunction(count => window.observe().input.length === count + 4,
        before.input.length, { timeout: 3000 });
      const after = await sample();
      assert.deepEqual(after.input.slice(-4), ['buttonPress','buttonUnpress','buttonPress','buttonUnpress']);
      assert.equal(after.pace.ack, before.pace.ack);
      assert.equal(after.pace.requested, speed);
      await p.focus('#game');
      const key = after.session.x >= 15 ? 'ArrowLeft' : 'ArrowRight';
      await p.keyboard.down(key);
      try {
        await p.waitForFunction(x => { const s = window.observe().session; return s && s.x !== x; }, after.session.x, { timeout: 4000 });
      } finally {
        await p.keyboard.up(key);
      }
      await p.waitForTimeout(600);
      const moved = await sample();
      assert.equal(moved.session.partyCount, 1);
      console.log('input', after.input.slice(-4), 'ROM', moved.pace, 'x', after.session.x, moved.session.x,
        await p.locator('#speed').getAttribute('title'));
    }
    assert((await p.evaluate(() => window.probe(true))).unchanged);
  } finally {
    await p.close();
  }
}
async function run(mode) {
  if (mode === 'pacing') return checkPacing();
  const fault = ['restore', 'pause'].includes(mode) ? mode : undefined;
  const pages = await Promise.all([player(3, fault), player(4)]);
  const [host, guest] = pages;
  try {
    const paced = ['duel', 'coop'].includes(mode) && await host.locator('#speed').isEnabled();
    let ack, limited = false;
    if (paced) {
      await Promise.all(pages.map(leavePlaza));
      await setSpeed(host, 8);
      await host.waitForFunction(() => window.observe().pace?.applied === 8);
      ack = await host.evaluate(() => window.observe().pace.ack);
    }
    await host.locator('#worldButton').click();
    await host.locator('#friends .trainer').filter({ hasText: 'AgentH' })
      .getByRole('button', { name: mode === 'coop' ? 'Team up' : 'Duel' }).click({ timeout: 8000 });
    // The loop below ends when the battle closes, so it must not start before the battle opens.
    await host.waitForFunction(() => !document.querySelector('#battle').hidden, null, { timeout: 8000 });
    let quit = false, leftAt;
    for (let i = 0; i < 3600; i++) {
      await host.keyboard.press('z', { delay: 50 });
      await host.waitForTimeout(70);
      if (mode === 'forfeit' && !leftAt && await guest.locator('#choices button').count()) {
        await guest.close();
        await host.waitForFunction(() => window.waiting, null, { timeout: 4000 });
        leftAt = Date.now();
        await host.waitForFunction(() => !document.querySelector('#friends').textContent.includes('AgentH'));
        await host.waitForFunction(() => window.forfeit, null, { timeout: 65000 });
        const waited = Date.now() - leftAt;
        assert(waited >= 59000, 'Grace period expired early');
        console.log('Guest forfeited after', waited, 'ms');
      }
      if (mode === 'reconnect' && !quit && await guest.locator('#choices button').count()) {
        for (const [p, other] of [[guest, host], [host, guest]]) {
          await p.evaluate(() => window.disconnect());
          await other.waitForFunction(() => window.waiting, null, { timeout: 4000 });
          await p.waitForFunction(() => window.resumed && !window.waiting, null, { timeout: 8000 });
          await other.waitForFunction(() => !window.waiting, null, { timeout: 4000 });
          await guest.locator('#choices button').first().waitFor({ timeout: 4000 });
        }
        if (await host.locator('#worldPanel').isHidden()) await host.locator('#worldButton').click();
        await host.locator('#leave').click();
        quit = true;
      }
      if (!quit && !['reconnect', 'forfeit'].includes(mode)) for (const p of pages) {
        const options = p.locator('#choices button:enabled');
        if (await options.count()) {
          if (paced) {
            const { pace } = await host.evaluate(() => window.probe());
            assert.deepEqual([pace.ack, pace.requested, pace.applied, pace.reason], [ack, 8, 1, 4]);
            limited = true;
          }
          const labels = await options.allTextContents();
          const label = labels.includes('Move 1') ? 'Move 1' : labels[0];
          console.log(mode, p === host ? 'host' : 'guest', label, labels.length);
          await options.nth(labels.indexOf(label)).click({ timeout: 2000 });
        }
      }
      if (await host.evaluate(() => document.querySelector('#battle').hidden)) break;
    }
    if (paced) {
      assert(limited);
      await host.waitForFunction(id => {
        const p = window.observe().pace;
        return p?.ack === id && p.applied === 8 && p.reason === 0;
      }, ack, { timeout: 4000 });
      console.log(mode, 'limited to 1× at prompts, back to 8× with the same acknowledgement');
    }
    for (const p of pages.filter(p => !p.isClosed())) {
      await p.waitForFunction(() => document.querySelector('#battle').hidden, null, { timeout: 5000 });
      if (fault && p === host) {
        const first = await p.evaluate(() => window.probe());
        assert.equal(first.restores, 1);
        assert(first.transitions.some(([, , active]) => active));
        if (fault === 'pause') {
          await p.waitForTimeout(500);
          const frozen = await p.evaluate(() => window.probe());
          assert.equal(frozen.session.seq, first.session.seq);
          assert.match(await p.locator('#toast').textContent(), /Reload your in-game save/);
          console.log('Snapshot unavailable, host paused safely.');
          continue;
        }
      }
      const state = await p.evaluate(() => window.probe(true));
      console.log(mode, JSON.stringify(state));
      if (p === host && !fault) {
        if (mode === 'reconnect') assert(quit);
        if (mode === 'forfeit') {
          assert(leftAt);
          assert.equal(state.replies.at(-1)[2], 1);
        }
        assert.deepEqual(state.replies.at(-1)?.slice(0, 2), [quit ? 0x23 : 0x22, 0]);
      }
      assert.equal(state.restores, fault && p === host ? 1 : 0);
      assert(state.unchanged && !state.session.exhibition && !state.session.staged && !state.session.inBattle);
      assert(state.leadMatches);
    }
    await guest.close();
    if (mode !== 'pause') await host.waitForFunction(() => !document.querySelector('#friends').textContent.includes('AgentH'), null, { timeout: 4000 });
  } catch (err) {
    for (const p of pages.filter(p => !p.isClosed())) console.error(await p.evaluate(async () => [document.querySelector('#worldPanel')?.innerText,
      document.querySelector('#toast')?.textContent, await window.probe()]));
    throw err;
  } finally {
    await Promise.all(pages.map(p => p.close()));
  }
}
try {
  const modes = process.argv.slice(2);
  const matches = ['duel', 'coop', 'reconnect', 'restore', 'pause'];
  for (const mode of modes.length ? modes : matches) {
    assert(matches.includes(mode) || ['pacing', 'forfeit'].includes(mode), 'Unknown scenario ' + mode);
    await run(mode);
  }
  assert.deepEqual(errors, []);
} finally {
  await browser.close();
}
