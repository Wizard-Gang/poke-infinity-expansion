import { test, before, after } from 'node:test';
import assert from 'node:assert/strict';
import { createHash, generateKeyPairSync, randomBytes, sign } from 'node:crypto';
import { encodeCBOR } from '@levischuck/tiny-cbor';
import { readFileSync } from 'node:fs';
import { cartridgeSave, cloudInterval, openProgress } from '../web/progress.js';
import { pack, sealSector, unpack } from '../web/save-check.js';
import { waitForServer } from './wait-server.js';

import { spawn } from 'node:child_process';
import { mkdtemp, rm } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { once } from 'node:events';
import { createServer } from 'node:net';
import { setTimeout as delay } from 'node:timers/promises';

// Node has navigator.locks from version 24. The page only asks for a lock that is free or fails.
if (!navigator.locks) {
  const held = new Set();
  Object.defineProperty(navigator, 'locks', { value: {
    async request(name, { ifAvailable }, callback) {
      assert.equal(ifAvailable, true);
      await null;
      if (held.has(name)) return callback(null);
      held.add(name);
      try {
        return await callback({ name });
      } finally {
        held.delete(name);
      }
    },
  } });
}

// The server only knows the pinned cartridge's save name.
const read = (file) => JSON.parse(readFileSync(new URL('../' + file, import.meta.url)));
const { saveId, saveSchema } = read('profiles/emerald.json');
const profile = read('profiles/saves/' + saveId + '.json');
const build = { id: 'emerald', world: 'Hoenn', saveId, saveSchema, saveLayoutSha256: profile.layouts[0], saveProfiles: { [saveId]: profile }, hash: 'c'.repeat(64) };
// The save SAVE number `count` would write, told apart by one byte.
function nativeSave(value, count = 1) {
  const part = new Uint8Array(3968).fill(value);
  part[profile.schema.offset] = saveSchema;
  part[profile.schema.offset + 1] = 0;
  part[profile.cartridge.offset] = profile.cartridge.value;
  part[profile.cartridge.offset + 1] = 0;
  let flash = null;
  for (let i = 0; i < count; i++) flash = cartridgeSave(flash, [new Uint8Array(1972).fill(value), ...Array(17).fill(part)], profile);
  return flash;
}
// What the page would upload: that save, with or without an mGBA state.
const checkpoint = async (value, state = [], from = build) =>
  new Uint8Array(await pack(from, 'Hoenn', value === null ? new Uint8Array() : nativeSave(value), Uint8Array.from(state)).arrayBuffer());

let origin,
  worker,
  directory,
  output = '';
