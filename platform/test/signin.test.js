import { test } from 'node:test';
import assert from 'node:assert/strict';
import { linkValue, signIn, trainerPanel } from '../web/signin.js';
import { cartridges, chooseCartridge } from '../web/cartridges.js';

// A sign-in screen that answers with scripted choices and records what it showed.
function screen(choices) {
  const shown = [];
  return {
    shown,
    open: (options) => shown.push(['open', options]),
    choice: async () => choices.shift() ?? assert.fail('no more choices'),
    busy: (on, text) => shown.push(['busy', on, text]),
    status: (text) => shown.push(['status', text]),
    close: () => shown.push(['close']),
  };
}
function service({ current = null, keyed = false, passkeys = true, ...overrides } = {}) {
  const calls = [];
  let account = current;
  const api = {
    calls,
    session: async () => { calls.push('session'); return { account, keyed: !!account && keyed }; },
    startSession: async () => { calls.push('cookie'); account ??= 'cookie'; return { account }; },
    passkeySupported: () => passkeys,
    usePasskey: async (operation, profile) => {
      calls.push([operation, profile]);
      account = operation === 'register' ? (profile ?? 'new') : 'keyed';
      keyed = true;
      return { account };
    },
    useLinkCode: async (code, profile) => { calls.push(['link', code, profile]); account = 'linked'; return { account }; },
    linkCode: async () => ({ code: '4F7K92QX', seconds: 300 }),
    logout: async (id) => { calls.push(['logout', id]); account = null; },
    authError: (error) => error.name === 'NotAllowedError' ? 'Passkey cancelled. You can try again.' : error.message,
    ...overrides,
  };
  return api;
}

test('a signed-in device goes straight to its trainer without showing the screen', async () => {
  const ui = screen([]);
  const account = service({ current: 'here', keyed: true });
  assert.deepEqual(await signIn({ ui, account }), { account: 'here', keyed: true });
  assert.deepEqual(ui.shown, []);
  assert.deepEqual(account.calls, ['session']);
});

test('a returning trainer signs in with one passkey prompt, and New trainer mints the account only through its passkey', async () => {
  for (const [action, operation, expected] of [['passkey', 'login', 'keyed'], ['new', 'register', 'new']]) {
    const ui = screen([{ action }]);
    const account = service();
    assert.deepEqual(await signIn({ ui, account }), { account: expected, keyed: true });
    assert.deepEqual(account.calls.filter((call) => Array.isArray(call)), [[operation, null]]);
    assert(!account.calls.includes('cookie'));
    assert.deepEqual(ui.shown.at(-1), ['close']);
  }
});

test('a canceled passkey stays on the screen with a message, and the next try can succeed', async () => {
  let tries = 0;
  const ui = screen([{ action: 'new' }, { action: 'new' }]);
  const account = service({
    usePasskey: async () => {
      if (!tries++) throw new DOMException('Canceled', 'NotAllowedError');
      return { account: 'new' };
    },
    session: async () => ({ account: tries > 1 ? 'new' : null, keyed: tries > 1 }),
  });
  assert.equal((await signIn({ ui, account })).account, 'new');
  assert(ui.shown.some(([kind, text]) => kind === 'status' && text === 'Passkey cancelled. You can try again.'));
  assert.deepEqual(ui.shown.filter(([kind]) => kind === 'busy').map(([, on]) => on), [true, false, true]);
});

test('a link code from another device is checked before it is sent, then opens that trainer', async () => {
  const ui = screen([{ action: 'link', code: '12' }, { action: 'link', code: '4f7k-92qx' }]);
  const account = service();
  assert.equal((await signIn({ ui, account })).account, 'linked');
  assert.deepEqual(account.calls.filter((call) => Array.isArray(call)), [['link', '4F7K92QX', null]]);
  assert.match(ui.shown.find(([kind]) => kind === 'status')[1], /8 letters/);
  assert.equal(linkValue('a2b3-c4d5-6'), 'A2B3C4D5');
});

test('without passkeys the screen says so, and this-device play or an agent console mints a cookie trainer', async () => {
  const ui = screen([{ action: 'device' }]);
  const account = service({ passkeys: false });
  assert.equal((await signIn({ ui, account })).account, 'cookie');
  assert.deepEqual(ui.shown[0], ['open', { passkeys: false }]);
  const agent = service();
  assert.equal((await signIn({ ui: screen([]), account: agent, agent: true })).account, 'cookie');
  assert.deepEqual(agent.calls, ['session', 'cookie', 'session']);
});

// Minimal stand-ins for the trainer panel's elements.
function panelRoot() {
  const nodes = {};
  const node = (name) => (nodes[name] ??= { name, hidden: false, disabled: false, textContent: '', onclick: null });
  return {
    nodes,
    querySelector: (selector) => node(selector.match(/data-trainer="(\w+)"/)[1]),
    querySelectorAll: () => ['protect', 'link', 'signOut'].map(node),
  };
}
const settle = () => new Promise((resolve) => setImmediate(resolve));

