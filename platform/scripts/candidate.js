import { readFileSync, lstatSync, realpathSync } from 'node:fs';
import { resolve } from 'node:path';
import { readCatalog } from '../adapters/emerald/catalog.js';
import { worldProfiles } from '../npc/profiles.js';
import { runtimeCatalog } from './plaza.js';
import { sourceCommit } from './game.js';
import { hostInput, sha256 } from './host-input.js';

// The cartridges that a release ships. The first is the main one.
export const releaseProfiles = ['profiles/emerald.json', 'profiles/gen1-frlg.json', 'profiles/gen2-hgss.json'];

// ROM_PROFILE names the profiles of a build's cartridges, separated by commas. The first is the main one.
export const profiles = () => (process.env.ROM_PROFILE || 'profiles/emerald.json').split(',')
  .map(file => JSON.parse(readFileSync(file, 'utf8')));

export function trainerAssets(looks) {
  return looks.map(({ graphicsId, frontPic, backPic }) => {
    if (!frontPic || !backPic) throw Error('Missing paired trainer assets');
    return { graphicsId, file: 'trainer-' + graphicsId + '.png' };
  });
}

function checkedFile(directory, name, digest) {
  const file = resolve(directory, name);
  if (realpathSync(file) !== file || !file.startsWith(resolve(directory) + '/')) throw Error('Invalid staged path');
  const stat = lstatSync(file);
  if (!stat.isFile() || stat.nlink !== 1 || (stat.mode & 0o222)) throw Error('Expected a read-only copy of ' + file);
  const bytes = readFileSync(file);
  if (sha256(bytes) !== digest) throw Error('Unexpected SHA-256 for ' + name);
  return bytes;
}

// Everything staged is checked against the pin.
// A pin without a catalog is a cartridge without a Battle Plaza: it has no trainer looks, sheets or
// World NPCs either.
export async function candidate({ handoff, artifact }, revision = sourceCommit()) {
  const pin = JSON.parse(readFileSync('test/fixtures/host-v1/builds.json'))[handoff];
  if (!pin) throw Error('Unknown candidate pin ' + handoff);
  const input = await hostInput(handoff, { artifact, revision });
  if ((input.host.capabilities & 255) !== 255) throw Error('Incomplete host interface');
  const sheets = pin.assets ?? {}, assets = new Map();
  if (!input.catalog) {
    if (Object.keys(sheets).length) throw Error('Unmatched trainer sheets');
    return { input, trainers: [], assets, save: pin.save, npcs: [] };
  }
  const { ids, plaza: full } = readCatalog(input.host, input.catalog);
  const plaza = runtimeCatalog({ ids, plaza: full });
  const trainers = trainerAssets(plaza.looks);
  const add = file => assets.set(file, checkedFile(resolve('.runs/assets', revision), file, sheets[file]));
  for (const trainer of trainers) {
    add(trainer.file);
    const run = 'trainer-' + trainer.graphicsId + '-run.png';
    if (Object.hasOwn(sheets, run)) {
      trainer.running = run;
      add(run);
    }
  }
  if (assets.size !== Object.keys(sheets).length) throw Error('Unmatched trainer sheets');
  return { input, plaza, trainers, assets, save: pin.save, npcs: worldProfiles(ids, plaza) };
}
