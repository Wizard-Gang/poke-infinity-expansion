import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';
import { createServer } from 'node:http';
import { test } from 'node:test';
import { gzipSync } from 'node:zlib';
import { activationWait, destination, judge, measureServed, observe, siteReader } from '../tools/release/live.mjs';
import { nextStep, planRollback, transfer } from '../tools/release/recover.mjs';

const sha = value => createHash('sha256').update(value).digest('hex');
const copy = value => structuredClone(value);
const settings = { compatibility_date: '2026-09-01', durable_objects: { bindings: [{ name: 'PLAYERS', class_name: 'PlayerAccount' }] },
  migrations: [{ tag: 'v1', new_sqlite_classes: ['PlayerAccount'] }], assets: { binding: 'ASSETS' } };
// Made-up packages: two games, and a page. `rom` and `page` decide which bytes change.
function makePackage(name, { page = name, roms = { emerald: name, 'gen1-frlg': 'same' }, slots = {}, service = 'service ' + name, change = {} } = {}) {
  const commit = sha('commit ' + name).slice(0, 40), bytes = {};
  const games = Object.entries(roms).map(([id, rom], i) => {
    const main = i === 0, file = main ? 'game.gz' : id + '.gz';
    bytes[file] = gzipSync(rom.repeat(500));
    return { id, main, file, rom: { sha256: sha(rom.repeat(500)) }, saveId: slots[id] ?? id + '-1', saveSchema: 5, saveLayoutSha256: sha('layout ' + id) };
  });
  const info = ({ id, rom, saveId, saveSchema, saveLayoutSha256 }) => ({ id, hash: rom.sha256, saveId, saveSchema, saveLayoutSha256 });
  bytes['build.json'] = Buffer.from(JSON.stringify({ ...info(games[0]), code: commit, others: games.slice(1).map(info) }));
  bytes['index.html'] = Buffer.from('<html>\n  <body>page ' + page + '\n  </body>\n</html>\n');
  bytes['style.css'] = Buffer.from('style');
  bytes._headers = Buffer.from('headers ' + name);
  const files = Object.fromEntries(Object.entries(bytes).map(([file, b]) => [file, measureServed(file, b)]));
  const pkg = { format: 1, commit, games, site: { files }, service: { sha256: sha(service), settings: { ...settings, ...change } } };
  return { bytes, pkg: { ...pkg, digest: sha(JSON.stringify(pkg)) } };
}

// A provider and its site in memory. It counts writes and transfers only what it does not hold.
function fakeHost(first) {
  const host = { writes: 0, objects: new Map(), versions: new Map(), active: [], site: {}, sent: [] };
  const digestOf = (made, name) => made.pkg.site.files[name].sha256;
  host.upload = (made, stopAfter = Infinity) => {
    let sent = 0;
    for (const [name, bytes] of Object.entries(made.bytes)) {
      if (name === '_headers' || host.objects.has(digestOf(made, name))) continue;
      if (sent++ >= stopAfter) throw Error('connection lost');
      host.objects.set(digestOf(made, name), bytes); host.writes++; host.sent.push(name);
    }
  };
  host.activate = (made, version) => {
    host.versions.set(version, made); host.writes++;
    host.active = [{ version, percentage: 100, digest: made.pkg.digest }];
    host.site = { ...made.bytes }; delete host.site._headers;
  };
  host.provider = { active: async () => copy(host.active), service: async version => host.versions.get(version).pkg.service.sha256 };
  host.read = async name => host.site[name] ?? null;
  host.held = () => [...host.objects.keys()];
  host.see = (made, more = {}) => observe({ address: 'https://game.test', provider: host.provider, read: host.read,
    names: [...Object.keys(made.pkg.site.files), ...Object.keys(first.pkg.site.files)], now: () => new Date('2026-12-28T12:00:00Z'), ...more });
  host.upload(first); host.activate(first, 'old-version');
  host.writes = 0; host.sent = [];
  return host;
}
async function setup(options) {
  const first = makePackage('one'), next = makePackage('two', options), host = fakeHost(first);
  const before = destination(await host.see(first), [{ version: 'old-version', commit: first.pkg.commit, digest: first.pkg.digest }]);
  const attempt = { commit: next.pkg.commit, digest: next.pkg.digest, previous: { version: 'v1.0.0', commit: before.commit, digest: before.digest } };
  const check = async ({ version = 'new-version', ...more } = {}) => judge({ pkg: next.pkg, attempt, version, before, seen: await host.see(next, more) });
  return { first, next, host, before, attempt, check };
}