async function freePort() {
  const portFinder = createServer();
  portFinder.listen(0, '127.0.0.1');
  await once(portFinder, 'listening');
  const port = portFinder.address().port;
  await new Promise((done) => portFinder.close(done));
  return port;
}
before(async () => {
  const port = await freePort();
  origin = 'http://localhost:' + port;
  directory = await mkdtemp(join(tmpdir(), 'wg-api-'));
  worker = spawn(
    process.execPath,
    [
      'node_modules/wrangler/bin/wrangler.js',
      'dev',
      '--local',
      '--port',
      String(port),
      '--host',
      'localhost:' + port,
      '--inspector-port',
      String(await freePort()),
      '--persist-to',
      directory,
      '--show-interactive-dev-session=false',
      // An isolated run (scripts/local.js) passes the config that serves its own build.
      ...(process.env.WG_WRANGLER_CONFIG ? ['--config', process.env.WG_WRANGLER_CONFIG] : []),
    ],
    { env: { ...process.env, TMPDIR: directory }, stdio: ['ignore', 'pipe', 'pipe'] },
  );
  worker.stdout.on('data', (chunk) => {
    output += chunk;
  });
  worker.stderr.on('data', (chunk) => {
    output += chunk;
  });
  await waitForServer(
    worker,
    async (signal) => (await fetch(origin + '/api/v1/session', { headers: { 'X-Game': 'wizardgang-v1' }, signal })).ok,
    { log: () => output },
  );
});
after(async () => {
  if (worker?.pid && worker.exitCode === null && !worker.signalCode) {
    const ended = once(worker, 'exit');
    worker.kill();
    await ended;
  }
  if (directory) await rm(directory, { recursive: true, force: true });
});
function device() {
  const jar = new Map();
  let profile = 'local';
  return async (path, body, extra = {}) => {
    const binary = body instanceof Uint8Array;
    const r = await fetch(origin + '/api/v1/' + path, {
      method: binary ? 'PUT' : body ? 'POST' : 'GET',
      headers: {
        origin,
        'X-Game': 'wizardgang-v1',
        'X-Profile': profile,
        Cookie: [...jar].map(([k, v]) => k + '=' + v).join('; '),
        'Content-Type': binary ? 'application/octet-stream' : 'application/json',
        ...extra,
      },
      body: binary ? body : JSON.stringify(body),
    });
    for (const cookie of r.headers.getSetCookie()) {
      const [k, v] = cookie.split(';')[0].split('=');
      if (v) jar.set(k, v);
      else jar.delete(k);
    }
    if ((path.endsWith('/verify') || (path === 'session' && body)) && r.ok)
      profile = (await r.clone().json()).account;
    if (path === 'logout' && r.ok) profile = 'local';
    return r;
  };
}
const sha = (data) => createHash('sha256').update(data).digest();
const b64 = (data) => Buffer.from(data).toString('base64url');
function testPasskey() {
  const { privateKey, publicKey } = generateKeyPairSync('ec', { namedCurve: 'P-256' });
  const { x, y } = publicKey.export({ format: 'jwk' });
  const id = randomBytes(32);
  const key = encodeCBOR(
    new Map([
      [1, 2],
      [3, -7],
      [-1, 1],
      [-2, Uint8Array.from(Buffer.from(x, 'base64url'))],
      [-3, Uint8Array.from(Buffer.from(y, 'base64url'))],
    ]),
  );
  let handle;
  return async (device, operation) => {
    const { challenge, user } = await (await device('passkeys/options', { operation })).json();
    const creating = operation === 'register';
    const data = Buffer.from(
      JSON.stringify({
        type: 'webauthn.' + (creating ? 'create' : 'get'),
        challenge,
        origin,
        crossOrigin: false,
      }),
    );
    const auth = Buffer.concat([sha('localhost'), Buffer.from([creating ? 69 : 5, 0, 0, 0, 0])]);
    const response = { clientDataJSON: b64(data) };
    if (creating) {
      handle = user.id;
      const attested = Buffer.concat([
        auth,
        Buffer.alloc(16),
        Buffer.from([0, id.length]),
        id,
        key,
      ]);
      response.attestationObject = b64(
        encodeCBOR(
          new Map([
            ['fmt', 'none'],
            ['attStmt', new Map()],
            ['authData', Uint8Array.from(attested)],
          ]),
        ),
      );
    } else {
      response.authenticatorData = b64(auth);
      response.userHandle = handle;
      response.signature = b64(sign('sha256', Buffer.concat([auth, sha(data)]), privateKey));
    }
    return device('passkeys/verify', {
      id: b64(id),
      rawId: b64(id),
      type: 'public-key',
      clientExtensionResults: {},
      response,
    });
  };
}
test('only the dev server knows login by name: the deploy config ignores the name', async () => {
  assert(!('names' in (await (await device()('session')).json())));
  const [a, b] = [device(), device()];
  const accounts = [];
  for (const d of [a, b]) accounts.push((await (await d('session', { name: 'RED' })).json()).account);
  assert.notEqual(accounts[0], accounts[1]);
});

