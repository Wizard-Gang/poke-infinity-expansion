import { test } from 'node:test';
import assert from 'node:assert/strict';
import { mkdirSync, mkdtempSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { runAll } from '../tools/checks/platform.mjs';

function run(t, sources, options = {}) {
  const root = mkdtempSync(join(tmpdir(), 'platform-checks-'));
  t.after(() => rmSync(root, { recursive: true, force: true }));
  mkdirSync(join(root, 'test'));
  writeFileSync(join(root, 'package.json'), '{"type":"module"}');
  for (const [name, source] of Object.entries(sources)) writeFileSync(join(root, 'test', name), source);
  const lines = [];
  return { ...runAll(root, { files: {}, tests: {}, say: line => lines.push(line), ...options }), log: lines.join('\n') };
}
const header = "import { test } from 'node:test';\n";
const pass = name => 'test(' + JSON.stringify(name) + ', () => {});\n';
const fail = name => 'test(' + JSON.stringify(name) + ", () => { throw Error('broken'); });\n";

test('every platform test file runs unless it is excluded by name', t => {
  const result = run(t, { 'new.test.js': header + pass('a') + pass('b'), 'game.test.js': 'throw Error()' },
    { files: { 'game.test.js': 'needs a game build' } });
  assert.deepEqual([result.passed, result.total, result.failed], [2, 2, []]);
  assert.match(result.log, /omitted game\.test\.js: needs a game build/);
});

test('a failing test, a crash and a file without tests each fail the platform check', t => {
  const result = run(t, { 'broken.test.js': header + pass('a') + fail('b'), 'crash.test.js': header + pass('a') + "throw Error('crash');",
    'empty.test.js': '', 'good.test.js': header + pass('a') });
  assert.deepEqual(result.failed, ['broken.test.js', 'crash.test.js', 'empty.test.js']);
  assert.match(result.log, /broken\.test\.js: 1 of 2/);
});

test('a skipped platform test is matched by its exact name', t => {
  const source = header + fail('one (a)') + pass('one (a) more') + pass('two');
  const tests = { 'some.test.js': { 'one (a)': 'known fault' } };
  const result = run(t, { 'some.test.js': source }, { tests });
  assert.deepEqual([result.passed, result.total, result.failed], [2, 2, []]);
  assert.match(result.log, /omitted "one \(a\)": known fault/);
  assert.deepEqual(run(t, { 'some.test.js': header + fail('one (a)') }, { tests }).failed, ['some.test.js']);
});