test('a complete release is verified, and only then', async () => {
  const { next, host, check } = await setup();
  host.upload(next); host.activate(next, 'new-version');
  assert.deepEqual(await check(), { outcome: 'verified', event: 'verified', digest: next.pkg.digest,
    observed: { commit: next.pkg.commit, digest: next.pkg.digest }, checkedAt: '2026-12-28T12:00:00.000Z', problems: [] });
  // The provider's answer was lost, but the digest on the version still names the package.
  assert.equal((await check({ version: null })).outcome, 'verified');
  host.active[0].digest = null;
  assert.equal((await check({ version: null })).outcome, 'unknown');
});

test('each changed byte, game fact and service stops a verified result', async () => {
  for (const [name, spoil] of Object.entries({
    page: host => { host.site['index.html'] = Buffer.from('something else'); },
    'missing game': host => { delete host.site['gen1-frlg.gz']; },
    service: host => { host.provider.service = async () => sha('another service'); },
  })) {
    const { next, host, check } = await setup();
    host.upload(next); host.activate(next, 'new-version'); spoil(host);
    const result = await check();
    assert.equal(result.outcome, 'partial', name);
    assert.equal(result.event, 'unknown'); assert.equal(result.observed, null); assert(result.problems.length, name);
  }
  // A package whose own build.json disagrees with its list of games.
  for (const [name, change, problem] of [
    ['slot', pkg => { pkg.games[0].saveId = 'x'; }, /another saveId/], ['layout', pkg => { pkg.games[1].saveLayoutSha256 = 'x'; }, /another saveLayoutSha256/],
    ['rom', pkg => { pkg.games[0].rom.sha256 = 'x'; }, /another ROM/], ['fewer', pkg => { pkg.games.pop(); }, /Unexpected game/],
    ['more', pkg => { pkg.games.push({ ...pkg.games[1], id: 'third' }); }, /third is missing/],
    ['main', pkg => { pkg.games[0].main = false; }, /another place/]]) {
    const { next, host, attempt, before } = await setup();
    host.upload(next); host.activate(next, 'new-version');
    const pkg = copy(next.pkg); change(pkg);
    const result = judge({ pkg, attempt, version: 'new-version', before, seen: await host.see(next) });
    assert.equal(result.outcome, 'partial', name); assert.match(result.problems.join(), problem);
  }
});

// What Cloudflare added to the live page on 28 December 2026, with the two values that change on every answer.
const added = (id, time) => String.raw`<script>(function(){function c(){var b=a.contentDocument||(a.contentWindow&&a.contentWindow.document);if(b){var d=b.createElement('script');d.innerHTML="window.__CF$cv$params={r:'ID',t:'TIME'};var l=window.parent.location,o;try{o=new URL(l.origin).origin}catch(e){try{o=new URL(new URL(l.href).origin).origin}catch(e){o=''}}var u='/cdn-cgi/challenge-platform/scripts/jsd/main.js?ray=ID',a=document.createElement('script');a.src=o?new URL(u,o).href:u;document.getElementsByTagName('head')[0].appendChild(a);";b.getElementsByTagName('head')[0].appendChild(d)}}if(document.body){var a=document.createElement('iframe');a.height=1;a.width=1;a.style.position='absolute';a.style.top=0;a.style.left=0;a.style.border='none';a.style.visibility='hidden';document.body.appendChild(a);if('loading'!==document.readyState)c();else if(window.addEventListener)document.addEventListener('DOMContentLoaded',c);else{var e=document.onreadystatechange||function(){};document.onreadystatechange=function(b){e(b);'loading'!==document.readyState&&(document.onreadystatechange=e,c())}}}})();</script>`
  .replaceAll('ID', id).replace('TIME', time);