test('a passkey trainer resumes the same save on another device', async () => {
  const a = device(),
    b = device(),
    c = device();
  const key = testPasskey();
  const reg = await key(a, 'register');
  assert.equal(reg.status, 200);
  const account = (await reg.json()).account;
  // A tab from before the reset cannot read or overwrite the new save.
  assert.equal((await a('slots/emerald')).status, 404);
  assert.equal((await a('saves/' + saveId)).status, 404);
  assert.equal((await a('slots/emerald', Uint8Array.of(1), { 'X-Revision': '0' })).status, 404);
  const save = 'slots/' + saveId,
    bytes = await checkpoint(4);
  assert.equal((await a(save, bytes, { 'X-Revision': '0' })).status, 200);
  const signin = await key(b, 'login');
  assert.equal(signin.status, 200);
  assert.equal((await signin.json()).account, account);
  assert.deepEqual(new Uint8Array(await (await b(save)).arrayBuffer()), bytes);
  assert.equal((await b(save, bytes, { 'X-Revision': '0' })).status, 200);
  assert.equal((await b(save, undefined, { 'If-None-Match': '"1"' })).status, 304);
  const rivals = await Promise.all([3, 9].map((v) => checkpoint(v)));
  const parallel = await Promise.all(rivals.map((v) => b(save, v, { 'X-Revision': '1' })));
  assert.deepEqual(parallel.map((r) => r.status).sort(), [200, 409]);
  assert.equal((await b('logout', {})).status, 200);
  assert.equal((await b(save)).status, 401);
  const other = (await (await testPasskey()(c, 'register')).json()).account;
  assert.notEqual(other, account);
  assert.equal((await c(save)).status, 204);
  assert.equal((await c(save, undefined, { 'X-Profile': account })).status, 401);
  assert.equal((await c('link/start', {}, { origin: 'https://example.invalid' })).status, 403);
});

test('a Press Start trainer moves to other devices with link codes and keeps one passkey each', async () => {
  const save = 'slots/' + saveId,
    bytes = await checkpoint(7);
  const a = device(),
    b = device(),
    c = device(),
    d = device();
  const minted = await a('session', {});
  assert.equal(minted.status, 200);
  const account = (await minted.json()).account;
  assert.deepEqual(await (await a('session')).json(), { account, keyed: false });
  // Pressing Start again keeps the same trainer.
  assert.deepEqual(await (await a('session', {})).json(), { account, keyed: false });
  assert.equal((await a(save, bytes, { 'X-Revision': '0' })).status, 200);

  // An unkeyed trainer shows a code at once. Device B types it and joins the same save.
  const started = await a('link/start', {});
  assert.equal(started.status, 200);
  const { code, seconds } = await started.json();
  assert.match(code, /^[2-9A-HJ-NP-Z]{8}$/);
  assert.equal(seconds, 300);
  const before = (await (await b('session', {})).json()).account;
  assert.notEqual(before, account);
  assert.equal((await b('link/verify', { code: 'ZZZZ-ZZZZ' })).status, 401);
  const joined = await b('link/verify', { code: code.slice(0, 4).toLowerCase() + '-' + code.slice(4) });
  assert.equal(joined.status, 200);
  assert.equal((await joined.json()).account, account);
  assert.deepEqual(new Uint8Array(await (await b(save)).arrayBuffer()), bytes);
  // A code works once.
  assert.equal((await c('link/verify', { code })).status, 401);

  // B registers its own passkey right away. Now A needs a passkey before adding keys or codes.
  const keyB = testPasskey();
  assert.equal((await keyB(b, 'register')).status, 200);
  assert.deepEqual(await (await a('session')).json(), { account, keyed: true });
  assert.equal((await a('link/start', {})).status, 403);
  assert.equal((await a('passkeys/options', { operation: 'register' })).status, 403);
  const next = await checkpoint(9);
  assert.equal((await b(save, next, { 'X-Revision': '1' })).status, 200);

  // A synced copy of B's passkey confirms A, which then links device C.
  const confirmed = await keyB(a, 'login');
  assert.equal((await confirmed.json()).account, account);
  const second = await a('link/start', {});
  assert.equal(second.status, 200);
  const joinedC = await c('link/verify', { code: (await second.json()).code });
  assert.equal((await joinedC.json()).account, account);
  assert.deepEqual(new Uint8Array(await (await c(save)).arrayBuffer()), next);
  assert.equal((await testPasskey()(c, 'register')).status, 200);

  // A device whose site data was cleared gets the trainer back with its passkey.
  const back = await keyB(d, 'login');
  assert.equal((await back.json()).account, account);
  assert.deepEqual(new Uint8Array(await (await d(save)).arrayBuffer()), next);
});

