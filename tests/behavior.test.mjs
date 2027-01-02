import { test } from 'node:test';
import assert from 'node:assert/strict';
import { compareBehavior } from '../tools/checks/behavior.mjs';
import { readContract, runTests } from '../tools/checks/games.mjs';

const revision = 'a'.repeat(40);
const attack = 'Sonic Boom deals fixed damage';
const pass = name => '[2] ' + name + ': \x1b[32mPASS\x1b[0m';
const raw = (name, prefix) => 'e08 RAW view-' + name + ' id=38 status=0 len=48 reply=' + prefix.padEnd(96, '0');

function fixture() {
  return new Map([
    [attack, pass(attack)],
    ['Host', [
      pass('Host teleport lands beside a tile the player could walk to, and nowhere else'),
      pass('Host field view is empty outside the field and in battle'),
      raw('outside', ''),
      raw('avatar', '17010000700040001020'),
      raw('avatar', '17020100530043001020'),
      raw('avatar', '17030200360046001020'),
      raw('avatar', '17040201190049001020'),
      raw('avatar', '17010300fcff4c001020'),
      raw('avatar', '17040701dfff4f001020'),
      pass("Host field view gives the avatar's drawn position, facing, frame and flip"),
      pass('Host battles act out each event between the trainers and clear the court at the end'),
    ].join('\r\n')],
    ['Avatar', pass('Avatar keeps every stylist choice through movement, battle and reload')],
    ['Clock', [
      pass('Clock profiles change at the exact minute and preserve night across midnight'),
      pass('Clock schedules coalesce missed days and Sundays without replay across slots'),
    ].join('\n')],
    ['Save', [
      pass('Save keeps the fields at the ends of its blocks over two reloads'),
      pass('Save of another cartridge or schema is refused'),
    ].join('\n')],
    ['Follower', [
      pass('Follower warp and reload remove duplicate objects and leave no stale sprite'),
      pass('Follower uses the active profile reaction and clears sprites on disable'),
    ].join('\n')],
  ]);
}

const compare = logs => compareBehavior('emerald', 'emerald', revision, logs);

for (const [name, { game }] of Object.entries(readContract().targets)) {
  test('behavior evidence identifies ' + game + ' and its product revision', () => {
    const report = compareBehavior(name, game, revision, fixture());
    assert.ok(report[0].includes(game + ' (' + name + ') at ' + revision));
    assert.equal(report.filter(line => line.endsWith('observed PASS')).length, 12);
    assert.ok(report.includes('avatar field records — 6/6 prefixes matched'));
    assert.match(report.at(-1), /Open:.*calls in play/);
  });
}

test('unregistered profiles, swapped games and missing revisions cannot inherit a match', () => {
  assert.throws(() => compareBehavior('future', 'future', revision, fixture()), /Missing behavior baseline/);
  assert.throws(() => compareBehavior('firered', 'emerald', revision, fixture()), /Missing behavior baseline/);
  assert.throws(() => compareBehavior('emerald', 'emerald', '', fixture()), /revision/);
});

test('empty filter and green totals for the wrong scenario both fail', () => {
  assert.throws(() => runTests(['Clock'], () => '- Tests TOTAL: 0'), /No test matches/);
  const logs = fixture();
  logs.set('Clock', pass('Clock unrelated') + '\n- Tests PASSED: 1\n- Tests TOTAL: 1');
  assert.throws(() => compare(logs), /Clock profiles.*found 0/);
  logs.delete('Clock');
  assert.throws(() => compare(logs), /Missing behavior log for Clock/);
});

test('duplicate, skipped and failing cases cannot satisfy the baseline', () => {
  const logs = fixture();
  logs.set('Save', logs.get('Save') + '\n' + logs.get('Save'));
  assert.throws(() => compare(logs), /found 2/);
  for (const verdict of ['SKIP', 'FAIL', 'PASS extra']) {
    assert.throws(() => compare(fixture().set(attack, pass(attack).replace('PASS', verdict))), /did not pass/);
  }
});

test('a nominal pass cannot hide changed, truncated or missing field replies', () => {
  const logs = fixture();
  const host = logs.get('Host');
  assert.throws(() => compare(logs.set('Host', host.replace('fcff', 'fc00'))), /avatar sample 4/);
  assert.throws(() => compare(logs.set('Host', host.replace('len=48', 'len=47'))), /invalid reply/);
  assert.throws(() => compare(logs.set('Host', host.replace('view-avatar', 'other'))), /sample count/);
});