const addTo = (host, script) => {
  const { read } = host;
  let answers = 0;
  host.read = async name => name === 'index.html' ? Buffer.from((await read(name)).toString().replace('</body>', script(++answers) + '</body>')) : read(name);
};
const eachTime = n => added(n.toString(16).padStart(16, 'a'), Buffer.from('time ' + n).toString('base64'));

test('the script that the edge adds to the page changes no result', async () => {
  const live = await setup();
  live.host.upload(live.next); live.host.activate(live.next, 'new-version'); addTo(live.host, eachTime);
  assert.notDeepEqual(await live.host.read('index.html'), await live.host.read('index.html'));
  const seen = await live.host.see(live.next);
  assert.deepEqual(seen.cleaned, ['index.html']);
  assert.equal((await live.check()).outcome, 'verified');
  assert.deepEqual(destination(seen).site.files['index.html'], live.next.pkg.site.files['index.html']);

  const idle = await setup(); addTo(idle.host, eachTime);
  assert.equal((await idle.check()).outcome, 'unchanged');
});

test('any other addition to the page is refused', async () => {
  for (const [name, script] of Object.entries({
    'another script': () => '<script>alert(1)</script>', 'another source': n => eachTime(n).replace('/cdn-cgi/', '/other/'),
    'more code': n => eachTime(n).replace('</script>', ';alert(1)</script>'), 'code in the ID': n => eachTime(n).replace(/r:'[^']+'/, "r:'x'+alert(1)+''"),
    'two IDs': n => eachTime(n).replace(/ray=\w+/, 'ray=0000000000000000'), 'a second script': n => '<script>alert(1)</script>' + eachTime(n),
    'the script twice': n => eachTime(n) + eachTime(n), 'text after it': n => eachTime(n) + 'x',
  })) {
    const { next, host, check } = await setup();
    host.upload(next); host.activate(next, 'new-version'); addTo(host, script);
    const result = await check();
    assert.equal(result.outcome, 'partial', name); assert.match(result.problems.join(), /unexpected files: index\.html/, name);
  }
});

test('an activation without an answer can still arrive, so unchanged waits an hour', async () => {
  const { next, host, before, attempt } = await setup(), seen = await host.see(next), at = Date.parse(seen.observedAt);
  const after = (activatedAt, version = null) => judge({ pkg: next.pkg, attempt, version, activatedAt, before, seen }).outcome;
  for (const version of [null, 'new-version'])
    assert.deepEqual([null, at, at - activationWait + 1, at - activationWait, NaN].map(time => after(time, version)),
      ['unchanged', 'unknown', 'unknown', 'unchanged', 'unknown']);
});

test('a lost first activation settles although the version before it has no service digest', async () => {
  const { next, host, attempt } = await setup(), { service } = host.provider;
  host.provider.service = async () => null;
  const seen = await host.see(next), before = { ...destination(seen), digest: attempt.previous.digest };
  assert.equal(before.service, null);
  const activatedAt = Date.parse(seen.observedAt) - activationWait;
  const look = (earlier, now) => judge({ pkg: next.pkg, attempt, activatedAt, before: earlier, seen: now });
  assert.equal(look(before, seen).outcome, 'unchanged');
  // Everything else must still be read, and a digest that was there before may not go missing.
  assert.equal(look(before, { ...seen, unread: [...seen.unread, { what: 'style.css', reason: 'x' }] }).outcome, 'unknown');
  assert.equal(look({ ...before, service: { sha256: await service(before.version) } }, seen).outcome, 'unknown');
  // The new version always needs its service digest.
  host.upload(next); host.activate(next, 'new-version');
  assert.equal(judge({ pkg: next.pkg, attempt, version: 'new-version', activatedAt, before, seen: await host.see(next) }).outcome, 'unknown');
});

