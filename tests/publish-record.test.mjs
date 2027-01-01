// The publisher with the real package reader and the real attempt record. GitHub and the provider are made up.
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { chmodSync, existsSync, mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import test from 'node:test';
import { gzipSync } from 'node:zlib';
import { requiredChecks } from '../tools/release/check-package.mjs';
import { digest, sealPackage } from '../tools/release/package.mjs';
import { sha256 } from '../tools/release/publish-package.mjs';
import { attemptRecord, checkPreparation, includedChanges, loadRelease, queuedRequest, releaseRequest } from '../tools/release/publish-record.mjs';
import { openState } from '../tools/release/publish-state.mjs';
import { approve, publish, reconcile } from '../tools/release/publish.mjs';
import { readAttempts, recordGaps } from '../tools/release/record.mjs';
import { buildReport } from '../tools/release/report.mjs';

const { targets } = JSON.parse(readFileSync('docs/contracts/targets.json', 'utf8'));
const commit = 'a'.repeat(40), before = 'b'.repeat(40), number = 100;
const host = { env: { ALLOW_PROD: '1' }, platform: 'darwin', config: { enabled: true }, container: false };

function releaseIssue() {
  const fields = { Type: 'RELEASE', Priority: 'P1', Impact: 'Players get the new version.', Risk: 'High', 'Risk rationale': 'It changes the live site.',
    Scope: 'One frozen package.', Acceptance: 'The live site matches.', Controls: 'One approval for each attempt.', Recovery: 'Restore the previous version.' };
  return { number, state: 'open', labels: [], title: '[ID-00100] [RELEASE] v1.0.0', body: Object.entries(fields).map(([name, text]) => '### ' + name + '\n\n' + text).join('\n\n') };
}
// GitHub in memory. `down` loses every write.
function fakeGitHub() {
  const rows = [], statuses = new Map(), comments = [], hub = { issue: releaseIssue(), down: false };
  hub.api = async (path, method = 'GET', body) => {
    if (method === 'GET') return structuredClone(hub.issue);
    if (hub.down) throw Error('GitHub request failed (503)');
    const status = /^\/deployments\/(\d+)\/statuses$/.exec(path);
    if (status) return void statuses.get(Number(status[1])).push({ id: statuses.get(Number(status[1])).length + 1, ...body });
    if (path !== '/deployments') return void comments.push({ id: comments.length + 1, author_association: 'MEMBER', ...body });
    const row = { id: rows.length + 1, sha: body.ref, payload: structuredClone(body.payload) };
    rows.push(row);
    statuses.set(row.id, []);
    return row;
  };
  hub.list = async path => structuredClone(path.startsWith('/deployments?') ? rows : path.startsWith('/deployments/') ? statuses.get(Number(path.split('/')[2]))
    : path.endsWith('/comments') ? comments.slice(0, 1) : []);
  return hub;
}

// A sealed package of two made-up games, with the checks and the report that the package check writes for it.
async function setup(t) {
  const base = mkdtempSync(join(tmpdir(), 'publish-record-')), dist = join(base, 'dist');
  t.after(() => {
    execFileSync('chmod', ['-R', 'u+w', base]);
    rmSync(base, { recursive: true, force: true });
  });
  mkdirSync(dist);
  const games = Object.entries(targets).map(([target, { game: id, saveId, saveSchema, saveLayoutSha256 }], i) => {
    const rom = Buffer.from(target.repeat(500)), hash = digest(rom.toString()), file = i ? id + '.gz' : 'game.gz';
    const manifest = { target, romSha256: hash, saveSchema, saveLayoutSha256 };
    writeFileSync(join(dist, file), gzipSync(rom));
    writeFileSync(join(dist, i ? id + '.manifest.json' : 'pokeemerald-host.manifest.json'), JSON.stringify(manifest));
    return { id, title: target, saveId, saveSchema, saveLayoutSha256, revision: commit, hash, size: rom.length, save: { block: 1 }, manifest, ...i && { file } };
  });
  const saveProfiles = Object.fromEntries(games.map(game => [game.saveId, { schema: { value: game.saveSchema }, layouts: [game.saveLayoutSha256] }]));
  const build = { ...games[0], code: commit, saveProfiles, others: games.slice(1) };
  writeFileSync(join(dist, 'build.json'), JSON.stringify(build));
  writeFileSync(join(dist, 'index.html'), 'page');
  const { dir, manifest } = await sealPackage({ dist, out: join(base, 'packages'), commit, catalogs: { emerald: 'c'.repeat(64) },
    bundle: site => 'const build = ' + readFileSync(join(site, 'build.json'), 'utf8'), settings: { compatibility_date: '2026-09-01' } });
  const destination = { format: 1, address: 'https://example.test', version: 'v-old', commit: before, digest: null, build: { ...build, code: before },
    site: { files: { ...manifest.site.files, 'index.html': { bytes: 3, sha256: sha256('old') } } }, service: null, confirmed: Object.keys(manifest.site.files), usage: {} };
  const report = buildReport({ manifest, build, destination, checks: { digest: manifest.digest, checks: requiredChecks.map(name => ({ name, passed: 1, total: 1 })), omissions: [] } });
  writeFileSync(dir + '.report.json', JSON.stringify(report));

  const gh = fakeGitHub(), clock = { now: Date.UTC(2026, 0, 1) }, now = () => clock.now += 1000;
  const prepared = { action: 'prepare', attempt: 1, run: 555, issue: number, version: 'v1.0.0', sha: commit, previous: 'live-' + '1'.repeat(16), digest: sha256(gh.issue.title + '\n' + gh.issue.body) };
  const records = join(base, 'records'), deps = { gh, dir: records, now: () => new Date(now()), changes: () => [7, 14] };
  const p = { dir, gh, clock, now, prepared, records, deps, host, active: 'v-old', state: openState(join(base, 'state'), now), verify: async () => ({ outcome: 'verified' }) };
  p.provider = { look: async () => ({ active: p.active, players: 0 }), fits: async () => {}, open: async () => ({ missing: ['index.html'] }),
    upload: async (candidate, session, sent) => { sent(1, 4); return 'done'; }, addVersion: async () => 'v-new', activate: async version => { p.active = version; } };
  p.load = () => Object.assign(p, loadRelease(dir, prepared, number, deps));
  p.approve = () => approve({ ...p, ask: async () => 'publish ' + manifest.digest.slice(0, 12) });
  p.events = async () => (await readAttempts(gh)).map(({ id, events }) => [id, ...events.map(({ name, files, bytes }) => [name, files, bytes].join(' '))]);
  return p;
}

test('a sealed package is published and its record on GitHub is complete', async t => {
  const p = await setup(t);
  p.load();
  assert.deepEqual(p.candidate.plan.upload, ['index.html']);
  await p.approve();
  assert.deepEqual(await publish(p), { outcome: 'live' });
  const service = [...p.candidate.service.values()][0].length;
  assert.deepEqual(await p.events(), [['v1.0.0-1', 'authorized 0 0', 'started 0 0', 'verified 1 ' + (service + 4)]]);
  const [attempt] = await readAttempts(p.gh);
  assert.deepEqual([attempt.issue, attempt.preparation, attempt.digest, attempt.previous, attempt.changes, attempt.planned],
    [number, 555, p.candidate.digest, { version: null, commit: before, digest: null }, [7, 14], { files: 1, bytes: service + 4, sha256: p.candidate.plan.sha256 }]);
  assert.doesNotMatch(JSON.stringify([await readAttempts(p.gh), await p.gh.list('/issues/100/comments')]), /v-old|v-new|example\.test/);
});

test('nothing is sent unless GitHub has the start of the attempt', async t => {
  const p = await setup(t);
  p.load();
  await p.approve();
  p.provider.open = async () => assert.fail('The publisher sent something');
  p.gh.down = true;
  await assert.rejects(publish(p), /Send nothing/);
  assert.equal(p.active, 'v-old');
  // Stopped is known, but GitHub doesn't have it. That blocks the next attempt until it is repaired.
  await assert.rejects(p.approve(), /Reconcile it first/);
  assert.deepEqual(await reconcile(p), { outcome: 'stopped', record: 'missing' });
  p.gh.down = false;
  assert.deepEqual(await reconcile(p), { outcome: 'stopped' });
  assert.deepEqual(await p.events(), [['v1.0.0-1', 'authorized 0 0', 'failed 0 0']]);
  assert.equal(p.state.attempt(), null);
});

test('an unclear result is recorded once and settled later, also by another process', async t => {
  const p = await setup(t);
  p.load();
  await p.approve();
  p.verify = async () => ({ outcome: 'stale', problems: [] });
  await assert.rejects(publish(p), /not verified/);
  await assert.rejects(reconcile(p), /not verified/);
  const service = [...p.candidate.service.values()][0].length;
  const events = ['v1.0.0-1', 'authorized 0 0', 'started 0 0', 'unknown 1 ' + (service + 4)];
  assert.deepEqual(await p.events(), [events]);
  // A new process knows only the attempt.
  assert.deepEqual(await reconcile({ ...p, record: attemptRecord(p.deps), verify: async () => ({ outcome: 'verified' }) }), { outcome: 'live' });
  assert.deepEqual(await p.events(), [[...events, 'verified 1 ' + (service + 4)]]);
});

test('a lost final record is repaired without another provider call', async t => {
  const p = await setup(t);
  p.load();
  await p.approve();
  p.verify = async () => {
    p.gh.down = true;
    return { outcome: 'verified' };
  };
  assert.deepEqual(await publish(p), { outcome: 'live', record: 'missing' });
  assert.equal((await recordGaps('v1.0.0-1', p.deps)).length, 1);
  p.gh.down = false;
  assert.deepEqual(await reconcile({ ...p, provider: {} }), { outcome: 'live' });
  assert.equal((await p.events())[0].length, 4);
});

test('an attempt that was stopped can be repeated with a new approval', async t => {
  const p = await setup(t), { addVersion } = p.provider;
  p.load();
  await p.approve();
  p.provider.addVersion = async () => { throw Error('refused'); };
  await assert.rejects(publish(p), /refused/);
  await assert.rejects(publish(p), /not approved/);
  p.provider.addVersion = addVersion;
  await p.approve();
  assert.deepEqual(await publish(p), { outcome: 'live' });
  const [first, second] = await p.events();
  assert.deepEqual([first.at(-1), first[0], second[0], second.at(-1).split(' ')[0]], ['failed 1 4', 'v1.0.0-1', 'v1.0.0-2', 'verified']);
});

test('a preparation from before the last release is refused, and the approval is kept', async t => {
  const p = await setup(t);
  p.load();
  p.prepared.previous = 'v0.9.0';
  await p.approve();
  await assert.rejects(publish(p), /changed since the preparation/);
  p.prepared.previous = 'live-' + '1'.repeat(16);
  assert.deepEqual(await publish(p), { outcome: 'live' });

  // The next release needs a preparation that was made after this one.
  const next = previous => attemptRecord({ ...p.deps, prepared: { ...p.prepared, version: 'v1.1.0', previous } }).history({ kind: 'release', commit }, { commit, digest: p.candidate.digest });
  for (const previous of [p.prepared.previous, 'v0.9.0', undefined]) await assert.rejects(next(previous), /changed since the preparation/);
  assert.deepEqual(await next('v1.0.0'), { version: 'v1.0.0', changes: [7, 14] });
});

test('a commit that this checkout does not have stops the publish before the approval is spent', async t => {
  const p = await setup(t);
  p.deps.changes = () => { throw Error('unknown commit'); };
  p.load();
  await p.approve();
  await assert.rejects(publish(p), /unknown commit/);
  assert.deepEqual([p.state.attempt(), await p.events()], [null, []]);
  p.deps.changes = () => [7];
  p.load();
  assert.deepEqual(await publish(p), { outcome: 'live' });
});

test('the lost record of an attempt that sent something is an error', async t => {
  const p = await setup(t), record = attemptRecord(p.deps), attempt = { approval: 'x', sent: { files: 0, bytes: 0 }, outcome: 'stopped' };
  await record.finish(attempt);
  await assert.rejects(record.finish({ ...attempt, sent: { files: 1, bytes: 9 } }), /lost the record/);
});

test('the package must come from the commit and the issue that were prepared', async t => {
  const p = await setup(t);
  for (const [change, message] of [[{ sha: before }, /not from the commit/], [{ issue: 101 }, /another release issue/], [{ action: 'noop' }, /incomplete/],
    [{ run: 0 }, /incomplete/], [{ attempt: 2 }, /incomplete/], [{ version: 'v1' }, /incomplete/], [{ digest: undefined }, /incomplete/]])
    assert.throws(() => loadRelease(p.dir, { ...p.prepared, ...change }, number, p.deps), message);
  assert.throws(() => checkPreparation(null, { commit }, number), /incomplete/);
  const page = join(p.dir, 'site/index.html');
  chmodSync(page, 0o600);
  writeFileSync(page, 'pagf');
  assert.throws(p.load, /changed after it was sealed/);
});

test('only a request that the Mac queue built and tested is taken from it', async t => {
  const p = await setup(t), folder = join(p.dir, '../../queue'), save = (name, value) => writeFileSync(join(folder, name), JSON.stringify(value));
  mkdirSync(join(folder, 'requests'), { recursive: true });
  save('status.json', { candidates: { '555-1': { ...p.prepared, state: 'awaiting verification' }, '556-1': { state: 'rejected' } } });
  assert.throws(() => queuedRequest(folder, '555-1'), /ENOENT/);
  for (const state of ['building', 'retry', 'invalidated', 'interrupted; inspect before retry']) {
    save('requests/555-1.json', { state });
    assert.throws(() => queuedRequest(folder, '555-1'), /not ready/);
  }
  save('requests/555-1.json', { state: 'awaiting owner approval' });
  assert.doesNotThrow(() => loadRelease(p.dir, queuedRequest(folder, '555-1'), number, p.deps));
  save('requests/556-1.json', { state: 'awaiting owner approval' });
  assert.throws(() => queuedRequest(folder, '556-1'), /does not know/);
  assert.throws(() => queuedRequest(folder, '../status'), /Name a request/);
});

test('an edited, blocked or closed release issue stops the publish', async t => {
  const p = await setup(t), { issue } = p.gh, request = releaseRequest(p.prepared, p.gh);
  assert.deepEqual(await request(number), { number, state: 'open', type: 'RELEASE' });
  p.load();
  await p.approve();
  for (const [change, message] of [[{ body: issue.body + ' More.' }, /changed after the preparation/], [{ title: '[ID-00100] [RELEASE] v1.0.1' }, /changed after the preparation/],
    [{ labels: [{ name: 'status:blocked' }] }, /blocked/], [{ state: 'closed' }, /./]]) {
    p.gh.issue = { ...issue, ...change };
    await assert.rejects(publish(p), message);
  }
  assert.deepEqual([p.active, existsSync(p.records)], ['v-old', false]);
});

test('the included changes are every issue on main since the version before', () => {
  const run = (command, ...args) => command === 'log' ? (assert.equal(args.at(-1), before + '..' + commit),
    '[ID-00007] [FIX] First change (#8)\n[ID-00014] [DOCS] Second change (#15)\n[ID-00007] [FIX] First change again (#16)') : '';
  assert.deepEqual(includedChanges(commit, { commit: before }, run), [7, 14]);
  assert.throws(() => includedChanges(commit, { commit: before }, () => { throw Error('not an ancestor'); }), /not an ancestor/);
});
