import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { pathToFileURL } from 'node:url';

const source = path => readFileSync(new URL('../../' + path, import.meta.url), 'utf8');
const { targets, size } = JSON.parse(source('docs/contracts/targets.json'));
const linker = source('game/ld_script_modern.ld');
const startup = source('game/src/crt0.s');
const reserve = Number(startup.match(/sp_sys:\s*\.word IWRAM_END - (0x[\da-f]+)/i)[1]);
const units = { B: 1, KB: 1024, MB: 1024 ** 2 };
const limits = Object.fromEntries(['ROM', 'EWRAM', 'IWRAM'].map(name => {
  const [, amount, unit] = linker.match(new RegExp('^\\s*' + name + ' .*LENGTH = (\\d+)([KM])$', 'm'));
  return [name, Number(amount) * units[unit + 'B']];
}));

function positive(n) {
  assert(Number.isSafeInteger(n) && n > 0, 'Expected positive integer measurement');
  return n;
}

export function memory(log, romBytes) {
  assert.equal(typeof log, 'string');
  const parts = log.split(/Memory region\s+Used Size\s+Region Size\s+%age Used/);
  assert.equal(parts.length, 2, 'Expected one linker memory table');
  const result = {};
  for (const line of parts[1].split(/\r?\n/)) {
    if (!/^\s*(ROM|EWRAM|IWRAM)\s*:/.test(line)) continue;
    const row = line.match(/^\s*(ROM|EWRAM|IWRAM):\s+(\d+)\s+(B|KB|MB)\s+(\d+)\s+(B|KB|MB)\s+[0-9]+(?:\.[0-9]+)?%\s*$/);
    assert(row, 'Invalid memory row');
    const [, name, used, unit, total, scale] = row;
    assert(!result[name], 'Duplicate region');
    const capacity = limits[name];
    assert.equal(Number(total) * units[scale], capacity, 'Wrong region capacity');
    const bytes = positive(Number(used) * units[unit]);
    result[name] = { bytes, capacity, free: capacity - bytes };
  }
  for (const name of Object.keys(limits)) assert(result[name], 'Missing ' + name);
  const { ROM, EWRAM, IWRAM } = result;
  ROM.manifestBytes = positive(romBytes);
  ROM.used = Math.max(ROM.bytes, romBytes);
  ROM.free = ROM.capacity - ROM.used;
  ROM.toWarning = size.warnBytes - ROM.used;
  ROM.toRejection = size.rejectBytes - ROM.used;
  IWRAM.systemStackGap = IWRAM.free - reserve;
  IWRAM.peakStack = null;
  const reject = ROM.toRejection <= 0 || EWRAM.free < 0 || IWRAM.systemStackGap <= 0;
  result.status = reject ? 'reject' : ROM.toWarning <= 0 ? 'warning' : 'within';
  return result;
}

function timing(runs, samples) {
  assert(Array.isArray(runs) && runs.length >= 2, 'Repeat the workload');
  return runs.map(run => {
    assert(Array.isArray(run) && run.length === samples, 'Incomplete sample');
    const sorted = Array.from(run, positive).sort((a, b) => a - b);
    const mid = Math.floor(samples / 2);
    const median = samples % 2 ? sorted[mid] : (sorted[mid - 1] + sorted[mid]) / 2;
    return { median, p95: sorted[Math.ceil(samples * 0.95) - 1] };
  });
}

export function compare(reports) {
  assert(Array.isArray(reports) && reports.length === Object.keys(targets).length);
  const results = {};
  let baseline;
  for (const report of reports) {
    const { target, revision, compiler, flags, runner, emulator, trace,
      warmup, samples, linkerLog, romBytes, runs } = report;
    assert(typeof target === 'string' && Object.hasOwn(targets, target) && !results[target], 'Unexpected or duplicate target');
    assert.match(revision, /^[0-9a-f]{40}$/);
    for (const value of [compiler, flags, runner, emulator, trace]) {
      assert(typeof value === 'string' && value.trim(), 'Missing workload metadata');
    }
    positive(warmup);
    positive(samples);
    const setup = { revision, compiler, flags, runner, emulator, trace, warmup, samples };
    baseline ??= setup;
    assert.deepEqual(setup, baseline, 'Incomparable reports');
    const frames = runs === undefined ? null : timing(runs, samples);
    results[target] = { memory: memory(linkerLog, romBytes), frames };
  }
  const measured = Object.values(results).map(r => r.frames?.length);
  assert(measured.every(count => count === measured[0]), 'Different run counts');
  return { setup: baseline, results, thresholds: size, frameLimitUs: null,
    status: Object.values(results).some(r => r.memory.status === 'reject') ? 'reject' : 'pending' };
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
  const output = compare(JSON.parse(readFileSync(process.argv[2], 'utf8')));
  console.log(JSON.stringify(output, null, 2));
  process.exitCode = output.status === 'reject' ? 1 : 2;
}
