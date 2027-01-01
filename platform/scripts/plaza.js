import { readFileSync } from 'node:fs';
import { sha256 } from './host-input.js';

// A small, deterministic projection of the verified catalog for the browser,
// the World and its agents. No second rules list.
export function runtimeCatalog({ ids, plaza }) {
  const { revision, romSha256, saveSchema, rulesDigest, format, constraints, map, looks, sets, teams } = plaza;
  const names = [], rules = [];
  for (const r of plaza.rentals) {
    if (!r.enabled) continue;
    const mon = plaza.species[r.species];
    // The engine display name omits regional and alternate forms.
    const key = r.species.slice('SPECIES_'.length);
    names[r.id] = mon.aliases?.includes('SPECIES_' + mon.name.toUpperCase()) ? mon.name :
      key.toLowerCase().replaceAll('_', ' ').replace(/\b\w/g, letter => letter.toUpperCase());
    rules[r.id] = {
      types: mon.types.map(t => plaza.types[t].name.toLowerCase()),
      abilities: mon.abilities.map(a => a.slot),
      moves: r.legalMoves.map(m => ids[m]),
    };
  }
  const items = Object.values(plaza.items).map(item => item.id);
  return { revision, romSha256, saveSchema, rulesDigest, format, constraints, map, looks,
    sets, teams, names, items, rules };
}

export function pinnedPlaza() {
  const { E03: pin } = JSON.parse(readFileSync(new URL('../test/fixtures/host-v1/builds.json', import.meta.url)));
  const bytes = readFileSync(new URL('../adapters/emerald/catalog/' + pin.romSha256 + '.json', import.meta.url));
  if (sha256(bytes) !== pin.runtimeSha256) throw Error('Unexpected Plaza runtime catalog digest');
  const catalog = JSON.parse(bytes);
  if (catalog.revision !== pin.revision || catalog.romSha256 !== pin.romSha256)
    throw Error('Mixed Plaza runtime catalog');
  return catalog;
}
