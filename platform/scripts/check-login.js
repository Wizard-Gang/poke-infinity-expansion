// Exercise the page sign-in (ADR-001), World admission and trainer recovery on a scratch Worker.
// Every trainer is disposable: a virtual authenticator, synthetic saves and agent-named trainers.
import assert from 'node:assert/strict';
import { chromium } from 'playwright-core';
import WebSocket from 'ws';
import { pack } from '../web/save-check.js';
import { trainerSave } from './trainers.js';

const origin = process.env.WG_ORIGIN;
assert.equal(new URL(origin).hostname, 'localhost');
const url = origin + '/api/v1/';
const browser = await chromium.launch({ channel: 'chrome', args: ['--mute-audio'] });
const sockets = [];
try {
  const build = await (await fetch(origin + '/build.json')).json();
  assert(build.handoff && !build.hostProbe);

  // One browser profile with its own cookie jar and event log, and, unless it plays without
  // passkeys, a virtual platform authenticator that answers every passkey prompt.
  async function device({ passkeys = true } = {}) {
    const context = await browser.newContext();
    const page = await context.newPage();
    const errors = [], events = [];
    let trainer, ready;
    // Chrome's emulated offline blocks new connections but leaves an open WebSocket up, so the
    // lost-connection step also closes the page's World socket itself.
    await page.addInitScript(() => {
      const Native = window.WebSocket;
      window.WebSocket = class extends Native {
        constructor(...args) {
          super(...args);
          window.disconnect = () => this.close();
        }
      };
    });
    page.on('pageerror', e => errors.push(e.message));
    page.on('websocket', ws => {
      ws.on('framesent', ({ payload }) => {
        if (typeof payload !== 'string') return;
        const event = JSON.parse(payload);
        if (event.type === 'name') trainer = event.name;
        if (event.type === 'state' && event.ready) ready = event;
      });
      ws.on('framereceived', ({ payload }) => {
        if (typeof payload === 'string' && JSON.parse(payload).type === 'hello') events.push('admitted');
      });
    });
    page.on('request', r => {
      const path = r.url().split('/api/v1/')[1];
      if (path === 'session' && r.method() === 'POST') events.push('cookie');
      if (path === 'passkeys/options') events.push('passkey');
      if (path === 'link/verify') events.push('link');
      if (path?.startsWith('slots/') && r.method() === 'GET') events.push('load');
    });
    const cdp = await context.newCDPSession(page);
    if (passkeys) {
      await cdp.send('WebAuthn.enable');
      await cdp.send('WebAuthn.addVirtualAuthenticator', { options: {
        protocol: 'ctap2', transport: 'internal', hasResidentKey: true,
        hasUserVerification: true, isUserVerified: true, automaticPresenceSimulation: true,
      } });
    }
    const session = async () => (await page.request.get(url + 'session',
      { headers: { Origin: origin, 'X-Game': 'wizardgang-v1', 'X-Profile': 'local' } })).json();
    const loaded = () => page.locator('#loading').waitFor({ state: 'hidden', timeout: 120000 });
    const signInShown = () => page.locator('#signin').waitFor({ state: 'visible', timeout: 30000 });
    const keys = async (until, label) => {
      for (let i = 0; i < 95; i++) {
        if (await until()) return;
        if (errors.length) throw Error(errors.join(', '));
        await page.keyboard.press(i % 10 ? 'KeyZ' : 'Enter', { delay: 80 });
        await page.waitForTimeout(145);
      }
      throw Error(label + ' ' + JSON.stringify(events) + ' ' + await page.locator('#toast').textContent());
    };
    return { context, page, cdp, errors, events, session, loaded, signInShown, keys,
      trainer: () => trainer, ready: () => ready, forget: () => { ready = undefined; } };
  }

  // 1. An agent console mints a cookie trainer without a screen, joins the World and loads the
  //    save, all before the cartridge boots. Press Start then needs no further login.
  const agent = await device({ passkeys: false });
  await agent.page.goto(origin + '/?agent=1');
  await agent.loaded();
  assert.deepEqual(agent.events, ['cookie', 'admitted', 'load']);
  assert(await agent.page.locator('#signin').isHidden());
  for (let i = 0; i < 20; i++) await agent.page.keyboard.press(i % 2 ? 'KeyZ' : 'Enter', { delay: 80 });
  assert.deepEqual(agent.events, ['cookie', 'admitted', 'load']);
  const { account } = await agent.session();
  assert(account);
  console.log('Agent console: cookie trainer, then World, then save, before the cartridge.');

  // A second tab of the same trainer is refused. It gives up its place in the World, and the first plays on.
  const spare = await agent.context.newPage();
  let heard = 0, closed = false;
  spare.on('websocket', ws => {
    ws.on('framereceived', ({ payload }) => { if (typeof payload === 'string' && JSON.parse(payload).type === 'hello') heard++; });
    ws.on('close', () => { closed = true; });
  });
  await spare.goto(origin + '/?agent=1');
  await spare.locator('#loading', { hasText: 'already open in another tab' }).waitFor({ state: 'visible', timeout: 30000 });
  await spare.waitForTimeout(3000);
  assert.equal(heard, 1);
  assert(closed, 'the refused tab kept its place in the World');
  assert(await agent.page.locator('#loading').isHidden());
  await spare.close();
  // A page that fails after it took the trainer lets go of it, so another tab can open the trainer.
  const broken = await browser.newContext();
  const failing = await broken.newPage();
  await failing.route(/\/bridge\.js/, async route => {
    const response = await route.fetch();
    await route.fulfill({ response, body: (await response.text()).replace(/export async function boot\([^{]*\{/, "$& throw Error('No emulator.');") });
  });
  await failing.goto(origin + '/?agent=1');
  await failing.locator('#loading', { hasText: 'No emulator.' }).waitFor({ state: 'visible', timeout: 30000 });
  const next = await broken.newPage();
  await next.goto(origin + '/?agent=1');
  await next.locator('#loading').waitFor({ state: 'hidden', timeout: 120000 });
  await broken.close();
  console.log('A refused tab and a failed page let go of the World place and the trainer.');

  // 2. The same trainer reopens with a synthetic save mounted before the first boot.
  const n = Number(process.argv[2] || 3);
  assert([1, 3].includes(n));
  const flash = await trainerSave(n);
  const data = Buffer.from(await pack(build, 'Lobby', flash, new Uint8Array()).arrayBuffer());
  const saved = await agent.page.request.put(url + 'slots/' + build.saveId, { data, headers: {
    Origin: origin, 'X-Game': 'wizardgang-v1', 'X-Profile': account, 'X-Revision': '0',
    'Content-Type': 'application/octet-stream' } });
  assert(saved.ok(), 'synthetic save rejected ' + saved.status());
  agent.events.length = 0;
  await agent.page.reload();
  await agent.loaded();
  assert.deepEqual(agent.events, ['admitted', 'load']);
  if (build.handoff !== 'E07') {
    await agent.keys(() => agent.page.locator('#worldButton').isVisible(), 'field entry');
    for (let i = 0; i < 60 && !agent.ready(); i++) await agent.page.waitForTimeout(100);
    const ready = agent.ready();
    assert.equal(agent.trainer(), 'AgentG');
    assert.equal(ready?.map, 261);
    assert.equal(ready.arena, n === 1);
    assert.equal(ready.rentals?.length, n === 1 ? 6 : undefined);
    assert(!('lead' in ready));
    console.log('Native trainer ready', ready.place, ready.x, ready.y, ready.rentals?.length ?? 0);
  }
  assert(!agent.events.includes('cookie'));
  assert.deepEqual(agent.errors, []);
  console.log('Same account reopened with synthetic flash and no new cookie.', build.revision);

  // 2b. The field autosave is an emulator state. Reloading the page puts that state back, and the
  //     game's mailbox must be found again in the restored memory. Twice, because the second
  //     reload starts from an autosave made after a restore.
  const autosaved = () => agent.page.evaluate(async key => {
    const { unpack } = await import('/save-check.js');
    const db = await new Promise((resolve, reject) => {
      const open = indexedDB.open('wizardgang-progress', 1);
      open.onsuccess = () => resolve(open.result);
      open.onerror = () => reject(open.error);
    });
    const entry = await new Promise(resolve => {
      const get = db.transaction('saves').objectStore('saves').get(key);
      get.onsuccess = () => resolve(get.result);
    });
    db.close();
    if (!entry) return null;
    const { state } = await unpack(entry.body);
    if (!state.length) return null;
    const digest = new Uint8Array(await crypto.subtle.digest('SHA-256', state));
    return Array.from(digest, b => b.toString(16).padStart(2, '0')).join('');
  }, build.saveId + ':account-' + account);
  let last = null;
  for (const round of [1, 2]) {
    const from = agent.ready();
    const moved = () => { const now = agent.ready(); return now.x !== from.x || now.y !== from.y; };
    for (let i = 0; i < 12 && !moved(); i++) {
      await agent.page.keyboard.press(['ArrowDown', 'ArrowLeft', 'ArrowRight', 'ArrowUp'][i % 4], { delay: 250 });
      await agent.page.waitForTimeout(400);
    }
    assert(moved(), 'the trainer could not walk after ' + (round - 1) + ' reloads');
    const stood = agent.ready(), before = last;
    // The autosave runs every 15 seconds, and only once a button was pressed since the last one.
    // Wait for one made after the walk: skip the first new one, and press B, which does nothing
    // in the field, before each.
    for (const _ of [1, 2]) {
      const seen = last;
      await agent.page.keyboard.press('KeyX', { delay: 80 });
      for (let i = 0; i < 80 && ((last = await autosaved()) === seen || !last); i++) await agent.page.waitForTimeout(500);
      assert(last && last !== seen, 'no field autosave');
    }
    assert.notEqual(last, before);
    agent.forget();
    agent.events.length = 0;
    await agent.page.reload();
    await agent.loaded();
    for (let i = 0; i < 100 && !agent.ready(); i++) await agent.page.waitForTimeout(100);
    const back = agent.ready();
    assert(back, 'the game did not reopen: ' + await agent.page.locator('#loading').textContent());
    assert.deepEqual([back.map, back.x, back.y], [stood.map, stood.x, stood.y]);
    assert(!agent.events.includes('cookie'));
    assert.deepEqual(agent.errors, []);
    console.log('Reload ' + round + ' after a field autosave reopened the game at', back.place, back.x, back.y, 'with no button pressed.');
  }

  // 2c. A soft reset works however long A+B+Start+Select stays down. The game resets again while it
  //     sees the buttons, which can wipe the page's new title offer. Each hold gets its own trainer.
  await agent.context.close();
  await Promise.all([120, 900, 3000].map(async hold => {
    const player = await device({ passkeys: false });
    const { page } = player;
    await page.goto(origin + '/?agent=1');
    await player.loaded();
    const { account } = await player.session();
    const put = await page.request.put(url + 'slots/' + build.saveId, { data, headers: {
      Origin: origin, 'X-Game': 'wizardgang-v1', 'X-Profile': account, 'X-Revision': '0',
      'Content-Type': 'application/octet-stream' } });
    assert(put.ok(), 'synthetic save rejected ' + put.status());
    await page.reload();
    await player.loaded();
    const inField = () => page.locator('#worldButton').isVisible();
    await player.keys(inField, 'field entry before the ' + hold + ' ms hold');
    const combo = ['KeyZ', 'KeyX', 'Enter', 'ShiftRight'];
    for (const key of combo) await page.keyboard.down(key);
    await page.waitForTimeout(hold);
    for (const key of combo) await page.keyboard.up(key);
    await page.locator('#worldButton').waitFor({ state: 'hidden', timeout: 5000 });
    // An offer that gets no answer fails after 3 seconds, so wait past that before playing on.
    await page.waitForTimeout(3500);
    assert(await page.locator('#loading').isHidden(), hold + ' ms hold: ' + await page.locator('#loading').textContent());
    player.forget();
    await player.keys(inField, 'field entry after the ' + hold + ' ms hold');
    for (let i = 0; i < 60 && !player.ready(); i++) await page.waitForTimeout(100);
    assert.equal(player.ready()?.map, 261);
    assert.deepEqual(player.errors, []);
    await player.context.close();
    console.log('Soft reset held ' + hold + ' ms returned to the title, and the game carried on.');
  }));

  // 3. A new trainer: the screen comes first and New trainer creates the account with its passkey.
  const first = await device();
  await first.page.goto(origin + '/');
  await first.signInShown();
  assert.deepEqual(first.events, []);
  await first.page.getByRole('button', { name: 'New trainer' }).click();
  await first.loaded();
  assert.deepEqual(first.events, ['passkey', 'admitted', 'load']);
  const created = await first.session();
  assert(created.account && created.keyed);
  console.log('New trainer created with a passkey before World admission.');

  // 4. A link code from the trainer panel opens the same trainer on a second device.
  await first.page.locator('#trainerButton').click();
  await first.page.locator('[data-trainer="link"]').click();
  const shown = first.page.locator('[data-trainer="code"]');
  await shown.waitFor({ state: 'visible' });
  const code = (await shown.textContent()).slice(0, 9);
  assert.match(code, /^[2-9A-HJ-NP-Z]{4}-[2-9A-HJ-NP-Z]{4}$/);
  const second = await device({ passkeys: false });
  await second.page.goto(origin + '/');
  await second.signInShown();
  await second.page.getByText('Use another device').click();
  await second.page.locator('#linkInput').fill(code);
  await second.page.getByRole('button', { name: 'Join' }).click();
  await second.loaded();
  assert.deepEqual(second.events, ['link', 'admitted', 'load']);
  assert.equal((await second.session()).account, created.account);
  await second.context.close();
  console.log('Link code opened the same trainer on another device.');

  // 5. Sign out on the page, then a returning player signs in with exactly one passkey prompt.
  await first.page.locator('[data-trainer="signOut"]').click();
  await first.signInShown();
  assert.equal((await first.session()).account, null);
  first.events.length = 0;
  await first.page.getByRole('button', { name: 'Sign in with a passkey' }).click();
  await first.loaded();
  assert.deepEqual(first.events, ['passkey', 'admitted', 'load']);
  assert.equal((await first.session()).account, created.account);
  assert.deepEqual(first.errors, []);
  console.log('Signed out on the page, then one passkey prompt back to the same trainer.');

  // 6. A lost connection pauses the game behind the notice until it rejoins.
  const network = offline => first.cdp.send('Network.emulateNetworkConditions',
    { offline, latency: 0, downloadThroughput: -1, uploadThroughput: -1 });
  await first.cdp.send('Network.enable');
  await network(true);
  first.events.length = 0;
  await first.page.evaluate(() => window.disconnect());
  await first.page.locator('#loading', { hasText: /connection/i }).waitFor({ state: 'visible', timeout: 30000 });
  await network(false);
  await first.loaded();
  assert.deepEqual(first.events, ['admitted']);
  assert.deepEqual(first.errors, []);
  console.log('A lost connection paused the game, and it rejoined.');
  await first.context.close();

  // 7. A full World refuses play on the page, before any save loads, and Try again admits once a
  //    place opens. Sixteen plain players fill it; agents would give way to the newcomer.
  const join = name => new Promise((resolve, reject) => {
    const ws = new WebSocket(origin.replace('http', 'ws') + '/world', { headers: { Origin: origin } });
    sockets.push(ws);
    ws.on('open', () => ws.send(JSON.stringify({ type: 'join', name, hash: build.hash, code: build.code, protocol: build.protocol })));
    ws.on('message', raw => { if (JSON.parse(raw).type === 'hello') resolve(ws); });
    ws.on('close', (status, reason) => reject(Error('Filler refused: ' + status + ' ' + reason)));
  });
  for (let i = 0; i < 16; i++) await join('Fill' + i);
  const late = await device({ passkeys: false });
  await late.page.goto(origin + '/');
  await late.signInShown();
  await late.page.getByRole('button', { name: 'Play on this device only' }).click();
  await late.page.locator('#loading', { hasText: 'World full' }).waitFor({ state: 'visible', timeout: 30000 });
  assert.deepEqual(late.events, ['cookie']);
  sockets.pop().close();
  await late.page.waitForTimeout(500);
  await late.page.getByRole('button', { name: 'Try again' }).click();
  await late.loaded();
  assert.deepEqual(late.events, ['cookie', 'admitted', 'load']);
  assert.deepEqual(late.errors, []);
  console.log('A full World refused play before the cartridge loaded, and Try again admitted.');
} finally {
  for (const ws of sockets) ws.close();
  await browser.close();
}
