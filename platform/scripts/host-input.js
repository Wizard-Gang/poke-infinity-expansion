import { lstatSync, readFileSync, realpathSync } from 'node:fs';
import { resolve } from 'node:path';
import { isDeepStrictEqual } from 'node:util';
import { verifyHost } from '../adapters/emerald/host.js';
import { buildKey, digest as sha256, sourceCommit } from './game.js';

export { sha256 };

// A manifest and a catalog name the commit they were built from, and no commit can hold its own name. So a
// pin keeps the digest of each with the commit it was recorded at. This puts that commit back into the exact
// bytes: the one "revision" value changes and nothing else, so the digest still covers every other byte.
export function atRevision(bytes, from, to) {
  const text = bytes.toString('utf8'), field = '"revision": "' + from + '"';
  if (!Buffer.from(text).equals(bytes) || JSON.parse(text).revision !== from || text.split(from).length !== 2 || !text.includes(field))
    throw Error('Expected the revision ' + from + ' exactly once');
  return Buffer.from(text.replace(field, '"revision": "' + to + '"'));
}

// Use only locally staged, immutable copies. Never follow a path into a checkout.
// The files are named after the profile's artifact, so two ROMs of one commit share its folder.
export async function hostInput(name, { artifact = 'pokeemerald-host', revision = sourceCommit() } = {}) {
  if (!/^[a-z0-9_-]+$/.test(artifact)) throw Error('Invalid artifact name');
  const pins = JSON.parse(readFileSync('test/fixtures/host-v1/builds.json'));
  if (!Object.hasOwn(pins, name)) throw Error('Unknown handoff ' + name);
  const pin = pins[name];
  if (![revision, pin.revision].every(sha => /^[a-f0-9]{40}$/.test(sha))) throw Error('Expected full commit IDs');
  const directory = resolve('.runs/handoffs', revision);
  let real;
  try {
    real = realpathSync(directory);
  } catch {
    throw Error('Nothing is staged for ' + revision + '. Run npm run stage.');
  }
  if (real !== directory) throw Error('Invalid handoff directory');
  function read(ext) {
    const file = resolve(directory, artifact + '.' + ext), stat = lstatSync(file);
    if (!stat.isFile() || stat.mode & 0o222 || stat.nlink !== 1) throw Error('Expected a read-only copy of ' + file);
    return readFileSync(file);
  }
  const { key, files } = JSON.parse(read('stage.json')), { compilerBuild, ...rest } = key;
  if (!isDeepStrictEqual(rest, buildKey(artifact, revision))) throw Error('Stale stage: ' + artifact + ' was built with other inputs');
  // The staged bytes are the ones that were built, and they are the pinned build but for its revision.
  function checked(ext, expected) {
    const bytes = read(ext), file = files[artifact + '.' + ext];
    if (sha256(ext === 'gba' ? bytes : atRevision(bytes, revision, pin.revision)) !== expected) throw Error('Unexpected ' + ext + ' SHA-256');
    if (file?.sha256 !== sha256(bytes) || file.bytes !== bytes.length) throw Error('Staged ' + ext + ' is not the file that was built');
    return bytes;
  }
  const rom = checked('gba', pin.romSha256);
  const manifestBytes = checked('manifest.json', pin.manifestSha256);
  const manifest = JSON.parse(manifestBytes);
  const host = await verifyHost(manifest, rom, revision);
  const catalog = pin.catalogSha256 === undefined ? undefined : JSON.parse(checked('catalog.json', pin.catalogSha256));
  return { rom, manifest, manifestBytes, host, catalog };
}
