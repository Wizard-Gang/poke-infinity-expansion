import { test } from 'node:test';
import assert from 'node:assert/strict';
import { platformMenu, OFFER } from '../web/platform.js';
import { trainerId, usePasskey } from '../web/account.js';

// Virtual clock and a cartridge following the native protocol transcript.
// The browser supplies no clock ticks to the real ROM.
async function setup(action, options = {}) {
  const events = [], answers = [...(options.answers ?? [])];
  let time = 0, e, seq = 0, reply, playerAt = 0, wiped = false;
  const box = {
    supportsMenu: true,
    supportsNpcs: !!options.callbacks?.npc,
    live: () => true,
    resetReady: () => wiped,
    exchange: () => e && { ...e },
    take: n => n === seq && reply,
    send(kind, f) {
      reply = { status: 0 };
      wiped = false;
      if (kind === 'offer' && options.wipe?.()) {
        // The game reset before it read the offer.
        wiped = true;
        reply = undefined;
      } else if (kind === 'offer') {
        events.push(['offer', f.actions]);
        e = { generation: f.generation, action, state: action ? 1 : 0, step: 0, exchangeId: action ? 1 : 0, answer: 0 };
        Object.assign(reply, f);
      } else if (kind === 'trainerId') events.push(['id', f.otId]);
      else {
        assert.deepEqual(f.exchange, e);
        const { kind, text, result, flags } = f;
        events.push([kind, result, flags, text, time]);
        if (kind === 5 && options.reject && !result) reply.status = options.reject;
        else {
          if (!(kind === 4 && e.state === 3 || kind === 3 && e.state === 2)) e.step++;
          e.state = kind === 4 ? 3 : kind === 5 ? flags === 2 ? 5 : 4 : 2;
          if (e.state === 2) playerAt = time;
          Object.assign(reply, { step: e.step, state: e.state });
        }
      }
      return ++seq;
    },
  };
  let online = true, active = true;
  const marker = name => async () => { events.push(name); };
  const account = {
    session: async () => {
      events.push('session');
      return { account: 'here', keyed: true };
    },
    trainerId,
    ...options.account,
  };
  const menu = platformMenu({
    box, account, loaded: () => 'here', encode: s => s, active: () => active, online: () => online,
    admit: marker('admit'), release: () => events.push('release'), stop: () => events.push('stop'),
    now: () => time,
    sleep: async ms => {
      time += ms;
      if (time > 500000) throw Error('Loop');
      if (e?.state === 2 && time - playerAt >= (options.answerDelay ?? 0)) {
        assert(answers.length, 'unexpected dialog');
        e.answer = answers.shift();
        e.state = 1;
        e.step++;
      }
      options.tick?.({ e, time, events, disconnect() { online = false; }, hide() { active = false; } });
    },
    ...options.callbacks,
  });
  await menu.offer();
  return { menu, events, box, now: () => time, done: () => events.filter(row => row[0] === 5).map(row => row.slice(1, 3)) };
}

test('the web offers only TITLE_GATE, so Emerald keeps its native menus', async () => {
  const { events } = await setup(1);
  assert.equal(OFFER, 1);
  assert.deepEqual(events.find(x => x[0] === 'offer'), ['offer', 1]);
  // The engine's own transcripts: without PASSKEY and LINK_CODE the main menu is native, and
  // without LOG_OUT the Start menu, the Plaza court's included, has SAVE.
  const { readFileSync } = await import('node:fs');
  const rows = readFileSync(new URL('./fixtures/host-v1/round07/menu.txt', import.meta.url), 'utf8').split('\n');
  const scenario = name => rows.filter(line => line.startsWith('e07 T ' + name + ' | ')).map(line => line.split(' | ')[1]);
  assert.deepEqual(scenario('menu-native'), ['OFFER actions=1', 'native main menu, 2 rows']);
  const start = scenario('logout-native').filter(row => row.startsWith('start menu row ')).map(row => row.replace(/^start menu row \d+ /, ''));
  assert.deepEqual(start, ['POK?DEX', 'POK?MON', 'BAG', 'POK?NAV', '??', 'SAVE', 'OPTION', 'EXIT']);
  assert(scenario('logout-court-native').includes('start menu row 1 SAVE'));
  for (const name of ['menu-native', 'logout-native', 'logout-court-native'])
    assert(!scenario(name).some(row => /PASSKEY|LINK CODE|LOG OUT/.test(row)));
});

test('TITLE rechecks the World place and the signed-in trainer, then sets the ID without another login', async () => {
  const { menu, events, box, done } = await setup(1);
  const first = box.exchange().generation;
  assert.deepEqual(await menu.run(), { account: 'here' });
  assert(events.indexOf('admit') < events.indexOf('session'));
  assert(events.indexOf('session') < events.findIndex(x => x[0] === 'id'));
  assert.deepEqual(events.find(x => x[0] === 'id'), ['id', await trainerId('here')]);
  assert.deepEqual(done(), [[0, 0]]);
  // A soft reset gets a fresh generation and the same trainer ID again.
  assert.notEqual(await menu.offer(), first);
  await menu.run();
  assert.equal(events.filter(x => x[0] === 'id').length, 2);
});

