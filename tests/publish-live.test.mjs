// A release and the way back from it with the real live check, rollback plan (#25) and attempt record (#23). GitHub, the
// provider and its site are made up, and the packages are only their lists.
import assert from 'node:assert/strict';
import { mkdtempSync, rmSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import test from 'node:test';
import { base, freeze, repository } from '../tools/governance/freeze.mjs';
import { measureServed } from '../tools/release/live.mjs';
import { sha256 } from '../tools/release/publish-package.mjs';
import { liveCheck, loadRollback, readDestination } from '../tools/release/publish-live.mjs';
import { attemptRecord, includedChanges, releaseRequest } from '../tools/release/publish-record.mjs';
import { openState } from '../tools/release/publish-state.mjs';
import { approve, approveRollback, publish, reconcile, rollback } from '../tools/release/publish.mjs';
import { readAttempts } from '../tools/release/record.mjs';

const address = 'https://example.test', host = { env: { ALLOW_PROD: '1' }, platform: 'darwin', config: { enabled: true }, container: false };
const settings = { compatibility_date: '2026-09-01', durable_objects: { bindings: [{ name: 'WORLD', class_name: 'World' }] }, migrations: [{ tag: 'v1' }], assets: {} };

function makePackage(name, { games = ['emerald', 'firered'], change = {} } = {}) {
  const commit = sha256('commit ' + name).slice(0, 40), list = games.map((id, i) => ({ id, main: !i, rom: { sha256: sha256(id) }, saveId: id + '-1', saveSchema: 5, saveLayoutSha256: sha256('layout ' + id) }));
  const [first, ...others] = list.map(({ rom, main, ...game }) => ({ ...game, hash: rom.sha256 }));
  const bytes = { 'index.html': Buffer.from('page ' + name), 'style.css': Buffer.from('style'), 'build.json': Buffer.from(JSON.stringify({ ...first, code: commit, others })) };
  const files = Object.fromEntries(Object.entries(bytes).map(([file, content]) => [file, measureServed(file, content)]));
  const pkg = { format: 1, commit, games: list, site: { files }, service: { sha256: sha256('service ' + name), settings: { ...settings, ...change } } };
  return { bytes, pkg: { ...pkg, digest: sha256(JSON.stringify(pkg)) } };
}

function fakeGitHub() {
  const rows = [], comments = [], hub = { issues: new Map() };
  hub.api = async (path, method = 'GET', body) => {
    if (method === 'GET') return structuredClone(hub.issues.get(Number(path.split('/')[2])));
    const status = /^\/deployments\/(\d+)\/statuses$/.exec(path);
    if (status) return void rows[status[1] - 1].statuses.push({ id: rows[status[1] - 1].statuses.length + 1, ...body });
    if (path !== '/deployments') return void comments.push(JSON.stringify(body));
    rows.push({ id: rows.length + 1, sha: body.ref, payload: structuredClone(body.payload), statuses: [] });
    return rows.at(-1);
  };
  hub.list = async path => structuredClone(path.startsWith('/deployments?') ? rows : path.startsWith('/deployments/') ? rows[path.split('/')[2] - 1].statuses : []);
  hub.text = () => JSON.stringify([rows, comments]);
  return hub;
}

function setup(t) {
  const dir = mkdtempSync(join(tmpdir(), 'publish-live-')), clock = { now: Date.UTC(2026, 0, 1) }, now = () => clock.now += 1000, gh = fakeGitHub();
  t.after(() => rmSync(dir, { recursive: true, force: true }));
  // The version from before these records carries no digest.
  const world = { versions: [{ version: 'v-0', made: makePackage('before'), digest: null }], active: 'v-0', players: 0, writes: [], broken: {} };
  const find = version => world.versions.find(found => found.version === version);
  const p = { world, gh, clock, now, host, state: openState(join(dir, 'state'), now), number: 100 };
  p.read = async name => world.broken[name] ?? find(world.active).made.bytes[name] ?? null;
  p.provider = {
    look: async () => ({ active: world.active, players: world.players }), fits: async () => {},
    active: async () => [{ version: world.active, percentage: 100, digest: find(world.active).digest }],
    service: async version => find(version).digest && find(version).made.pkg.service.sha256,
    versions: async () => world.versions.map(({ version, digest }) => ({ version, digest })).reverse(),
    open: async () => { world.writes.push('open'); return { missing: ['index.html'] }; },
    upload: async (candidate, session, send) => { world.writes.push('upload'); send(1, 9); return 'done'; },
    addVersion: async ({ made }) => {
      world.writes.push('version');
      world.versions.push({ version: 'v-' + world.versions.length, made, digest: made.pkg.digest });
      return world.versions.at(-1).version;
    },
    activate: async version => {
      world.writes.push('activate ' + version);
      if (world.lost !== 'request') world.active = version;
      if (world.lost) throw Error('No answer');
    },
  };
  const deps = { gh, dir: join(dir, 'records'), now: () => new Date(now()), changes: (...given) => p.changes?.(...given) ?? [7] };
  p.prepare = (version, made, previous) => {
    const issue = p.number++, fields = { Type: 'RELEASE', Priority: 'P1', Impact: 'Players get it.', Risk: 'High', 'Risk rationale': 'It changes the live site.', Scope: 'One frozen package.',
      Acceptance: 'The live site matches.', Controls: 'One approval for each attempt.', Recovery: 'Restore the previous version.' };
    const text = { title: '[ID-00' + issue + '] [RELEASE] ' + version, body: Object.entries(fields).map(([name, value]) => '### ' + name + '\n\n' + value).join('\n\n') };
    gh.issues.set(issue, { number: issue, state: 'open', labels: [], ...text });
    return { action: 'prepare', attempt: 1, run: issue + 500, issue, version, sha: made.pkg.commit, previous, digest: sha256(text.title + '\n' + text.body) };
  };
  p.release = async (version, made, previous) => {
    const prepared = p.prepare(version, made, previous), { pkg } = made, { issue } = prepared;
    const before = await readDestination({ address, provider: p.provider, pkg, gh, read: p.read });
    const candidate = { made, commit: pkg.commit, digest: pkg.digest, destination: before, service: new Map([['server.js', Buffer.from('code')]]),
      plan: { upload: ['index.html'], remove: [], service: 'upload', bytes: 13, sha256: sha256('plan ' + version) } };
    const r = { ...p, candidate, issue, request: releaseRequest(prepared, gh), record: attemptRecord({ prepared, ...deps }), verify: liveCheck({ pkg, before, provider: p.provider, read: p.read, now: () => new Date(now()) }) };
    await approve({ ...r, report: {}, ask: async () => 'publish ' + pkg.digest.slice(0, 12) });
    return { prepared, before, result: await publish(r) };
  };
  p.back = (from, to, prepared) => {
    const r = { ...p, ...loadRollback({ from, to, prepared, issue: prepared.issue, address, provider: p.provider, verifyDir: made => made.pkg, read: p.read, ...deps }) };
    r.approve = () => approveRollback({ ...r, ask: async text => (r.shown = text, 'roll back ' + /"sha256": "(\w{12})/.exec(text)[1]) });
    return r;
  };
  p.events = async () => (await readAttempts(gh)).map(({ id, kind, events }) => [id, kind, ...events.map(({ name }) => name)].join(' '));
  return p;
}
// Two releases, and the way back from the second one.
async function released(t, options = {}) {
  const p = setup(t), one = makePackage('one', options.one), two = makePackage('two', options.two);
  const first = await p.release('v1.0.0', one, 'live-' + '1'.repeat(16)), second = await p.release('v1.1.0', two, 'v1.0.0');
  assert.deepEqual([first.before.digest, first.result, second.before.digest, second.result], [null, { outcome: 'live' }, one.pkg.digest, { outcome: 'live' }]);
  p.world.writes.length = 0;
  return Object.assign(p, { one, two, first, second, r: p.back(two, one, first.prepared) });
}
const history = ['v1.0.0-1 release authorized started verified', 'v1.1.0-1 release authorized started verified'];

test('an approved rollback sends nothing, is verified and becomes the live record', async t => {
  const { world, gh, events, one, two, r } = await released(t, { one: { games: ['emerald'] } });
  // The approval shows which saves nobody can load afterwards. A site that answers wrongly does not prevent the way back.
  world.broken['build.json'] = Buffer.from('broken');
  await r.approve();
  assert.match(r.shown, /firered: saves in firered-1 stay stored, but nobody can load them/);
  assert.deepEqual(world.writes, []);
  world.broken = {};
  assert.deepEqual(await rollback(r), { outcome: 'live' });
  assert.deepEqual([world.writes, world.active], [['activate v-1'], 'v-1']);
  assert.deepEqual(await events(), [...history, 'v1.0.0-2 rollback authorized started verified']);
  const attempt = (await readAttempts(gh)).at(-1);
  assert.deepEqual([attempt.previous, attempt.planned.files, attempt.planned.bytes, attempt.changes, attempt.events.at(-1).files],
    [{ version: 'v1.1.0', commit: two.pkg.commit, digest: two.pkg.digest }, 0, 0, [7], 0]);
  assert.equal(attempt.digest, one.pkg.digest);
  assert.doesNotMatch(gh.text(), /v-\d|example\.test/);
  await assert.rejects(rollback(r), /refused/);
});

// The real preparation on a made-up main with one change for each package.
function prepareOn(p, version, live, made) {
  const commits = made.map(({ pkg }) => pkg.commit), id = 1, repo = { id: 1520818646, full_name: repository }, at = '2026-01-01T00:00:00Z';
  const issueOf = (number, type, summary) => ({ number, title: '[ID-00' + number + '] [' + type + '] ' + summary, assignees: [{ id }], labels: [], state: type === 'RELEASE' ? 'open' : 'closed', state_reason: 'completed',
    body: Object.entries({ Type: type, Priority: 'P1', Risk: 'Low', Impact: 'Players get it.', 'Risk rationale': 'It is a small change.', Scope: 'One reviewed change.', Acceptance: 'The site matches.', Controls: 'One review for each.' })
      .map(([name, text]) => '### ' + name + '\n' + text).join('\n') });
  const issues = commits.map((_, i) => issueOf(200 + i, 'FIX', 'Correct page ' + i));
  p.changes = (commit, from) => includedChanges(commit, from, (command, ...args) => {
    const [after, last] = args.at(-1).split('..').map(sha => commits.indexOf(sha));
    return command === 'log' ? issues.slice(after + 1, last + 1).map(({ title }, i) => title + ' (#' + (i + 1) + ')').join('\n') : '';
  });
  return readAttempts(p.gh).then(attempts => freeze({ actor: id, issue: issueOf(300, 'RELEASE', version), live, attempts, history: [...commits].reverse().concat(base), list: () => [],
    tags: [['v1.1.0', 1], ['v1.0.0', 0]].map(([tag, i]) => ({ version: tag, sha: commits[i] })), message: sha => issues[commits.indexOf(sha)].title,
    get: path => path.startsWith('/actions/') ? { workflow_runs: [{ id, head_sha: path.split('=').at(-1), event: 'push', head_branch: 'main', workflow_id: path.includes('games.yml') ? 470885371 : 470444369, status: 'completed', conclusion: 'success', updated_at: at }] }
      : path.startsWith('/issues/') ? issues[path.split('/')[2] - 200] : [path.split('/')[2]].map(sha => ({ number: 1, merged_at: at, merge_commit_sha: sha, base: { ref: 'main' }, title: issues[commits.indexOf(sha)].title,
        user: { id }, head: { sha }, body: '### Issue\nCloses #' + (200 + commits.indexOf(sha)) + '\n### Risk\nLow' })),
    run: { id: 9, event: 'workflow_dispatch', workflow_id: 470782671, path: '.github/workflows/release.yml', run_attempt: 1, head_branch: 'main', head_sha: commits.at(-1), created_at: at,
      actor: { id }, triggering_actor: { id }, repository: repo, head_repository: repo } }));
}

test('the next release after a rollback is prepared, goes live and lists every change since the version that is live', async t => {
  const p = await released(t), three = makePackage('three'), all = [p.one, p.two, three];
  await p.r.approve();
  assert.deepEqual(await rollback(p.r), { outcome: 'live' });
  await assert.rejects(prepareOn(p, 'v1.1.1', 'v1.1.0', all), /does not match the live version/);
  const frozen = await prepareOn(p, 'v1.1.1', 'v1.0.0', all), changes = frozen.changes.map(({ issue }) => issue);
  assert.deepEqual([frozen.sha, frozen.previous, changes], [three.pkg.commit, 'v1.0.0', [201, 202]]);
  // A preparation from before the rollback is still refused by the publisher.
  await assert.rejects(p.release('v1.1.1', three, 'v1.1.0'), /live version changed since the preparation/);
  p.number--;
  const { result } = await p.release('v1.1.1', three, frozen.previous), attempt = (await readAttempts(p.gh)).at(-1);
  assert.deepEqual([result, attempt.id, attempt.state, attempt.previous.version, attempt.changes], [{ outcome: 'live' }, 'v1.1.1-1', 'verified', 'v1.0.0', changes]);
});

test('a rollback that does not fit is refused before anything is approved or spent', async t => {
  const other = await released(t, { one: { change: { migrations: [] } } });
  await assert.rejects(other.r.approve(), /refused: The setting migrations of the service differs/);
  const p = await released(t), { world, one, two, first, second, r } = p;
  assert.throws(() => p.back(two, one, second.prepared), /not from the commit that was frozen/);
  await r.approve();
  const kept = world.versions, refused = async message => {
    await assert.rejects(rollback(r), message);
    assert.deepEqual([world.writes, p.state.attempt(), await p.events()], [[], null, history]);
  };
  world.versions = kept.filter(({ version }) => version !== 'v-1');
  await refused(/no longer has that version/);
  // Someone published by hand.
  world.versions = [...kept, { version: 'v-9', made: two, digest: null }];
  world.active = 'v-9';
  await refused(/not the package to go back from/);
  world.active = 'v-2';
  world.versions = kept;
  p.gh.issues.get(first.prepared.issue).state = 'closed';
  await refused(/no open release request/);
  p.gh.issues.get(first.prepared.issue).state = 'open';
  assert.deepEqual(await rollback(r), { outcome: 'live' });
});

test('the way back belongs to a preparation that was live', async t => {
  const p = await released(t), { r, one, first } = p, prior = { commit: p.two.pkg.commit, digest: p.two.pkg.digest }, { commit, digest } = one.pkg;
  assert.deepEqual(await r.record.history({ kind: 'rollback', commit, digest }, prior), { version: 'v1.1.0', changes: [7] });
  const others = p.back(p.two, one, { ...first.prepared, run: 1 });
  await assert.rejects(others.record.history({ kind: 'rollback', commit, digest }, prior), /do not show that this version was live/);
  await assert.rejects(r.record.history({ kind: 'rollback', commit, digest: 'f'.repeat(64) }, prior), /do not show/);
  await assert.rejects(r.record.history({ kind: 'rollback', commit, digest }, { commit, digest }), /not the last recorded one/);
});

test('a lost rollback is settled by looking, and a wrong site is never a success', async t => {
  for (const [lost, outcome, last] of [['answer', 'live', 'verified'], ['request', 'stopped', 'failed']]) {
    const p = await released(t), { r, world } = p;
    await r.approve();
    world.lost = lost;
    await assert.rejects(rollback(r), /unknown whether/);
    await assert.rejects(r.approve(), /Reconcile it first/);
    p.clock.now += 61 * 60000;
    assert.deepEqual(await reconcile(r), { outcome });
    assert.deepEqual([world.writes, (await p.events()).at(-1)], [['activate v-1'], 'v1.0.0-2 rollback authorized started unknown ' + last]);
  }
  const p = await released(t), { r, world } = p;
  await r.approve();
  world.broken['style.css'] = Buffer.from('other');
  await assert.rejects(rollback(r), /not verified.*partial: Missing or unexpected files: style\.css/);
  await assert.rejects(reconcile(r), /not verified/);
  world.broken = {};
  assert.deepEqual(await reconcile(r), { outcome: 'live' });
});

test('traffic on two versions stops the plan', async t => {
  const { r, provider } = await released(t), { active } = provider;
  provider.active = async () => [...await active(), { version: 'v-1', percentage: 1, digest: null }];
  await assert.rejects(r.approve(), /Traffic is split/);
});