test('a failed upload leaves the earlier version, and a new attempt sends only the rest', async () => {
  const { next, host, before, check } = await setup();
  assert.throws(() => host.upload(next, 1), /connection lost/);
  const result = await check({ version: null });
  assert.equal(result.outcome, 'unchanged'); assert.equal(result.event, 'failed');
  assert.deepEqual(result.observed, { commit: before.commit, digest: before.digest });

  assert.equal(nextStep({ result, pkg: next.pkg, held: host.held() }).action, 'repair record');
  assert.deepEqual([nextStep({ result, pkg: next.pkg, recorded: true })].map(s => [s.action, s.blocked]), [['check again', true]]);
  const step = nextStep({ result, pkg: next.pkg, held: host.held(), recorded: true });
  assert.equal(step.action, 'new attempt'); assert.equal(step.approval, 'new');
  assert.deepEqual(step.transfer.reuse.sort(), ['game.gz', 'gen1-frlg.gz', 'style.css']);
  assert.deepEqual(step.transfer.upload.sort(), ['build.json', 'index.html']);
  host.sent = []; host.upload(next);
  assert.deepEqual(host.sent.sort(), step.transfer.upload);
  host.activate(next, 'new-version');
  assert.equal((await check()).outcome, 'verified');
});

test('two active versions are a partial activation, also when the site looks complete', async () => {
  const { next, host, check } = await setup();
  host.upload(next); host.activate(next, 'new-version');
  host.active = [{ version: 'new-version', percentage: 90, digest: next.pkg.digest }, { version: 'old-version', percentage: 10 }];
  const result = await check();
  assert.equal(result.outcome, 'partial');
  const step = nextStep({ result, pkg: next.pkg, recorded: true });
  assert.deepEqual([step.action, step.blocked, step.choices], ['incident', true, ['rollback', 'forward fix']]);
});

test('earlier answers under the new version are stale and settle without a write', async () => {
  const { first, next, host, check } = await setup({ roms: { emerald: 'two', 'gen1-frlg': 'same', third: 'third' } });
  host.upload(next); host.activate(next, 'new-version'); host.writes = 0;
  // An old cache answers for the old files and does not know the new one.
  host.site['build.json'] = first.bytes['build.json']; delete host.site['third.gz'];
  const result = await check();
  assert.equal(result.outcome, 'stale'); assert.match(result.problems[0], /build\.json, third\.gz/);
  assert.equal(nextStep({ result, pkg: next.pkg }).action, 'check again');
  assert.equal(nextStep({ result, pkg: next.pkg, checks: 5 }).action, 'incident');
  // A file that the new version no longer has is stale too.
  const { first: big, host: host2, next: small } = await setup();
  big.bytes['old.js'] = Buffer.from('old'); host2.site['old.js'] = big.bytes['old.js'];
  const before = destination(await host2.see(big), []), seen = async () => host2.see(small, { names: [...Object.keys(big.bytes), 'index.html'] });
  host2.upload(small); host2.activate(small, 'new-version'); host2.site['old.js'] = big.bytes['old.js'];
  const attempt = { commit: small.pkg.commit, digest: small.pkg.digest, previous: { commit: before.commit, digest: null } };
  const kept = judge({ pkg: small.pkg, attempt, version: 'new-version', before: { ...before, site: { files: { ...before.site.files, 'old.js': measureServed('old.js', big.bytes['old.js']) } } }, seen: await seen() });
  assert.equal(kept.outcome, 'stale'); assert.match(kept.problems[0], /old\.js/);
  host.site = { ...next.bytes }; delete host.site._headers;
  const settled = await check();
  assert.equal(settled.outcome, 'verified');
  assert.deepEqual([nextStep({ result: settled, pkg: next.pkg })].map(s => [s.action, s.blocked]), [['repair record', true]]);
  assert.deepEqual(nextStep({ result: settled, pkg: next.pkg, recorded: true }).blocked, false);
  assert.equal(host.writes, 0);
});

test('a version from somewhere else is never taken for this attempt', async () => {
  const { next, host, check } = await setup();
  const foreign = makePackage('three');
  host.upload(foreign); host.activate(foreign, 'their-version');
  for (const version of ['new-version', null]) {
    const result = await check({ version });
    assert.equal(result.outcome, 'other'); assert.equal(nextStep({ result, pkg: next.pkg }).action, 'incident');
  }
});

