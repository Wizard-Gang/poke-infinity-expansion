// Stage the games of this commit: npm run stage
// Builds them from game/. ROM_PROFILE names the cartridges' profiles, separated by commas, Emerald's by default.
// The ROM and trainer sheets must match the pin byte for byte, and so must the manifest and catalog but for the
// commit that they name. <artifact>.stage.json records the exact bytes and what they were built with.
import { existsSync, mkdirSync, mkdtempSync, readFileSync, readdirSync, realpathSync, renameSync, rmSync, writeFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { pathToFileURL } from 'node:url';
import { candidate, profiles } from './candidate.js';
import { gameBuild, sourceCommit } from './game.js';
import { atRevision, sha256 } from './host-input.js';

// Two ROMs of one commit share its folder. A file that is there already stays, and candidate checks it.
function place(root, revision, contents) {
  const dest = join(root, revision);
  const missing = Object.entries(contents).filter(([name]) => !existsSync(join(dest, name)));
  if (!missing.length) return Object.keys(contents).length && console.log('Keeping existing stage', dest);
  mkdirSync(root, { recursive: true });
  if (realpathSync(root) !== resolve(root)) throw Error('Invalid staging path');
  const draft = mkdtempSync(join(root, 'new-'));
  try {
    for (const [name, bytes] of missing) writeFileSync(join(draft, name), bytes, { flag: 'wx', mode: 0o400 });
    if (!existsSync(dest)) renameSync(draft, dest);
    else for (const [name] of missing) renameSync(join(draft, name), join(dest, name));
  } finally {
    rmSync(draft, { recursive: true, force: true });
  }
}

// Returns the checked candidate. A build that is staged already isn't built again.
export async function stage(profile, revision = sourceCommit()) {
  const pin = JSON.parse(readFileSync('test/fixtures/host-v1/builds.json'))[profile.handoff];
  if (!pin) throw Error('Unknown candidate pin ' + profile.handoff);
  const { artifact = 'pokeemerald-host' } = profile, files = {}, sheets = {};
  if (existsSync(join('.runs/handoffs', revision, artifact + '.stage.json'))) return candidate(profile, revision);
  const { dir, ...built } = gameBuild(profile, revision), recorded = {};
  for (const [ext, hash] of [['gba', pin.romSha256], ['manifest.json', pin.manifestSha256], ['catalog.json', pin.catalogSha256]]) {
    const name = artifact + '.' + ext;
    if (!hash && ext === 'catalog.json') {
      if (built.files[name]) throw Error('The pin has no ' + name);
      continue; // no Battle Plaza (candidate.js)
    }
    const bytes = readFileSync(join(dir, name));
    if (sha256(bytes) !== built.files[name]?.sha256) throw Error(name + ' changed after the build');
    if (sha256(ext === 'gba' ? bytes : atRevision(bytes, revision, pin.revision)) !== hash)
      throw Error(name + ' is not the pinned build ' + profile.handoff + '. If game/ changed on purpose, run npm run pin.');
    files[name] = bytes;
    recorded[name] = hash;
  }
  // Where a digest here differs from the built one, the revision is the only difference.
  files[artifact + '.stage.json'] = JSON.stringify({ ...built, pin: { name: profile.handoff, revision: pin.revision, sha256: recorded } }, null, 2) + '\n';
  // Sheets are found by content, so a renamed picture still counts and a changed one never does.
  const people = join(dir, 'graphics/object_events/pics/people'), pictures = new Map();
  for (const file of readdirSync(people, { recursive: true })) {
    if (!file.endsWith('.png')) continue;
    const bytes = readFileSync(join(people, file));
    pictures.set(sha256(bytes), bytes);
  }
  for (const [name, hash] of Object.entries(pin.assets ?? {})) {
    if (!pictures.has(hash)) throw Error('game/ has no picture for ' + name);
    sheets[name] = pictures.get(hash);
  }
  place('.runs/handoffs', revision, files);
  place('.runs/assets', revision, sheets);
  return candidate(profile, revision);
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
  if (process.argv.length > 2) throw Error('Expected no argument. The games are built from this commit.');
  const revision = sourceCommit();
  for (const profile of profiles()) {
    const { input, trainers } = await stage(profile, revision);
    console.log('Staged', profile.handoff, revision, input.host.romSha256, trainers.length, 'trainer looks');
  }
}
