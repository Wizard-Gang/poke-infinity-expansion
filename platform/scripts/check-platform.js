import assert from 'node:assert/strict';
import { withHostPage } from './host-browser.js';

// Drive the native interface on disposable, empty flash. Never export mailbox
// command bytes, display text, credentials or saves from the browser.
export async function checkPlatform({ rom, host, manifest }) {
  // Later cartridges add link, battle and agent bits above the platform's eight.
  assert.equal(host.capabilities & 255, 255);
  const result = await withHostPage(rom, page => page.evaluate(async ({ manifest, revision, size }) => {
    const { boot } = await import('/bridge.js');
    const { verifyHost, dialog } = await import('/host.js');
    const { menuText } = await import('/adapter.js');
    const { platformMenu } = await import('/platform.js');
    const core = await boot(document.querySelector('canvas'), { hash: manifest.romSha256, size, id: 'test' });
    const host = await verifyHost(manifest, core.FS.readFile(core.gameName), revision);
    const delay = ms => new Promise(resolve => setTimeout(resolve, ms));
    async function until(read, label) {
      for (let i = 0; i < 400; i++) {
        const result = read();
        if (result) return result;
        await delay(20);
      }
      throw Error('No ' + label + ' (action ' + box?.exchange()?.action + ', state ' + box?.exchange()?.state + ')');
    }
    const box = await until(() => host.locate(core.worldMemory()), 'mailbox');
    box.enable();
    const before = core.getSave().slice(0, 0x20000);
    const events = [];
    async function send(kind, fields) {
      const seq = box.send(kind, fields);
      if (!seq) throw Error('Invalid ' + kind);
      const reply = await until(() => box.take(seq), kind + ' acknowledgement');
      if (reply.status) throw Error(kind + ' status ' + reply.status);
      return reply;
    }
    async function press(key) {
      core.buttonPress(key);
      await delay(85);
      core.buttonUnpress(key);
      await delay(130);
    }
    async function title() {
      for (let i = 0; i < 55; i++) {
        await press(i % 2 ? 'a' : 'start');
        const current = box.exchange();
        if (current?.state === 1 && current.action === 1) return current;
      }
      throw Error('Missing TITLE');
    }
    async function respond(exchange, kind, text = '', result = 0, flags = 0) {
      const reply = await send('platformReply', { exchange, kind, text: menuText(text), result, flags });
      events.push([exchange.action, kind, reply.step, reply.state]);
    }
    await send('offer', { generation: 3, actions: 1 });
    const pace = [];
    for (const speed of [1, 2, 4, 8]) {
      const seq = box.requestSpeed(speed);
      const p = await until(() => {
        const current = box.pace();
        return current?.ack === seq && current.requested === speed && current;
      }, 'speed');
      pace.push([p.requested, p.applied, p.reason]);
    }
    const first = await title();
    const identity = await send('identity');
    await respond(first, dialog.wait, 'Joining the world...');
    const waiting = await until(() => box.exchange()?.state === 3 && box.exchange(), 'WAIT');
    await respond(waiting, dialog.wait, 'Joining the world...');
    for (let i = 0; i < 8 && box.exchange()?.answer !== 2; i++) await press('b');
    const canceled = await until(() => box.exchange()?.answer === 2 && box.exchange(), 'WAIT cancellation');
    await respond(canceled, dialog.done, '', 1);
    // Exercise admission on the real cartridge with the page-owned account already signed in.
    // A full World must never reach the main menu or set a trainer ID.
    let full = true, online = false, sessions = 0, releases = 0;
    const loaded = 'AgentG';
    const menu = platformMenu({
      box, encode: menuText, active: () => true, online: () => online,
      release: () => releases++, loaded: () => loaded,
      admit: async () => { if (full) throw Error('World full'); online = true; },
      account: {
        session: async () => { sessions++; return { account: loaded, keyed: true }; },
        trainerId: async () => 0x8a3f51c2,
      },
      stop: () => { throw Error('Unexpected account change'); },
    });
    const offered = await menu.offer();
    const retry = await title();
    const refused = await menu.run();
    if (!refused?.failed || sessions || online) throw Error('Full world admitted');
    full = false;
    const admitted = await title();
    const choice = await menu.run();
    if (choice?.account !== loaded || !online || sessions !== 1) throw Error('Admission failed');
    const pending = await send('identity');
    box.requestSpeed(1);
    async function frames(n) {
      const start = (await until(() => box.pace(), 'counter')).vblanks;
      await until(() => {
        const p = box.pace();
        return p && ((p.vblanks - start) >>> 0) >= n;
      }, 'menu fade');
    }
    // The native menu on empty flash is NEW GAME and OPTION. Walking past them opens no exchange,
    // because PASSKEY and LINK CODE are not offered.
    await frames(160);
    for (const key of ['down', 'down', 'down', 'up', 'up', 'up']) {
      await press(key);
      await frames(20);
    }
    const afterMenu = box.exchange();
    if (afterMenu?.exchangeId !== admitted.exchangeId || afterMenu.state !== 4) throw Error('A menu row opened an exchange');
    const flash = core.getSave();
    return { empty: identity.saveStatus, pending: pending.trainerIdPending, pace, events, offered,
      first: first.exchangeId, retry: retry.exchangeId, admitted: admitted.exchangeId, releases,
      unchanged: before.every((b, i) => b === flash[i]) };
  }, { manifest, revision: host.revision, size: rom.length }));
  console.log(JSON.stringify({ revision: host.revision, ...result }));
  assert.equal(result.empty, 0);
  assert.equal(result.pending, 1);
  assert.deepEqual(result.pace.map(p => p[0]), [1, 2, 4, 8]);
  assert.deepEqual(result.events, [[1, 4, 1, 3], [1, 4, 1, 3], [1, 5, 3, 4]]);
  assert.equal(result.first, 1);
  assert.equal(result.retry, 1);
  assert.equal(result.admitted, 2);
  // TITLE's own release before and after each run.
  assert.equal(result.releases, 4);
  assert(result.unchanged);
}
