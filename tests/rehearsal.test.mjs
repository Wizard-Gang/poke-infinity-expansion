// The whole way of a release, from its request to the verified live version, with every failure on the way. It uses the real
// preparation, Mac queue, package, publish command, live check and attempt record. Made up are GitHub, the provider with its
// site, the games and the results of the local checks. No request leaves this machine.
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { chmodSync, mkdirSync, mkdtempSync, readFileSync, readdirSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import test from 'node:test';
import { gzipSync } from 'node:zlib';
import { base, freeze, repository, reviewers } from '../tools/governance/freeze.mjs';
import { checkProse, validateIssue } from '../tools/governance/policy.mjs';
import { requiredChecks } from '../tools/release/check-package.mjs';
import { digest, sealPackage, serviceSettings } from '../tools/release/package.mjs';
import { cloudflare } from '../tools/release/publish-cloudflare.mjs';
import { run } from '../tools/release/publish-command.mjs';
import { readDestination, savedCheck } from '../tools/release/publish-live.mjs';
import { sha256 } from '../tools/release/publish-package.mjs';
import { includedChanges } from '../tools/release/publish-record.mjs';
import { openState } from '../tools/release/publish-state.mjs';
import { readAttempts } from '../tools/release/record.mjs';
import { nextStep } from '../tools/release/recover.mjs';
import { buildReport } from '../tools/release/report.mjs';

const { targets } = JSON.parse(readFileSync('docs/contracts/targets.json', 'utf8'));
const [reviewer, writer] = reviewers;
const address = 'https://example.test', account = 'a'.repeat(32), settings = serviceSettings(), first = 'live-' + '1'.repeat(16);
const mac = { env: { ALLOW_PROD: '1' }, platform: 'darwin', config: { enabled: true }, container: false };
const hash = n => sha256('commit ' + n).slice(0, 40);
const day = n => new Date(Date.UTC(2026, 0, n)).toISOString();

const issueOf = (number, type, summary, state = 'closed') => ({ number, state, state_reason: state === 'closed' ? 'completed' : null, labels: [], assignees: [{ id: 1 }],
  title: '[ID-' + String(number).padStart(5, '0') + '] [' + type + '] ' + summary,
  body: Object.entries({ Type: type, Priority: 'P1', Risk: 'High', Impact: 'Players get the change.', 'Risk rationale': 'It changes the live site.', Scope: 'One reviewed change.',
    Acceptance: 'The live site matches.', Controls: 'One approval for each attempt.', Recovery: 'Restore the previous version.' }).map(([name, text]) => '### ' + name + '\n' + text).join('\n') });

// GitHub in memory: main with one issue, one reviewed pull request and one squash commit for each change, and the deployment records.
function fakeGitHub() {
  const history = [base], issues = new Map(), pulls = new Map(), verified = new Map(), rows = [], comments = [];
  const hub = { history, issues, comments, verified, titles: new Map(), writes: 0, down: false };
  hub.merge = (summary, at) => {
    const number = issues.size + 1, sha = hash(number), issue = issueOf(number, 'FIX', summary);
    issues.set(number, issue);
    pulls.set(sha, { number: number + 500, title: issue.title, merged_at: at, merge_commit_sha: sha, base: { ref: 'main' }, user: { id: writer }, head: { sha: hash('head ' + number) },
      body: '### Issue\nCloses #' + number + '\n### Risk\nHigh\n### Recovery\nRestore the previous version.' });
    verified.set(sha, at);
    history.unshift(sha);
    hub.titles.set(sha, issue.title);
    return sha;
  };
  hub.api = async (path, method = 'GET', body) => {
    if (method === 'GET') {
      const checks = /^\/actions\/workflows\/(\w+)\.yml\/runs.*head_sha=(.*)$/.exec(path), at = checks && verified.get(checks[2]);
      if (checks) return { workflow_runs: at ? [{ id: 4, head_sha: checks[2], event: 'push', head_branch: 'main', workflow_id: checks[1] === 'games' ? 470885371 : 470444369,
        status: 'completed', conclusion: 'success', updated_at: at }] : [] };
      return structuredClone(path.startsWith('/commits/') ? [pulls.get(path.split('/')[2])] : issues.get(Number(path.split('/')[2])));
    }
    if (hub.down) throw Error('GitHub request failed (503)');
    hub.writes++;
    const status = /^\/deployments\/(\d+)\/statuses$/.exec(path), comment = /^\/issues\/comments\/(\d+)$/.exec(path);
    if (status) return void rows[status[1] - 1].statuses.push({ id: rows[status[1] - 1].statuses.length + 1, ...body });
    if (comment) return void Object.assign(comments[comment[1] - 1], body);
    if (path !== '/deployments') return void comments.push({ id: comments.length + 1, author_association: 'CONTRIBUTOR', user: { id: 1 }, path, ...body });
    const row = { id: rows.length + 1, creator: { id: 1 }, sha: body.ref, payload: structuredClone(body.payload), statuses: [] };
    rows.push(row);
    return row;
  };
  hub.list = async path => structuredClone(path.startsWith('/deployments?') ? rows.map(({ statuses, ...row }) => row) : path.startsWith('/deployments/') ? rows[path.split('/')[2] - 1].statuses
    : path.startsWith('/pulls/') ? [...pulls.values()].filter(pr => path === '/pulls/' + pr.number + '/reviews').map(({ head }) =>
      ({ user: { id: reviewer }, commit_id: head.sha, author_association: 'CONTRIBUTOR', state: 'APPROVED', submitted_at: day(1) }))
    : path.endsWith('/comments') ? comments.filter(comment => comment.path === path) : []);
  return hub;
}

// The provider and the site that it serves. A version has the service, its settings and the list of site files.
function fakeProvider() {
  const world = { stored: new Map(), versions: new Map(), active: null, players: 0, requests: [], bytes: 0, fail: null, lost: false, activated: () => {}, activations: [], broken: {}, bucket: 2 };
  const bindings = [...settings.durable_objects.bindings.map(binding => ({ type: 'durable_object_namespace', ...binding })), ...settings.ratelimits.map(binding => ({ type: 'ratelimit', ...binding })),
    { name: 'APP_ORIGIN', type: 'plain_text', text: address }, { name: settings.assets.binding, type: 'assets' }, { name: 'KEY', type: 'secret_text' }];
  world.add = version => {
    const id = 'v-' + (world.versions.size + 1);
    world.versions.set(id, { ...version, id, annotations: { 'workers/message': version.message }, resources: { bindings, script_runtime: { migration_tag: settings.migrations.at(-1).tag } } });
    return id;
  };
  const reply = (result, status = 200) => new Response(JSON.stringify({ success: status < 400, result, errors: [] }), { status });
  let manifest;
  world.fetch = async (url, { method, body }) => {
    const { host: name, pathname } = new URL(url), path = pathname.split('/workers').slice(1).join('/workers');
    assert.equal(name, 'api.cloudflare.com');
    if (method === 'GET') return path.endsWith('/deployments') ? reply({ deployments: [{ versions: [{ version_id: world.active, percentage: 100 }] }] })
      : path.endsWith('/versions') ? reply({ items: [...world.versions.values()].reverse() }) : reply(world.versions.get(path.split('/').at(-1)));
    const kind = path.endsWith('assets-upload-session') ? 'session' : path.startsWith('/assets/upload') ? 'files' : path.endsWith('/deployments') ? 'activate' : 'version';
    const carried = kind === 'files' ? await Promise.all([...body].map(async ([key, file]) => [key, Buffer.from(await file.text(), 'base64')])) : [];
    if (world.fail?.(kind, world.requests.filter(request => request.kind === kind).length)) return reply(null, 500);
    const names = carried.map(([key]) => Object.keys(manifest).find(file => manifest[file].hash === key).slice(1));
    world.requests.push({ kind, names });
    if (kind === 'session') {
      ({ manifest } = JSON.parse(body));
      const missing = [...new Set(Object.values(manifest).map(file => file.hash))].filter(key => !world.stored.has(key));
      return reply({ jwt: 'session', buckets: Array.from({ length: Math.ceil(missing.length / world.bucket) }, (_, i) => missing.slice(i * world.bucket, (i + 1) * world.bucket)) });
    }
    for (const [key, bytes] of carried) {
      world.bytes += bytes.length;
      world.stored.set(key, bytes);
    }
    if (kind === 'files') return reply({ jwt: 'session' });
    const sent = JSON.parse(body);
    if (kind === 'version') {
      const code = Buffer.from(sent.modules.find(module => module.name === sent.main_module).content_base64, 'base64');
      world.bytes += code.length;
      return reply({ id: world.add({ code, message: sent.annotations['workers/message'], files: Object.fromEntries(Object.entries(manifest).map(([file, entry]) => [file.slice(1), entry.hash])) }) });
    }
    if (world.lost !== 'request') world.active = sent.versions[0].version_id;
    world.activations.push(sent.versions[0].version_id);
    world.activated();
    return world.lost ? reply(null, 502) : reply({});
  };
  world.read = async name => world.broken[name] ?? world.stored.get(world.versions.get(world.active).files[name]) ?? null;
  world.sent = () => world.requests.flatMap(({ names }) => names).sort();
  return world;
}

// Seals a made-up site of both games. `edit` changes a file or a game before that.
async function makePackage(p, commit, { page = 'page', style = 'a{}', roms = {}, edit = () => {} } = {}) {
  const dist = mkdtempSync(join(p.base, 'dist-'));
  const games = Object.entries(targets).map(([target, { game: id, saveId, saveSchema, saveLayoutSha256 }], i) => {
    const rom = Buffer.from((roms[id] ?? target).repeat(500)), romHash = digest(rom.toString()), file = i ? id + '.gz' : 'game.gz';
    const manifest = { target, romSha256: romHash, saveSchema, saveLayoutSha256 };
    writeFileSync(join(dist, file), gzipSync(rom));
    writeFileSync(join(dist, i ? id + '.manifest.json' : 'pokeemerald-host.manifest.json'), JSON.stringify(manifest));
    return { id, title: target, saveId, saveSchema, saveLayoutSha256, revision: commit, hash: romHash, size: rom.length, save: { block: 1 }, manifest, ...i && { file } };
  });
  const saveProfiles = Object.fromEntries(games.map(game => [game.saveId, { schema: { value: game.saveSchema }, layouts: [game.saveLayoutSha256] }]));
  const build = { ...games[0], code: commit, saveProfiles, others: games.slice(1) };
  edit(build, dist);
  for (const [name, text] of Object.entries({ 'build.json': JSON.stringify(build), 'index.html': page, 'style.css': style, _headers: '/*' })) writeFileSync(join(dist, name), text);
  return sealPackage({ dist, out: join(p.base, 'packages'), commit, catalogs: { emerald: 'c'.repeat(64) }, settings,
    bundle: site => 'const build = ' + readFileSync(join(site, 'build.json'), 'utf8') });
}

// The Mac queue as it is installed, except for its download from GitHub and its Docker build. It gets the run that release.yml
// left behind, with the real receipt in the name of its second job.
const queueCode = `
import json, sys
from pathlib import Path
sys.path.insert(0, 'tools/release')
import queued, watch
root, hub, now = Path(sys.argv[1]), json.load(sys.stdin), int(sys.argv[2])
def get(path):
    if path.startswith(watch.RUNS): return dict(total_count=len(hub['runs']), workflow_runs=[dict(run) for run in hub['runs']])
    if path == 'branches/main': return dict(protected=True)
    if path.startswith('git/trees/'):
        folders = {'.github': 'c' * 40, 'tools': 'd' * 40}
        if '?' not in path:
            return dict(truncated=False, tree=[dict(path=k, type='tree', sha=v) for k, v in folders.items()])
        folder = next(k for k, v in folders.items() if path == 'git/trees/' + v + '?recursive=1')
        return dict(truncated=False, tree=[dict(path=p.split('/', 1)[1], type='blob', mode='100644', sha=hub['code'])
                                           for p in watch.PINS if p.startswith(folder + '/')])
    if path.startswith('issues/'):
        if path[7:] not in hub['issues']: raise ValueError('Release issue unavailable')
        return hub['issues'][path[7:]]
    if path.startswith('compare/'):
        before, after = [hub['history'][0] if name == 'main' else name for name in path[8:].split('?')[0].split('...')]
        ahead = hub['history'].index(before) >= hub['history'].index(after)
        return dict(status='ahead' if ahead else 'behind', merge_base_commit=dict(sha=before if ahead else after))
    if path.startswith('actions/workflows/'):
        sha = path.split('head_sha=')[1]
        return dict(workflow_runs=[dict(workflow_id=int(path.split('/')[2]), head_sha=sha, event='push', head_branch='main', status='completed', conclusion='success', updated_at=hub['verified'][sha])])
    run = next(run for run in hub['runs'] if run['id'] == int(path.split('/')[2]))
    if 'attempts' not in path: return run
    return dict(total_count=2, jobs=[dict(name=name, run_id=run['id'], head_sha=run['head_sha'], conclusion='success') for name in ('prepare', run['receipt'])])
def build(key, item, folder, validate):
    with (root / 'builds').open('a') as log: log.write(key + ' ' + validate(key, item) + '\\n')
    watch.save(folder / (key + '.json'), dict(state='awaiting owner approval', upload_enabled=False))
status = root / 'status.json'
state = json.loads(status.read_text()) if status.exists() else {}
trust = dict(owner=1, after=0, live=hub['live'], build_enabled=True, blobs={path: 'pinned' for path in watch.PINS})
watch.save(root / 'trust.json', trust)
watch.poll(state, trust, now, get)
watch.save(status, state)
queued.consume(root, build, now, get)
`;
// One look of the queue, ten minutes after the one before.
function poll(p, { code = 'pinned' } = {}) {
  p.clock.now += 600000;
  const { issues, history, verified } = p.hub;
  execFileSync('python3', ['-B', '-c', queueCode, p.queue, String(Math.floor(p.clock.now / 1000))],
    { input: JSON.stringify({ code, runs: p.runs, live: p.live, history, issues: Object.fromEntries(issues), verified: Object.fromEntries(verified) }) });
}
const inQueue = (p, name) => JSON.parse(readFileSync(join(p.queue, name), 'utf8'));
const builds = p => readdirSync(p.queue).includes('builds') ? readFileSync(join(p.queue, 'builds'), 'utf8').trim().split('\n') : [];

// The live site from before these records: Emerald alone, in another save slot, from a publisher that attached nothing.
async function setup(t) {
  const folder = mkdtempSync(join(tmpdir(), 'rehearsal-')), clock = { now: Date.parse(day(5)) };
  t.after(() => {
    execFileSync('chmod', ['-R', 'u+w', folder]);
    rmSync(folder, { recursive: true, force: true });
  });
  const p = { base: folder, clock, hub: fakeGitHub(), world: fakeProvider(), host: mac, number: 900, runs: [], live: first, tags: [], queue: join(folder, 'queue') };
  const { hub, world } = p, now = () => clock.now += 1000, dir = join(folder, 'private'), records = join(folder, 'records');
  for (const name of [p.queue, dir]) mkdirSync(name);
  writeFileSync(join(dir, 'config.json'), JSON.stringify({ enabled: true, address, account, service: 'site', token: 'made-up', githubToken: 'made-up', queue: p.queue }), { mode: 0o600 });
  const [emerald] = Object.values(targets), rom = Buffer.from('old game');
  const build = { id: emerald.game, title: 'old', code: hash('old'), hash: sha256(rom), size: rom.length, saveId: 'old-slot', saveSchema: emerald.saveSchema, saveLayoutSha256: emerald.saveLayoutSha256, others: [] };
  p.old = { 'index.html': Buffer.from('old page'), 'style.css': Buffer.from('a{}'), 'game.gz': gzipSync(rom), 'build.json': Buffer.from(JSON.stringify(build)) };
  // The earlier publisher names files by another rule, so the provider asks again for one that did not change (#137).
  const oldName = (name, bytes) => sha256('earlier ' + name + bytes).slice(0, 32);
  for (const [name, bytes] of Object.entries(p.old)) world.stored.set(oldName(name, bytes), bytes);
  world.active = p.before = world.add({ code: 'old code', message: 'Older', files: Object.fromEntries(Object.entries(p.old).map(([name, bytes]) => [name, oldName(name, bytes)])) });
  p.state = openState(dir, now);
  p.provider = cloudflare({ account, service: 'site', token: 'made-up', players: async () => world.players, fetch: world.fetch });
  // The same as git log on the made-up main.
  const log = (command, ...args) => {
    const [from, to] = args.at(-1).split('..').map(sha => hub.history.indexOf(sha));
    return command === 'log' ? hub.history.slice(to, from).reverse().map(sha => hub.titles.get(sha)).join('\n') : '';
  };
  // Each call starts from what is on disk, like a new process.
  p.run = (...args) => run(args, { host: p.host, dir, gh: hub, fetch: world.fetch, read: world.read, visit: async () => world.players, now, say: () => {},
    recording: { dir: records, changes: (commit, live) => includedChanges(commit, live, log) },
    ask: async text => (p.shown = text, p.typed ?? /type: (.+)\n/.exec(text)[1]) });
  // What the live check says about the open attempt.
  p.judge = () => savedCheck({ provider: p.provider, read: world.read, now: () => new Date(now()) })(p.state.attempt());
  hub.merge('Correct the first page', day(2));
  return p;
}

// The operator's request, the frozen commit and what the Mac queue makes of the receipt.
async function ask(p, version) {
  const number = ++p.number, { hub } = p, actor = { id: 1 }, repo = { id: 1520818646, full_name: repository };
  const dispatch = { id: number - 820, event: 'workflow_dispatch', workflow_id: 470782671, path: '.github/workflows/release.yml', run_attempt: 1, head_branch: 'main', head_sha: hub.history[0], created_at: day(4),
    actor, triggering_actor: actor, repository: repo, head_repository: repo };
  hub.issues.set(number, issueOf(number, 'RELEASE', version, 'open'));
  const frozen = await freeze({ actor: 1, issue: await hub.api('/issues/' + number), history: hub.history, live: p.live, tags: p.tags, attempts: await readAttempts(hub), get: hub.api, list: hub.list,
    message: sha => hub.titles.get(sha), run: dispatch });
  p.runs.push({ ...dispatch, status: 'completed', conclusion: 'success', receipt: 'Frozen ' + [frozen.action, number, frozen.sha, frozen.issueDigest, frozen.previous].join(' ') });
  return { frozen, issue: number, version, key: dispatch.id + '-1' };
}
async function prepare(p, version) {
  const request = await ask(p, version);
  poll(p);
  assert.equal(inQueue(p, 'requests/' + request.key + '.json').state, 'awaiting owner approval');
  return request;
}
// The totals that check-package.mjs counts.
const totals = { saves: 2, cartridges: 1 };
const passed = ({ digest: sealed }) => ({ digest: sealed, checks: requiredChecks.map(name => ({ name, passed: totals[name], total: totals[name] })), omissions: [] });
function failed(manifest) {
  const results = passed(manifest);
  results.checks.find(({ name }) => name === 'saves').passed = 1;
  return results;
}

// The package that the queue would have built and checked, and the commands that the owner runs for it.
async function release(p, version, { request, checks = passed, ...options } = {}) {
  request ??= await prepare(p, version);
  const { dir, manifest } = await makePackage(p, request.frozen.sha, options), { key } = request;
  writeFileSync(dir + '.checks.json', JSON.stringify(checks(manifest)));
  return { ...request, dir, manifest, approve: () => p.run('approve', key, dir), publish: () => p.run('publish', key, dir), report: () => JSON.parse(readFileSync(dir + '.report.json', 'utf8')) };
}
async function deliver(p, version, options) {
  const r = await release(p, version, options);
  p.world.requests.length = p.world.bytes = 0;
  await r.approve();
  assert.equal(await r.publish(), 'live');
  // What a finished release changes for the next one. Its tag is created by hand here (#27).
  p.live = version;
  p.tags = [{ version, sha: r.frozen.sha }, ...p.tags];
  return r;
}
const events = async p => (await readAttempts(p.hub)).map(({ id, events: list }) => [id, ...list.map(({ name }) => name)].join(' '));
const kinds = p => p.world.requests.map(({ kind }) => kind);
const servedBuild = async p => JSON.parse(await p.world.read('build.json'));

test('one reviewed change goes from its request to a verified live version', async t => {
  const p = await setup(t), request = await prepare(p, 'v1.0.0');
  // A merge during the build and the tests changes nothing about the candidate. Missed and repeated looks don't either.
  const newer = p.hub.merge('Change the page again', day(4));
  for (let i = 0; i < 3; i++) poll(p);
  assert.deepEqual(builds(p), [request.key + ' ' + hash(1)]);
  const r = await release(p, 'v1.0.0', { request });
  assert.deepEqual([r.manifest.commit, r.manifest.games.map(({ id }) => id)], [hash(1), Object.values(targets).map(({ game }) => game)]);
  assert.match(request.frozen.notes, /\[ID-00001\] \[FIX\] Correct the first page$/);
  await r.approve();
  assert.match(p.shown, /Every emerald trainer starts a new game: slot old-slot/);
  assert.deepEqual([kinds(p), p.hub.writes], [[], 0]);
  assert.equal(await r.publish(), 'live');
  const [attempt] = await readAttempts(p.hub);
  assert.deepEqual([attempt.commit, attempt.digest, attempt.changes, attempt.preparation + '-1', attempt.state], [hash(1), r.manifest.digest, [1], request.key, 'verified']);
  assert.equal(p.world.bytes, r.report().plan.bytes);
  assert.deepEqual([(await servedBuild(p)).code === newer, p.hub.comments.length], [false, 1]);
  assert.doesNotMatch(JSON.stringify([await p.hub.list('/deployments?'), await p.hub.list('/deployments/1/statuses'), p.hub.comments]), /v-\d|example\.test|made-up/);
});

test('only what changed is sent, and an identical release sends nothing', async t => {
  const p = await setup(t), r = await deliver(p, 'v1.0.0'), sent = kinds(p).length;
  assert.deepEqual([await r.publish(), kinds(p).length, (await events(p)).length], ['already live', sent, 1]);
  p.hub.merge('Change a colour', day(3));
  await deliver(p, 'v1.0.1', { style: 'a{color:red}' });
  // Every release names its commit in build.json.
  assert.deepEqual(p.world.sent(), ['build.json', 'style.css']);
  p.hub.merge('Correct a map', day(3));
  await deliver(p, 'v1.0.2', { style: 'a{color:red}', roms: { 'gen1-frlg': 'corrected' } });
  assert.deepEqual(p.world.sent(), ['build.json', 'gen1-frlg.gz', 'gen1-frlg.manifest.json']);
  assert.deepEqual(await events(p), ['v1.0.0-1', 'v1.0.1-1', 'v1.0.2-1'].map(id => id + ' authorized started verified'));
});

test('nothing is written before a valid approval, whatever is wrong', async t => {
  const p = await setup(t), r = await release(p, 'v1.0.0'), live = p.world.active, { issues } = p.hub, issue = issues.get(r.issue);
  const refused = async (message, act = r.publish) => {
    await assert.rejects(act(), message);
    assert.deepEqual([kinds(p), p.hub.writes, p.world.active, p.state.attempt()], [[], 0, live, null]);
  };
  await refused(/not approved/);
  p.typed = 'yes';
  await refused(/Not approved/, r.approve);
  delete p.typed;
  issues.delete(r.issue);
  await refused(/./, r.approve);
  issues.set(r.issue, { ...issue, state: 'closed' });
  await refused(/no open release request/, r.approve);
  issues.set(r.issue, issue);
  await r.approve();
  for (const [players, message] of [[1, /Players are online/], [null, /number of players is unknown/]]) {
    p.world.players = players;
    await refused(message);
  }
  p.world.players = 0;
  const other = p.state.lock();
  await refused(/Another publisher/);
  other();
  // Someone else publishes after the approval.
  p.world.active = p.world.add({ ...p.world.versions.get(live) });
  await assert.rejects(r.publish(), /approval is for another/);
  p.world.active = live;
  p.clock.now += 31 * 60000;
  await refused(/expired/);
  // The same request still goes live once the owner approves it again.
  await r.approve();
  assert.equal(await r.publish(), 'live');
});

test('a session without a release request has nothing to publish', async t => {
  const p = await setup(t), pack = await makePackage(p, hash(1));
  poll(p);
  assert.deepEqual([inQueue(p, 'status.json').status, inQueue(p, 'status.json').candidates, builds(p)], ['ok', {}, []]);
  await assert.rejects(p.run('approve', '81-1', pack.dir), /no such file/);
  await prepare(p, 'v1.0.0');
  assert.equal(builds(p).length, 1);
  // A request that changed after its preparation, ran again, or came from other preparation code never reaches a build.
  const issue = q => q.hub.issues.get(901);
  for (const spoil of [q => { issue(q).body += ' edited'; }, q => { issue(q).state = 'closed'; }, q => { issue(q).assignees = [{ id: 2 }]; }, q => { q.runs[0].run_attempt = 2; }, () => ({ code: 'changed' })]) {
    const q = await setup(t);
    await ask(q, 'v1.0.0');
    const changed = spoil(q);
    poll(q, changed?.code ? changed : {});
    assert.deepEqual([Object.values(inQueue(q, 'status.json').candidates).filter(({ state }) => state !== 'rejected'), builds(q)], [[], []]);
  }
});

test('a package that is incomplete, changed, untested or too large never reaches an approval', async t => {
  const p = await setup(t), request = await prepare(p, 'v1.0.0'), { sha } = request.frozen;
  await assert.rejects(makePackage(p, sha, { edit: build => { build.others = []; } }), /Expected firered once/);
  await assert.rejects(makePackage(p, sha, { edit: build => { build.hash = '0'.repeat(64); } }), /not the game that the site names/);
  const untested = await release(p, 'v1.0.0', { request, page: 'failed', checks: failed });
  await assert.rejects(untested.approve(), /unsolved problems/);
  const r = await release(p, 'v1.0.0', { request }), file = join(r.dir, 'site/index.html');
  // The command can't read the present usage, so the report warns. With the usage given, a spent allowance is a problem.
  await r.approve();
  assert.match(p.shown, /Unknown usage: dailyRequests/);
  const build = JSON.parse(readFileSync(join(r.dir, 'site/build.json'), 'utf8')), before = await readDestination({ address, provider: p.provider, pkg: r.manifest, gh: p.hub, read: p.world.read });
  assert.deepEqual(buildReport({ manifest: r.manifest, build, checks: passed(r.manifest), destination: { ...before, usage: { dailyRequests: { used: 99500 } } } }).problems, ['Over the allowance: dailyRequests']);
  chmodSync(file, 0o600);
  writeFileSync(file, 'pagf');
  for (const step of [r.approve, r.publish]) await assert.rejects(step(), /changed after it was sealed/);
  assert.deepEqual([kinds(p), p.hub.writes], [[], 0]);
});

test('bytes that change after the approval need a new one', async t => {
  const p = await setup(t), r = await release(p, 'v1.0.0');
  await r.approve();
  const changed = await release(p, 'v1.0.0', { request: r, page: 'another page' });
  await assert.rejects(changed.publish(), /approval is for another/);
  assert.deepEqual([kinds(p), p.hub.writes], [[], 0]);
});

test('an interrupted upload stops, and the next attempt sends only the rest', async t => {
  const p = await setup(t), r = await release(p, 'v1.0.0', { style: 'a{color:red}', roms: { emerald: 'new one', 'gen1-frlg': 'new two' } }), live = p.world.active;
  await r.approve();
  // An allowance that runs out at the provider looks the same.
  p.world.fail = (kind, count) => kind === 'files' && count === 1;
  await assert.rejects(r.publish(), /provider refused/);
  const sent = p.world.sent();
  assert.deepEqual([sent.length, p.world.active, await events(p)], [2, live, ['v1.0.0-1 authorized started failed']]);
  p.world.fail = null;
  p.world.requests.length = 0;
  await assert.rejects(r.publish(), /not approved/);
  await r.approve();
  assert.equal(await r.publish(), 'live');
  assert.deepEqual([...sent, ...p.world.sent()].sort(), [...r.report().plan.upload].sort());
  assert.deepEqual((await events(p))[1], 'v1.0.0-2 authorized started verified');
  // One version has one comment, whatever happened to it.
  assert.equal(p.hub.comments.length, 1);
});

test('a lost activation is settled by looking, never by a second one', async t => {
  for (const lost of ['answer', 'request']) {
    const p = await setup(t), r = await release(p, 'v1.0.0'), live = p.world.active;
    await r.approve();
    p.world.lost = lost;
    await assert.rejects(r.publish(), /unknown whether the new version is live/);
    await assert.rejects(r.approve(), /Reconcile it first/);
    const writes = kinds(p);
    if (lost === 'answer') assert.equal(await p.run('reconcile'), 'live');
    else {
      assert.equal((await p.judge()).outcome, 'unknown');
      await assert.rejects(p.run('reconcile'), /an hour after/);
      p.clock.now += 61 * 60000;
      assert.equal((await p.judge()).outcome, 'unchanged');
      assert.equal(await p.run('reconcile'), 'stopped');
      assert.equal(p.world.active, live);
    }
    assert.deepEqual([kinds(p), writes.filter(kind => kind === 'activate').length], [writes, 1]);
    assert.deepEqual(await events(p), ['v1.0.0-1 authorized started unknown ' + (lost === 'answer' ? 'verified' : 'failed')]);
  }
});

test('a failed ledger update blocks the next release until it is repaired, without sending again', async t => {
  const p = await setup(t), r = await release(p, 'v1.0.0');
  await r.approve();
  p.world.activated = () => { p.hub.down = true; };
  await assert.rejects(r.publish(), /record on GitHub is incomplete/);
  const writes = kinds(p);
  assert.deepEqual([await events(p), nextStep({ result: await p.judge(), pkg: r.manifest }).action], [['v1.0.0-1 authorized started'], 'repair record']);
  await assert.rejects(prepare(p, 'v1.0.1'), /no final result/);
  p.hub.down = false;
  assert.equal(await p.run('reconcile'), 'live');
  assert.deepEqual([kinds(p), await events(p), p.hub.comments.length], [writes, ['v1.0.0-1 authorized started verified'], 1]);
});

test('a version that serves another file is never recorded as a success', async t => {
  const p = await setup(t), r = await release(p, 'v1.0.0');
  await r.approve();
  p.world.activated = () => { p.world.broken['game.gz'] = Buffer.from('another game'); };
  await assert.rejects(r.publish(), /not verified/);
  const result = await p.judge();
  assert.deepEqual([result.outcome, nextStep({ result, pkg: r.manifest }).action, await events(p)], ['partial', 'incident', ['v1.0.0-1 authorized started unknown']]);
});

test('an approved rollback sends nothing, and the next release follows from the version that is live again', async t => {
  const p = await setup(t), one = await deliver(p, 'v1.0.0');
  p.hub.merge('Change a colour', day(3));
  const two = await deliver(p, 'v1.0.1', { style: 'a{color:red}' }), back = [one.key, one.dir, two.dir];
  p.world.requests.length = 0;
  await assert.rejects(p.run('rollback', ...back), /has not approved/);
  await p.run('approve-rollback', ...back);
  assert.deepEqual(kinds(p), []);
  assert.equal(await p.run('rollback', ...back), 'live');
  assert.deepEqual([kinds(p), (await servedBuild(p)).code], [['activate'], one.frozen.sha]);
  p.live = 'v1.0.0';
  p.hub.merge('Correct the colour', day(3));
  const three = await release(p, 'v1.0.2', { style: 'a{color:green}' });
  await three.approve();
  assert.equal(await three.publish(), 'live');
  const attempts = await readAttempts(p.hub);
  assert.deepEqual([attempts.map(({ id, state }) => id + ' ' + state), attempts.at(-1).changes, p.hub.comments.length],
    [['v1.0.0-1', 'v1.0.1-1', 'v1.0.0-2', 'v1.0.2-1'].map(id => id + ' verified'), [3, 5], 3]);
});

// The steps for the operator are in docs/publishing.md. Everything that they need has to be on the Mac or at the provider.
test('from the first release there is no automatic way back, and the one by hand restores every file', async t => {
  const p = await setup(t), r = await deliver(p, 'v1.0.0'), { world } = p;
  const oldDir = join(p.base, 'old'), faulty = world.active;
  mkdirSync(oldDir);
  world.requests.length = 0;
  const writes = p.hub.writes;
  await assert.rejects(p.run('approve-rollback', r.key, oldDir, r.dir));
  assert.deepEqual([kinds(p), p.hub.writes], [[], writes]);

  // From here on by hand, after an approval of its own.
  const [file] = readdirSync(join(p.base, 'private/used')).filter(name => name.startsWith('attempt-'));
  const { subject: { priorVersion }, saved: { before } } = JSON.parse(readFileSync(join(p.base, 'private/used', file), 'utf8'));
  assert.equal(priorVersion, p.before);
  const storage = id => world.versions.get(id).resources;
  assert.deepEqual(storage(priorVersion), storage(world.active));
  assert.equal((await p.provider.look()).players, 0);
  await p.provider.activate(priorVersion, { commit: before.commit });
  for (const [name, bytes] of Object.entries(p.old)) {
    const served = await world.read(name);
    assert.deepEqual([served, sha256(served)], [bytes, before.site.files[name].sha256]);
  }
  // Only the earlier Emerald slot can be loaded. What was played since stays stored in both new slots.
  const build = await servedBuild(p);
  assert.deepEqual([[build, ...build.others].map(({ saveId }) => saveId), Object.values(targets).some(({ saveId }) => saveId === 'old-slot')], [['old-slot'], false]);

  // The fix goes live straight from there. The faulty version never gets players again.
  p.hub.merge('Correct the fault', day(3));
  const fix = await release(p, 'v1.0.1');
  world.activations.length = 0;
  await fix.approve();
  assert.equal(await fix.publish(), 'live');
  assert.deepEqual([world.activations, world.activations.includes(faulty)], [[world.active], false]);
  assert.deepEqual((await readAttempts(p.hub)).at(-1).changes, [1, 3]);

  // That was the way back from the first release alone. After the fix, the same version is one that nobody recorded.
  p.tags = [{ version: 'v1.0.1', sha: fix.frozen.sha }, ...p.tags];
  p.live = 'v1.0.1';
  await p.provider.activate(priorVersion, { commit: before.commit });
  p.hub.merge('Correct another fault', day(3));
  const next = await release(p, 'v1.0.2'), written = [p.hub.writes, kinds(p).length];
  await next.approve();
  await assert.rejects(next.publish(), /live version is not the last recorded one/);
  assert.deepEqual([[p.hub.writes, kinds(p).length], world.active, p.state.attempt()], [written, priorVersion, null]);
});

test('a failed candidate reaches engineering through GitHub alone, and the fix is a new version', async t => {
  const p = await setup(t), r = await release(p, 'v1.0.0', { checks: failed });
  await assert.rejects(r.approve(), /unsolved problems/);
  assert.deepEqual(r.report().checks.map(({ name, passed: count, total }) => name + ': ' + count + ' of ' + total).sort(), ['cartridges: 1 of 1', 'saves: 1 of 2']);
  // What the operator files: fixed fields of the report and no output of the checks.
  const { commit, digest: sealed, problems } = r.report(), number = 950, body = issueOf(number, 'FIX', '').body.replace('### Scope\nOne reviewed change.',
    '### Scope\nRelease request #' + r.issue + ' stopped before its approval. Commit ' + commit + ', package ' + sealed + '. ' + problems.join('. ') + '. Nothing was sent.');
  p.hub.issues.set(number, { ...issueOf(number, 'FIX', 'Correct the failed candidate', 'open'), body });

  // The receiving session has GitHub and nothing else.
  const issue = await p.hub.api('/issues/' + number), { type } = validateIssue(issue), revision = /Commit ([0-9a-f]{40})/.exec(issue.body)[1];
  checkProse(issue.body);
  assert.deepEqual([type, p.hub.history.includes(revision), issue.body.includes('saves: 1 of 2 passed')], ['FIX', true, true]);
  assert.doesNotMatch(issue.body, /example\.test|v-\d|made-up/);
  assert.equal(issue.body.includes(p.base), false);
  assert.deepEqual([await events(p), kinds(p)], [[], []]);

  const fixed = p.hub.merge('Correct the failed candidate', day(3)), next = await release(p, 'v1.0.1');
  await next.approve();
  assert.deepEqual([next.frozen.sha, await next.publish(), await events(p)], [fixed, 'live', ['v1.0.1-1 authorized started verified']]);
});