test('an offer wiped by another reset fails at once, and the next one is taken', async () => {
  let wipe = false;
  const { menu, events, now } = await setup(1, { wipe: () => wipe });
  wipe = true;
  const before = now();
  await assert.rejects(menu.offer(), /Exchange ended/);
  assert(now() - before < 100);
  wipe = false;
  assert(await menu.offer());
  assert.deepEqual(await menu.run(), { account: 'here' });
  assert.equal(events.filter(x => x[0] === 'id').length, 1);
});

test('a full World, a lost connection or a hidden tab ends TITLE without reaching the menu', async () => {
  for (const options of [{ callbacks: { admit: async () => { throw Error('Full'); } } },
    { tick: ctx => ctx.disconnect() }, { tick: ctx => ctx.hide() }]) {
    const { menu, events, done } = await setup(1, { ...options, account: { session: () => new Promise(() => {}) } });
    const result = await menu.run();
    assert(result.failed || result.canceled);
    assert(!events.some(x => x[0] === 'id'));
    assert(done().every(([result]) => result > 0));
  }
});

test('a session that changed in another tab stops the game and blocks uploads', async () => {
  const { menu, events, done } = await setup(1, { account: { session: async () => ({ account: 'there', keyed: true }) } });
  assert((await menu.run()).failed);
  assert(events.includes('stop'));
  assert(!events.some(x => x[0] === 'id'));
  assert.deepEqual(done(), [[2, 0]]);
  assert.equal(menu.canUpload(), false);
});

test('slow admission refreshes WAIT every three seconds, and B cancels it', async () => {
  let finish;
  const { menu, events, done } = await setup(1, {
    callbacks: { admit: () => new Promise(resolve => { finish = resolve; }) },
    tick: ({ e, time }) => {
      if (time > 6800 && e.answer !== 2) { e.answer = 2; e.step++; }
    },
  });
  assert((await menu.run()).canceled);
  const waits = events.filter(x => x[0] === 4);
  assert.equal(waits.length, 3);
  assert.equal(waits[1][4] - waits[0][4], 3000);
  assert.deepEqual(done(), [[1, 0]]);
  assert(!events.includes('session'));
  finish();
});

test('a reset during TITLE or an exchange left from an older offer never sets an ID', async () => {
  const reset = await setup(1, { tick({ e }) { e.generation++; } });
  assert((await reset.menu.run()).failed);
  assert.deepEqual(reset.done(), []);
  assert(!reset.events.includes('session'));
  for (const action of [2, 3, 4]) {
    const old = await setup(action);
    assert((await old.menu.run()).failed);
    assert.deepEqual(old.done(), [[2, 0]]);
    assert(!old.events.includes('admit'));
  }
  const inactive = await setup(0);
  assert.equal(await inactive.menu.run(), undefined);
});

test('passkey timeout reserves verification time and cancellation never posts credentials', async t => {
  const requests = [], controller = new AbortController();
  const old = globalThis.window;
  t.after(() => { if (old) globalThis.window = old; else delete globalThis.window; });
  globalThis.window = { SimpleWebAuthnBrowser: {
    browserSupportsWebAuthn: () => true,
    startAuthentication: async ({ optionsJSON }) => {
      assert.equal(optionsJSON.timeout, 75000);
      controller.abort();
      return {};
    },
  } };
  t.mock.method(globalThis, 'fetch', async url => { requests.push(url); return Response.json({ timeout: 120000 }); });
  await assert.rejects(usePasskey('login', 'here', { signal: controller.signal, remaining: () => 95000 }), { name: 'AbortError' });
  assert.deepEqual(requests, ['/api/v1/passkeys/options']);
});

test('the game puts an invitation to the player: YES, NO, or closed by the World', async () => {
  const act = () => {}, refuse = () => {};
  const ask = async (answers, live = () => true) => {
    const run = await setup(5, { answers, answerDelay: 100, callbacks: { npc: () => ({ text: 'AgentG wants to battle!', act, refuse, live }) } });
    return { result: await run.menu.run(), done: run.done(), flags: run.events.find(row => row[0] === 2)[2] };
  };
  const offered = await setup(5, { callbacks: { npc: () => ({}) } });
  assert.deepEqual(offered.events[0], ['offer', 33]);
  const yes = await ask([1]);
  assert.equal(yes.result.act, act);
  assert.equal(yes.flags, 1); // starts on NO
  assert.deepEqual(yes.done, [[0, 0]]);
  assert.equal((await ask([2])).result.act, refuse);
  let looks = 0;
  const ended = await ask([], () => ++looks < 2);
  assert.equal(ended.result.act, undefined);
  assert.deepEqual(ended.done, [[1, 0]]);
});
