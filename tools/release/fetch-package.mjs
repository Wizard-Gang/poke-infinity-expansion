// Copies a sealed package out of the toolchain container: node tools/release/fetch-package.mjs <container>:<package folder>
// `docker cp` alone can't write into the read-only folder that it makes, so the copy goes through tar.
// The copy gets its name only after every byte was measured again. The container gets no folder and no credentials.
import { spawn } from 'node:child_process';
import { chmodSync, existsSync, lstatSync, mkdirSync, mkdtempSync, readdirSync, renameSync, rmSync } from 'node:fs';
import { join, posix, resolve } from 'node:path';
import { pathToFileURL } from 'node:url';
import { root, verifyPackage } from './package.mjs';

const docker = ['--context', 'colima-pokeinfinity'];

function done(child, name) {
  return new Promise((accept, reject) => {
    let errors = '';
    child.stderr.on('data', text => { errors += text; });
    child.on('error', reject);
    child.on('close', status => status === 0 ? accept() : reject(Error(name + ' failed: ' + (errors.trim() || 'it was interrupted'))));
  });
}
async function copy(source, into) {
  const from = spawn('docker', [...docker, 'cp', source, '-'], { stdio: ['ignore', 'pipe', 'pipe'] });
  const to = spawn('tar', ['-xpf', '-', '-C', into], { stdio: ['pipe', 'ignore', 'pipe'] });
  to.stdin.on('error', () => {}); // tar stopped early, and its own status says why
  from.stdout.pipe(to.stdin);
  to.on('close', () => from.stdout.unpipe().resume()); // Otherwise docker waits for ever with the rest.
  const results = await Promise.allSettled([done(from, 'docker cp'), done(to, 'tar')]);
  for (const { reason } of results) if (reason) throw reason;
}
function walk(path, visit) {
  const stat = lstatSync(path);
  visit(path, stat);
  if (stat.isDirectory()) for (const name of readdirSync(path)) walk(join(path, name), visit);
}
function remove(dir) {
  walk(dir, (path, stat) => { if (stat.isDirectory()) chmodSync(path, 0o700); });
  rmSync(dir, { recursive: true, force: true });
}

// The results of the checks lie next to the package. They name its digest, and the report compares it.
export async function fetchPackage(source, { out = join(root, 'build/packages'), targets } = {}) {
  const [, container, folder] = /^([A-Za-z0-9][\w.-]*):(\/.+?)\/*$/.exec(source) ?? [], digest = posix.basename(folder ?? '');
  if (!container || !/^[0-9a-f]{64}$/.test(digest)) throw Error('Name the container and the full path of the package in it');
  const dir = join(out, digest), checks = digest + '.checks.json';
  mkdirSync(out, { recursive: true });
  if (existsSync(dir)) throw Error('There is a copy already: ' + dir);
  const work = mkdtempSync(join(out, '.fetching-'));
  try {
    await copy(container + ':' + folder, work);
    await copy(container + ':' + folder + '.checks.json', work);
    const copied = join(work, digest), manifest = verifyPackage(copied, targets);
    if (manifest.digest !== digest) throw Error('The container has another package under this name');
    walk(copied, (path, { mode }) => { if (mode & 0o222) throw Error('The copy is not read-only'); });
    if (!lstatSync(join(work, checks)).isFile()) throw Error('The results of the checks are not a plain file');
    renameSync(join(work, checks), join(out, checks));
    // Moving a folder needs write permission on the folder itself.
    chmodSync(copied, 0o700);
    renameSync(copied, dir);
    chmodSync(dir, 0o500);
    return { dir, manifest };
  } finally {
    remove(work);
  }
}

if (process.argv[1] && import.meta.url === pathToFileURL(resolve(process.argv[1])).href) try {
  if (process.argv.length !== 3) throw Error('Usage: node tools/release/fetch-package.mjs <container>:<package folder>');
  const { dir, manifest } = await fetchPackage(process.argv[2]);
  console.log('Copied and verified ' + manifest.digest + ' from ' + manifest.commit + '\n' + dir);
} catch (error) {
  console.error(error.message);
  process.exitCode = 1;
}
