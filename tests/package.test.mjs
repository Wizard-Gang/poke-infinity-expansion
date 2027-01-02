// The release package and its report, with a made-up package. No game build, service or network is needed.
import assert from 'node:assert/strict';
import { chmodSync, existsSync, mkdirSync, mkdtempSync, readFileSync, readdirSync, rmSync, statSync, symlinkSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { delimiter, join } from 'node:path';
import { test } from 'node:test';
import { gzipSync } from 'node:zlib';
import { checkPackage, requiredChecks } from '../tools/release/check-package.mjs';
import { checkBuild, digest, packageDigest, sealPackage, servedFiles, serviceSettings, verifyPackage } from '../tools/release/package.mjs';
import { generatedFiles, listSite, measureGenerated } from '../tools/site/files.mjs';
import { fetchPackage } from '../tools/release/fetch-package.mjs';
import { buildReport, freeLimits, planFiles, summary } from '../tools/release/report.mjs';

const { targets } = JSON.parse(readFileSync('docs/contracts/targets.json', 'utf8'));
const commit = 'a'.repeat(40), catalogs = { emerald: 'c'.repeat(64) };
const json = file => JSON.parse(readFileSync(file, 'utf8'));

function game(name, text = name) {
  const target = targets[name], rom = Buffer.from(text.repeat(500)), hash = digest(rom.toString());
  const { saveId, saveSchema, saveLayoutSha256 } = target;
  return { rom, info: { id: target.game, title: name, saveId, saveSchema, saveLayoutSha256, revision: commit, hash, size: rom.length, save: { block: 1 },
    manifest: { target: name, romSha256: hash, saveSchema, saveLayoutSha256 } } };
}
// `edit` changes the made-up site before it is sealed.
function makeSite(t, edit = () => {}, texts = {}) {
  const base = mkdtempSync(join(tmpdir(), 'package-')), dist = join(base, 'dist');
  t.after(() => {
    unlock(base);
    rmSync(base, { recursive: true, force: true });
  });
  mkdirSync(dist);
  const emerald = game('emerald', texts.emerald), others = Object.keys(targets).slice(1).map(name => game(name, texts[name]));
  const saveProfiles = Object.fromEntries(Object.values(targets).map(({ saveId, saveSchema, saveLayoutSha256 }) => [saveId, { schema: { value: saveSchema }, layouts: [saveLayoutSha256] }]));
  const build = { ...emerald.info, code: commit, saveProfiles, others: others.map(({ info }) => ({ ...info, file: info.id + '.gz' })) };
  const files = { '_headers': texts.headers ?? 'headers', 'index.html': texts.page ?? 'page', 'game.gz': gzipSync(emerald.rom), 'pokeemerald-host.manifest.json': JSON.stringify(build.manifest),
    ...Object.fromEntries(others.flatMap(({ rom, info }) => [[info.id + '.gz', gzipSync(rom)], [info.id + '.manifest.json', JSON.stringify(info.manifest)]])) };
  edit(build, files);
  for (const [name, bytes] of Object.entries({ ...files, 'build.json': JSON.stringify(build) })) writeFileSync(join(dist, name), bytes);
  return { base, dist, out: join(base, 'packages') };
}
function unlock(dir) {
  chmodSync(dir, 0o700);
  for (const entry of readdirSync(dir, { withFileTypes: true })) {
    if (entry.isDirectory()) unlock(join(dir, entry.name));
    else if (entry.isFile()) chmodSync(join(dir, entry.name), 0o600);
  }
}
const bundle = site => 'const build = ' + readFileSync(join(site, 'build.json'), 'utf8');
const seal = (t, edit, texts) => {
  const { dist, out } = makeSite(t, edit, texts);
  return sealPackage({ dist, out, commit, catalogs, bundle, settings: { compatibility_date: '2026-09-01' } });
};
const passing = ({ digest }) => ({ digest, checks: requiredChecks.map(name => ({ name, passed: 2, total: 2 })), omissions: [{ name: 'phones', reason: 'by hand' }] });
const buildOf = dir => json(join(dir, 'site/build.json'));
function destinationOf({ dir, manifest }, change = {}) {
  return { format: 1, address: 'https://example.test', version: 'v1', commit: manifest.commit, digest: manifest.digest, build: buildOf(dir),
    site: { files: manifest.site.files }, service: { sha256: manifest.service.sha256 }, confirmed: Object.keys(servedFiles(manifest.site.files)),
    usage: { dailyRequests: { used: 10 }, storedAccountBytes: { used: 10 } }, ...change };
}
const report = ({ dir, manifest }, destination, checks = passing(manifest)) => buildReport({ manifest, build: buildOf(dir), checks, destination, now: new Date(0) });

test('a package holds every game and gets the same digest each time', async t => {
  const one = await seal(t), two = await seal(t);
  assert.equal(one.manifest.digest, two.manifest.digest);
  assert.notEqual((await seal(t, undefined, { page: 'other' })).manifest.digest, one.manifest.digest);
  assert.deepEqual(one.manifest.games.map(({ id, main, file, saveId }) => [id, main, file, saveId]),
    [['emerald', true, 'game.gz', 'emerald-v8'], ['gen1-frlg', false, 'gen1-frlg.gz', 'gen1-frlg-v3'], ['gen2-hgss', false, 'gen2-hgss.gz', 'gen2-hgss-v1']]);
  assert.deepEqual(verifyPackage(one.dir), one.manifest);
  assert.equal(statSync(join(one.dir, 'site/game.gz')).mode & 0o777, 0o400);
  assert.equal(statSync(one.dir).mode & 0o777, 0o500);
});

test('a changed service setting changes the digest, and no setting names a live service', async t => {
  const { dist, out } = makeSite(t), options = { dist, out, commit, catalogs, bundle };
  const [a, b] = [await sealPackage({ ...options, settings: { flag: 1 } }), await sealPackage({ ...options, settings: { flag: 2 } })];
  assert.notEqual(a.manifest.digest, b.manifest.digest);
  const settings = serviceSettings();
  assert.deepEqual(Object.keys(settings).sort(), ['assets', 'compatibility_date', 'compatibility_flags', 'durable_objects', 'migrations', 'ratelimits']);
  assert.equal(settings.assets.directory, undefined);
});

const wrong = [
  ['a missing game', build => { build.others.shift(); delete build.saveProfiles['gen1-frlg-v3']; }, /Expected firered once/],
  ['the last game missing', build => { build.others.pop(); delete build.saveProfiles['gen2-hgss-v1']; }, /Expected heartgold once/],
  ['an extra game', build => { build.others.push({ ...build.others[0], id: 'other', saveId: 'other' }); }, /Unsupported game other/],
  ['a game twice', build => { build.others.push(build.others[0]); }, /Expected firered once/],
  ['a shared slot', build => { build.others[0].saveId = build.saveId; }, /share a save slot/],
  ['a wrong slot', build => { build.saveId = 'emerald-v5'; }, /saveId is emerald-v5/],
  ['an unknown schema', build => { build.saveSchema = 8; }, /saveSchema is 8/],
  ['a wrong layout', build => { build.others[0].saveLayoutSha256 = '0'.repeat(64); }, /saveLayoutSha256/],
  ['a profile that refuses its own saves', build => { build.saveProfiles['emerald-v8'].layouts = []; }, /refuses its own saves/],
  ['a profile for another slot', build => { build.saveProfiles.other = {}; }, /do not match the games/],
  ['a changed game', (build, files) => { files['gen1-frlg.gz'] = gzipSync('other'); }, /gen1-frlg: the download is not the game/],
  ['a missing game file', (build, files) => { delete files['gen1-frlg.gz']; }, /gen1-frlg: the download is not the game/],
  ['the first game served for the second', build => { build.others[0].file = 'game.gz'; }, /share a download/],
  ['a manifest of another build', (build, files) => { files['gen1-frlg.manifest.json'] = files['pokeemerald-host.manifest.json']; }, /manifest belongs to another build/],
  ['a missing manifest', (build, files) => { delete files['gen1-frlg.manifest.json']; }, /manifest is missing/],
  ['another commit', build => { build.code = 'b'.repeat(40); }, /not from commit/],
  ['uncommitted changes', build => { build.code += '+dirty'; }, /not from commit/],
  ['the other game first', build => {
    const { others: [red, ...rest], code, saveProfiles, ...emerald } = build;
    for (const key of Object.keys(build)) delete build[key];
    Object.assign(build, red, { code, saveProfiles, others: [emerald, ...rest] });
  }, /The first game is gen1-frlg/],
];
for (const [name, edit, message] of wrong)
  test('no package is sealed with ' + name, async t => {
    const { dist, out } = makeSite(t, edit);
    await assert.rejects(sealPackage({ dist, out, commit, catalogs, bundle, settings: {} }), message);
    assert.deepEqual(existsSync(out) ? readdirSync(out) : [], []);
  });

test('a build that changed after it was recorded is refused, generated world data included', t => {
  const { base } = makeSite(t);
  mkdirSync(join(base, 'npc'));
  for (const name of generatedFiles) writeFileSync(join(base, name), '{}');
  const built = { site: listSite(join(base, 'dist')), generated: measureGenerated(base) };
  checkBuild(base, built);
  for (const name of generatedFiles) {
    writeFileSync(join(base, name), '{"extra":1}');
    assert.throws(() => checkBuild(base, built), /generated world data changed/, name);
    rmSync(join(base, name));
    assert.throws(() => checkBuild(base, built), /generated world data changed/, name);
    writeFileSync(join(base, name), '{}');
  }
  checkBuild(base, built);
  // A record from before these files were measured proves nothing about them.
  assert.throws(() => checkBuild(base, { site: built.site }), /generated world data changed/);
  writeFileSync(join(base, 'dist/index.html'), 'edited');
  assert.throws(() => checkBuild(base, built), /dist changed/);
});

test('no package is sealed with a service of another site or without its catalog', async t => {
  const { dist, out } = makeSite(t), options = { dist, out, commit, catalogs, bundle, settings: {} };
  await assert.rejects(sealPackage({ ...options, bundle: () => 'other' }), /bundled for another site/);
  await assert.rejects(sealPackage({ ...options, catalogs: {} }), /catalog does not match/);
  symlinkSync('/etc/hostname', join(dist, 'link'));
  await assert.rejects(sealPackage(options), /Not a plain file: link/);
});

test('a package that changed after sealing is refused', async t => {
  const changes = [
    dir => writeFileSync(join(dir, 'site/index.html'), 'edited'),
    dir => writeFileSync(join(dir, 'site/extra.js'), 'extra'),
    dir => rmSync(join(dir, 'site/index.html')),
    dir => writeFileSync(join(dir, 'service/server.js'), readFileSync(join(dir, 'service/server.js')) + '\n'),
    dir => writeFileSync(join(dir, 'service/other.js'), ''),
    dir => writeFileSync(join(dir, 'note.txt'), ''),
    dir => symlinkSync('index.html', join(dir, 'site/link')),
    dir => {
      const manifest = json(join(dir, 'package.json'));
      manifest.service.settings.compatibility_date = '2020-01-01';
      writeFileSync(join(dir, 'package.json'), JSON.stringify(manifest));
    },
  ];
  for (const change of changes) {
    const { dir } = await seal(t);
    unlock(dir);
    verifyPackage(dir);
    change(dir);
    assert.throws(() => verifyPackage(dir), Error, String(change));
  }
});

test('an identical package sends nothing', async t => {
  const pack = await seal(t), result = report(pack, destinationOf(pack));
  assert.deepEqual([result.plan.upload, result.plan.remove, result.plan.service, result.plan.bytes], [[], [], 'reuse', 0]);
  assert.deepEqual(result.games, { changed: [], reused: ['emerald', 'gen1-frlg', 'gen2-hgss'] });
  assert.deepEqual(result.saves.map(({ effect }) => effect), ['current', 'current', 'current']);
  assert.deepEqual([result.problems, result.warnings, result.ready], [[], [], true]);
  assert.deepEqual(result.rollback, { version: 'v1', commit, digest: pack.manifest.digest });
});

test('one changed game sends that game and leaves the others', async t => {
  const live = await seal(t), next = await seal(t, undefined, { firered: 'newer' }), result = report(next, destinationOf(live));
  assert.deepEqual(result.plan.upload, ['build.json', 'gen1-frlg.gz', 'gen1-frlg.manifest.json']);
  assert.deepEqual(result.games, { changed: ['gen1-frlg'], reused: ['emerald', 'gen2-hgss'] });
  assert.equal(result.plan.service, 'upload');
  const sizes = result.plan.upload.reduce((sum, name) => sum + next.manifest.site.files[name].bytes, next.manifest.service.files['server.js'].bytes);
  assert.equal(result.plan.bytes, sizes);
  assert.equal(result.saves.find(({ id }) => id === 'gen1-frlg').effect, 'compatible');
});

test('only confirmed files are reused, and another extension is another file', async t => {
  const pack = await seal(t), { manifest } = pack, confirmed = ['index.html'];
  assert.deepEqual(planFiles(manifest, destinationOf(pack, { confirmed })).reuse, confirmed);
  assert.deepEqual(planFiles(manifest, destinationOf(pack, { confirmed: undefined })).reuse, []);
  const page = manifest.site.files['index.html'];
  const elsewhere = files => planFiles(manifest, destinationOf(pack, { site: { files }, confirmed: Object.keys(files) }));
  assert.deepEqual([elsewhere({ 'old.html': page }).reuse, elsewhere({ 'old.html': page }).remove], [['index.html'], ['old.html']]);
  assert.deepEqual(elsewhere({ 'old.txt': page }).reuse, []);
});

test('headers belong to the version settings and are never a sent file', async t => {
  const live = await seal(t), next = await seal(t, undefined, { headers: 'other' }), { plan } = report(next, destinationOf(live));
  assert.notEqual(next.manifest.service.sha256, live.manifest.service.sha256);
  assert.deepEqual([plan.upload, plan.service, plan.bytes], [[], 'upload', next.manifest.service.files['server.js'].bytes]);
  assert(![...plan.reuse, ...plan.remove].includes('_headers'));
});

test('a known file under a new name, or a removed one, still needs a new version', async t => {
  const pack = await seal(t), files = pack.manifest.site.files, { 'index.html': page, ...rest } = files;
  const plan = site => planFiles(pack.manifest, destinationOf(pack, { site: { files: site }, confirmed: Object.keys(site) }));
  assert.deepEqual([plan({ ...files, 'old.html': page }).remove, plan({ ...files, 'old.html': page }).service], [['old.html'], 'upload']);
  // The old name now holds other bytes, and the wanted bytes exist under another name.
  const moved = plan({ ...rest, 'index.html': files['game.gz'], 'game.html': page });
  assert.deepEqual([moved.upload, moved.service], [[], 'upload']);
});

test('the package digest follows from package.json alone', async t => {
  const { manifest } = await seal(t);
  assert.equal(packageDigest(manifest), manifest.digest);
  const changed = structuredClone(manifest);
  changed.site.files['index.html'].sha256 = '0'.repeat(64);
  assert.notEqual(packageDigest(changed), manifest.digest);
  // A digest copied from elsewhere in the file is never trusted.
  assert.equal(packageDigest({ ...manifest, service: { ...manifest.service, sha256: 'x' }, site: { ...manifest.site, sha256: 'x' } }), manifest.digest);
});

test('the plan digest changes with the destination, its version and the package', async t => {
  const pack = await seal(t), other = await seal(t, undefined, { page: 'other' });
  const plans = [report(pack, destinationOf(pack)), report(pack, destinationOf(pack, { version: 'v2' })),
    report(pack, destinationOf(pack, { address: 'https://other.test' })), report(other, destinationOf(pack))].map(({ plan }) => plan.sha256);
  assert.equal(new Set(plans).size, 4);
  assert.equal(report(pack, destinationOf(pack)).plan.sha256, plans[0]);
});

test('a fresh start is named before approval, and saves that cannot load block it', async t => {
  const pack = await seal(t), { others, ...emerald } = buildOf(pack.dir);
  const old = destinationOf(pack, { digest: null, build: { ...emerald, saveId: 'emerald-v5', saveSchema: 4 } }), result = report(pack, old);
  assert.deepEqual(result.saves, [{ id: 'emerald', from: 'emerald-v5', to: 'emerald-v8', effect: 'fresh' }, { id: 'gen1-frlg', from: null, to: 'gen1-frlg-v3', effect: 'new' },
    { id: 'gen2-hgss', from: null, to: 'gen2-hgss-v1', effect: 'new' }]);
  assert(result.warnings.some(text => /Every emerald trainer starts a new game/.test(text)));
  assert.equal(result.ready, true);
  const blocked = live => report(pack, destinationOf(pack, { build: live })).problems.join();
  assert.match(blocked({ ...emerald, saveSchema: 4 }), /schema/);
  assert.match(blocked({ ...emerald, others: [...others, { id: 'third', saveId: 'third' }] }), /also has third/);
});

test('missing, failed or foreign checks and an unknown destination are never ready', async t => {
  const pack = await seal(t), live = destinationOf(pack), good = passing(pack.manifest);
  const problems = (destination, checks) => {
    const result = report(pack, destination, checks);
    assert.equal(result.ready, false);
    return result.problems.join();
  };
  assert.match(problems(live, null), /not checked/);
  assert.match(problems(live, { ...good, digest: 'other' }), /another package/);
  assert.match(problems(live, { ...good, checks: good.checks.slice(1) }), /not run/);
  assert.match(problems(live, { ...good, checks: good.checks.map(check => ({ ...check, passed: 1 })) }), /1 of 2 passed/);
  assert.match(problems(live, { ...good, checks: good.checks.map(check => ({ ...check, passed: 0, total: 0 })) }), /0 of 0/);
  assert.match(problems(null), /No destination/);
  assert.match(problems({ ...live, version: null }), /live version is unknown/);
  assert.match(problems({ ...live, build: null }), /live games/);
  assert.match(problems({ ...live, commit: 'b'.repeat(40) }), /disagree/);
});

test('unknown usage is a warning and too much usage blocks', async t => {
  const pack = await seal(t), usage = given => report(pack, destinationOf(pack, { usage: given }));
  const unknown = usage(undefined);
  assert.deepEqual(unknown.usage.filter(({ state }) => state === 'unknown').map(({ name }) => name), ['dailyRequests', 'storedAccountBytes']);
  assert.deepEqual([unknown.warnings.length, unknown.ready], [2, true]);
  const full = { dailyRequests: { used: freeLimits.dailyRequests }, storedAccountBytes: { used: 0 } };
  assert.match(usage(full).problems.join(), /Over the allowance: dailyRequests/);
  assert.equal(usage({ ...full, dailyRequests: { used: freeLimits.dailyRequests, limit: 1e7 } }).ready, true);
  assert.match(usage({ siteFiles: { limit: 2 } }).problems.join(), /siteFiles/);
});

test('a check counts only when it ends well, on the package that was measured', async t => {
  const { dir, manifest } = await seal(t), quiet = { say() {} };
  const good = args => ({ status: 0, stdout: args.includes('cartridges') ? 'An agent console went straight to Emerald.' : '# tests 2\n# pass 2\n' });
  const totals = runCheck => checkPackage(dir, { ...quiet, runCheck }).checks.map(({ passed, total }) => passed + '/' + total);
  assert.deepEqual(totals(good), ['2/2', '1/1']);
  assert.deepEqual(totals(args => ({ ...good(args), status: 1 })), ['0/2', '0/1']);
  assert.deepEqual(totals(() => ({ status: 0, stdout: '# tests 1\n# pass 1\n' })), ['0/2', '0/1']);
  assert.deepEqual(totals(() => ({ status: null, stdout: null, error: Error('timeout') })), ['0/2', '0/1']);
  let turn = 0;
  assert.throws(() => checkPackage(dir, { ...quiet, runCheck: good, verify: () => ({ ...manifest, digest: String(turn++) }) }), /changed during/);
});

test('the summary names the plan, the saves and every open point', async t => {
  const pack = await seal(t), text = summary(report(pack, null));
  for (const part of [pack.manifest.digest, 'Not checked', 'phones', 'No destination was given', 'cannot be approved']) assert(text.includes(part), part);
});

test('a package leaves the container complete, read-only and with its checks, or not at all', async t => {
  const { dir, manifest } = await seal(t), base = mkdtempSync(join(tmpdir(), 'fetch-')), path = process.env.PATH;
  t.after(() => {
    process.env.PATH = path;
    unlock(base);
    rmSync(base, { recursive: true, force: true });
  });
  writeFileSync(dir + '.checks.json', JSON.stringify(passing(manifest)));
  // Stands in for `docker cp <container>:<path> -`, which writes a tar archive.
  const docker = after => writeFileSync(join(base, 'docker'), '#!/bin/sh\nset -e\n[ "$3" = cp ] && [ "$5" = - ]\np=${4#box:}\n' +
    'PATH=${PATH#*:} tar -cf - -C "$(dirname "$p")" "$(basename "$p")"' + after + '\n', { mode: 0o755 });
  process.env.PATH = base + delimiter + path;
  const out = join(base, 'packages'), fetch = (source = 'box:' + dir) => fetchPackage(source, { out });
  const refused = async (message, source) => {
    await assert.rejects(fetch(source), message);
    assert.deepEqual(readdirSync(out), []);
  };
  mkdirSync(out);
  docker('');
  await refused(/Name the container/, dir);
  await refused(/Name the container/, 'box:/tmp/other');
  await refused(/failed/, 'box:/missing/' + manifest.digest);
  docker(' | head -c 3000');
  await refused(/tar failed|changed after|ENOENT/);
  docker('; exit 1');
  await refused(/docker cp failed/);
  // tar stops while the container still sends, as on a full disk. The copy must end, not wait for ever.
  docker('; head -c 5000000 /dev/zero');
  writeFileSync(join(base, 'tar'), '#!/bin/sh\nexit 1\n', { mode: 0o755 });
  await refused(/failed/);
  rmSync(join(base, 'tar'));
  docker('');
  // A copy that could still be changed, and one with another byte.
  const page = join(dir, 'site/index.html');
  chmodSync(page, 0o600);
  await refused(/not read-only/);
  writeFileSync(page, 'pagf');
  chmodSync(page, 0o400);
  await refused(/changed after it was sealed/);
  chmodSync(page, 0o600);
  writeFileSync(page, 'page');
  chmodSync(page, 0o400);

  const copy = await fetch();
  assert.equal(copy.manifest.digest, manifest.digest);
  assert.deepEqual(readdirSync(out).sort(), [manifest.digest, manifest.digest + '.checks.json']);
  assert.equal(statSync(copy.dir).mode & 0o777, 0o500);
  assert.equal(statSync(join(copy.dir, 'site')).mode & 0o777, 0o500);
  assert.equal(statSync(join(copy.dir, 'site/game.gz')).mode & 0o777, 0o400);
  assert.deepEqual(json(copy.dir + '.checks.json'), passing(manifest));
  await assert.rejects(fetch(), /a copy already/);
  assert.deepEqual(verifyPackage(copy.dir), manifest);
});