test('whatever cannot be read stays unknown and blocks the next attempt', async () => {
  const cases = {
    'provider down': host => { host.provider.active = async () => { throw Error('timeout'); }; },
    'no versions': host => { host.active = []; },
    'shares below 100 %': host => { host.active[0].percentage = 60; },
    'one file': host => { const { read } = host; host.read = async name => { if (name === 'style.css') throw Error('answered 503'); return read(name); }; },
    service: host => { host.provider.service = async () => null; },
    'changed meanwhile': host => { let calls = 0; const { active } = host.provider;
      host.provider.active = async () => calls++ ? [{ version: 'old-version', percentage: 100 }] : active(); },
  };
  for (const [name, spoil] of Object.entries(cases)) {
    const { next, host, check } = await setup();
    host.upload(next); host.activate(next, 'new-version'); spoil(host);
    const result = await check();
    assert.equal(result.outcome, 'unknown', name); assert.equal(result.observed, null);
    const step = nextStep({ result, pkg: next.pkg, held: host.held(), recorded: true });
    assert.deepEqual([step.action, step.blocked], ['check again', true], name);
  }
  // The caller left out a file.
  const short = await setup(); short.host.upload(short.next); short.host.activate(short.next, 'new-version');
  const result = await short.check({ names: ['index.html'] });
  assert.equal(result.outcome, 'unknown'); assert.match(result.problems.join(), /Not read: style\.css/);
  // The provider names the earlier version, but the site already serves the new page.
  const { next, host, check } = await setup();
  host.site['index.html'] = next.bytes['index.html'];
  assert.equal((await check()).outcome, 'unknown');
});

test('evidence for another package or another start is refused', async () => {
  const { first, next, host, before, attempt } = await setup(), seen = await host.see(next);
  const judged = change => () => judge({ pkg: next.pkg, attempt, version: 'new-version', before, seen, ...change });
  assert.throws(judged({ pkg: first.pkg }), /another package/);
  assert.throws(judged({ attempt: { ...attempt, previous: { ...attempt.previous, commit: 'x' } } }), /another version/);
  assert.throws(judged({ version: 'old-version' }), /its own/);
  assert.throws(() => nextStep({ result: judged({})(), pkg: first.pkg }), /another package/);
  assert.throws(() => destination(seen, [{ version: 'old-version', commit: 'x', digest: 'x' }]), /another commit/);
  host.active = [];
  assert.throws(() => destination({ ...seen, active: null }), /settled/);
});

test('an unrecorded live version has no digest', async () => {
  const { first, host } = await setup(), seen = await host.see(first), live = destination(seen);
  assert.equal(live.digest, null); assert.equal(live.commit, first.pkg.commit); assert.equal(live.version, 'old-version');
  assert.deepEqual(live.site.files['game.gz'], first.pkg.site.files['game.gz']);
  // The provider knows its files by other names, so nothing can be reused.
  assert.deepEqual(live.confirmed, []);
  const known = destination(seen, [{ version: 'old-version', commit: first.pkg.commit, digest: first.pkg.digest }]);
  assert.deepEqual(known.confirmed, Object.keys(first.pkg.site.files).filter(name => name !== '_headers').sort());
});

async function rollback(options, change = () => {}) {
  const { first, next, host, before } = await setup(options);
  host.upload(next); host.activate(next, 'new-version'); host.writes = 0;
  const destinationNow = destination(await host.see(next), [{ version: 'new-version', commit: next.pkg.commit, digest: next.pkg.digest }]);
  const input = { live: next.pkg, target: { version: 'old-version', package: first.pkg }, destination: destinationNow,
    versions: [...host.versions.keys()], held: host.held() };
  change(input);
  return { first, next, host, before, input, result: planRollback(input) };
}