// One browser's IndexedDB, kept across reloads. Entries are copied like structured clones.
function deviceStore() {
  const disk = new Map();
  globalThis.indexedDB = {
    open() {
      const req = {};
      setTimeout(() => {
        req.result = {
          transaction() {
            const tx = {};
            const done = (result) => {
              setTimeout(() => tx.oncomplete());
              return { result };
            };
            tx.objectStore = () => ({
              put: (data, key) => done(disk.set(key, { ...data }) && undefined),
              get: (key) => done(disk.has(key) ? { ...disk.get(key) } : undefined),
            });
            return tx;
          },
        };
        req.onsuccess();
      });
      return req;
    },
  };
  return disk;
}
// An mGBA core whose state is 32 KiB of noise, like its PNG states, tagged with a step number.
function emulator(step) {
  const files = new Map();
  const slot = '/states/emerald-x.ss1';
  const flash = new Uint8Array(131072 + 16).fill(255);
  flash.set(nativeSave(7));
  const core = {
    ram: Uint8Array.from(randomBytes(32768)),
    gameName: '/games/emerald-x.gba',
    filePaths: () => ({ saveStatePath: '/states' }),
    FS: {
      analyzePath: (path) => ({ exists: files.has(path) }),
      unlink: (path) => files.delete(path),
      readdir: () => ['emerald-x.ss1'],
      readFile: (path) => files.get(path),
      writeFile: (path, data) => files.set(path, Uint8Array.from(data)),
    },
    saveState: () => !!files.set(slot, Uint8Array.from(core.ram)),
    loadState: () => !!(core.ram = Uint8Array.from(files.get(slot))),
    getSave: () => flash,
    pauseGame() {},
    resumeGame() {},
  };
  core.ram[0] = step;
  return core;
}
test('reopening the same trainer pulls the latest save and an empty trainer starts with clean flash', async () => {
  const dev = device();
  const other = device();
  const { account } = await (await dev('session', {})).json();
  const { account: blankAccount } = await (await other('session', {})).json();
  const path = 'slots/' + saveId;
  const core = emulator(0);
  const open = (device, account) => openProgress({
    build,
    account,
    request: (path, _account, { headers } = {}) => device(path, undefined, headers),
    report: assert.fail,
  });
  const save = async (value, revision) => {
    assert.equal((await dev(path, await checkpoint(value), { 'X-Revision': String(revision) })).status, 200);
  };
  deviceStore();
  await save(7, 0);
  const first = await open(dev, account);
  const savePath = first.prepare(core);
  assert.deepEqual(core.FS.readFile(savePath), nativeSave(7));
  await assert.rejects(open(dev, account), /already open in another tab/);
  await first.release();
  await save(9, 1);
  const refreshed = await open(dev, account);
  assert.equal(refreshed.prepare(core), savePath);
  assert.deepEqual(core.FS.readFile(savePath), nativeSave(9));
  await refreshed.release();
  const blank = await open(other, blankAccount);
  assert.equal(blank.prepare(core), savePath);
  assert.equal(core.FS.analyzePath(savePath).exists, false);
  await blank.release();
});
test('creating a passkey keeps the existing trainer save when title telemetry is unavailable', async () => {
  const dev = device();
  const secondDevice = device();
  const { account } = await (await dev('session', {})).json();
  const request = async (path, _account, { body, headers } = {}) => {
    return dev(path, body && new Uint8Array(await body.arrayBuffer()), headers);
  };
  deviceStore();
  const progress = await openProgress({ build, account, request, report: assert.fail });
  const core = emulator(1);
  const flash = core.getSave();
  flash.fill(255);
  progress.prepare(core);
  await progress.checkpoint(core, () => ({ mode: 1, free: true, place: 'ROUTE 101' }));

  // Updating only mGBA's clock cannot replace a field checkpoint with an empty cartridge.
  flash[131072] = 15;
  await progress.checkpoint(core, () => undefined, false, true);
  assert.equal((await unpack(await (await dev('slots/' + saveId)).blob())).state[0], 1);

  // The game writes its native save before the first passkey is registered. Only a whole save counts.
  flash.set(nativeSave(7));
  await progress.checkpoint(core, () => undefined, false, true);
  const key = testPasskey();
  assert.equal((await (await key(dev, 'register')).json()).account, account);
  assert.equal((await (await key(secondDevice, 'login')).json()).account, account);
  const fromCloud = await unpack(await (await secondDevice('slots/' + saveId)).blob());
  assert.deepEqual(fromCloud.sav, flash);
  await progress.release();
});
test('closing the tab mid-battle uploads the last field save, and a reload resumes it', async () => {
  const dev = device();
  const { account } = await (await dev('session', {})).json();
  const sent = [];
  let pageAlive = true;
  // The page's api(): a keepalive upload reaches the server even when the page is gone.
  const request = async (path, _account, { body, headers = {}, keepalive } = {}) => {
    const bytes = body && new Uint8Array(await body.arrayBuffer());
    if (bytes) sent.push({ size: bytes.length, keepalive, encoding: headers['Content-Encoding'] });
    const r = await dev(path, bytes, headers);
    if (!r.ok && r.status !== 304) throw Object.assign(Error(String(r.status)), { status: r.status });
    return pageAlive ? r : new Promise(() => {});
  };
  const options = { build, account, fresh: false, request, report: assert.fail };
  const disk = deviceStore();
  let inMatch = false;
  const tab = await openProgress({ ...options, canCapture: () => !inMatch });
  const core = emulator(1);
  tab.prepare(core);
  let state = { mode: 1, free: true, place: 'ROUTE 101' };
  const read = () => state;
  // First field checkpoint goes to the account; the next stays on the device until 2 minutes pass.
  tab.changed();
  await tab.checkpoint(core, read);
  core.ram[0] = 2;
  tab.changed();
  await tab.checkpoint(core, read);
  assert.ok(cloudInterval >= 120000 && cloudInterval <= 300000);
  assert.deepEqual(sent.map((s) => s.keepalive), [false]);
  // A trainer's approach, then the battle itself: neither is ever captured.
  core.ram[0] = 3;
  state = { mode: 1, free: false, place: 'ROUTE 101' };
  tab.changed();
  await tab.checkpoint(core, read);
  core.ram[0] = 4;
  state = { mode: 2 };
  tab.changed();
  await tab.checkpoint(core, read);
  assert.equal(sent.length, 1);
  // A pagehide queued before LINEUP must not capture a staged team even
  // if the engine still reports free movement and native flash changed.
  state = { mode: 1, free: true };
  const queued = tab.checkpoint(core, read);
  inMatch = true;
  core.getSave().set(nativeSave(8));
  await queued;
  // The tab closes mid-battle: the step-2 field save leaves gzipped, under the keepalive limit,
  // and the page dies before it hears back, so this device still holds it as unsent.
  pageAlive = false;
  void tab.checkpoint(core, read, false, false, true);
  await delay(500);
  assert.equal(sent.length, 2);
  assert.equal(sent[1].keepalive, true);
  assert.deepEqual(sent.map((s) => s.encoding), ['gzip', 'gzip']);
  assert.ok(sent[1].size <= 65536);
  assert.equal([...disk.values()][0].dirty, true);
  tab.release();
  await delay(50);
  // Reload on this device: the unsent copy is acknowledged as the upload that already landed.
  pageAlive = true;
  const reload = await openProgress(options);
  const resumed = emulator(0);
  reload.prepare(resumed);
  assert.equal(await reload.restore(resumed, read), true);
  assert.equal(resumed.ram[0], 2);
  reload.release();
  await delay(50);
  // A browser without this device's copy gets the same field save from the account.
  deviceStore();
  const elsewhere = await openProgress(options);
  const fresh = emulator(0);
  elsewhere.prepare(fresh);
  assert.equal(await elsewhere.restore(fresh, read), true);
  assert.equal(fresh.ram[0], 2);
  elsewhere.release();
});