test('the trainer panel saves first, protects the trainer, and shows a link code that expires', async (t) => {
  t.mock.timers.enable({ apis: ['setInterval', 'Date'] });
  const root = panelRoot(), order = [];
  const me = { account: 'here', keyed: false };
  const account = service({ current: 'here' });
  const wrapped = { ...account, usePasskey: async (...args) => { order.push('passkey'); return account.usePasskey(...args); } };
  trainerPanel({ root, account: wrapped, current: () => me, save: async () => order.push('save'), leave() {}, notify() {} });
  assert.match(root.nodes.state.textContent, /no passkey/);
  root.nodes.protect.onclick();
  await settle();
  await settle();
  assert.deepEqual(order, ['save', 'passkey']);
  assert.equal(me.keyed, true);
  assert.equal(root.nodes.protect.textContent, 'Add another passkey');
  root.nodes.link.onclick();
  await settle();
  await settle();
  assert.match(root.nodes.code.textContent, /^4F7K-92QX · works for 5:00$/);
  t.mock.timers.tick(301000);
  assert.equal(root.nodes.code.hidden, true);
});

test('signing out an unprotected trainer asks first, and a passkey for another trainer reloads into it', async () => {
  const root = panelRoot(), events = [];
  const me = { account: 'here', keyed: false };
  const account = service({ current: 'here' });
  let answer = false;
  trainerPanel({ root, account, current: () => me, save: async () => events.push('save'),
    leave: () => events.push('leave'), notify: (text) => events.push(text), confirm: () => answer, reload: () => events.push('reload') });
  root.nodes.signOut.onclick();
  await settle();
  assert.deepEqual(events, []);
  answer = true;
  root.nodes.signOut.onclick();
  await settle();
  await settle();
  assert.deepEqual(events, ['save', 'leave', 'reload']);
  assert.deepEqual(account.calls.at(-1), ['logout', 'here']);

  // Linking a keyed trainer needs a fresh passkey; that passkey turns out to be another trainer's.
  const other = panelRoot(), seen = [];
  const keyedMe = { account: 'here', keyed: true };
  const locked = service({
    current: 'here', keyed: true,
    linkCode: async () => { throw Object.assign(Error('Use this trainer’s passkey first.'), { status: 403 }); },
    usePasskey: async () => ({ account: 'there' }),
  });
  trainerPanel({ root: other, account: locked, current: () => keyedMe, save: async () => seen.push('save'),
    leave() {}, notify: (text) => seen.push(text), reload: () => seen.push('reload') });
  other.nodes.link.onclick();
  for (let i = 0; i < 4; i++) await settle();
  assert.deepEqual(seen, ['save', 'Opening that trainer…', 'reload']);
  assert.equal(other.nodes.status.textContent, '');
  assert.equal(other.nodes.code, undefined); // no code was shown
});

test('only a local server that takes names offers the name form, and a name or a blank opens a trainer', async () => {
  for (const [typed, sent] of [['Red-7 too long', 'Red7too'], ['', '']]) {
    let name;
    const ui = screen([{ action: 'name', name: typed }]);
    let account = null;
    const api = service({ session: async () => ({ account, names: true }), startSession: async (value) => { name = value; account = 'here'; } });
    assert.equal((await signIn({ ui, account: api })).account, 'here');
    assert.equal(name, sent);
    assert.deepEqual(ui.shown[0], ['open', { passkeys: true, names: true }]);
  }
});

test('the list opens a cartridge, remembers it, and stays away from agents and from a build of one', async () => {
  const one = { id: 'emerald', saveId: 'emerald-v5', hash: 'a', code: 'c', plaza: { map: 1 } };
  const build = { ...one, others: [{ id: 'gen1-frlg', saveId: 'gen1-frlg', hash: 'b', file: 'gen1-frlg.gz', plaza: null }] };
  let kept = null;
  const storage = { read: () => kept, write: (id) => { kept = id; } }, shown = [];
  const pick = (id) => ({ choice: async (list, selected) => { shown.push([list.map((c) => c.id), selected]); return id; } });
  const none = { choice: () => assert.fail('the list was shown') };

  assert.deepEqual(await chooseCartridge({ build: one, ui: none, storage }), one);
  assert.deepEqual(await chooseCartridge({ build, ui: none, storage, agent: true }), one);
  assert.equal(kept, null);
  // The chosen cartridge keeps what the site shares and never the first one's Plaza.
  const story = await chooseCartridge({ build, ui: pick('gen1-frlg'), storage });
  assert.deepEqual(story, { ...build.others[0], code: 'c' });
  assert.deepEqual(await chooseCartridge({ build, ui: pick('emerald'), storage }), one);
  // A cartridge that has left the build is not selected.
  kept = 'gone';
  await chooseCartridge({ build, ui: pick('emerald'), storage });
  const both = cartridges(build).map((c) => c.id);
  assert.deepEqual(shown, [[both, 'emerald'], [both, 'gen1-frlg'], [both, 'emerald']]);
});
