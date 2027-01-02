import test from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { compare, memory } from '../tools/checks/budgets.mjs';

const { targets } = JSON.parse(readFileSync('docs/contracts/targets.json', 'utf8'));
function log(rom = 30000000, ewram = 241548, iwram = 25000) {
  return [
    'Memory region         Used Size  Region Size  %age Used',
    '           EWRAM: ' + ewram + ' B 256 KB 92.14%',
    '           IWRAM: ' + iwram + ' B 32 KB 76.29%',
    '             ROM: ' + rom + ' B 32 MB 89.41%'
  ].join('\n');
}

function pair() {
  return Object.keys(targets).map(target => ({
    target, revision: 'b'.repeat(40), compiler: 'GCC 13.3.1', flags: '-O2',
    runner: 'fixture', emulator: 'synthetic-v1', trace: 'neutral boot',
    warmup: 120, samples: 20, romBytes: 30000001,
    linkerLog: log(30000000, target === 'emerald' ? 241700 : 241548),
    runs: [Array.from({ length: 20 }, (_, i) => 20 - i), Array(20).fill(50)]
  }));
}

test('comparable targets retain per-run median and nearest-rank p95', () => {
  const { results, status, frameLimitUs } = compare(pair());
  assert.equal(results.firered.memory.EWRAM.free, 20596);
  assert.equal(results.emerald.memory.EWRAM.free, 20444);
  assert.equal(results.emerald.memory.ROM.free, 33554432 - 30000001);
  for (const target of Object.values(results)) {
    assert.deepEqual(target.frames, [{ median: 10.5, p95: 19 }, { median: 50, p95: 50 }]);
    assert.equal(target.memory.IWRAM.peakStack, null);
  }
  assert.equal(frameLimitUs, null);
  assert.equal(status, 'pending');
});

for (const [limit, below, at] of [[31457280, 'within', 'warning'], [32505856, 'warning', 'reject']]) {
  for (const delta of [-1, 0, 1]) {
    const n = limit + delta;
    test('ROM used bytes ' + n + ' from either measurement', () => {
      for (const result of [memory(log(n), 30000000), memory(log(), n)]) {
        assert.equal(result.status, delta < 0 ? below : at);
        assert.equal(result.ROM.toRejection, 32505856 - n);
      }
    });
  }
}

test('static stack gap and RAM limits include both sides of equality', () => {
  for (const delta of [-1, 0, 1]) {
    const m = memory(log(100, 200, 32320 + delta), 100);
    assert.equal(m.IWRAM.free, 448 - delta);
    assert.equal(m.IWRAM.systemStackGap, 0 - delta);
    assert.equal(m.status, delta < 0 ? 'within' : 'reject');
    for (const capacity of [32768, 262144]) {
      const ram = capacity === 32768 ? log(100, 200, capacity + delta) : log(100, capacity + delta);
      assert.equal(memory(ram, 100).status, capacity === 32768 || delta > 0 ? 'reject' : 'within');
    }
  }
});

test('missing, malformed, duplicate and incompatible linker evidence fails closed', () => {
  const rows = log().split('\n');
  for (const line of rows) assert.throws(() => memory(log().replace(line, ''), 1));
  for (const text of [log() + '\n' + rows[1], log() + log(), log().replace('32 KB', '64 KB'),
    log(0), log(-1), log().replace('256 KB', '256 B')]) assert.throws(() => memory(text, 1));
  assert.throws(() => memory(log()));
  assert.equal(memory(log().replace('30000000 B', '30 MB'), 1).status, 'warning');
});

test('mixed or incomplete comparison inputs cannot pass', () => {
  for (const field of ['revision', 'compiler', 'flags', 'runner', 'emulator', 'trace', 'warmup', 'samples']) {
    const reports = pair();
    reports[1][field] = field === 'revision' ? 'a'.repeat(40) : reports[1][field] + 1;
    assert.throws(() => compare(reports), /Incomparable/);
    delete reports[1][field];
    assert.throws(() => compare(reports));
  }
  const [a, b, ...rest] = pair();
  assert.throws(() => compare([a]));
  assert.throws(() => compare([a, b, ...rest].slice(1)));
  assert.throws(() => compare([a, a, ...rest]));
  for (const runs of [undefined, [], [a.runs[0]], [...a.runs, a.runs[0]], [[1], [1]],
    [a.runs[0], Array(20).fill(-1)]]) assert.throws(() => compare([a, { ...b, runs }, ...rest]));
});

test('absent timing remains pending and cannot mask a rejected cartridge', () => {
  const reports = pair();
  for (const report of reports) delete report.runs;
  assert.equal(compare(reports).status, 'pending');
  reports[0].romBytes = 32505856;
  assert.equal(compare(reports).status, 'reject');
});
