// Offline audit of the combined FireRed and LeafGreen build. Every Pokémon that only one of the two
// games had needs a source in one save. See game/docs/frlg-exclusives.md.
import { readFileSync, readdirSync } from 'node:fs';

const names = text => text.trim().split(/\s+/);
export const exclusives = {
  FireRed: names(`EKANS ARBOK ODDISH GLOOM VILEPLUME BELLOSSOM PSYDUCK GOLDUCK GROWLITHE ARCANINE SHELLDER
    CLOYSTER SCYTHER SCIZOR ELEKID ELECTABUZZ WOOPER QUAGSIRE MURKROW QWILFISH DELIBIRD SKARMORY`),
  LeafGreen: names(`SANDSHREW SANDSLASH VULPIX NINETALES BELLSPROUT WEEPINBELL VICTREEBEL SLOWPOKE SLOWBRO
    SLOWKING STARYU STARMIE MAGBY MAGMAR PINSIR AZURILL MARILL AZUMARILL MISDREAVUS SNEASEL REMORAID
    OCTILLERY MANTINE`),
};
export const deoxysForms = ['NORMAL', 'ATTACK', 'DEFENSE', 'SPEED'];

const encounters = 'src/data/wild_encounters.json';
const families = [1, 2, 3].map(gen => 'src/data/pokemon/species_info/gen_' + gen + '_families.h');
const forms = 'src/data/pokemon/form_change_tables.h';
const itemBalls = 'data/scripts/item_ball_scripts_frlg.inc';
const maps = readdirSync('game/data/maps').filter(name => name.endsWith('_Frlg')).sort();
const mapFile = (map, file) => 'data/maps/' + map + '/' + file;
export const fromDisk = path => readFileSync('game/' + path, 'utf8');
const word = name => new RegExp('\\b' + name + '\\b');

function wildSpecies(read, kanto) {
  const found = new Set();
  for (const group of JSON.parse(read(encounters)).wild_encounter_groups) {
    if (group.label !== 'gWildMonHeaders') continue;
    for (const table of group.encounters) {
      // wild_encounters_to_header.py gives the Kanto build only the tables with this label.
      if (!table.base_label.includes('FireRed') || !kanto.has(table.map)) continue;
      for (const field of Object.values(table))
        if (field?.encounter_rate > 0) for (const mon of field.mons) found.add(mon.species.replace('SPECIES_', ''));
    }
  }
  return found;
}

// Trades are left out: one save must be enough.
export function evolutions(read) {
  const found = [];
  for (const file of families) {
    const entries = read(file).split(/^ {4}\[SPECIES_(\w+)\] *=/m);
    for (let i = 1; i < entries.length; i += 2) {
      const list = entries[i + 1].match(/\.evolutions = EVOLUTION\(([\s\S]*?)\),\n/)?.[1] ?? '';
      for (const [, method, item, to] of list.matchAll(/\{(EVO_LEVEL|EVO_ITEM), *(\w+), *SPECIES_(\w+)/g))
        found.push({ from: entries[i], to, item: method === 'EVO_ITEM' ? item : undefined });
    }
  }
  return found;
}

export function audit(read = fromDisk) {
  const mapData = maps.map(map => read(mapFile(map, 'map.json')));
  const scripts = maps.map(map => read(mapFile(map, 'scripts.inc')));
  const kanto = new Set(mapData.map(text => JSON.parse(text).id));
  const balls = read(itemBalls).split(/^(\w+)::/m);
  const obtainable = item => [...mapData, ...scripts].some(text => word(item).test(text)) ||
    balls.some((body, i) => i % 2 === 0 && i > 0 && word(item).test(body) &&
      mapData.some(text => word(balls[i - 1]).test(text)));

  const sources = new Map([...wildSpecies(read, kanto)].map(name => [name, 'Wild']));
  const steps = evolutions(read);
  for (let size = -1; size !== sources.size;) {
    size = sources.size;
    for (const { from, to, item } of steps) {
      if (sources.has(from) && !sources.has(to) && (!item || obtainable(item))) sources.set(to, 'Evolves from ' + title(from));
    }
  }
  // A day care egg holds the first stage of its parent.
  for (const { from, to } of steps)
    if (!sources.has(from) && sources.has(to) && !steps.some(step => step.to === from)) sources.set(from, 'Egg of ' + title(to));

  const problems = [];
  const rows = Object.entries(exclusives).flatMap(([game, list]) => list.map(name => {
    if (!sources.has(name)) problems.push(game + ': ' + name + ' has no source');
    return { game, name: title(name), source: sources.get(name) };
  }));

  const script = map => read(mapFile(map, 'scripts.inc'));
  const needs = (text, pattern, problem) => { if (!pattern.test(text)) problems.push(problem); };
  needs(script('BirthIsland_Exterior_Frlg'), /seteventmon SPECIES_DEOXYS\b/, 'DEOXYS has no battle');
  needs(script('OneIsland_PokemonCenter_1F_Frlg'), /giveitem ITEM_AURORA_TICKET\b/, 'DEOXYS has no ticket');
  needs(script('TwoIsland_JoyfulGameCorner_Frlg'), /giveitem_msg \w+, ITEM_METEORITE\b/, 'The METEORITE is not given back');
  const next = new Map([...read(forms).matchAll(/sDeoxys(\w+)FormChangeTable\[\] =\s*\{\s*\{FORM_CHANGE_ITEM_USE, *SPECIES_DEOXYS_(\w+), *ITEM_METEORITE\}/g)]
    .map(([, from, to]) => [from.toUpperCase(), to]));
  const reached = new Set();
  for (let form = 'NORMAL'; form && !reached.has(form); form = next.get(form)) reached.add(form);
  for (const form of deoxysForms) if (!reached.has(form)) problems.push('DEOXYS cannot change to ' + form);
  return { rows, problems };
}

export const title = name => name[0] + name.slice(1).toLowerCase();
