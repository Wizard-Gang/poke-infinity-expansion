// Plays the exact bytes of a sealed package on a scratch service: npm run package:check -- <package>
// Uses new browser profiles and storage of its own. The package is measured before and after.
import { spawnSync } from 'node:child_process';
import { mkdirSync, writeFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { pathToFileURL } from 'node:url';
import { root, verifyPackage } from './package.mjs';

const tap = (output, word) => Number(new RegExp('^# ' + word + ' (\\d+)$', 'm').exec(output)?.[1] ?? 0);
const checks = {
  // Each game: a new trainer boots it, saves, reloads and resumes. The other slot refuses that save.
  saves: { args: ['test', '--test-reporter=tap', 'scripts/check-slots.js'],
    count: output => ({ passed: tap(output, 'tests') === 2 ? tap(output, 'pass') : 0, total: 2 }) },
  // The game list, one download per game, a save for each, the shared World and an agent console.
  cartridges: { args: ['cartridges'],
    count: output => ({ passed: output.includes('An agent console went straight to') ? 1 : 0, total: 1 }) },
};
export const requiredChecks = Object.keys(checks);
export const omissions = [
  { name: 'Sign-in, reconnect, matches and account tests', reason: 'they need test settings or another build, and run on the commit in the required games check' },
  { name: 'Phones, NPC routes, co-op and optional match scenarios', reason: 'no automated release check covers them' },
];

function run(args, dir, log) {
  const env = { ...process.env, WG_PACKAGE: dir, WG_OWNER: 'package-check-' + process.pid, WRANGLER_SEND_METRICS: 'false' };
  const result = spawnSync(process.execPath, ['scripts/local.js', ...args], { cwd: join(root, 'platform'), env, encoding: 'utf8', maxBuffer: 2 ** 25, timeout: 900000 });
  writeFileSync(log, result.stdout + result.stderr, { mode: 0o600 });
  return result;
}

export function checkPackage(dir, { runCheck = run, verify = verifyPackage, say = console.log } = {}) {
  const before = verify(dir), results = [], logs = join(root, 'build/package-checks');
  mkdirSync(logs, { recursive: true });
  for (const [name, { args, count }] of Object.entries(checks)) {
    const { status, stdout, error } = runCheck(args, dir, join(logs, name + '.log')), found = count(stdout ?? '');
    // A run that ends badly never counts as complete, whatever it printed.
    if ((status !== 0 || error) && found.passed === found.total) found.passed = 0;
    results.push({ name, ...found });
    say(name + ': ' + found.passed + ' of ' + found.total + ' passed');
  }
  if (verify(dir).digest !== before.digest) throw Error('The package changed during its checks');
  return { digest: before.digest, checks: results, omissions };
}

if (process.argv[1] && import.meta.url === pathToFileURL(resolve(process.argv[1])).href) try {
  if (process.argv.length !== 3) throw Error('Usage: npm run package:check -- <package>');
  const dir = resolve(process.argv[2]), results = checkPackage(dir);
  writeFileSync(dir + '.checks.json', JSON.stringify(results, null, 2) + '\n', { mode: 0o600 });
  for (const { name, reason } of omissions) console.log('Not checked: ' + name + ', because ' + reason);
  if (results.checks.some(({ passed, total }) => passed !== total)) throw Error('A check failed. Read build/package-checks/ and keep it private.');
} catch (error) {
  console.error(error.message);
  process.exitCode = 1;
}
