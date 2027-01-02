// The command line of the publisher with made-up settings, sealed packages, and the provider, its site and GitHub in memory.
import assert from 'node:assert/strict';
import { execFileSync, spawnSync } from 'node:child_process';
import { chmodSync, existsSync, mkdirSync, mkdtempSync, readFileSync, readdirSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import test from 'node:test';
import { gzipSync } from 'node:zlib';
import { requiredChecks } from '../tools/release/check-package.mjs';
import { digest, sealPackage } from '../tools/release/package.mjs';
import { assetHash } from '../tools/release/publish-cloudflare.mjs';
import { run } from '../tools/release/publish-command.mjs';
import { sha256 } from '../tools/release/publish-package.mjs';
import { readAttempts } from '../tools/release/record.mjs';

const { targets } = JSON.parse(readFileSync('docs/contracts/targets.json', 'utf8'));
const address = 'https://example.test', account = 'a'.repeat(32), token = 'provider-token', githubToken = 'github-token', first = 'live-' + '1'.repeat(16);
const mac = { env: { ALLOW_PROD: '1' }, platform: 'darwin', config: { enabled: true }, container: false };
const packageSettings = { compatibility_date: '2026-09-01', compatibility_flags: [], durable_objects: { bindings: [{ name: 'WORLD', class_name: 'World' }] }, migrations: [{ tag: 'v1' }], assets: {} };

function fakeGitHub() {
  const rows = [], comments = [], hub = { issues: new Map(), down: false };
  hub.api = async (path, method = 'GET', body) => {
    if (method === 'GET') return structuredClone(hub.issues.get(Number(path.split('/')[2])));
    if (hub.down) throw Error('GitHub request failed (503)');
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

// The site serves the files of the active version. The provider has none of the older files under the names that this publisher uses.
function fakeProvider(old) {
  const bindings = [{ name: 'WORLD', type: 'durable_object_namespace', class_name: 'World' }, { name: 'APP_ORIGIN', type: 'plain_text', text: address }];
  const world = { stored: new Map(), versions: new Map([['v-0', { files: old, message: 'Older' }]]), active: 'v-0', players: 0, writes: [], broken: {}, lost: false };
  const reply = (result, status = 200) => new Response(JSON.stringify({ success: status < 400, result, errors: [] }), { status });
  const shown = id => ({ id, annotations: { 'workers/message': world.versions.get(id).message }, resources: { script_runtime: { migration_tag: 'v1' }, bindings } });
  world.fetch = async (url, { method, body, headers }) => {
    const { host, pathname, search } = new URL(url), path = pathname.split('/workers')[1] + search;
    assert.equal(host, 'api.cloudflare.com');
    if (!path.startsWith('/assets/')) assert.equal(headers.Authorization, 'Bearer ' + token);
    if (method === 'GET') return path.endsWith('/deployments') ? reply({ deployments: [{ versions: [{ version_id: world.active, percentage: 100 }] }] })
      : path.endsWith('?deployable=true') ? reply({ items: [...world.versions.keys()].reverse().map(shown) }) : reply(shown(path.split('/').at(-1)));
    if (path.endsWith('assets-upload-session')) {
      world.manifest = JSON.parse(body).manifest;
      const missing = Object.values(world.manifest).map(({ hash }) => hash).filter(hash => !world.stored.has(hash));
      world.writes.push('session');
      return reply({ jwt: missing.length ? 'session' : 'done', buckets: missing.length ? [missing] : [] });
    }
    if (path.startsWith('/assets/')) {
      world.writes.push('files');
      for (const [hash, file] of body) world.stored.set(hash, Buffer.from(await file.text(), 'base64'));
      return reply({ jwt: 'done' });
    }
    if (path.endsWith('/deployments')) {
      world.writes.push('activate');
      world.active = JSON.parse(body).versions[0].version_id;
      return world.lost ? reply(null, 502) : reply({});
    }
    world.writes.push('version');
    const id = 'v-' + world.versions.size;
    world.versions.set(id, { files: Object.fromEntries(Object.entries(world.manifest).map(([name, { hash }]) => [name.slice(1), world.stored.get(hash)])), message: JSON.parse(body).annotations['workers/message'] });
    return reply({ id });
  };
  world.read = async name => world.broken[name] ?? world.versions.get(world.active).files[name] ?? null;
  return world;
}

async function setup(t) {
  const base = mkdtempSync(join(tmpdir(), 'publish-command-')), at = (...names) => join(base, ...names);
  t.after(() => {
    execFileSync('chmod', ['-R', 'u+w', base]);
    rmSync(base, { recursive: true, force: true });
  });
  mkdirSync(at('private'));
  mkdirSync(at('queue/requests'), { recursive: true });
  const pack = async name => {
    const commit = sha256(name).slice(0, 40), dist = at('dist-' + name);
    mkdirSync(dist);
    const games = Object.entries(targets).map(([target, { game: id, saveId, saveSchema, saveLayoutSha256 }], i) => {
      const rom = Buffer.from(target.repeat(500)), hash = digest(rom.toString()), file = i ? id + '.gz' : 'game.gz', manifest = { target, romSha256: hash, saveSchema, saveLayoutSha256 };
      writeFileSync(join(dist, file), gzipSync(rom));
      writeFileSync(join(dist, i ? id + '.manifest.json' : 'pokeemerald-host.manifest.json'), JSON.stringify(manifest));
      return { id, title: target, saveId, saveSchema, saveLayoutSha256, revision: commit, hash, size: rom.length, save: { block: 1 }, manifest, ...i && { file } };
    });
    const saveProfiles = Object.fromEntries(games.map(game => [game.saveId, { schema: { value: game.saveSchema }, layouts: [game.saveLayoutSha256] }]));
    writeFileSync(join(dist, 'build.json'), JSON.stringify({ ...games[0], code: commit, saveProfiles, others: games.slice(1) }));
    writeFileSync(join(dist, 'index.html'), 'page ' + name);
    const { dir, manifest } = await sealPackage({ dist, out: at('packages'), commit, catalogs: { emerald: 'c'.repeat(64) },
      bundle: site => 'const build = ' + readFileSync(join(site, 'build.json'), 'utf8'), settings: packageSettings });
    writeFileSync(dir + '.checks.json', JSON.stringify({ digest: manifest.digest, checks: requiredChecks.map(name => ({ name, passed: 1, total: 1 })), omissions: [] }));
    return { dir, manifest };
  };
  const before = await pack('before'), files = Object.fromEntries(Object.keys(before.manifest.site.files).map(name => [name, readFileSync(join(before.dir, 'site', name))]));
  const world = fakeProvider(files), gh = fakeGitHub(), clock = { now: Date.UTC(2026, 0, 1) }, said = [], candidates = {};
  const p = { base, at, pack, world, gh, clock, said, host: mac, settings: { enabled: true, address, account, service: 'site', token, githubToken, queue: at('queue') } };
  p.save = (settings = p.settings) => writeFileSync(at('private/config.json'), JSON.stringify(settings), { mode: 0o600 });
  p.save();
  p.request = (number, version, { manifest }, previous) => {
    const fields = { Type: 'RELEASE', Priority: 'P1', Impact: 'Players get it.', Risk: 'High', 'Risk rationale': 'It changes the live site.', Scope: 'One frozen package.',
      Acceptance: 'The live site matches.', Controls: 'One approval for each attempt.', Recovery: 'Restore the previous version.' };
    const title = '[ID-00' + number + '] [RELEASE] ' + version, body = Object.entries(fields).map(([name, text]) => '### ' + name + '\n\n' + text).join('\n\n'), key = number + 500 + '-1';
    gh.issues.set(number, { number, state: 'open', labels: [], title, body });
    candidates[key] = { action: 'prepare', attempt: 1, run: number + 500, issue: number, version, sha: manifest.commit, previous, digest: sha256(title + '\n' + body) };
    writeFileSync(at('queue/status.json'), JSON.stringify({ candidates }));
    writeFileSync(at('queue/requests', key + '.json'), JSON.stringify({ state: 'awaiting owner approval' }));
    return key;
  };
  // Each call starts from what is on disk, like a new process.
  p.run = (...args) => run(args, { host: p.host, dir: at('private'), gh, fetch: world.fetch, read: world.read, recording: { dir: at('records'), changes: (commit, live) => live ? [8] : [7, 8] }, now: () => clock.now += 1000,
    visit: async (site, { code }) => {
      assert.equal(site, address);
      p.visited = code;
      return world.players;
    }, say: text => said.push(text), ask: async text => {
      said.push(text);
      return p.typed ?? /type: (.+)\n/.exec(text)[1];
    } });
  return p;
}
const last = async p => (await readAttempts(p.gh)).at(-1).events.map(({ name }) => name).join(' ');

test('a release, a rollback and its record, each from the command line', async t => {
  const p = await setup(t), { world, said } = p, one = await p.pack('one'), two = await p.pack('two');
  const release = p.request(100, 'v1.0.0', one, first), next = p.request(101, 'v1.1.0', two, 'v1.0.0');
  assert.equal(await p.run('approve', release, one.dir), 'approved');
  // The owner reads the summary of the report before typing.
  assert.match(said[0], new RegExp('Package ' + one.manifest.digest + '[^]*Live    https://example\\.test[^]*To send: ' + (2 * Object.keys(targets).length + 2) + ' files and the service, [0-9]+ bytes\\. Reused: 0 files[^]*type: publish ' + one.manifest.digest.slice(0, 12)));
  assert.deepEqual(world.writes, []);
  assert.equal(await p.run('publish', release, one.dir), 'live');
  assert.deepEqual(world.writes, ['session', 'files', 'version', 'activate']);
  await p.run('approve', next, two.dir);
  // Now the provider has the files that did not change.
  assert.match(said.at(-2), new RegExp('To send: 2 files and the service, [0-9]+ bytes\\. Reused: ' + 2 * Object.keys(targets).length + ' files'));
  assert.equal(await p.run('publish', next, two.dir), 'live');
  assert.equal(p.visited, two.manifest.commit);

  // The site is unusable, so the player count takes the live build from its package.
  world.writes.length = 0;
  world.broken['build.json'] = Buffer.from('broken');
  const back = [release, one.dir, two.dir];
  await assert.rejects(p.run('rollback', ...back), /has not approved/);
  assert.equal(await p.run('approve-rollback', ...back), 'approved');
  world.broken = {};
  assert.equal(await p.run('rollback', ...back), 'live');
  assert.deepEqual([world.writes, world.active, await last(p)], [['activate'], 'v-1', 'authorized started verified']);

  const text = said.join('\n') + p.gh.text();
  for (const value of [token, githubToken, account, p.base]) assert.ok(!text.includes(value));
  assert.doesNotMatch(p.gh.text(), /example\.test|v-\d/);
});

test('after a way back by hand from the first release, only the version before it can be replaced', async t => {
  const p = await setup(t), { world, at } = p, one = await p.pack('one'), fix = await p.pack('fix'), first100 = [p.request(100, 'v1.0.0', one, first), one.dir];
  await p.run('approve', ...first100);
  await p.run('publish', ...first100);
  const next = [p.request(101, 'v1.0.1', fix, 'v1.0.0'), fix.dir], records = p.gh.text(), refused = async () => {
    await p.run('approve', ...next);
    world.writes.length = 0;
    await assert.rejects(p.run('publish', ...next), /live version is not the last recorded one/);
    // Refused before the approval is spent.
    assert.deepEqual([world.writes, p.gh.text(), existsSync(at('private/approval.json'))], [[], records, true]);
  };
  // The same files under a name that no attempt on this Mac knows.
  world.versions.set('v-9', { ...world.versions.get('v-0') });
  world.active = 'v-9';
  await refused();
  // The right version, on a Mac that has lost the attempt.
  world.active = 'v-0';
  const [file] = readdirSync(at('private/used')).filter(name => name.startsWith('attempt-')), saved = readFileSync(at('private/used', file), 'utf8');
  rmSync(at('private/used', file));
  await refused();
  // An attempt that never went live proves nothing.
  writeFileSync(at('private/used', file), JSON.stringify({ ...JSON.parse(saved), outcome: 'stopped' }));
  await refused();
  writeFileSync(at('private/used', file), saved);

  await p.run('approve', ...next);
  assert.equal(await p.run('publish', ...next), 'live');
  const { id, state, previous, changes } = (await readAttempts(p.gh)).at(-1), before = JSON.parse(saved).prior;
  assert.deepEqual([id, state, previous, changes], ['v1.0.1-1', 'verified', { version: null, ...before }, [7, 8]]);
  assert.doesNotMatch(p.gh.text(), /v-\d/);

  // The fix ends the exception, although its own record starts from the same version. So does every later release.
  const again = await p.pack('again'), refusedAfter = async (...args) => {
    world.active = 'v-0';
    await p.run('approve', ...args);
    const before = p.gh.text();
    world.writes.length = 0;
    await assert.rejects(p.run('publish', ...args), /live version is not the last recorded one/);
    assert.deepEqual([world.writes, p.gh.text(), world.active, existsSync(at('private/approval.json'))], [[], before, 'v-0', true]);
  }, repaired = world.active;
  await refusedAfter(p.request(104, 'v1.0.2', again, 'v1.0.1'), again.dir);
  world.active = repaired;
  const two = await p.pack('two'), three = await p.pack('three'), second = [p.request(102, 'v1.1.0', two, 'v1.0.1'), two.dir];
  await p.run('approve', ...second);
  await p.run('publish', ...second);
  await refusedAfter(p.request(103, 'v1.1.1', three, 'v1.1.0'), three.dir);
});

test('a lost activation of the fix closes on the version before the first release', async t => {
  const p = await setup(t), { world } = p, one = await p.pack('one'), fix = await p.pack('fix'), first100 = [p.request(100, 'v1.0.0', one, first), one.dir];
  await p.run('approve', ...first100);
  await p.run('publish', ...first100);
  world.active = 'v-0';
  const next = [p.request(101, 'v1.0.1', fix, 'v1.0.0'), fix.dir];
  await p.run('approve', ...next);
  world.lost = true;
  await assert.rejects(p.run('publish', ...next), /unknown whether/);
  world.active = 'v-0';
  p.clock.now += 61 * 60000;
  assert.equal(await p.run('reconcile'), 'stopped');
  world.lost = false;
  await p.run('approve', ...next);
  assert.equal(await p.run('publish', ...next), 'live');
  assert.equal(await last(p), 'authorized started verified');
});

test('reconciling after a restart needs only what the attempt saved', async t => {
  const p = await setup(t), { world } = p, one = await p.pack('one'), args = [p.request(100, 'v1.0.0', one, first), one.dir];
  await assert.rejects(p.run('reconcile'), /No attempt is open/);
  await p.run('approve', ...args);
  world.lost = true;
  await assert.rejects(p.run('publish', ...args), /unknown whether/);
  await assert.rejects(p.run('approve', ...args), /Reconcile it first/);
  rmSync(p.at('queue/status.json'));
  world.broken['index.html'] = world.versions.get('v-0').files['index.html'];
  await assert.rejects(p.run('reconcile'), /stale: Earlier files: index\.html/);
  world.broken = {};
  p.gh.down = true;
  await assert.rejects(p.run('reconcile'), /record on GitHub is incomplete/);
  p.gh.down = false;
  assert.equal(await p.run('reconcile'), 'live');
  assert.deepEqual([world.writes, await last(p)], [['session', 'files', 'version', 'activate'], 'authorized started unknown verified']);
});

test('a missing or wrong setting stops every step before anything is approved', async t => {
  const p = await setup(t), one = await p.pack('one'), args = [p.request(100, 'v1.0.0', one, first), one.dir], untouched = async message => {
    for (const step of ['approve', 'publish']) await assert.rejects(p.run(step, ...args), error => message.test(error.message) && !error.message.includes(p.wrong ?? token));
    assert.deepEqual([p.said, p.world.writes, readdirSync(p.at('private'))], [[], [], p.files ?? ['config.json']]);
  };
  for (const name of ['address', 'account', 'service', 'token', 'githubToken', 'queue']) {
    p.save({ ...p.settings, [name]: undefined });
    await untouched(new RegExp('Missing or wrong in the private settings: ' + name + '$'));
  }
  for (const [name, wrong] of [['address', 'http://plain.test'], ['address', 'https://example.test/path'], ['account', 'my-account'], ['service', '../other'], ['queue', 'relative/queue'], ['queue', p.at('nowhere')]]) {
    p.wrong = wrong;
    p.save({ ...p.settings, [name]: wrong });
    await untouched(new RegExp('settings: ' + name + '$'));
  }
  delete p.wrong;
  p.save();
  chmodSync(p.at('private/config.json'), 0o644);
  await untouched(/Other users of this machine can read/);
  rmSync(p.at('private/config.json'));
  p.files = [];
  await untouched(/private settings are missing/);
});

test('the command refuses wrong arguments, a disabled host, another request and a wrong phrase', async t => {
  const p = await setup(t), one = await p.pack('one'), key = p.request(100, 'v1.0.0', one, first), args = [key, one.dir];
  for (const wrong of [[], ['deploy'], ['toString'], ['approve', key], ['publish', ...args, 'more'], ['rollback', ...args], ['reconcile', key]]) await assert.rejects(p.run(...wrong), /Usage/);
  for (const [change, message] of [[{ config: { enabled: false } }, /disabled/], [{ env: { ALLOW_PROD: '1', CLAUDECODE: '1' } }, /agent session/]]) {
    p.host = { ...mac, ...change };
    for (const step of ['approve', 'publish']) await assert.rejects(p.run(step, ...args), message);
  }
  p.host = mac;
  p.typed = 'yes';
  await assert.rejects(p.run('approve', ...args), /Not approved/);
  delete p.typed;
  await assert.rejects(p.run('publish', ...args), /has not approved/);
  // An error of the system names the folder. The command does not.
  await assert.rejects(p.run('approve', '999-1', one.dir), ({ message }) => /ENOENT.*\[private\]/.test(message) && !message.includes(p.base));
  // Neither does the error of a damaged file show what is in it.
  writeFileSync(p.at('queue/requests', key + '.json'), '{ "state": private-marker }');
  await assert.rejects(p.run('approve', ...args), ({ message }) => /not valid JSON/.test(message) && !message.includes('private-m'));
  writeFileSync(p.at('queue/requests', key + '.json'), JSON.stringify({ state: 'invalidated' }));
  await assert.rejects(p.run('approve', ...args), /not ready: invalidated/);
  assert.deepEqual(p.world.writes, []);
});

test('a changed site or an unchecked package needs a new look before anything is sent', async t => {
  const p = await setup(t), { world } = p, one = await p.pack('one'), two = await p.pack('two'), first100 = [p.request(100, 'v1.0.0', one, first), one.dir];
  await p.run('approve', ...first100);
  await p.run('publish', ...first100);
  world.writes.length = 0;
  const args = [p.request(101, 'v1.1.0', two, 'v1.0.0'), two.dir];
  await p.run('approve', ...args);
  world.broken['gen1-frlg.gz'] = Buffer.from('changed');
  await assert.rejects(p.run('publish', ...args), /approval is for another plan/);
  world.broken = {};
  world.players = 1;
  await assert.rejects(p.run('publish', ...args), /Players are online/);
  world.players = 0;
  rmSync(two.dir + '.checks.json');
  await assert.rejects(p.run('publish', ...args), /unsolved problems/);
  assert.match(p.said.at(-1), /The package was not checked/);
  assert.ok(!existsSync(p.at('private/attempt.json')));
  assert.deepEqual(world.writes, []);
});

test('the real entry point never shows a damaged settings file or its folder', t => {
  const home = mkdtempSync(join(tmpdir(), 'publish-home-')), dir = join(home, 'Library/Application Support/pokeinfinity/publisher'), file = join(dir, 'config.json');
  t.after(() => rmSync(home, { recursive: true, force: true }));
  mkdirSync(dir, { recursive: true });
  const start = (...args) => spawnSync(process.execPath, ['tools/release/publish.mjs', ...args], { encoding: 'utf8', env: { PATH: process.env.PATH, HOME: home } });
  for (const text of ['{ "token": "private-marker", }', '{ "token": private-marker }', 'private-marker', '']) {
    writeFileSync(file, text, { mode: 0o600 });
    for (const args of [[], ['reconcile']]) {
      const { status, stdout, stderr } = start(...args);
      assert.deepEqual([status, stdout, stderr], [1, '', 'publish: The private settings are not readable\n']);
    }
  }
  rmSync(file);
  mkdirSync(file);
  assert.equal(start().stderr, 'publish: The private settings are not readable\n');
});

test('agent reconciliation is bound to one active release and never sends files', async t => {
  const p = await setup(t), { world } = p, one = await p.pack('one');
  const args = [p.request(100, 'v1.0.0', one, first), one.dir];
  await p.run('approve', ...args);
  world.broken['index.html'] = world.versions.get('v-0').files['index.html'];
  await assert.rejects(p.run('publish', ...args), /stale/);
  const attempt = JSON.parse(readFileSync(p.at('private/attempt.json')));
  const pin = { attempt: attempt.id, digest: attempt.subject.digest, issuedAt: p.clock.now, expiresAt: p.clock.now + 600000 };
  const grant = change => p.save({ ...p.settings, enabled: false, agentReconcile: { ...pin, ...change } });
  const agent = { ...mac, env: { ALLOW_PROD: '1', CODEX_THREAD_ID: 'test' } };
  p.host = agent;
  const recover = () => p.run('reconcile-agent');
  await assert.rejects(recover(), /grant/);
  for (const change of [{ expiresAt: 1 }, { expiresAt: p.clock.now + 3600000 }, { attempt: '00000000-0000-0000-0000-000000000000' }, { digest: 'f'.repeat(64) }]) {
    grant(change);
    await assert.rejects(recover(), /grant/);
  }
  grant();
  for (const change of [{ container: true }, { platform: 'linux' }, { env: {} }, { env: { ...agent.env, CI: '1' } }]) {
    p.host = { ...agent, ...change };
    await assert.rejects(recover(), /Mac host|ALLOW_PROD|CI/);
  }
  p.host = agent;
  await assert.rejects(p.run('reconcile-agent', 'publish'), /Usage/);
  await assert.rejects(recover(), /stale/);
  world.broken = {};
  assert.equal(await recover(), 'live');
  await assert.rejects(recover(), /No attempt is open/);
  assert.deepEqual([world.writes, await last(p)], [['session', 'files', 'version', 'activate'], 'authorized started unknown verified']);
});
