// Record changed games for the next release: npm run pin -- <new names, such as E15 F04>
// One name for each cartridge of a release, by the letter its pin has now. Builds game/ at this commit, runs each
// cartridge's native Host tests and records the hashes. Trainer sheets are kept. Commit the result: later commits
// build the same games, and only the revision in their manifests differs (atRevision in host-input.js).
import { readFileSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { releaseProfiles } from './candidate.js';
import { gameBuild, hostTests, sourceCommit } from './game.js';
import { sha256 } from './host-input.js';
import { stage } from './stage.js';

const names = process.argv.slice(2), revision = sourceCommit();
const pinsFile = 'test/fixtures/host-v1/builds.json', pins = JSON.parse(readFileSync(pinsFile));
const cartridges = releaseProfiles.map((file) => {
  const before = JSON.parse(readFileSync(file)), handoff = names.find((name) => name[0] === before.handoff[0]);
  return { file, before, profile: { ...before, handoff } };
});
if (names.length !== cartridges.length || !cartridges.every(({ profile }) => /^[A-Z]\d+$/.test(profile.handoff ?? '')))
  throw Error('Expected a name for each of ' + cartridges.map(({ before }) => before.handoff).join(', '));
for (const { before, profile: { handoff } } of cartridges) if (pins[handoff] && handoff !== before.handoff) throw Error(handoff + ' is taken');

const notes = [];
for (const { file, before, profile } of cartridges) {
  const { artifact, handoff } = profile, source = gameBuild(profile, revision).dir, tests = hostTests(source, profile);
  const digest = (ext) => sha256(readFileSync(join(source, artifact + '.' + ext)));
  const { saveBytes, saveSchema } = JSON.parse(readFileSync(join(source, artifact + '.manifest.json')));
  // The blocks as linked: each but the third has 128 spare bytes to move about in (ASLR in src/load_save.c).
  const save = { gSaveblock1: saveBytes.SaveBlock1 + 128, gSaveblock2: saveBytes.SaveBlock2 + 128,
    gSaveblock3: saveBytes.SaveBlock3, gPokemonStorage: saveBytes.PokemonStorage + 128 };
  // A pin without a catalog is a cartridge without a Battle Plaza (candidate.js).
  const { assets, catalogSha256 } = pins[before.handoff];
  delete pins[before.handoff];
  pins[handoff] = { revision, romSha256: digest('gba'), manifestSha256: digest('manifest.json'),
    ...(catalogSha256 && { catalogSha256: digest('catalog.json') }), save, ...(assets && { assets }) };
  notes.push('Pinned ' + handoff + ' ' + revision + ' ' + pins[handoff].romSha256 + ' (Host tests ' + tests + ' of ' + tests + ')');
  if (saveSchema !== before.saveSchema) notes.push('Save schema ' + saveSchema + ': give ' + file + ' a new saveId and saveSchema, and add its profiles/saves file.');
}
// Nothing changes before every cartridge has passed.
writeFileSync(pinsFile, JSON.stringify(pins, null, 2) + '\n');
for (const { file, profile } of cartridges) writeFileSync(file, JSON.stringify(profile, null, 2) + '\n');
for (const { profile } of cartridges) await stage(profile, revision);
console.log(notes.join('\n'));
