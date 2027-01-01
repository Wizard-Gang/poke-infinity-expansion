// The publisher against a fake provider. Nothing here can reach a real one: every request goes to the fake.
import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import { mkdirSync, mkdtempSync, readFileSync, readdirSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { dirname, join, resolve } from 'node:path';
import test from 'node:test';
import { assetHash, cloudflare } from '../tools/release/publish-cloudflare.mjs';
import { parseJsonc } from '../platform/scripts/wrangler-config.js';
import { readPackage, sha256 } from '../tools/release/publish-package.mjs';
import { openState } from '../tools/release/publish-state.mjs';
import { approve, hostProblems, publish, reconcile } from '../tools/release/publish.mjs';

const root = resolve(import.meta.dirname, '..');
const account = 'a'.repeat(32), commit = 'c'.repeat(40), issue = 900;
const digestOf = pack => sha256(JSON.stringify([pack.site.files, pack.service.files, pack.service.settings]));
// Stands in for verifyPackage, which needs two real games. tests/publish-record.test.mjs uses the real one.
function verify(dir) {
  const pack = JSON.parse(readFileSync(join(dir, 'package.json'), 'utf8'));
  if (digestOf(pack) !== pack.digest) throw Error('The digest does not match');
  return pack;
}
const oldSite = { '_headers': '/*\n  X: 1\n', 'index.html': '<p>old', 'style.css': 'a{}', 'emerald.gz': 'game one', 'firered.gz': 'game two' };
const mac = { env: { ALLOW_PROD: '1' }, platform: 'darwin', config: { enabled: true }, container: false };
const bindings = [{ name: 'WORLD', type: 'durable_object_namespace', class_name: 'World' }, { name: 'APP_ORIGIN', type: 'plain_text', text: 'https://example.test' },
  { name: 'AUTH_LIMIT', type: 'ratelimit', namespace_id: '1', simple: { limit: 12, period: 60 } }, { name: 'ASSETS', type: 'assets' }];
// The shape of the Worker configuration, without its name and address.
const settings = { compatibility_date: '2026-09-01', compatibility_flags: ['nodejs_compat'],
  ratelimits: [{ name: 'AUTH_LIMIT', namespace_id: '1', simple: { limit: 12, period: 60 } }], durable_objects: { bindings: [{ name: 'WORLD', class_name: 'World' }] },
  migrations: [{ tag: 'v1' }, { tag: 'v2' }], assets: { binding: 'ASSETS', run_worker_first: ['/world'] } };

// The parts of the provider's API that the client uses, with every request counted.
function fakeProvider({ site = oldSite, service = 'old code' } = {}) {
  const stored = new Set(Object.entries(site).map(([name, text]) => assetHash(name, Buffer.from(text))));
  const version = (id, code) => ({ id, code, resources: { script_runtime: { migration_tag: 'v2' },
    bindings: [...structuredClone(bindings), { name: 'KEY', type: 'secret_text' }] } });
  const world = { stored, versions: [version('v-old', service)], active: 'v-old', players: 0, writes: [], bytes: 0, before: () => {}, fail: null };
  const reply = (result, status = 200) => new Response(JSON.stringify({ success: status < 400, result, errors: status < 400 ? [] : [{ code: 10001, message: 'secret detail' }] }), { status });
  world.fetch = async (url, { method, body, headers }) => {
    const path = new URL(url).pathname.replace('/client/v4/accounts/' + account + '/workers', '');
    assert.equal(new URL(url).host, 'api.cloudflare.com');
    if (method === 'GET') {
      if (new URL(url).search === '?deployable=true') return reply({ items: [...world.versions].reverse() });
      if (path.endsWith('/deployments')) return reply({ deployments: [{ versions: [{ version_id: world.active, percentage: 100 }] }] });
      if (path.endsWith('/versions')) return reply({ items: [...world.versions].reverse() });
      return reply(world.versions.find(({ id }) => path.endsWith('/' + id)));
    }
    const kind = path.endsWith('assets-upload-session') ? 'session' : path.startsWith('/assets/upload') ? 'files' : path.endsWith('/deployments') ? 'activate' : 'version';
    world.before(kind);
    if (world.fail === kind) return reply(null, 500);
    world.writes.push(kind);
    if (kind === 'session') {
      world.manifest = JSON.parse(body).manifest;
      const missing = [...new Set(Object.values(world.manifest).map(({ hash }) => hash))].filter(hash => !stored.has(hash));
      return reply({ jwt: missing.length ? 'session' : 'done', buckets: missing.map(hash => [hash]) });
    }
    if (kind === 'files') {
      assert.equal(headers.Authorization, 'Bearer session');
      for (const [hash, file] of body) {
        world.bytes += Buffer.from(await file.text(), 'base64').length;
        stored.add(hash);
      }
      return reply(Object.values(world.manifest).every(({ hash }) => stored.has(hash)) ? { jwt: 'done' } : {});
    }
    if (kind === 'activate') {
      world.active = JSON.parse(body).versions[0].version_id;
      return world.lost ? reply(null, 502) : reply({});
    }
    const id = 'v-' + (world.versions.length + 1);
    assert.equal(new URL(url).pathname.split('/workers/')[1] + new URL(url).search, 'workers/site/versions?deploy=false');
    world.sent = JSON.parse(body);
    const code = Buffer.from(world.sent.modules.find(({ name }) => name === world.sent.main_module).content_base64, 'base64').toString();
    world.bytes += code.length;
    const added = { ...version(id, code), annotations: world.sent.annotations };
    // Without a version ID the provider takes the binding from the newest version, live or not.
    added.resources.bindings = world.sent.bindings.map(({ name, type, version_id: from }) => type !== 'inherit' ? { name, type } :
      (from ? world.versions.find(v => v.id === from) : world.versions.at(-1)).resources.bindings.find(binding => binding.name === name));
    world.versions.push(added);
    return reply({ id });
  };
  return world;
}

// A tested package on disk, with the report that the package check would write for it.
function setup(t, { site = { ...oldSite, 'style.css': 'a{color:red}' }, service = 'new code', world = fakeProvider(), known = oldSite, change = () => {} } = {}) {
  const dir = mkdtempSync(join(tmpdir(), 'publish-'));
  t.after(() => rmSync(dir, { recursive: true, force: true }));
  const list = (folder, files) => Object.fromEntries(Object.entries(files).map(([name, text]) => {
    mkdirSync(dirname(join(dir, folder, name)), { recursive: true });
    writeFileSync(join(dir, folder, name), text);
    return [name, { bytes: Buffer.byteLength(text), sha256: sha256(text) }];
  }));
  const pack = { format: 1, commit, site: { files: list('site', site) }, service: { files: list('service', { 'server.js': service }), settings } };
  pack.service.sha256 = sha256(JSON.stringify([pack.service, site._headers]));
  pack.digest = digestOf(pack);
  writeFileSync(join(dir, 'package.json'), JSON.stringify(pack));
  const names = Object.keys(site).filter(name => name !== '_headers');
  const upload = names.filter(name => site[name] !== known[name]), sendsService = service !== 'old code';
  const plan = { upload, reuse: names.filter(name => !upload.includes(name)), remove: Object.keys(known).filter(name => !(name in site)),
    service: sendsService ? 'upload' : 'reuse', bytes: upload.reduce((sum, name) => sum + site[name].length, 0) + (sendsService ? service.length : 0) };
  plan.sha256 = sha256(JSON.stringify([plan, pack.digest, world.active]));
  const report = { format: 1, commit, digest: pack.digest, ready: true, problems: [], checks: [{ name: 'boot', passed: 2, total: 2 }], plan,
    destination: { address: 'https://example.test', version: 'v-old', commit: 'b'.repeat(40), digest: null } };
  change({ dir, pack, report });
  const clock = { now: 1e12 }, now = () => clock.now, records = [];
  const parts = { state: openState(join(dir, 'state'), now), now, issue, world, clock, records, dir, report, host: mac,
    release: { number: issue, state: 'open', type: 'RELEASE' }, request: async () => parts.release,
    provider: cloudflare({ account, service: 'site', token: 't', players: async () => world.players, fetch: world.fetch }),
    record: { history: async () => ({}), start: async attempt => { records.push(['start', attempt]); }, finish: async attempt => { records.push(['finish', attempt]); }, unclear: async attempt => { records.push(['unclear', attempt]); } },
    verify: async () => ({ outcome: 'verified' }) };
  parts.read = () => parts.candidate = readPackage(dir, report, verify);
  parts.approve = (typed = 'publish ' + pack.digest.slice(0, 12)) => approve({ ...parts, ask: async () => typed });
  parts.publish = () => publish(parts);
  return parts;
}
const refused = async (parts, message, writes = 0) => {
  await assert.rejects(parts.publish(), message);
  assert.equal(parts.world.writes.length, writes);
  assert.equal(parts.world.active, 'v-old');
};

test('an approved package goes live once, and only changed bytes are sent', async t => {
  const p = setup(t);
  p.read();
  await p.approve();
  assert.deepEqual(p.world.writes, []);
  assert.deepEqual(await p.publish(), { outcome: 'live' });
  assert.deepEqual(p.world.writes, ['session', 'files', 'version', 'activate']);
  assert.equal(p.world.bytes, p.candidate.plan.bytes);
  assert.equal(p.world.active, 'v-2');
  assert.equal(p.world.versions[1].code, 'new code');
  // Bindings, secrets included, are inherited by name. The headers travel as a setting, not as a file.
  assert.deepEqual(p.world.sent.bindings, ['WORLD', 'APP_ORIGIN', 'AUTH_LIMIT', 'ASSETS', 'KEY'].map(name => name === 'ASSETS' ? { name, type: 'assets' } : { name, type: 'inherit', version_id: 'v-old' }));
  assert.deepEqual(p.world.sent.modules.map(({ name, content_base64: text }) => [name, Buffer.from(text, 'base64').toString()]), [['server.js', 'new code'], ['_headers', oldSite._headers]]);
  assert.ok(!('/_headers' in p.world.manifest) && !('migrations' in p.world.sent));
  assert.equal(p.world.sent.annotations['workers/message'], 'Package ' + p.candidate.digest + ', service ' + p.candidate.serviceDigest);
  assert.deepEqual(p.world.sent.assets.config, { run_worker_first: ['/world'] });
  assert.deepEqual(p.records.map(([step, { outcome }]) => [step, outcome]), [['start', null], ['finish', 'live']]);
  assert.doesNotMatch(JSON.stringify(p.records), /v-old|v-2|example\.test/);
  // Repeating it needs a new approval and a new report.
  await assert.rejects(p.publish(), /not approved/);
  await p.approve();
  await assert.rejects(p.publish(), /live version changed/);
  assert.equal(p.world.writes.length, 4);
});

test('the live check and the rollback plan can read back what was attached to a version', async t => {
  const p = setup(t), { provider } = p;
  assert.deepEqual(await provider.active(), [{ version: 'v-old', percentage: 100, digest: null }]);
  assert.equal(await provider.service('v-old'), null);
  p.read();
  await p.approve();
  await p.publish();
  const { digest, serviceDigest } = p.candidate, writes = p.world.writes.length;
  assert.deepEqual(await provider.active(), [{ version: 'v-2', percentage: 100, digest }]);
  assert.equal(await provider.service('v-2'), serviceDigest);
  assert.deepEqual(await provider.versions(), [{ version: 'v-2', digest }, { version: 'v-old', digest: null }]);
  assert.equal(p.world.writes.length, writes);
});

test('an identical package writes nothing', async t => {
  const same = setup(t, { site: oldSite, service: 'old code' });
  same.read();
  assert.deepEqual(await same.publish(), { outcome: 'already live' });
  assert.deepEqual([same.world.writes, same.records], [[], []]);
  await assert.rejects(same.approve(), /already live/);
});

test('without a current approval of exactly this publish nothing is written', async t => {
  const p = setup(t);
  p.read();
  await refused(p, /not approved/);
  await assert.rejects(p.approve('yes'), /Not approved/);
  await refused(p, /not approved/);
  await p.approve();
  p.clock.now += 30 * 60000;
  await refused(p, /expired/);
  for (const [name, change] of Object.entries({
    commit: c => ({ ...c, commit: 'd'.repeat(40) }), digest: c => ({ ...c, digest: 'd'.repeat(64) }), plan: c => ({ ...c, plan: { ...c.plan, sha256: 'd'.repeat(64) } }),
    address: c => ({ ...c, destination: { ...c.destination, address: 'https://other.test' } }), priorVersion: c => ({ ...c, destination: { ...c.destination, version: 'v-x' } }),
  })) {
    await p.approve();
    const mine = p.candidate;
    p.candidate = change(mine);
    await refused(p, new RegExp('for another ' + name));
    p.candidate = mine;
  }
  // A copy of a used approval stays used.
  await p.approve();
  const file = join(p.dir, 'state/approval.json'), copy = readFileSync(file);
  await p.publish();
  writeFileSync(file, copy);
  await assert.rejects(p.publish(), /already used/);
});

test('a note, an earlier release or a closed request is not a release request', async t => {
  const p = setup(t);
  p.read();
  await p.approve();
  for (const release of [null, { number: issue, state: 'closed', type: 'RELEASE' }, { number: issue, state: 'open', type: 'OPS' }, { number: 1, state: 'open', type: 'RELEASE' }]) {
    p.release = release;
    await refused(p, /no open release request/);
    await assert.rejects(p.approve(), /no open release request/);
  }
});

test('players, an unknown count, a changed live version or another publisher stop it before any write', async t => {
  const p = setup(t);
  p.read();
  await p.approve();
  p.world.players = 1;
  await refused(p, /Players are online/);
  for (const unknown of [undefined, null, NaN, '0']) {
    p.world.players = unknown;
    await refused(p, /unknown/);
  }
  p.world.players = 0;
  const free = openState(join(p.dir, 'state')).lock();
  await refused(p, /Another publisher/);
  free();
  p.world.versions.push({ ...p.world.versions[0], id: 'v-other' });
  p.world.active = 'v-other';
  await assert.rejects(p.publish(), /live version changed/);
  assert.deepEqual(p.world.writes, []);
});

test('a change during the upload stops it before players get the new version', async t => {
  for (const [change, message] of [
    [p => { p.world.players = 2; }, /Players are online/], [p => { p.clock.now += 31 * 60000; }, /expired/], [p => { p.release = null; }, /no open release request/],
  ]) {
    const p = setup(t);
    p.read();
    await p.approve();
    p.world.before = kind => { if (kind === 'version') change(p); };
    await refused(p, message, 3);
    assert.equal(p.records.at(-1)[1].outcome, 'stopped');
    assert.equal(p.state.attempt(), null);
    await assert.rejects(p.publish());
  }
});

test('a changed, untested or misreported package is refused', t => {
  const cases = [
    [({ dir }) => writeFileSync(join(dir, 'site/emerald.gz'), 'game 0ne'), /changed after it was tested: emerald.gz/],
    [({ dir }) => writeFileSync(join(dir, 'service/server.js'), 'bad'), /changed after it was tested/],
    [({ dir, pack }) => writeFileSync(join(dir, 'package.json'), JSON.stringify({ ...pack, service: { ...pack.service, settings: {} } })), /digest does not match/],
    [({ report }) => { report.digest = 'd'.repeat(64); }, /another package/],
    [({ report }) => { report.ready = false; }, /unsolved problems/],
    [({ report }) => { report.checks = []; }, /did not pass/],
    [({ report }) => { report.checks[0].passed = 1; }, /did not pass/],
    [({ report }) => { report.usage = [{ state: 'over' }]; }, /free allowance/],
    [({ report }) => { report.plan.upload = []; }, /does not cover/],
    [({ report }) => { report.plan.bytes--; }, /wrong transfer size/],
    [({ report }) => { report.destination = null; }, /no destination/],
  ];
  for (const [change, message] of cases) assert.throws(setup(t, { change }).read, message);
});

test('changed headers go live with a new version and are never listed as a file', async t => {
  const p = setup(t, { site: { ...oldSite, '_headers': '/*\n  X: 2\n', '_redirects': '/a /b\n' }, change: ({ report }) => {
    report.plan.upload = report.plan.upload.filter(name => name !== '_redirects');
    report.plan.bytes = 'new code'.length;
  } });
  p.read();
  await p.approve();
  assert.deepEqual(await p.publish(), { outcome: 'live' });
  assert.deepEqual(p.world.writes, ['session', 'version', 'activate']);
  assert.deepEqual(p.world.sent.modules.map(({ name }) => name), ['server.js', '_headers', '_redirects']);
});

test('settings that the publisher does not know stop it before the approval is spent', async t => {
  const p = setup(t);
  p.read();
  await p.approve();
  const known = p.candidate.settings;
  p.candidate.settings = { ...known, kv_namespaces: [] };
  await refused(p, /does not know the service setting kv_namespaces/);
  const { assets: _, ...rest } = known;
  p.candidate.settings = rest;
  await refused(p, /does not state its service settings/);
  p.candidate.settings = known;
  assert.deepEqual(await p.publish(), { outcome: 'live' });
});

test('the real service configuration is understood', async t => {
  const { name, main, vars, dev, workers_dev, preview_urls, assets: { directory, ...assets }, ...real } = parseJsonc(readFileSync(join(root, 'platform/wrangler.jsonc'), 'utf8'));
  for (const extra of [{}, { kv_namespaces: [] }]) {
    const p = setup(t), live = p.world.versions[0].resources;
    p.read();
    p.candidate.settings = { ...real, assets, ...extra };
    live.bindings = [...real.durable_objects.bindings.map(binding => ({ type: 'durable_object_namespace', ...binding })),
      ...real.ratelimits.map(binding => ({ type: 'ratelimit', ...binding })), ...bindings.filter(({ type }) => ['assets', 'plain_text'].includes(type))];
    await p.approve();
    if (extra.kv_namespaces) await refused(p, /does not know the service setting kv_namespaces/);
    else assert.deepEqual(await p.publish(), { outcome: 'live' });
  }
});

test('changed site files need a plan that sends the service', t => {
  assert.throws(setup(t, { service: 'old code' }).read, /includes the service/);
});

test('the provider must still have what the plan reuses, and the same bindings and storage', async t => {
  const lost = setup(t);
  lost.read();
  await lost.approve();
  lost.world.stored.delete(assetHash('emerald.gz', Buffer.from('game one')));
  await refused(lost, /no longer has 1 files/, 1);
  const bindingOf = (v, name) => v.resources.bindings.find(binding => binding.name === name);
  for (const [change, message] of [
    [v => { v.resources.script_runtime.migration_tag = 'v1'; }, /storage migration/],
    [v => { v.resources.bindings.shift(); }, /another setting .* WORLD/],
    [v => { bindingOf(v, 'WORLD').class_name = 'Other'; }, /another setting .* WORLD/],
    [v => { bindingOf(v, 'AUTH_LIMIT').simple.limit = 99; }, /another setting .* AUTH_LIMIT/],
    [v => { bindingOf(v, 'APP_ORIGIN').text = 'https://other.test'; }, /another setting .* APP_ORIGIN/],
    [v => { v.resources.bindings.push({ name: 'EXTRA', type: 'kv_namespace' }); }, /package lacks: EXTRA/],
  ]) {
    const p = setup(t);
    p.read();
    await p.approve();
    change(p.world.versions[0]);
    await refused(p, message);
  }
});

test('settings of a newer version that was never live do not go live', async t => {
  const p = setup(t), live = p.world.versions[0].resources.bindings;
  live.find(({ name }) => name === 'KEY').hidden = 'live secret';
  const draft = structuredClone(p.world.versions[0]);
  draft.id = 'v-draft';
  draft.resources.bindings.find(({ name }) => name === 'APP_ORIGIN').text = 'https://other.test';
  draft.resources.bindings.find(({ name }) => name === 'KEY').hidden = 'draft secret';
  p.world.versions.push(draft);
  p.read();
  await p.approve();
  assert.deepEqual(await p.publish(), { outcome: 'live' });
  assert.deepEqual(p.world.versions.find(({ id }) => id === p.world.active).resources.bindings, live);
});

test('an attempt is only called stopped while the earlier version is seen live', async t => {
  for (const kind of ['files', 'version']) {
    const p = setup(t);
    p.read();
    await p.approve();
    p.world.before = now => { if (now === kind) p.world.active = 'v-third'; };
    p.world.versions.push({ ...p.world.versions[0], id: 'v-third' });
    await assert.rejects(p.publish(), /live version changed/);
    assert.equal(p.records.at(-1)[0], 'unclear');
    await assert.rejects(p.publish(), /Reconcile it first/);
    await assert.rejects(reconcile(p), /Another version is live/);
    p.world.active = 'v-old';
    assert.deepEqual(await reconcile(p), { outcome: 'stopped' });
  }
  // The provider can't be read after the failure.
  const p = setup(t);
  p.read();
  await p.approve();
  p.world.before = () => { p.provider.look = async () => { throw Error('No answer'); }; };
  await assert.rejects(p.publish(), /No answer/);
  assert.equal(p.state.attempt().phase, 'uploaded');
  assert.equal(p.records.at(-1)[0], 'unclear');
});

test('a failed upload leaves the earlier version live, and its message hides the provider details', async t => {
  for (const fail of ['session', 'files', 'version']) {
    const p = setup(t);
    p.read();
    await p.approve();
    p.world.fail = fail;
    await assert.rejects(p.publish(), error => /refused POST \(500, 10001\)/.test(error.message) && !/secret detail|a{32}/.test(error.message));
    assert.deepEqual([p.world.active, p.state.attempt(), p.records.at(-1)[1].outcome], ['v-old', null, 'stopped']);
  }
  const p = setup(t);
  p.read();
  await p.approve();
  p.record.start = async () => { throw Error('GitHub is down'); };
  await refused(p, /GitHub is down/);
});

test('an unclear activation blocks every publish until it is reconciled, which never sends anything', async t => {
  const p = setup(t);
  p.read();
  await p.approve();
  p.world.lost = true;
  await assert.rejects(p.publish(), /unknown whether the new version is live/);
  assert.equal(p.records.at(-1)[0], 'unclear');
  const writes = p.world.writes.length;
  await assert.rejects(p.approve(), /Reconcile it first/);
  await assert.rejects(p.publish(), /Reconcile it first/);
  p.verify = async () => ({ outcome: 'partial', problems: ['Missing or unexpected files: style.css'] });
  await assert.rejects(reconcile(p), /not verified.*partial: Missing or unexpected files: style\.css/);
  p.verify = async () => ({ outcome: 'verified' });
  assert.deepEqual(await reconcile(p), { outcome: 'live' });
  await assert.rejects(reconcile(p), /No attempt is open/);
  assert.equal(p.world.writes.length, writes);

  const failed = setup(t);
  failed.read();
  await failed.approve();
  failed.world.fail = 'activate';
  // A slow upload doesn't shorten the wait after the activation.
  failed.world.before = kind => { if (kind === 'files') failed.clock.now += 29 * 60000; };
  await assert.rejects(failed.publish(), /unknown whether/);
  failed.clock.now += 59 * 60000;
  await assert.rejects(reconcile(failed), /an hour after/);
  failed.clock.now += 2 * 60000;
  failed.world.active = 'v-third';
  await assert.rejects(reconcile(failed), /Another version is live/);
  failed.world.active = 'v-old';
  assert.deepEqual(await reconcile(failed), { outcome: 'stopped' });
});

test('a failed record is repaired without another upload, and a crash leaves the attempt open', async t => {
  const p = setup(t), { finish } = p.record;
  p.read();
  await p.approve();
  p.record.finish = async () => { throw Error('GitHub is down'); };
  assert.deepEqual(await p.publish(), { outcome: 'live', record: 'missing' });
  await assert.rejects(p.approve(), /Reconcile it first/);
  p.record.finish = finish;
  const writes = p.world.writes.length;
  assert.deepEqual(await reconcile(p), { outcome: 'live' });
  assert.deepEqual([p.records.at(-1)[1].outcome, p.world.writes.length], ['live', writes]);
  p.state.saveAttempt({ id: 'x', phase: 'uploading', approval: 'y', subject: { issue, commit, priorVersion: 'v-2' } });
  await assert.rejects(p.publish(), /Reconcile it first/);
  assert.deepEqual(await reconcile(p), { outcome: 'stopped' });
});

test('only the owner on the enabled Mac host may publish', async t => {
  const { env } = mac;
  assert.deepEqual(hostProblems(mac), []);
  for (const [change, message] of [
    [{ config: null }, /disabled/], [{ config: { enabled: 'yes' } }, /disabled/], [{ platform: 'linux' }, /Mac host/], [{ container: true }, /Mac host/],
    [{ env: {} }, /ALLOW_PROD/], [{ env: { ...env, CI: 'true' } }, /CI/], [{ env: { ...env, GITHUB_ACTIONS: 'true' } }, /CI/],
    [{ env: { ...env, CLAUDECODE: '1' } }, /agent/], [{ env: { ...env, CODEX_THREAD_ID: 'x' } }, /agent/],
  ]) {
    const host = { ...mac, ...change }, p = setup(t);
    assert.match(hostProblems(host).join(), message);
    // The steps check it themselves, so no other caller can leave it out.
    p.read();
    await p.approve();
    p.host = host;
    await refused(p, message);
    await assert.rejects(p.approve(), message);
  }
  const p = setup(t);
  p.read();
  delete p.host;
  await assert.rejects(p.approve(), /disabled/);
  await refused(p, /disabled/);
  const { status, stderr } = spawnSync(process.execPath, [join(root, 'tools/release/publish.mjs')], { encoding: 'utf8', env: { PATH: process.env.PATH, HOME: tmpdir(), ALLOW_PROD: '1' } });
  assert.equal(status, 1);
  assert.match(stderr, /disabled on this machine/);
});

test('no workflow, container or game check can start the publisher or see a provider token', () => {
  const files = [...readdirSync(join(root, '.github/workflows')).map(name => '.github/workflows/' + name), 'tools/toolchain/Dockerfile', 'tools/toolchain/smoke.sh', 'tools/toolchain/parity.mjs'];
  for (const file of files)
    assert.doesNotMatch(readFileSync(join(root, file), 'utf8'), /publish:site|publish\.mjs|release\.js.*--publish|wrangler (deploy|versions|rollback|secret)|CLOUDFLARE|ALLOW_PROD|secrets\./i, file);
});

for (const outcomes of [['stale', 'verified'], Array(5).fill('stale'), ['partial'], ['other'], ['unknown'], ['stale', 'partial']]) {
  test('post-activation checks: ' + outcomes.join(', '), async t => {
    const p = setup(t), waits = [];
    p.read();
    await p.approve();
    let checks = 0;
    p.verify = async () => ({ outcome: outcomes[checks++] });
    p.wait = async ms => {
      waits.push(ms);
      assert.equal(p.state.attempt().phase, 'active');
      assert.throws(() => p.state.lock());
      assert.equal(p.records.at(-1)[0], 'start');
    };
    if (outcomes.at(-1) === 'verified') {
      assert.deepEqual(await p.publish(), { outcome: 'live' });
      assert.equal(p.records.at(-1)[0], 'finish');
    } else {
      await assert.rejects(p.publish(), /not verified/);
      assert.equal(p.records.at(-1)[0], 'unclear');
      await assert.rejects(p.publish(), /Reconcile it first/);
    }
    assert.equal(checks, outcomes.length);
    assert.deepEqual(waits, [1000, 2000, 4000, 8000].slice(0, checks - 1));
    assert.deepEqual(p.world.writes, ['session', 'files', 'version', 'activate']);
  });
}

test('a different active version during a stale wait stops verification', async t => {
  const p = setup(t);
  p.read();
  await p.approve();
  let checks = 0;
  p.verify = async () => ({ outcome: ++checks === 1 ? 'stale' : 'verified' });
  p.wait = async () => { p.world.active = 'v-old'; };
  await assert.rejects(p.publish(), /not verified/);
  assert.equal(checks, 1);
  assert.equal(p.records.at(-1)[0], 'unclear');
  assert.deepEqual(p.world.writes, ['session', 'files', 'version', 'activate']);
});
