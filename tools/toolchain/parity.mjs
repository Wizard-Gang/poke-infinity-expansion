// Build this commit from nothing on the Mac and in Docker, then compare: node tools/toolchain/parity.mjs [--tests]
// Each side has its own checkout, npm cache and outputs. Docker gets one commit and no credentials, folders or socket
// of the Mac, and its network is cut before the build. --tests also runs the automated tests there.
// Logs, both build records and the report stay in the ignored build/ folder. Nothing is published.
import { execFileSync, spawn } from 'node:child_process';
import { closeSync, mkdirSync, mkdtempSync, openSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join, resolve } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';
import { isDeepStrictEqual } from 'node:util';

const root = fileURLToPath(new URL('../../', import.meta.url));
const image = 'pokeinfinity/toolchain:13.3.1', docker = ['--context', 'colima-pokeinfinity'];
const packages = ['make', 'gcc', 'g++', 'libpng-dev', 'pkg-config', 'python3', 'git', 'procps', 'chromium'];

// Compares two build records (tools/site/build.mjs). A problem blocks parity. Only a different Node version and
// different compression of the same content are explained, because neither changes what a player gets.
export function compareRecords(native, container) {
  const problems = [], explained = [];
  const same = (name, a, b) => isDeepStrictEqual(a, b) || problems.push(name + ' differs');
  same('commit', native.commit, container.commit);
  const ids = record => record.games.map(({ id }) => id);
  same('list of games', ids(native), ids(container));
  if (!native.games.length) problems.push('No game was built');
  for (const game of native.games) {
    const other = container.games.find(({ id }) => id === game.id);
    if (!other) continue;
    for (const field of new Set([...Object.keys(game), ...Object.keys(other)])) same(game.id + ' ' + field, game[field], other[field]);
  }
  const a = native.site.files, b = container.site.files;
  for (const name of [...new Set([...Object.keys(a), ...Object.keys(b)])].sort()) {
    if (!a[name] || !b[name]) problems.push(name + ' is only on one side');
    else if (isDeepStrictEqual(a[name], b[name])) continue;
    else if (a[name].content && isDeepStrictEqual(a[name].content, b[name].content)) explained.push(name + ': same content, compressed differently');
    else problems.push(name + ' differs');
  }
  same('site content', native.site.contentSha256, container.site.contentSha256);
  if (native.node !== container.node) explained.push('Node ' + native.node + ' on the Mac, ' + container.node + ' in Docker');
  return { problems, explained };
}

const run = (command, args, options = {}) => execFileSync(command, args, { encoding: 'utf8', maxBuffer: 2 ** 28, ...options }).trim();
const inDocker = (...args) => run('docker', [...docker, ...args]);

// Runs a command with its output in a log, so both sides can build at the same time.
function logged(log, command, args, options = {}) {
  const out = openSync(log, 'a');
  return new Promise((done, failed) => {
    const child = spawn(command, args, { ...options, stdio: ['ignore', out, out] });
    child.on('error', failed);
    child.on('exit', code => code === 0 ? done() : failed(Error(command + ' failed. See ' + log)));
  }).finally(() => closeSync(out));
}

