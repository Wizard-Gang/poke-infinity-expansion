// Offline audit of the combined HeartGold and SoulSilver build. A place with a Johto wild table needs
// every Pokémon that only one of the two games had there. See game/docs/hgss-exclusives.md.
import { evolutions, fromDisk, title } from './exclusives.mjs';

const wild = (...places) => ({ places });
const from = parent => ({ parent });
const other = source => ({ source });
export const johtoExclusives = {
  HeartGold: {
    MANKEY: wild('Route 9', 'Route 42'),
    PRIMEAPE: from('MANKEY'),
    GROWLITHE: wild('Route 7', 'Route 8', 'Route 36', 'Route 37', 'Route 48'),
    ARCANINE: from('GROWLITHE'),
    OMANYTE: other('Helix Fossil from the Ruins of Alph'),
    OMASTAR: from('OMANYTE'),
    SPINARAK: wild('Route 2', 'Route 30', 'Route 31', 'Route 37'),
    ARIADOS: from('SPINARAK'),
    GLIGAR: wild('Route 45'),
    GLISCOR: from('GLIGAR'),
    MANTINE: wild('Route 41'),
    MANTYKE: from('MANTINE'),
    PHANPY: wild('Route 45', 'Mt. Silver'),
    DONPHAN: from('PHANPY'),
    SABLEYE: other('Swarm on Route 9'),
    BALTOY: other('Swarm on Route 3'),
    CLAYDOL: from('BALTOY'),
    ANORITH: other('Claw Fossil from Cliff Cave'),
    ARMALDO: from('ANORITH'),
    LATIAS: other('Roams Kanto'),
    KYOGRE: other('Embedded Tower'),
  },
  SoulSilver: {
    VULPIX: wild('Route 7', 'Route 8', 'Route 36', 'Route 37', 'Route 48'),
    NINETALES: from('VULPIX'),
    MEOWTH: wild('Route 5', 'Route 6', 'Route 7', 'Route 8', 'Route 38', 'Route 39'),
    PERSIAN: from('MEOWTH'),
    KABUTO: other('Dome Fossil from the Ruins of Alph'),
    KABUTOPS: from('KABUTO'),
    LEDYBA: wild('Route 2', 'Route 30', 'Route 31', 'Route 37'),
    LEDIAN: from('LEDYBA'),
    TEDDIURSA: wild('Route 45', 'Mt. Silver'),
    URSARING: from('TEDDIURSA'),
    DELIBIRD: wild('Ice Path'),
    SKARMORY: wild('Route 45'),
    MAWILE: other('Swarm on Route 9'),
    GULPIN: other('Swarm on Route 3'),
    SWALOT: from('GULPIN'),
    LILEEP: other('Root Fossil from Cliff Cave'),
    CRADILY: from('LILEEP'),
    LATIOS: other('Roams Kanto'),
    GROUDON: other('Embedded Tower'),
  },
};

// "Route 30" is MAP_ROUTE30, and "Ice Path" is every map that starts with MAP_ICE_PATH.
const mapName = place => 'MAP_' + place.toUpperCase().replace('ROUTE ', 'ROUTE').replace('. ', '_').replaceAll(' ', '_');
const isIn = (map, place) => map === mapName(place) || map.startsWith(mapName(place) + '_');

// Only tables with this label belong to the two games. The Kanto maps still have FireRed's tables.
const johtoTables = read => JSON.parse(read('src/data/wild_encounters.json')).wild_encounter_groups
  .filter(group => group.label === 'gWildMonHeaders').flatMap(group => group.encounters)
  .filter(table => table.base_label.startsWith('gJohto_'));
const holds = (table, name) => Object.values(table)
  .some(field => field?.encounter_rate > 0 && field.mons.some(mon => mon.species === 'SPECIES_' + name));

export function auditJohto(read = fromDisk) {
  const tables = johtoTables(read);
  const steps = evolutions(read);
  const problems = [];
  const rows = Object.entries(johtoExclusives).flatMap(([game, list]) => {
    const found = {};
    for (const [name, { places = [] }] of Object.entries(list)) {
      found[name] = [];
      for (const place of places) {
        const here = tables.filter(table => isIn(table.map, place));
        if (here.some(table => holds(table, name))) found[name].push(place);
        else if (here.length) problems.push(game + ': ' + name + ' is missing on ' + place);
      }
    }
    return Object.entries(list).map(([name, { places, parent, source }]) => {
      // Mantyke is the egg of its parent, so the step may run either way.
      if (parent && !steps.some(step => [step.from, step.to].sort().join() === [name, parent].sort().join()))
        problems.push(game + ': ' + name + ' does not belong to ' + parent);
      const original = places?.join(', ') ?? source ?? (name === 'MANTYKE' ? 'Egg of ' : 'Evolves from ') + title(parent);
      const here = parent ? (found[parent].length ? original : '') : found[name].join(', ');
      return { game, name: title(name), original, here: here || 'Not yet' };
    });
  });
  return { rows, problems, places: [...new Set(tables.map(table => table.map))] };
}
