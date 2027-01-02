// Runs the service groups named, or every group: node tools/checks/services.mjs [group ...]
// Stage the games first. `slots` needs every game, the others need only Emerald.
// Each command owns a scratch Worker, storage and browser.
import { spawnSync } from 'node:child_process';
import { appendFileSync, mkdirSync, readdirSync, readFileSync, writeFileSync } from 'node:fs';
import { basename, join, resolve } from 'node:path';
import { pathToFileURL } from 'node:url';
import { releaseProfiles } from '../../platform/scripts/candidate.js';
import { startFailures } from '../../platform/test/wait-server.js';

const root = resolve(import.meta.dirname, '../..');
const dir = join(root, 'build', 'service-checks');
const checks = [
  ['service', ['test', '--test-reporter=tap', 'account', 'checkpoint', 'keyboard', 'world']],
  ['slots', ['test', '--test-reporter=tap', 'scripts/check-slots.js']],
  ['login', ['login']],
  ['matches', ['matches', 'duel', 'restore', 'pause']],
];

export const groups = checks.map(([name]) => name);

export function passed(name, output) {
  if (name === 'login') return output.includes('A lost connection paused the game, and it rejoined.') &&
    output.includes('A full World refused play before the cartridge loaded') ? 1 : 0;
  if (name === 'matches') return ['duel', 'restore', 'pause'].every(mode => output.includes('\n' + mode + ' {')) &&
    output.includes('Snapshot unavailable, host paused safely.') ? 3 : 0;
  const total = Number(/^# tests (\d+)$/m.exec(output)?.[1]);
  const count = Number(/^# pass (\d+)$/m.exec(output)?.[1]);
  if (name === 'slots' && total !== releaseProfiles.length) return 0;
  return count > 0 && count === total ? count : 0;
}

const testSource = () => {
  const folder = join(root, 'platform/test');
  return [...readdirSync(folder).filter(file => file.endsWith('.js')).map(file => join(folder, file)), join(root, 'platform/scripts/check-slots.js')]
    .map(file => readFileSync(file, 'utf8')).join('\n');
};

// Why a group failed, for the public log: how it ended, its counts, a server that did not start and the names of its failed tests, and no other output.
// A name is shown only when the tests in this repository contain it word for word, apart from its first word, because a name made at run time could hold data.
export function failure({ status, signal, error, stdout }, source = testSource()) {
  const output = stdout ?? '', number = key => new RegExp('^# ' + key + ' (\\d+)$', 'm').exec(output)?.[1];
  const total = number('tests'), names = new Set(), hidden = [];
  for (const [, text] of output.matchAll(/^ *not ok \d+ - (.*)$/gm)) {
    const name = text.replace(/ # (?:SKIP|TODO)\b.*$/, '').replace(/\\([\\#])/g, '$1'), file = basename(name), rest = name.slice(name.indexOf(' '));
    if (/^[\w-]+\.(?:test\.)?js$/.test(file)) names.add(file);
    else if (name && source.includes(name)) names.add('"' + name + '"');
    // Some names start with a game or a mode, such as `mode + ' native seats resume privately'`.
    else if (rest.length > 15 && source.includes(rest)) names.add('"…' + rest + '"');
    else hidden.push(name);
  }
  if (hidden.length) names.add(hidden.length + ' with a name that is not in the source');
  const ending = error?.code === 'ETIMEDOUT' ? 'timed out' : error ? 'could not run to its end (' + (error.code ?? 'unknown error') + ')'
    : signal ? 'was stopped by ' + signal : total === undefined ? 'ended without a test summary' + (status ? ' (exit code ' + status + ')' : '') : 'ran to its end';
  return [ending + (total === undefined ? '' : ', ' + (number('pass') ?? 0) + ' of ' + total + ' tests passed'),
    ...Object.values(startFailures).filter(text => output.includes(text)).map(text => text.slice(0, -1)),
    ...names.size ? ['Failed: ' + [...names].join(', ')] : []].join('. ');
}

function run(name, args) {
  const env = { ...process.env, WRANGLER_SEND_METRICS: 'false', WG_OWNER: 'service-check-' + process.pid };
  env.ROM_PROFILE = name === 'slots' ? releaseProfiles.join(',') : releaseProfiles[0];
  delete env.WG_MATCH_BUILD;
  const result = spawnSync(process.execPath, ['scripts/local.js', ...args], {
    cwd: join(root, 'platform'), env, encoding: 'utf8', maxBuffer: 32 * 1024 * 1024, timeout: 900000,
  });
  // Keep browser diagnostics, including checkpoint and account data, off the public log.
  mkdirSync(dir, { recursive: true });
  writeFileSync(join(dir, name + '.log'), result.stdout + result.stderr, { mode: 0o600 });
  return result;
}

export function verify(runCheck = run, report = console.log, wanted = groups) {
  if (!wanted.length || new Set(wanted).size !== wanted.length || wanted.some(name => !groups.includes(name)))
    throw Error('Expected some of these groups, each once: ' + groups.join(', '));
  for (const [name, args] of checks.filter(([name]) => wanted.includes(name))) {
    const result = runCheck(name, args), { status, stdout, error } = result;
    const count = status === 0 && !error && passed(name, stdout);
    if (!count) throw Error(name + ' failed or incomplete: ' + failure(result) + '. Replay locally and inspect build/service-checks/' + name + '.log');
    report(name + ': ' + count + '/' + count + ' passed');
  }
}

if (process.argv[1] && import.meta.url === pathToFileURL(resolve(process.argv[1])).href) {
  const named = process.argv.slice(2);
  verify(undefined, line => {
    console.log(line);
    if (process.env.GITHUB_STEP_SUMMARY) appendFileSync(process.env.GITHUB_STEP_SUMMARY, '- ' + line + '\n');
  }, named.length ? named : groups);
}