async function main(args) {
  const tests = args.includes('--tests');
  if (args.some(arg => arg !== '--tests')) throw Error('Usage: node tools/toolchain/parity.mjs [--tests]');
  if (process.platform !== 'darwin') throw Error('Run this on the Mac');
  if (run('git', ['status', '--porcelain', '--untracked-files=all'], { cwd: root })) throw Error('Commit or remove every change first');
  const commit = run('git', ['rev-parse', 'HEAD'], { cwd: root }), dir = resolve(root, 'build/parity', commit);
  rmSync(dir, { recursive: true, force: true });
  mkdirSync(dir, { recursive: true });
  const work = mkdtempSync(join(tmpdir(), 'parity-')), source = join(work, 'source'), started = Date.now();
  const say = text => console.log(Math.round((Date.now() - started) / 1000) + 's ' + text);
  // Only these variables reach the Mac build, so no credential of the shell does.
  const env = { PATH: process.env.PATH, HOME: process.env.HOME, TMPDIR: tmpdir(), npm_config_cache: join(work, 'npm') };
  let container;
  try {
    say('Checking both compilers and the image');
    await logged(join(dir, 'toolchain.log'), 'python3', [join(root, 'tools/toolchain/check.py')]);
    mkdirSync(source);
    for (const step of [['init', '--quiet'], ['fetch', '--quiet', '--depth', '1', root, commit], ['checkout', '--quiet', '--detach', commit]])
      run('git', step, { cwd: source });
    container = inDocker('run', '--detach', '--rm', '--init', '--cap-drop=ALL', '--security-opt=no-new-privileges', image, 'sleep', 'infinity');
    const pack = join(work, 'source.tar');
    run('tar', ['--no-xattrs', '-cf', pack, '-C', source, '.'], { env: { ...process.env, COPYFILE_DISABLE: '1' } });
    execFileSync('docker', [...docker, 'exec', '-i', container, 'sh', '-c', 'mkdir /home/node/source && tar -xf - -C /home/node/source'],
      { stdio: [openSync(pack, 'r'), 'ignore', 'inherit'] });
    const inside = (log, script) => logged(join(dir, log), 'docker', [...docker, 'exec', '--workdir', '/home/node/source', container, 'sh', '-c', script]);
    const install = 'npm --prefix platform ci --ignore-scripts --no-audit --no-fund', record = 'build/release-inputs/' + commit + '.json';

    say('Building both games and the site on each side');
    const sides = await Promise.allSettled([
      logged(join(dir, 'native.log'), 'sh', ['-c', install + ' && npm run build'], { cwd: source, env })
        .then(() => { say('The Mac build is done'); return readFileSync(join(source, record), 'utf8'); }),
      inside('docker.log', install).then(() => inDocker('network', 'disconnect', 'bridge', container))
        .then(() => inside('docker.log', 'npm run build'))
        .then(() => { say('The Docker build is done'); return inDocker('exec', container, 'cat', '/home/node/source/' + record); }),
    ]);
    const broken = sides.find(({ status }) => status === 'rejected');
    if (broken) throw broken.reason;
    const [native, other] = sides.map(({ value }) => JSON.parse(value));
    writeFileSync(join(dir, 'native.json'), JSON.stringify(native, null, 2) + '\n');
    writeFileSync(join(dir, 'docker.json'), JSON.stringify(other, null, 2) + '\n');

    const first = (command, ...rest) => run(command, rest, { env }).split('\n')[0];
    const tools = {
      mac: { macOS: first('sw_vers', '-productVersion'), node: native.node, 'c++': first('c++', '--version'), make: first('make', '--version'),
        libpng: first('pkg-config', '--modversion', 'libpng'), python: first('python3', '--version'), git: first('git', '--version') },
      docker: { image: inDocker('image', 'inspect', '--format', '{{.Id}}', image), node: other.node,
        ...Object.fromEntries(inDocker('exec', container, 'dpkg-query', '-W', '-f', '${Package}\t${Version}\n', ...packages).split('\n').map(line => line.split('\t'))) },
    };
    const result = compareRecords(native, other);
    writeFileSync(join(dir, 'report.json'), JSON.stringify({ commit, ...result, tools }, null, 2) + '\n');
    for (const { id, key, files } of native.games) say(id + ' ' + Object.values(files)[0].sha256 + ' ' + key.compilerBuild);
    for (const text of result.explained) say('Explained: ' + text);
    if (result.problems.length) throw Error('The builds differ:\n' + result.problems.join('\n'));
    say('Same games, same site content ' + native.site.contentSha256);

    if (tests) {
      say('Testing in Docker without a network');
      const failed = [], test = (name, script) => inside('test-' + name + '.log', script)
        .then(() => say(name + ' tests passed'), error => failed.push(error.message));
      await Promise.all([test('repository', 'npm run check'), ...native.games.map(({ key }) => test(key.target, 'node tools/checks/games.mjs ' + key.target))]);
      // Alone, because its browser and server tests have time limits.
      await test('platform', 'npm --prefix platform test -- --all');
      if (failed.length) throw Error(failed.join('\n'));
    }
    say('Report in ' + dir);
  } finally {
    if (container) inDocker('rm', '--force', container);
    rmSync(work, { recursive: true, force: true });
  }
}

if (process.argv[1] && import.meta.url === pathToFileURL(resolve(process.argv[1])).href) {
  try {
    await main(process.argv.slice(2));
  } catch (error) {
    console.error(error.message);
    process.exitCode = 1;
  }
}
