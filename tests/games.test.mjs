import { test } from 'node:test';
import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import { mkdtempSync, readFileSync, readdirSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { make } from '../platform/scripts/game.js';
import { checkTargetNames, checkTargets, readRegistrations, compare, readContract, runTests, testCounts, usedBytes } from '../tools/checks/games.mjs';
import { groups } from '../tools/checks/services.mjs';

const MiB = 2 ** 20;
const contract = {
  interface: { major: 1, minor: 0, layoutSha256: 'aa' },
  size: { warnBytes: 30 * MiB, rejectBytes: 31 * MiB },
  targets: {
    one: { capabilities: 7, catalog: '1.0', saveSchema: 5, saveLayoutSha256: 'bb', tests: ['Host'] },
    two: { capabilities: 7, catalog: null, saveSchema: 5, saveLayoutSha256: 'cc', tests: ['Host'] },
  },
};
function built(manifest = {}, catalog = { catalog: { major: 1, minor: 0 }, saveSchema: 5 }) {
  const rom = Buffer.alloc(64, 0xff);
  rom.fill(1, 0, 40);
  return { rom, catalog, manifest: { target: 'one', major: 1, minor: 0, layoutSha256: 'aa', capabilities: 7, saveSchema: 5,
    saveLayoutSha256: 'bb', romBytes: 40, ...manifest } };
}
const log = (...lines) => 'make: noise\n\n' + lines.map(line => '- Tests ' + line + '\n').join('') + '\n';
const good = log('\x1b[32mPASSED\x1b[0m:          12', '\x1b[34mTOTAL\x1b[0m:           12');

test('a missing, unknown or repeated target blocks the check', () => {
  checkTargetNames(contract, ['two', 'one']);
  assert.throws(() => checkTargetNames(contract, ['one']), /does not ship two/);
  assert.throws(() => checkTargetNames(contract, ['one', 'two', 'three']), /No contract for three/);
  assert.throws(() => checkTargetNames(contract, ['one', 'two', 'two']), /twice/);
  assert.throws(() => checkTargetNames({ targets: {} }, []), /names no target/);
});

test('a game that matches its contract passes, with or without a catalog', () => {
  assert.deepEqual(compare('one', contract, built()), { problems: [], warnings: [], used: 40 });
  assert.deepEqual(compare('two', contract, built({ target: 'two', saveLayoutSha256: 'cc' }, null)).problems, []);
});

test('each incompatible interface, catalog, schema or layout field blocks the game', () => {
  for (const [field, value] of [['target', 'two'], ['major', 2], ['minor', 1], ['layoutSha256', 'ab'], ['capabilities', 3],
    ['saveSchema', 6], ['saveLayoutSha256', 'cc']])
    assert.equal(compare('one', contract, built({ [field]: value })).problems.length, 1, field);
  assert.equal(compare('one', contract, built({}, null)).problems.length, 1);
  assert.equal(compare('one', contract, built({}, { catalog: { major: 2, minor: 0 }, saveSchema: 5 })).problems.length, 1);
  assert.equal(compare('one', contract, built({}, { catalog: { major: 1, minor: 0 }, saveSchema: 4 })).problems.length, 1);
  assert.equal(compare('two', contract, built({ target: 'two', saveLayoutSha256: 'cc' })).problems.length, 1);
});

test('a ROM warns from 30 MiB and is rejected from 31 MiB', () => {
  const rom = Buffer.alloc(32 * MiB, 0xff);
  const at = romBytes => {
    const { problems, warnings } = compare('one', contract, { ...built({ romBytes }), rom });
    return [problems.length, warnings.length];
  };
  assert.deepEqual([30 * MiB - 1, 30 * MiB, 31 * MiB - 1, 31 * MiB, 32 * MiB].map(at), [[0, 0], [0, 1], [0, 1], [1, 0], [1, 0]]);
});

test('a manifest cannot report less than the ROM holds', () => {
  const { rom } = built();
  assert.equal(usedBytes(rom, 40), 40);
  for (const size of [39, 65, 40.5, undefined]) assert.throws(() => usedBytes(rom, size), /wrong ROM size/);
});

test('zero selected, failing and known failing native tests block the game', () => {
  assert.deepEqual(testCounts(good), { total: 12, passed: 12, ok: true });
  assert.deepEqual(runTests(['Host'], () => good), [{ filter: 'Host', total: 12, passed: 12, ok: true }]);
  assert.throws(() => runTests(['Host', 'Gone'], filter => filter === 'Host' ? good : '\nNo tests found.\n\n'), /^Error: No test matches Gone$/);
  assert.throws(() => runTests(['Host'], () => log('FAILED: 1', 'PASSED: 11', 'TOTAL: 12')), /11 of 12/);
  assert.throws(() => runTests(['Host'], () => log('KNOWN_FAILING: 1', 'PASSED: 11', 'TOTAL: 12')), /11 of 12/);
  assert.throws(() => runTests([], () => good), /selects no native tests/);
});

test("the caller's language does not reach make or change the order of the sources", t => {
  const dir = mkdtempSync(join(tmpdir(), 'language-')), before = { LANG: process.env.LANG, LC_ALL: process.env.LC_ALL };
  t.after(() => {
    rmSync(dir, { recursive: true });
    for (const [name, value] of Object.entries(before)) value === undefined ? delete process.env[name] : process.env[name] = value;
  });
  for (const file of ['agb_flash.c', 'agb_flash_1m.c', 'AgbRfu.c']) writeFileSync(join(dir, file), '');
  writeFileSync(join(dir, 'Makefile'), 'all:\n\t@echo "$(wildcard *.c) [$$LANG] [$$LC_ALL]"\n');
  for (const language of ['C', 'en_US.UTF-8']) {
    process.env.LANG = process.env.LC_ALL = language;
    make(dir, 'make.log');
    assert.equal(readFileSync(join(dir, 'build/make.log'), 'utf8').trim(), 'AgbRfu.c agb_flash.c agb_flash_1m.c [] [C]');
  }
});

test('the command refuses a target without a contract', () => {
  for (const args of [[], ['diamond'], ['toString'], ['emerald', 'firered']])
    assert.equal(spawnSync(process.execPath, ['tools/checks/games.mjs', ...args]).status, 1, args.join(' '));
});

// Each test file of a region belongs to the check of its game, so a new file can't be left out.
const storyTests = (region, more) => [...readdirSync('game/test').filter(file => file.startsWith(region + '_') && file.endsWith('.c')),
  ...more.map(name => name + '.c')].map(file => 'test/' + file);

const workflow = name => readFileSync('.github/workflows/' + name + '.yml', 'utf8');

test('every PR and main push runs a real games check without a game build', () => {
  const fast = workflow('games');
  assert.match(fast, /pull_request:\n    branches: \[main\]\n    types: \[opened, reopened, synchronize, ready_for_review\]/);
  assert.match(fast, /push:\n    branches: \[main\]/);
  assert.match(fast, /jobs:\n  games:\n    name: games\n/);
  assert.match(fast, /node --test --test-reporter=tap tests\/games.test.mjs tests\/contracts.test.mjs tests\/services.test.mjs/);
  assert.match(fast, /pipefail[\s\S]*# tests [\s\S]*# skipped 0/);
  assert.doesNotMatch(fast, /paths(-ignore)?:|if:|continue-on-error|matrix|linux-x64|npm (ci|run)|tools\/checks\/|unshare/);
});

test('only protected preparation checks out the selected game candidate for the full suite', () => {
  const release = workflow('release'), [prepare, receipt] = release.split('\n  receipt:\n');
  assert.match(prepare, /on:\n  workflow_dispatch:/);
  assert.match(prepare, /if: github.ref == 'refs\/heads\/main' && vars\.MIGRATION_READY == 'true'/);
  assert.doesNotMatch(prepare, /pull_request:|push:|schedule:|tools\/checks\/|npm /);
  assert.match(receipt, /needs: prepare\n    name: Frozen \$\{\{ needs.prepare.outputs.receipt \}\}/);
  assert.match(receipt, /permissions:\n      contents: read\n    runs-on:/);
  assert.match(receipt, /ref: \$\{\{ steps.candidate.outputs.sha \}\}\n          persist-credentials: false/);
  assert.match(receipt, /test "\$\(git rev-parse HEAD\)" = "\$CANDIDATE"/);
  assert.doesNotMatch(receipt, /github.sha|refs\/heads\/main|continue-on-error|upload-artifact|secrets\.|GITHUB_TOKEN|: write/);
  assert.match(receipt, /linux-x64\.sh[\s\S]*npm --prefix platform ci --ignore-scripts[\s\S]*node tools\/site\/build.mjs[\s\S]*node tools\/checks\/games.mjs[\s\S]*unshare --net[\s\S]*--no-new-privs[\s\S]*node tools\/checks\/services.mjs\s*'/);
  const live = readContract();
  const targets = [...receipt.matchAll(/^ +node tools\/checks\/games\.mjs (\w+)$/gm)].map(m => m[1]);
  assert.deepEqual(targets.sort(), Object.keys(live.targets).sort());
  assert.deepEqual([...groups].sort(), ['login', 'matches', 'service', 'slots']);
  const required = { emerald: ['Host', 'Plaza', 'Save', 'Avatar', 'Clock', 'Follower', 'Badge', 'TMs', 'Match call'], firered: ['Host', 'Save', 'Avatar', 'Clock', 'Follower', 'Badge', 'TMs', 'Match call'],
    heartgold: ['Host', 'Save', 'Avatar', 'Clock', 'Follower', 'Badge', 'TMs', 'Match call', ...storyTests('johto', ['apricorn_tree', 'mom_gifts', 'mom_savings', 'pokegear_clock'])] };
  assert.deepEqual(targets.sort(), Object.keys(required).sort());
  for (const [target, filters] of Object.entries(required)) {
    const configured = live.targets[target].tests;
    const check = names => assert.deepEqual([...names].sort(), [...filters].sort(), target);
    check(configured);
    for (const removed of filters) assert.throws(() => check(configured.filter(name => name !== removed)));
  }
});

test('read the frozen SHA from the receipt, reject malformed outputs and skip only a verified no-op', t => {
  const receipt = workflow('release').split('\n  receipt:\n')[1];
  const parse = receipt.match(/id: candidate[\s\S]*?run: \|\n([\s\S]+?)\n      - /)[1];
  const dir = mkdtempSync(join(tmpdir(), 'frozen-'));
  t.after(() => rmSync(dir, { recursive: true, force: true }));
  const out = join(dir, 'output'), sha = 'b'.repeat(40);
  const check = (value, expected) => {
    writeFileSync(out, '');
    const r = spawnSync('bash', ['-e', '-c', parse], { env: { PATH: process.env.PATH,
      GITHUB_SHA: 'a'.repeat(40), GITHUB_OUTPUT: out, RECEIPT: value }, encoding: 'utf8' });
    assert.equal(r.status === 0, Boolean(expected), r.stderr);
    assert.equal(readFileSync(out, 'utf8'), expected ?? '');
  };
  const fields = '5 ' + sha + ' ' + 'c'.repeat(64) + ' v1.2.3';
  check('prepare ' + fields, 'action=prepare\nsha=' + sha + '\n');
  check('prepare ' + fields.replace('v1.2.3', 'live-' + '0'.repeat(16)), 'action=prepare\nsha=' + sha + '\n');
  check('noop ' + fields, 'action=noop\nsha=' + sha + '\n');
  for (const number of ['9999', '10000', '99999']) check('prepare ' + fields.replace('5', number), 'action=prepare\nsha=' + sha + '\n');
  for (const number of ['0', '00005', '100000']) check('prepare ' + fields.replace('5', number));
  for (const invalid of ['', 'prepare', 'unknown ' + fields, 'prepare ' + fields + ' extra',
    'prepare ' + fields.replace(sha, 'main'), 'prepare ' + fields + '\naction=noop']) check(invalid);
  assert.deepEqual([...receipt.matchAll(/^ +if: (.+)$/gm)].map(m => m[1]),
    Array(2).fill("steps.candidate.outputs.action == 'prepare'"));
  assert.match(receipt, /test "\$SUITE" = success/);
});

test('the receipt refuses a missing, skipped, cancelled or failed candidate suite', () => {
  const receipt = workflow('release').split('\n  receipt:\n')[1];
  const guard = receipt.slice(receipt.lastIndexOf('run: |') + 'run: |'.length);
  for (const ACTION of ['prepare', 'noop', 'other']) {
    for (const SUITE of ['success', 'skipped', 'cancelled', 'failure', '']) {
      const r = spawnSync('bash', ['-e', '-c', guard], { env: { PATH: process.env.PATH, ACTION, SUITE } });
      assert.equal(r.status === 0, (ACTION === 'prepare' && SUITE === 'success') ||
        (ACTION === 'noop' && SUITE === 'skipped'), ACTION + '/' + SUITE);
    }
  }
});

test('the site selects every shipped game and a complete disposable registration', async () => {
  const { chooseCartridge } = await import('../platform/web/cartridges.js');
  const c = readContract(), r = readRegistrations('a'.repeat(40));
  const current = checkTargets(c, r);
  assert.deepEqual(current.shipped, ['emerald', 'firered', 'heartgold']);
  assert.deepEqual(current.notShipped, ['platinum']);
  const source = c.targets.firered;
  const target = c.targets.synthetic = { ...source, game: 'fixture', cartridge: 65535, saveId: 'fixture-slot' };
  const entry = structuredClone(r.release.find(item => item.key.target === 'firered'));
  r.pins.fixture = structuredClone(r.pins[entry.profile.handoff]);
  entry.file = 'fixture.json';
  Object.assign(entry.profile, { id: target.game, saveId: target.saveId, handoff: 'fixture', artifact: 'fixture-host',
    title: 'Fixture', world: 'Fixture' });
  Object.assign(entry.key, { target: 'synthetic', flags: ['HOST=1', 'BUILD=synthetic'] });
  r.engine.push('synthetic');
  r.release.push(entry);
  r.layouts.synthetic = structuredClone(r.layouts.firered);
  const slot = r.slots[target.saveId] = structuredClone(r.slots[source.saveId]);
  slot.cartridge.value = target.cartridge;
  assert.deepEqual(checkTargets(c, r).shipped, [...current.shipped, 'synthetic']);
  const [first, ...others] = r.release.map(item => item.profile);
  for (const { game, saveId } of Object.values(c.targets)) {
    let saved;
    const choice = await chooseCartridge({ build: { ...first, others },
      ui: { choice: async list => list.find(item => item.id === game).id },
      storage: { read: () => undefined, write: id => { saved = id; } } });
    assert.equal(saved, game);
    assert.equal(choice.saveId, saveId);
  }
});

test('preflight rejects incomplete or ambiguous registrations', () => {
  const registry = readRegistrations('a'.repeat(40));
  function reject(change, reason) {
    const c = readContract(), r = structuredClone(registry);
    change(c.targets, r, r.release[1]);
    assert.throws(() => checkTargets(c, r), reason);
  }
  for (const { key: { target } } of registry.release)
    reject((t, r) => r.release = r.release.filter(({ key }) => key.target !== target), new RegExp('does not ship ' + target));
  reject((t, r) => r.engine.push('firered'), /one engine/);
  reject((t, r) => r.host.capabilities ^= 1, /capabilities/);
  reject((t, r, e) => e.key.flags.pop(), /build flags/);
  reject((t, r, e) => e.file = r.release[0].file, /repeated file/);
  reject((t, r, e) => e.profile.world = '', /site profile/);
  reject((t, r, e) => delete r.pins[e.profile.handoff], /pin/);
  reject((t, r) => delete r.layouts.firered, /engine layout/);
  reject((t, r) => delete r.slots[t.firered.saveId], /incompatible slot/);
  reject((t, r) => r.slots.extra = r.slots[t.firered.saveId], /Unregistered/);
  for (const field of ['game', 'saveId', 'cartridge'])
    reject(t => t.firered[field] = t.emerald[field], /Duplicate/);
});