// Plays one trainer whose uploads can lose their reply after the account has stored them.
async function flakyTab(dev, { report = assert.fail } = {}) {
  // From an address of its own, so these trainers don't use up this file's session limit.
  const { account } = await (await dev('session', {}, { 'CF-Connecting-IP': '198.51.100.80' })).json();
  const puts = [], net = { lose: 0 };
  const request = async (path, _account, { body, headers = {} } = {}) => {
    const r = await dev(path, body && new Uint8Array(await body.arrayBuffer()), headers);
    if (body) puts.push([Number(headers['X-Revision']), r.status]);
    if (body && net.lose && net.lose--) throw TypeError('Failed to fetch');
    if (!r.ok && r.status !== 304) throw Object.assign(Error(String(r.status)), { status: r.status });
    return r;
  };
  const options = { build, account, fresh: false, request, report };
  const read = () => ({ mode: 1, free: true, place: 'ROUTE 101' });
  const tab = await openProgress(options), core = emulator(0);
  tab.prepare(core);
  const play = (step, ...how) => {
    core.ram[0] = step;
    tab.changed();
    return tab.checkpoint(core, read, ...how);
  };
  const reopen = async () => {
    await tab.release();
    const next = await openProgress(options), resumed = emulator(0);
    next.prepare(resumed);
    assert.equal(await next.restore(resumed, read), true);
    await next.release();
    return resumed.ram[0];
  };
  return { account, play, reopen, puts, net };
}
test('an upload whose reply was lost is settled before the next one, and nothing rolls back', async () => {
  const disk = deviceStore(), { account, play, reopen, puts, net } = await flakyTab(device());
  net.lose = 1;
  await assert.rejects(play(1), /Cloud sync will retry/);
  // Step 1 landed at revision 1. Its exact bytes go again first, then step 2.
  await play(2, false, true);
  assert.deepEqual(puts, [[0, 200], [0, 200], [1, 200]]);
  await play(3);
  assert.equal(await reopen(), 3);
  assert.equal(disk.has(saveId + ':account-' + account + ':recovery'), false);
});
test('a lost reply is still settled after a reload with newer progress', async () => {
  deviceStore();
  const { play, reopen, puts, net } = await flakyTab(device());
  net.lose = 1;
  await assert.rejects(play(1), /Cloud sync will retry/);
  await play(2);
  await play(3);
  assert.equal(puts.length, 1);
  assert.equal(await reopen(), 3);
  assert.deepEqual(puts, [[0, 200], [0, 200], [1, 200]]);
});
test('a write from another device is never overwritten, and this device keeps saving with a standing notice', async () => {
  const dev = device(), notes = [];
  const disk = deviceStore();
  const { account, play, reopen, puts, net } = await flakyTab(dev, { report: (...note) => notes.push(note) });
  const key = saveId + ':account-' + account;
  net.lose = 1;
  await assert.rejects(play(1), /Cloud sync will retry/);
  // Another device opens step 1 and saves step 9 over it.
  const other = pack(build, 'ROUTE 102', nativeSave(9), Uint8Array.of(9));
  const wrote = await dev('slots/' + saveId, new Uint8Array(await other.arrayBuffer()), { 'X-Revision': '1' });
  assert.equal(wrote.status, 200);
  await assert.rejects(play(2, false, true), /Another device saved this trainer/);
  assert.deepEqual(puts, [[0, 200], [0, 409]]);
  assert.equal(notes.length, 1);
  assert.equal(notes[0][1], true);
  // Later checkpoints stay on this device, quietly, and none goes up.
  await play(3);
  assert.equal((await unpack(disk.get(key).body, build)).state[0], 3);
  await assert.rejects(play(4, false, true), /Another device saved this trainer/);
  assert.equal(puts.length, 2);
  assert.equal(notes.length, 1);
  // The reload opens the other device's save and sets this device's newest one aside.
  assert.equal(await reopen(), 9);
  assert.equal((await unpack(disk.get(key + ':recovery').body, build)).state[0], 4);
});
test('a ROM change restores compatible flash only and a schema mismatch preserves existing entries', async () => {
  const disk = deviceStore();
  const old = nativeSave(9);
  const account = 'local-test';
  const key = build.saveId + ':account-' + account;
  const core = emulator(3);
  const body = pack({ ...build, hash: 'old' }, 'Plaza', old, Uint8Array.of(88));
  const request = async () => new Response(body, { headers: { 'X-Revision': '1' } });
  const incompatible = { ...build, saveSchema: saveSchema + 1 };
  await assert.rejects(openProgress({ build: incompatible, account, request }), /schema/);
  assert.equal(disk.has(key), false);
  const current = await openProgress({ build, account, request });
  assert.deepEqual(core.FS.readFile(current.prepare(core)), old);
  await current.restore(core, assert.fail);
  assert.equal(core.ram[0], 3);
  await current.release();
  disk.get(key).dirty = true;
  await assert.rejects(openProgress({ build: incompatible, account, request: assert.fail }), /schema/);
  assert.equal(disk.get(key).dirty, true);
});

