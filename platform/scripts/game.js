// The games, built from game/ at this repository's own commit. Nothing is read from another repository.
import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { closeSync, existsSync, mkdirSync, openSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { availableParallelism, homedir } from 'node:os';
import { delimiter, join, resolve } from 'node:path';
import { isDeepStrictEqual } from 'node:util';

// What to give make for each cartridge's host ROM.
const targets = {
  'pokeemerald-host': { target: 'emerald', flags: ['HOST=1'], extensions: ['gba', 'manifest.json', 'catalog.json'] },
  'pokefirered-host': { target: 'firered', flags: ['HOST=1', 'BUILD=firered'], extensions: ['gba', 'manifest.json'] },
  'pokeheartgold-host': { target: 'heartgold', flags: ['HOST=1', 'BUILD=heartgold'], extensions: ['gba', 'manifest.json'] },
};
const COMPILER = '13.3.1'; // Another release builds a ROM with another SHA-256.

const git = (...args) => execFileSync('git', args, { encoding: 'utf8', maxBuffer: 2 ** 28, stdio: ['ignore', 'pipe', 'inherit'] }).trim();
export const digest = bytes => createHash('sha256').update(bytes).digest('hex');

// The commit that the games and the site are built from. A game file that isn't in it stops the build,
// because the ROM would not have it.
export function sourceCommit() {
  const revision = git('rev-parse', 'HEAD');
  if (!/^[0-9a-f]{40}$/.test(revision)) throw Error('Expected a full 40-character commit');
  if (git('status', '--porcelain', '--untracked-files=all', '--', ':/game')) throw Error('game/ has uncommitted changes. Commit them first.');
  return revision;
}

// What decides the bytes of a build. A build or stage with any other key is stale.
export function buildKey(artifact, revision) {
  if (!Object.hasOwn(targets, artifact)) throw Error('Unknown artifact ' + artifact);
  const { target, flags } = targets[artifact];
  return { revision, target, mode: 'host', compiler: COMPILER, flags };
}

// make sees only these variables, so a CFLAGS or DEBUG of the shell can't change a ROM behind its key.
// The language is fixed: Make 3.81 lists the sources in the language's order, and the ROM is linked in that order.
// The Mac's compiler is the one that tools/toolchain/check.py verified.
function buildEnv() {
  const env = { LC_ALL: 'C' };
  for (const name of ['PATH', 'HOME', 'TMPDIR']) if (process.env[name]) env[name] = process.env[name];
  const mac = join(homedir(), 'Library/Caches/pokeinfinity/arm-gnu-toolchain-13.3.rel1-darwin-arm64-arm-none-eabi/bin');
  if (process.platform === 'darwin' && existsSync(mac)) env.PATH = mac + delimiter + env.PATH;
  return env;
}

function compilerBuild(env) {
  const ask = option => execFileSync('arm-none-eabi-gcc', [option], { encoding: 'utf8', env }).trim();
  let version;
  try {
    version = ask('-dumpfullversion');
  } catch {
    throw Error('The games need arm-none-eabi-gcc ' + COMPILER + '. See docs/toolchain.md.');
  }
  if (version !== COMPILER) throw Error('The games need GCC ' + COMPILER + ', not ' + version);
  return ask('--version').split('\n')[0];
}

// Runs a command with all its output in a log file. A failure names the log and shows its end.
export function logged(log, command, args, options = {}) {
  const out = openSync(log, 'w');
  try {
    execFileSync(command, args, { ...options, stdio: ['ignore', out, out] });
  } catch {
    throw Error(command + ' ' + args.join(' ') + ' failed. Last lines of ' + log + ':\n' + tail(log));
  } finally {
    closeSync(out);
  }
}
export const tail = (file, lines = 30) => readFileSync(file, 'utf8').trimEnd().split('\n').slice(-lines).join('\n');

export function make(dir, log, ...args) {
  mkdirSync(join(dir, 'build'), { recursive: true });
  logged(join(dir, 'build', log), 'make', ['-j' + availableParallelism(), ...args], { cwd: dir, env: buildEnv() });
}

// One cartridge built from game/ at a commit: its folder, key and files. Every key has a checkout of its
// own, and a finished build is used again only while its record and every file still match.
export function gameBuild({ artifact = 'pokeemerald-host' }, revision = sourceCommit()) {
  const key = { ...buildKey(artifact, revision), compilerBuild: compilerBuild(buildEnv()) };
  const checkout = resolve('.runs/game', revision, artifact + '-' + digest(JSON.stringify(key)).slice(0, 12));
  const dir = join(checkout, 'game'), record = checkout + '.json';
  const measure = () => Object.fromEntries(targets[artifact].extensions.map(ext => {
    const bytes = readFileSync(join(dir, artifact + '.' + ext));
    return [artifact + '.' + ext, { bytes: bytes.length, sha256: digest(bytes) }];
  }));
  if (existsSync(record)) {
    const built = JSON.parse(readFileSync(record));
    if (!existsSync(dir) || !isDeepStrictEqual(built, { key, files: measure() })) throw Error('Stale game build. Delete ' + checkout + ' and its .json file.');
    return { dir, ...built };
  }
  // Without a record the last build did not finish.
  rmSync(checkout, { recursive: true, force: true });
  mkdirSync(checkout, { recursive: true });
  const inside = (...args) => git('-C', checkout, ...args);
  inside('init', '--quiet');
  inside('sparse-checkout', 'set', 'game');
  inside('fetch', '--quiet', '--depth', '1', git('rev-parse', '--show-toplevel'), revision);
  inside('checkout', '--quiet', '--detach', revision);
  console.log('Building ' + artifact + ' at ' + revision.slice(0, 10) + ' (about 2.5 minutes on 4 cores)');
  make(dir, 'make-' + artifact + '.log', ...key.flags);
  const built = { key, files: measure() };
  writeFileSync(record, JSON.stringify(built, null, 2) + '\n');
  return { dir, ...built };
}

// Runs the cartridge's native Host tests in a checkout and returns how many passed. Throws if one fails.
export function hostTests(dir, { artifact }) {
  const name = 'check-' + artifact + '.log';
  make(dir, name, 'check', 'TESTS=Host', ...targets[artifact].flags.filter(flag => flag !== 'HOST=1'));
  const end = tail(join(dir, 'build', name), 8).replace(/\x1b\[\d*m/g, '');
  const [passed, total] = ['PASSED', 'TOTAL'].map(word => Number(end.match(new RegExp(word + ':\\s+(\\d+)'))?.[1]));
  if (!total || passed !== total) throw Error('Host tests of ' + artifact + ' did not all pass:\n' + end);
  return total;
}
