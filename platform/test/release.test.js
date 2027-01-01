import { test } from 'node:test';
import assert from 'node:assert/strict';
import { execFileSync, spawnSync } from 'node:child_process';
import { mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { onlinePlayers } from '../scripts/release.js';
import { releasePlan, releasePlans } from '../scripts/release-plan.js';
import { releaseProfiles } from '../scripts/candidate.js';
import { buildKey } from '../scripts/game.js';
import { sha256 } from '../scripts/host-input.js';
import { localConfig } from '../scripts/wrangler-config.js';

test('release admission ignores World NPCs but still blocks every human seat', () => {
  const roster = { id: 'probe', players: [{ id: 'probe' }, { id: 'runner', agent: true }] };
  assert.equal(onlinePlayers(roster), 0);
  roster.players.push({ id: 'sparring', agent: false, npc: true });
  assert.equal(onlinePlayers(roster), 0);
  roster.players.push({ id: 'trainer', agent: false, npc: false });
  assert.equal(onlinePlayers(roster), 1);
  roster.players.push({ id: 'unknown' });
  assert.equal(onlinePlayers(roster), 2);
});

test('a new save ID starts everyone afresh, and under the same ID old saves must still load', () => {
  const live = { hash: 'a', code: 'b', saveId: 'emerald-v3', save: { gSaveblock3: 1268, gPokemonStorage: 34876 } };
  const built = { ...live, saveSchema: 0 };
  assert.equal(releasePlan(live, built), 'current');
  assert.equal(releasePlan(live, { ...built, hash: 'c' }), 'compatible');
  assert.equal(releasePlan(live, { ...built, code: 'd' }), 'compatible');
  assert.equal(releasePlan(live, { ...built, saveId: 'emerald-v5', saveSchema: 4, save: { gSaveblock3: 1412 } }), 'fresh');
  assert.throws(() => releasePlan(live, { ...built, saveId: undefined }), /namespace/);
  for (const hash of ['a', 'c']) {
    assert.throws(() => releasePlan(live, { ...built, hash, saveSchema: 1 }), /schema/);
    assert.throws(() => releasePlan(live, { ...built, hash, save: { ...live.save, gSaveblock3: 1269 } }), /size/);
  }
  assert.throws(() => releasePlan({ ...live, save: undefined }, { ...built, hash: 'c' }), /signature/);
});

test('a release plans each cartridge, and never takes one off the site', () => {
  const emerald = { id: 'emerald', saveId: 'emerald-v5', hash: 'a', save: {}, code: '1' };
  const red = { id: 'gen1-frlg', saveId: 'gen1-frlg', hash: 'b', save: {}, saveSchema: 0 };
  const plans = (live, built) => releasePlans(live, built).map(([{ id }, plan]) => [id, plan]);
  assert.deepEqual(plans(emerald, { ...emerald, saveId: 'emerald-v6', others: [red] }), [['emerald', 'fresh'], ['gen1-frlg', 'new']]);
  const both = { ...emerald, others: [red] };
  assert.deepEqual(plans(both, both), [['emerald', 'current'], ['gen1-frlg', 'current']]);
  assert.deepEqual(plans(both, { ...both, others: [{ ...red, hash: 'c' }] }), [['emerald', 'current'], ['gen1-frlg', 'compatible']]);
  assert.throws(() => plans(both, { ...both, others: [{ ...red, saveSchema: 1 }] }), /schema/);
  assert.throws(() => plans(both, emerald), /gen1-frlg/);
});

test('the platform check refuses all arguments and has no publish command', () => {
  assert.equal(JSON.parse(readFileSync('package.json')).scripts.release, undefined);
  for (const args of [['--publish'], ['a'.repeat(40)], ['--publish', '--yes']]) {
    const { status, stderr } = spawnSync(process.execPath, ['scripts/release.js', ...args], { encoding: 'utf8' });
    assert.equal(status, 1);
    assert.match(stderr, /Platform publishing is retired/);
  }
});

test('the default settings name no live service, address or account', () => {
  const live = JSON.parse(readFileSync('live.json')), local = localConfig();
  assert.notEqual(local.name, live.name);
  assert.equal(new URL(local.vars.APP_ORIGIN).hostname, 'localhost');
  for (const key of ['account_id', 'route', 'routes', 'env']) assert.ok(!Object.hasOwn(local, key), key);
  assert.equal(local.workers_dev, false);
  assert.equal(local.preview_urls, false);
  assert.ok(!readFileSync('wrangler.jsonc', 'utf8').includes(live.routes[0].pattern));
});

test('the live service keeps its name and route', () => {
  const live = JSON.parse(readFileSync('live.json'));
  // Accounts and saves belong to this name and these classes.
  assert.equal(live.name, 'pokeemerald-deploy');
  assert.deepEqual(live.routes, [{ pattern: 'wizardgang.ai', custom_domain: true }]);
});

test('a candidate needs a known pin and the pinned files', t => {
  const root = mkdtempSync(join(tmpdir(), 'wg-candidate-'));
  t.after(() => rmSync(root, { recursive: true, force: true }));
  const revision = 'c'.repeat(40), dir = join(root, '.runs/handoffs', revision);
  const fixtures = join(root, 'test/fixtures/host-v1');
  mkdirSync(dir, { recursive: true });
  mkdirSync(fixtures, { recursive: true });
  const manifest = JSON.stringify({ revision }, null, 2);
  const files = { 'pokeemerald-host.gba': 'rom', 'pokeemerald-host.manifest.json': manifest };
  const measured = Object.fromEntries(Object.entries(files).map(([name, text]) => [name, { bytes: text.length, sha256: sha256(text) }]));
  files['pokeemerald-host.stage.json'] = JSON.stringify({ key: { ...buildKey('pokeemerald-host', revision), compilerBuild: 'test' }, files: measured });
  for (const [name, text] of Object.entries(files)) writeFileSync(join(dir, name), text, { mode: 0o400 });
  const pin = { revision, romSha256: sha256('rom'), manifestSha256: sha256(manifest), assets: {} };
  const script = new URL('../scripts/candidate.js', import.meta.url);
  const load = (change = {}, handoff = 'sample', at = revision) => {
    writeFileSync(join(fixtures, 'builds.json'), JSON.stringify({ sample: { ...pin, ...change } }));
    execFileSync(process.execPath, ['--input-type=module', '-e',
      `import { candidate } from '${script}'; await candidate(${JSON.stringify({ handoff })}, '${at}')`], { cwd: root, stdio: 'pipe' });
  };
  assert.throws(() => load({}, 'sample', 'd'.repeat(40)), /Nothing is staged/);
  assert.throws(() => load({}, 'other'), /Unknown candidate pin/);
  assert.throws(() => load({ romSha256: sha256('other') }), /gba SHA-256/);
  assert.throws(() => load({ manifestSha256: sha256('[]') }), /manifest.json SHA-256/);
});

test('each release cartridge is built here, and no build input names another repository', () => {
  for (const file of releaseProfiles) {
    const profile = JSON.parse(readFileSync(file));
    assert.ok(buildKey(profile.artifact, 'c'.repeat(40)).flags.includes('HOST=1'));
    for (const key of ['fork', 'revision']) assert.ok(!Object.hasOwn(profile, key), key);
  }
  for (const name of ['game', 'stage', 'build', 'pin', 'release', 'candidate', 'host-input'])
    assert.doesNotMatch(readFileSync('scripts/' + name + '.js', 'utf8'), /https:\/\/github|git@/, name);
});
