// Scratch lane only. Keep the playable build, production catalog and saves untouched.
import { copyFileSync, readFileSync, writeFileSync } from 'node:fs';
import { writeHostPackage } from './host-package.js';
import { join } from 'node:path';
import { hostInput } from './host-input.js';
import { readCatalog } from '../adapters/emerald/catalog.js';
import { runtimeCatalog } from './plaza.js';
import { worldProfiles } from '../npc/profiles.js';

export async function stageMatches(dir, worldGen, plazaGen) {
  const input = await hostInput(process.env.WG_MATCH_BUILD);
  const { host, manifest, catalog } = input;
  const { ids, plaza } = readCatalog(host, catalog);
  const runtime = runtimeCatalog({ ids, plaza });
  const file = join(dir, 'build.json');
  const build = JSON.parse(readFileSync(file));
  if (build.saveSchema !== plaza.saveSchema) throw Error('Synthetic trainer save schema mismatch');
  build.trainers = plaza.looks.map(({ graphicsId }) => {
    const asset = build.trainers.find(t => t.graphicsId === graphicsId);
    if (!asset) throw Error('Missing trainer graphics for the native catalog');
    return asset;
  });
  Object.assign(build, writeHostPackage(dir, input), { catalogHash: host.romSha256,
    saveId: 'match-probe', saveProfiles: { 'match-probe': build.saveProfiles[build.saveId] }, hostProbe: manifest,
    plaza: { names: runtime.names, format: runtime.format, wire: runtime.constraints.wire } });
  writeFileSync(file, JSON.stringify(build));
  copyFileSync('scripts/match-probe.js', join(dir, 'match-probe.js'));
  writeFileSync(worldGen, JSON.stringify(worldProfiles(ids, runtime)));
  writeFileSync(plazaGen, JSON.stringify(runtime));
}
