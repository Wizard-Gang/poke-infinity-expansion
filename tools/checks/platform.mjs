// Runs every platform test that needs no game build, browser or local service.
// A new test file runs by default. Anything left out is named here with its reason.
import { spawnSync } from 'node:child_process';
import { readdirSync } from 'node:fs';
import { resolve } from 'node:path';
import { pathToFileURL } from 'node:url';

// These read the catalog of a built game, so tools/checks/games.mjs runs them after building it.
export const catalogTests = ['exhibition.test.js', 'plaza.test.js', 'round05.test.js'];

export const needsBuild = {
  ...Object.fromEntries(catalogTests.map(name => [name, 'runs in the check of the game with a catalog'])),
  'account.test.js': 'needs a game build and a local service',
  'checkpoint.test.js': 'needs a game build and a browser',
  'keyboard.test.js': 'needs a game build and a browser',
  'world.test.js': 'needs a game build and a local service',
};

export const skippedTests = {};

const literal = name => '^' + name.replace(/[.*+?^${}()|[\]\\]/g, '\\$&') + '$';

// Runs the file directly, because `node --test` counts a file without tests as one passing test.
export function runFile(file, cwd, skipped = []) {
  const args = ['--test-reporter=tap', ...skipped.map(name => '--test-skip-pattern=' + literal(name)), file];
  // A run started from another test would otherwise report in Node's internal format.
  const { NODE_TEST_CONTEXT, ...env } = process.env;
  const { status, stdout, stderr, error } = spawnSync(process.execPath, args,
    { cwd, env, encoding: 'utf8', maxBuffer: 64 * 1024 * 1024, timeout: 120000 });
  const count = name => Number(new RegExp('^# ' + name + ' (\\d+)$', 'm').exec(stdout)?.[1] ?? 0);
  const [total, passed] = [count('tests'), count('pass')];
  return { ok: status === 0 && total > 0 && passed === total, passed, total, output: stdout + stderr + (error ? error.message : '') };
}

export function runAll(cwd, { files = needsBuild, tests = skippedTests, say = console.log } = {}) {
  const found = readdirSync(resolve(cwd, 'test')).filter(name => name.endsWith('.test.js')).sort();
  const sum = { passed: 0, total: 0, failed: [] };
  for (const name of found) {
    if (Object.hasOwn(files, name)) {
      say('omitted ' + name + ': ' + files[name]);
      continue;
    }
    const skipped = Object.entries(tests[name] ?? {});
    const result = runFile('test/' + name, cwd, skipped.map(([title]) => title));
    sum.passed += result.passed;
    sum.total += result.total;
    if (!result.ok) {
      sum.failed.push(name);
      say(result.output);
    }
    say((result.ok ? 'passed ' : 'FAILED ') + name + ': ' + result.passed + ' of ' + result.total);
    for (const [title, reason] of skipped) say('  omitted "' + title + '": ' + reason);
  }
  say('Platform tests: ' + sum.passed + ' of ' + sum.total + ' passed' + (sum.failed.length ? ', failed: ' + sum.failed.join(', ') : ''));
  return sum;
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
  const { total, failed } = runAll(resolve(import.meta.dirname, '../../platform'));
  if (!total || failed.length) process.exitCode = 1;
}