test('a compatible rollback sends nothing and is verified like any attempt', async () => {
  const { first, next, host, result, input } = await rollback();
  assert.deepEqual([result.ready, result.problems, result.consequences, result.plan.upload], [true, [], [], []]);
  assert.equal(result.plan.kind, 'rollback'); assert.equal(result.plan.from.commit, next.pkg.commit); assert.match(result.plan.sha256, /^[a-f0-9]{64}$/);
  // The digest depends on where it starts, so an approval cannot be used from another live version.
  assert.notEqual(planRollback({ ...input, destination: { ...input.destination, version: 'x' } }).plan.sha256, result.plan.sha256);
  assert.equal(host.writes, 0);
  host.upload(first); assert.equal(host.writes, 0);
  host.activate(first, 'restored-version');
  const attempt = { commit: first.pkg.commit, digest: first.pkg.digest, previous: { commit: next.pkg.commit, digest: next.pkg.digest } };
  const judged = judge({ pkg: first.pkg, attempt, version: 'restored-version', before: input.destination, seen: await host.see(next) });
  assert.equal(judged.outcome, 'verified'); assert.deepEqual(transfer(first.pkg, host.held()).upload, []);
});

test('a rollback is refused across files, storage, migrations and save formats', async () => {
  const editTarget = edit => input => { input.target = { ...input.target, package: copy(input.target.package) }; edit(input.target.package); };
  for (const [name, change, problem] of [
    ['files', input => { input.held = input.held.filter(d => d !== input.target.package.site.files['index.html'].sha256); }, /no longer has: index\.html/],
    ['version', input => { input.versions = ['new-version']; }, /no longer has that version/],
    ['schema', editTarget(pkg => { pkg.games[0].saveSchema = 4; }), /cannot load the saves in emerald-1: another saveSchema/],
    ['layout', editTarget(pkg => { pkg.games[1].saveLayoutSha256 = 'x'; }), /another saveLayoutSha256/],
    ['slot of another game', editTarget(pkg => { pkg.games[0].id = 'x'; }), /belongs to another game/],
    ['unknown format', input => { input.live = copy(input.live); delete input.live.games[0].saveSchema; }, /cannot load/],
    ['migrations', editTarget(pkg => { pkg.service.settings.migrations = []; }), /setting migrations of the service differs/],
    ['storage', editTarget(pkg => { pkg.service.settings.durable_objects.bindings[0].class_name = 'Other'; }), /setting durable_objects of the service differs/],
    ['a removed store', editTarget(pkg => { pkg.service.settings.kv_namespaces = [{ binding: 'OLD' }]; }), /live setting kv_namespaces is unknown/],
    ['unknown storage', input => { input.live = copy(input.live); delete input.live.service.settings.durable_objects; }, /live setting durable_objects is unknown/],
    ['unsealed', input => { input.target = { version: 'old-version', package: null }; }, /no sealed package/],
    ['same package', input => { input.target = { version: 'new-version', package: input.live }; }, /already live/],
    ['moved on', input => { input.destination = { ...input.destination, digest: null }; }, /not the package to go back from/],
  ]) {
    const { result } = await rollback({}, change);
    assert.equal(result.ready, false, name); assert.equal(result.plan, null, name); assert.match(result.problems.join('\n'), problem, name);
  }
});

test('a rollback that puts saves out of reach says so in the approved plan', async () => {
  const { result } = await rollback({ slots: { emerald: 'emerald-2' } });
  assert.equal(result.ready, true); assert.match(result.consequences.join(), /emerald: saves in emerald-2 stay stored/);
  assert.deepEqual(result.plan.consequences, result.consequences);
});

test('the site reader goes past caches and tells a missing file from a failure', async t => {
  const asked = [], server = createServer((request, response) => {
    asked.push(request.url);
    const { pathname } = new URL(request.url, 'http://x');
    if (pathname === '/broken') return response.writeHead(503).end('error page');
    if (pathname === '/moved') return response.writeHead(302, { Location: '/' }).end();
    response.writeHead(pathname === '/' ? 200 : 404).end(pathname === '/' ? 'page' : 'nothing');
  });
  await new Promise(done => server.listen(0, '127.0.0.1', done));
  t.after(() => server.close());
  const read = siteReader('http://127.0.0.1:' + server.address().port + '/');
  assert.equal((await read('index.html')).toString(), 'page'); await read('index.html');
  assert.equal(await read('absent.js'), null);
  await assert.rejects(read('broken'), /answered 503/); await assert.rejects(read('moved'));
  assert.equal(new Set(asked).size, asked.length);
});