// A flash as it is while SAVE rewrites it: the first sectors are of the new save already.
function torn(value) {
  const flash = nativeSave(value);
  flash.set(nativeSave(value, 2).subarray(0, 9 * 4096));
  return flash;
}
test('the vault refuses a save that is not whole or not this cartridge\u2019s, and keeps the slot', async () => {
  const dev = device();
  await dev('session', {});
  const path = 'slots/' + saveId;
  const put = async (from, flash, revision = 1) => dev(path,
    new Uint8Array(await pack(from, 'Hoenn', flash, new Uint8Array(3)).arrayBuffer()), { 'X-Revision': String(revision) });
  assert.deepEqual(await (await dev('slots')).json(), { slots: [] });
  assert.equal((await put(build, nativeSave(5), 0)).status, 200);
  const good = nativeSave(6);
  const broken = (change) => { const copy = good.slice(); change(copy, new DataView(copy.buffer)); return copy; };
  for (const [flash, reason] of [
    [torn(6), /two saves/],
    [broken((b) => b.fill(255, 16 * 4096, 17 * 4096)), /missing/],
    [broken((b) => b[4096]++), /broken/],
    [broken((b) => b[4096 + 3968]++), /broken/],
    [broken((b, v) => { v.setUint16(0x90, saveSchema - 1, true); sealSector(v, 0, profile); }), /schema/],
    [broken((b, v) => { v.setUint16(0x92, 1, true); sealSector(v, 0, profile); }), /another cartridge/],
  ]) {
    const refused = await put(build, flash);
    assert.equal(refused.status, 422);
    assert.match((await refused.json()).error, reason);
  }
  for (const other of [{ saveId: 'gen1-frlg-v3' }, { saveLayoutSha256: 'f'.repeat(64) }, { saveLayoutSha256: undefined }, { saveSchema: 0 }])
    assert.equal((await put({ ...build, ...other }, good)).status, 422);
  assert.equal((await dev(path, Uint8Array.of(0, 0, 0, 1, 9), { 'X-Revision': '1' })).status, 422);
  assert.equal((await dev('slots/gen1-frlg-v3', await checkpoint(6), { 'X-Revision': '0' })).status, 404);
  const kept = await dev(path);
  assert.equal(kept.headers.get('x-revision'), '1');
  assert.deepEqual((await unpack(await kept.blob())).sav, nativeSave(5));
  // A rebuild with the same layout goes on in the same slot.
  assert.equal((await put({ ...build, hash: 'd'.repeat(64) }, good)).status, 200);
});
test('the vault keeps the save before the current one and puts it back', async () => {
  const dev = device(), stranger = device();
  await dev('session', {});
  await stranger('session', {});
  const path = 'slots/' + saveId;
  const put = async (revision, ...args) => assert.equal((await dev(path, await checkpoint(...args), { 'X-Revision': String(revision) })).status, 200);
  const restore = (d, revision) => d(path + '/restore', {}, { 'X-Revision': String(revision) });
  const current = async () => unpack(await (await dev(path)).blob());
  await put(0, 1, [1]);
  assert.equal((await restore(dev, 1)).status, 404);
  await put(1, 2, [2]);
  // Field checkpoints on the same cartridge save, and a new game with no save yet, leave the good copy alone.
  await put(2, 2, [3]);
  assert.equal((await restore(dev, 2)).status, 409);
  assert.equal((await restore(stranger, 0)).status, 404);
  assert.deepEqual(await (await restore(dev, 3)).json(), { revision: 4 });
  let now = await current();
  assert.deepEqual([now.sav, now.state.length], [nativeSave(1), 0]);
  // Restoring again undoes it, on the flash alone.
  assert.equal((await restore(dev, 4)).status, 200);
  now = await current();
  assert.deepEqual([now.sav, now.state.length], [nativeSave(2), 0]);
  await put(5, null, [4]);
  await put(6, null, [5]);
  const { slots: [slot] } = await (await dev('slots')).json();
  assert.deepEqual([slot.saveId, slot.revision, slot.place, slot.layout, slot.rom], [saveId, 7, 'Hoenn', build.saveLayoutSha256, build.hash]);
  assert(slot.previousAt > 0 && slot.previousAt <= slot.savedAt);
  assert.equal('bytes' in slot, false);
  assert.equal((await restore(dev, 7)).status, 200);
  assert.deepEqual((await current()).sav, nativeSave(2));
});
test('a flash caught while SAVE writes it stays off the account and off the device', async () => {
  const disk = deviceStore(), sent = [], notes = [];
  const request = async (path, _account, { method, body } = {}) => {
    if (method === 'PUT') sent.push(body);
    return new Response(method === 'PUT' ? '{"revision":' + sent.length + '}' : null, { headers: { 'X-Revision': '0' } });
  };
  const tab = await openProgress({ build, account: 'torn', request, report: (text) => notes.push(text) });
  const core = emulator(1), field = () => ({ mode: 1, free: true, place: 'ROUTE 101' });
  tab.prepare(core);
  await tab.checkpoint(core, field);
  assert.equal(sent.length, 1);
  core.getSave().set(torn(8));
  tab.changed();
  await tab.checkpoint(core, field, false, true);
  await tab.checkpoint(core, field, false, false, true);
  await assert.rejects(tab.checkpoint(core, field, true), /still saving/);
  assert.equal(sent.length, 1);
  const [entry] = disk.values();
  assert.deepEqual((await unpack(entry.body)).sav.subarray(0, 131072), nativeSave(7));
  // Once SAVE is done, the new save goes up.
  core.getSave().set(nativeSave(8, 2));
  await tab.checkpoint(core, field, false, true);
  assert.equal(sent.length, 2);
  assert.deepEqual(notes, []);
  await tab.release();
});
test('a damaged save on the device is set aside for the account\u2019s last good one', async () => {
  const account = 'damaged', key = saveId + ':account-' + account;
  const good = pack(build, 'Hoenn', nativeSave(3), Uint8Array.of(1));
  const bad = { body: pack(build, 'Hoenn', torn(4), Uint8Array.of(2)), revision: 2, dirty: true };
  for (const remote of [good, null]) {
    const disk = deviceStore(), notes = [], asked = [];
    disk.set(key, bad);
    const request = async (path, _account, options = {}) => {
      asked.push([options.method ?? 'GET', options.headers?.['If-None-Match']]);
      return new Response(remote, { headers: { 'X-Revision': remote ? '2' : '0' } });
    };
    const progress = await openProgress({ build, account, request, report: (text) => notes.push(text) });
    assert.deepEqual(asked, [['GET', undefined]]);
    assert.equal(progress.hasData, !!remote);
    if (remote) assert.deepEqual((await unpack(disk.get(key).body)).sav, nativeSave(3));
    assert.equal(disk.get(key + ':recovery').body, bad.body);
    assert.match(notes.join(), remote ? /damaged, so your last good account save/ : /damaged and your account has no other/);
    await progress.release();
  }
});
test('a save the account refuses is kept on the device, and the account\u2019s copy opens', async () => {
  const disk = deviceStore(), notes = [], account = 'refused', key = saveId + ':account-' + account;
  disk.set(key, { body: pack(build, 'Hoenn', nativeSave(4), Uint8Array.of(2)), revision: 1, dirty: true });
  const request = async (path, _account, { method } = {}) => {
    if (method === 'PUT') throw Object.assign(Error('refused'), { status: 422 });
    return new Response(pack(build, 'Hoenn', nativeSave(3), Uint8Array.of(1)), { headers: { 'X-Revision': '1' } });
  };
  const progress = await openProgress({ build, account, request, report: (text) => notes.push(text) });
  assert.deepEqual((await unpack(disk.get(key).body)).sav, nativeSave(3));
  assert.deepEqual((await unpack(disk.get(key + ':recovery').body)).sav, nativeSave(4));
  assert.match(notes.join(), /did not accept/);
  await progress.release();
});
