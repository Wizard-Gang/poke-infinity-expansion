// Offline check of the combined Diamond, Pearl and Platinum build: which Pokémon have no source in one
// save yet, and where the region plan puts them. See game/docs/dppt-exclusives.md.
// Gaps are only reported. Run it with --strict to fail on them.
import { readdirSync } from 'node:fs';
import { resolve } from 'node:path';
import { fileURLToPath } from 'node:url';
import { fromDisk, title as capitalize } from './exclusives.mjs';
import { readDescriptions } from './regions.mjs';

const names = text => text.trim().split(/\s+/);
// What only Platinum had without an event. Manaphy, which needs an event everywhere, is in the Pokédex list.
export const sinnohExclusives = {
  Diamond: names(`SEEL DEWGONG SCYTHER SCIZOR MURKROW HONCHKROW LARVITAR PUPITAR TYRANITAR POOCHYENA MIGHTYENA
    ARON LAIRON AGGRON KECLEON CRANIDOS RAMPARDOS STUNKY SKUNTANK DIALGA`),
  Pearl: names(`SLOWPOKE SLOWBRO SLOWKING PINSIR MISDREAVUS MISMAGIUS HOUNDOUR HOUNDOOM STANTLER SPHEAL SEALEO
    WALREIN BAGON SHELGON SALAMENCE SHIELDON BASTIODON GLAMEOW PURUGLY PALKIA`),
  Platinum: names('TANGELA TANGROWTH ARTICUNO ZAPDOS MOLTRES TROPIUS'),
};
// The regional Pokédex of Platinum, in its order.
export const sinnohDex = names(`TURTWIG GROTLE TORTERRA CHIMCHAR MONFERNO INFERNAPE PIPLUP PRINPLUP EMPOLEON STARLY
  STARAVIA STARAPTOR BIDOOF BIBAREL KRICKETOT KRICKETUNE SHINX LUXIO LUXRAY ABRA KADABRA ALAKAZAM MAGIKARP GYARADOS
  BUDEW ROSELIA ROSERADE ZUBAT GOLBAT CROBAT GEODUDE GRAVELER GOLEM ONIX STEELIX CRANIDOS RAMPARDOS SHIELDON
  BASTIODON MACHOP MACHOKE MACHAMP PSYDUCK GOLDUCK BURMY WORMADAM MOTHIM WURMPLE SILCOON BEAUTIFLY CASCOON DUSTOX
  COMBEE VESPIQUEN PACHIRISU BUIZEL FLOATZEL CHERUBI CHERRIM SHELLOS GASTRODON HERACROSS AIPOM AMBIPOM DRIFLOON
  DRIFBLIM BUNEARY LOPUNNY GASTLY HAUNTER GENGAR MISDREAVUS MISMAGIUS MURKROW HONCHKROW GLAMEOW PURUGLY GOLDEEN
  SEAKING BARBOACH WHISCASH CHINGLING CHIMECHO STUNKY SKUNTANK MEDITITE MEDICHAM BRONZOR BRONZONG PONYTA RAPIDASH
  BONSLY SUDOWOODO MIME_JR MR_MIME HAPPINY CHANSEY BLISSEY CLEFFA CLEFAIRY CLEFABLE CHATOT PICHU PIKACHU RAICHU
  HOOTHOOT NOCTOWL SPIRITOMB GIBLE GABITE GARCHOMP MUNCHLAX SNORLAX UNOWN RIOLU LUCARIO WOOPER QUAGSIRE WINGULL
  PELIPPER GIRAFARIG HIPPOPOTAS HIPPOWDON AZURILL MARILL AZUMARILL SKORUPI DRAPION CROAGUNK TOXICROAK CARNIVINE
  REMORAID OCTILLERY FINNEON LUMINEON TENTACOOL TENTACRUEL FEEBAS MILOTIC MANTYKE MANTINE SNOVER ABOMASNOW SNEASEL
  WEAVILE UXIE MESPRIT AZELF DIALGA PALKIA MANAPHY ROTOM GLIGAR GLISCOR NOSEPASS PROBOPASS RALTS KIRLIA GARDEVOIR
  GALLADE LICKITUNG LICKILICKY EEVEE VAPOREON JOLTEON FLAREON ESPEON UMBREON LEAFEON GLACEON SWABLU ALTARIA TOGEPI
  TOGETIC TOGEKISS HOUNDOUR HOUNDOOM MAGNEMITE MAGNETON MAGNEZONE TANGELA TANGROWTH YANMA YANMEGA TROPIUS RHYHORN
  RHYDON RHYPERIOR DUSKULL DUSCLOPS DUSKNOIR PORYGON PORYGON2 PORYGON_Z SCYTHER SCIZOR ELEKID ELECTABUZZ ELECTIVIRE
  MAGBY MAGMAR MAGMORTAR SWINUB PILOSWINE MAMOSWINE SNORUNT GLALIE FROSLASS ABSOL GIRATINA`);
export const wanted = [...new Set([...sinnohDex, ...Object.values(sinnohExclusives).flat()])];

// Each slice of the region plan on issue 9, in order of travel. The first stage of every family has one slice, and
// so has every item that an evolution needs. A slice with `built` must hold all of its Pokémon and items.
const slice = (places, pokemon, items = '', built = false) =>
  ({ places, pokemon: names(pokemon), items: items ? names(items) : [], built });
export const plan = [
  slice(['Route 201', 'Lake Verity'], 'STARLY BIDOOF KRICKETOT', '', true),
  slice(['Briar Lane', 'Copperwick'], 'SHINX BUDEW BUNEARY PACHIRISU BURMY ABRA CHINGLING BRONZOR', '', true),
  slice(['Tollgate Road', 'Hushwood', 'Fernhollow'],
    'WURMPLE COMBEE CHERUBI HOOTHOOT PICHU POOCHYENA AIPOM HERACROSS SCYTHER PINSIR STANTLER RALTS BONSLY', 'LEAF_STONE', true),
  slice(['Windrow Pass', 'Windrow Tunnel', 'Larkspire'],
    'ZUBAT GEODUDE ONIX MACHOP MEDITITE NOSEPASS ARON CLEFFA DRIFLOON SWABLU GLIGAR TOGEPI EEVEE',
    'MOON_STONE THUNDER_STONE RAZOR_FANG', true),
  slice(['Saltmere Path', 'Tidebell Cave', 'Saltmere'],
    'TURTWIG CHIMCHAR PIPLUP MAGIKARP WINGULL BUIZEL SHELLOS CHATOT GLAMEOW STUNKY SLOWPOKE SEEL SPHEAL AZURILL TENTACOOL FINNEON REMORAID MANTYKE',
    'WATER_STONE KINGS_ROCK', true),
  slice(['Gullwater', 'Mistfen', 'Stillwater'],
    'PSYDUCK GOLDEEN FEEBAS WOOPER BARBOACH SKORUPI CROAGUNK CARNIVINE YANMA TANGELA TROPIUS KECLEON GASTLY MISDREAVUS MURKROW DUSKULL ROTOM SPIRITOMB',
    'PRISM_SCALE DUSK_STONE REAPER_CLOTH'),
  slice(['Cinder Road', 'Cinder Works', 'Emberdown'],
    'PONYTA HOUNDOUR HIPPOPOTAS RHYHORN MAGBY ELEKID MAGNEMITE PORYGON CRANIDOS SHIELDON',
    'FIRE_STONE METAL_COAT PROTECTOR MAGMARIZER ELECTIRIZER UPGRADE DUBIOUS_DISC LINKING_CORD'),
  slice(['Frostbarrow Trail', 'Frostbarrow Cave', 'Frostbarrow'], 'SNOVER SNEASEL SWINUB SNORUNT ABSOL',
    'ICE_STONE RAZOR_CLAW DAWN_STONE'),
  slice(['Highmoor', 'Starfall Crater', 'Starfall'],
    'GIBLE LARVITAR BAGON GIRAFARIG LICKITUNG RIOLU MIME_JR HAPPINY MUNCHLAX', 'SHINY_STONE OVAL_STONE'),
  slice(['Summit Road', 'Silent Hall', 'Crown Belfry'],
    'UNOWN UXIE MESPRIT AZELF DIALGA PALKIA GIRATINA ARTICUNO ZAPDOS MOLTRES MANAPHY'),
];

const special = { HM_SURF: 'Surf', HM_ROCK_SMASH: 'Rock Smash', MIME_JR: 'Mime Jr.', MR_MIME: 'Mr. Mime', PORYGON_Z: 'Porygon-Z', UPGRADE: 'Up-Grade', KINGS_ROCK: 'King’s Rock' };
export const title = name => special[name] ?? name.split('_').map(capitalize).join(' ');
// "Route 201" is MAP_ROUTE201, and "Hushwood" is every map that starts with MAP_HUSHWOOD.
const mapName = place => 'MAP_' + place.toUpperCase().replace('ROUTE ', 'ROUTE').replaceAll(' ', '_');
const isIn = (map, place) => map === mapName(place) || map.startsWith(mapName(place) + '_');
// One form is enough, except for the forms of other regions, which are other Pokémon.
const species = name => name.replace(/_(PLANT|SANDY|TRASH|WEST|EAST|OVERCAST|SUNSHINE|ALTERED|ORIGIN)$/, '').replace(/^UNOWN_.*/, 'UNOWN');

const tools = {
  water_mons: ['HM_SURF', 'HM03'], rock_smash_mons: ['HM_ROCK_SMASH', 'HM06'],
  old_rod: ['OLD_ROD'], good_rod: ['GOOD_ROD'], super_rod: ['SUPER_ROD'],
};
const families = [1, 2, 3, 4].map(gen => 'src/data/pokemon/species_info/gen_' + gen + '_families.h');

// Trades with another player are left out: one save must be enough.
export function sinnohEvolutions(read = fromDisk, maps = new Set()) {
  const found = [];
  for (const file of families) {
    const entries = read(file).split(/^ {4}\[SPECIES_(\w+)\] *=/m);
    for (let i = 1; i < entries.length; i += 2) {
      const list = entries[i + 1].match(/\.evolutions = EVOLUTION\(([\s\S]*?)\),\n/)?.[1] ?? '';
      for (const [, method, value, to, conditions = ''] of
        list.matchAll(/\{(EVO_LEVEL|EVO_ITEM), *(\w+), *SPECIES_(\w+)(?:, *CONDITIONS\(((?:\{[^}]*\},?\s*)*)\))?\}/g)) {
        const step = { from: species(entries[i]), to: species(to), items: method === 'EVO_ITEM' ? [value.replace('ITEM_', '')] : [], party: [] };
        let possible = true;
        for (const [, condition, wants] of conditions.matchAll(/\{(\w+)(?:, *(\w+))?[^}]*\}/g)) {
          if (condition === 'IF_HOLD_ITEM') step.items.push(wants.replace('ITEM_', ''));
          else if (condition === 'IF_SPECIES_IN_PARTY') step.party.push(species(wants.replace('SPECIES_', '')));
          else if (condition === 'IF_REGION') possible &&= wants === 'REGION_SINNOH';
          else if (condition === 'IF_NOT_REGION') possible &&= wants !== 'REGION_SINNOH';
          else if (condition === 'IF_IN_MAP') possible &&= maps.has(wants);
          // The place names here belong to Hoenn, and nothing raises beauty.
          else if (condition === 'IF_IN_MAPSEC' || condition === 'IF_MIN_BEAUTY') possible = false;
        }
        if (possible) found.push(step);
      }
    }
  }
  return found;
}

// Adds every evolution that the sources and items allow.
function evolve(sources, steps, hasItem) {
  for (let size = -1; size !== sources.size;) {
    size = sources.size;
    for (const { from, to, items, party } of steps)
      if (sources.has(from) && !sources.has(to) && items.every(hasItem) && party.every(name => sources.has(name)))
        sources.set(to, { how: 'Evolves from ' + title(from), maps: new Set() });
  }
}

// Shares out what one save gets only once. `free` has no limit, and `stock` counts the single Pokémon, items and trades.
// A copy that evolves is gone, but the save had each stage on the way.
function shareOut(names, free, reachable, steps, stock) {
  const got = new Set(free);
  const take = (key, left) => (left.get(key) ?? 0) > 0 && left.set(key, left.get(key) - 1);
  const make = (name, left, path = []) => {
    if (free.has(name)) return { left, line: [name] };
    const rest = new Map(left);
    if (take(name, rest)) return { left: rest, line: [name] };
    for (const { from, to, items, party } of steps) {
      if (to !== name || path.includes(from) || !party.every(partner => reachable.has(partner))) continue;
      const made = make(from, left, [...path, name]);
      if (!made) continue;
      const after = new Map(made.left);
      if (items.every(item => take('ITEM_' + item, after))) return { left: after, line: [...made.line, name] };
    }
  };
  // Last stages come first, because their copy also covers the earlier ones.
  const height = (name, path = []) => Math.max(0, ...steps.filter(({ from, to }) => from === name && reachable.has(to) && !path.includes(to))
    .map(({ to }) => 1 + height(to, [...path, name])));
  for (const { name } of names.map(name => ({ name, height: height(name) })).sort((a, b) => a.height - b.height)) {
    const made = got.has(name) ? undefined : make(name, stock);
    if (!made) continue;
    stock = made.left;
    made.line.forEach(stage => got.add(stage));
  }
  return got;
}

function readSinnoh(read) {
  const maps = new Map(), readScript = path => read(path).replace(/\/\*[\s\S]*?\*\//g, '');
  for (const folder of readdirSync('game/data/maps', { withFileTypes: true }).filter(entry => entry.isDirectory()).map(entry => entry.name).sort()) {
    const text = read('data/maps/' + folder + '/map.json');
    const data = JSON.parse(text);
    if (data.region === 'REGION_SINNOH') maps.set(data.id, { text, script: readScript('data/maps/' + folder + '/scripts.inc') });
  }
  const shared = readdirSync('game/data/scripts').filter(name => name.startsWith('sinnoh')).sort().map(name => readScript('data/scripts/' + name));
  return { maps, scripts: [...[...maps].map(([map, { script }]) => ({ map, script })), ...shared.map(script => ({ map: '', script }))] };
}

const isChoice = line => /@.*one of several/i.test(line);
// How often one save gets each item. A shop never runs out. A script counts once, because its branches repeat a gift.
function itemsIn(maps, scripts) {
  const items = new Map(), add = (name, count) => items.set(name, (items.get(name) ?? 0) + count);
  // A map file names the items on the ground. In a script only these lines hand one over or sell it.
  for (const { text } of maps.values()) for (const [, name] of text.matchAll(/"ITEM_(\w+)"/g)) add(name, 1);
  for (const { script } of scripts) {
    const lines = [...script.matchAll(/^\s*(giveitem\w*|additem|finditem|\.2byte)\b[^@\n]*?\bITEM_(\w+).*$/gm)].filter(([line]) => !isChoice(line));
    for (const name of new Set(lines.map(match => match[2]))) add(name, lines.some(match => match[2] === name && match[1] === '.2byte') ? Infinity : 1);
  }
  return items;
}

export function auditSinnoh(read = fromDisk, slices = plan) {
  const { maps, scripts } = readSinnoh(read);
  const items = itemsIn(maps, scripts);
  const hasItem = name => items.has(name);
  const sources = new Map(), waiting = new Map(), wild = new Set(), stock = new Map([...items].map(([name, count]) => ['ITEM_' + name, count]));
  const add = (name, how, map) => {
    const here = sources.get(name) ?? { how, maps: new Set() };
    sources.set(name, here);
    if (map) here.maps.add(map);
  };

  const timed = readDescriptions(read('include/constants/game_description.h')).find(block => block.define === 'PLATINUM').values.GAME_HAS_TIME_ENCOUNTERS === 'TRUE';
  const group = JSON.parse(read('src/data/wild_encounters.json')).wild_encounter_groups.find(({ label }) => label === 'gWildMonHeaders');
  const rods = Object.entries(group.fields.find(field => field.type === 'fishing_mons').groups);
  for (const table of group.encounters) {
    if (!table.base_label.startsWith('gSinnoh_') || !maps.has(table.map)) continue;
    if (!timed && /_(Day|Evening|Night)$/.test(table.base_label)) continue;
    for (const [field, { encounter_rate: rate, mons = [] }] of Object.entries(table).filter(([, value]) => value?.mons)) {
      if (!(rate > 0)) continue;
      mons.forEach((mon, slot) => {
        const tool = field === 'fishing_mons' ? rods.find(([, slots]) => slots.includes(slot))?.[0] : field;
        const name = species(mon.species.replace('SPECIES_', ''));
        if (!tools[tool] || tools[tool].some(hasItem)) { add(name, 'Wild', table.map); wild.add(name); }
        else waiting.set(name, tools[tool][0]);
      });
    }
  }

  const trades = [];
  for (const { map, script } of scripts) {
    const single = new Set();
    for (const [line, command] of script.matchAll(/^\s*(givemon|giveegg|setwildbattle|seteventmon)\b.*$/gm)) {
      if (isChoice(line)) continue;
      for (const [, name] of line.split('@')[0].matchAll(/\bSPECIES_(\w+)/g)) {
        add(species(name), command.startsWith('give') ? 'Gift' : 'Scene', map);
        single.add(species(name));
      }
    }
    for (const name of single) stock.set(name, (stock.get(name) ?? 0) + 1);
    for (const [, name] of script.matchAll(/^[^@\n]*\bINGAME_TRADE_(\w+)/gm)) {
      const entry = read('src/data/trade.h').split('[INGAME_TRADE_' + name + ']')[1]?.split('\n    }')[0] ?? '';
      const [given, asked] = ['species', 'requestedSpecies'].map(field => entry.match(new RegExp('\\.' + field + ' = SPECIES_(\\w+)'))?.[1]);
      if (given && asked) trades.push({ given: species(given), asked: species(asked), map });
    }
  }

  const steps = sinnohEvolutions(read, maps);
  const dayCare = [...read('data/scripts/day_care.inc').matchAll(/^(\w+)::?/gm)].map(match => match[1]);
  const texts = [...[...maps.values()].map(({ text }) => text), ...scripts.map(({ script }) => script)];
  const hasDayCare = texts.some(text => dayCare.some(label => new RegExp('\\b' + label + '\\b').test(text)));
  const grow = (found, has, swaps) => {
    for (let size = -1; size !== found.size;) {
      size = found.size;
      evolve(found, steps, has);
      for (const { given, asked, map } of swaps) if (found.has(asked)) {
        if (!found.has(given)) found.set(given, { how: 'Trade for ' + title(asked), maps: new Set() });
        if (map) found.get(given).maps.add(map);
      }
      if (hasDayCare) for (const { from, to } of steps) if (found.has(to) && !found.has(from)) found.set(from, { how: 'Egg of ' + title(to), maps: new Set() });
    }
    return found;
  };
  // With a day care every Pokémon can be bred again. Without one, only wild Pokémon have no limit.
  const free = new Map([...sources].filter(([name]) => hasDayCare || wild.has(name)).map(([name]) => [name, { maps: new Set() }]));
  grow(free, name => items.get(name) === Infinity, hasDayCare ? trades : []);
  grow(sources, hasItem, trades);
  trades.forEach((trade, index) => stock.set('ITEM_TRADE ' + index, 1));
  const swaps = trades.map(({ given, asked }, index) => ({ from: asked, to: given, items: ['TRADE ' + index], party: [] }));
  const got = shareOut(wanted, new Set(free.keys()), sources, [...steps, ...swaps], stock);

  const placeOf = new Map(slices.flatMap(({ places, pokemon }) => pokemon.map(name => [name, places.join(', ')])));
  const rows = wanted.map(name => {
    const games = Object.keys(sinnohExclusives).filter(game => sinnohExclusives[game].includes(name));
    if (got.has(name)) return { name, games, source: sources.get(name).how };
    const step = steps.filter(({ to }) => to === name).sort((a, b) => a.items.length - b.items.length)[0];
    const lacks = waiting.get(name) ?? step?.items.find(item => !hasItem(item));
    return { name, games, next: placeOf.has(name) ? 'planned for ' + placeOf.get(name) : step ? 'evolves from ' + title(step.from) : 'no plan', lacks, tooFew: sources.has(name) };
  });

  const problems = [];
  for (const { places, pokemon, items: needed, built } of slices.filter(({ built }) => built)) {
    for (const name of pokemon)
      if (![...sources.get(name)?.maps ?? []].some(map => places.some(place => isIn(map, place)))) problems.push(title(name) + ' is missing on ' + places.join(', '));
    for (const name of needed) if (!hasItem(name)) problems.push(title(name) + ' is missing, planned for ' + places.join(', '));
  }
  const unmarked = slices.filter(({ places, built }) => !built && [...maps.keys()].some(map => places.some(place => isIn(map, place)))).map(({ places }) => places.join(', '));
  return { rows, gaps: rows.filter(row => !row.source), problems, unmarked };
}

// Whether the finished plan reaches every listed Pokémon, and which items its evolutions need.
export function reviewPlan(read = fromDisk, slices = plan) {
  const planned = slices.flatMap(({ pokemon }) => pokemon), steps = sinnohEvolutions(read);
  const all = new Map(planned.map(name => [name, { maps: new Set() }])), free = new Map(all);
  const items = new Set(slices.flatMap(slice => slice.items));
  evolve(all, steps, name => items.has(name));
  evolve(free, steps, () => false);
  const needed = steps.filter(({ from, to, items }) => items.length && all.has(from) && wanted.includes(to) && !free.has(to) &&
    !steps.some(step => step.to === to && !step.items.length)).flatMap(step => step.items);
  return { missing: wanted.filter(name => !all.has(name)), planned, items: [...items], needed: [...new Set(needed)] };
}

// The tables of the guide page. They follow the plan only, so a new wild table never changes the page.
export function planTables(read = fromDisk, slices = plan) {
  const steps = sinnohEvolutions(read);
  const mark = name => Object.keys(sinnohExclusives).filter(game => sinnohExclusives[game].includes(name)).map(game => ' (' + game + ')').join('');
  const where = name => slices.find(({ pokemon }) => pokemon.includes(name))?.places.join(', ') ??
    'Evolves from ' + title(steps.find(({ to }) => to === name).from);
  return {
    places: slices.map(({ places, pokemon, items }) =>
      '| ' + [places.join(', '), pokemon.map(name => title(name) + mark(name)).join(', '), items.map(title).join(', ') || 'None'].join(' | ') + ' |'),
    ...Object.fromEntries(Object.entries(sinnohExclusives).map(([game, list]) => [game, list.map(name => '| ' + title(name) + ' | ' + where(name) + ' |')])),
  };
}

export function report({ rows, gaps, problems, unmarked }) {
  const of = list => list.filter(row => row.source).length + ' of ' + list.length;
  return [
    ...gaps.map(({ name, games, next, lacks, tooFew }) => title(name) + (games.length ? ' (only in ' + games.join(', ') + ')' : '') + ': ' + next +
      (lacks ? ', needs ' + title(lacks) : '') + (tooFew ? ', but one save gets too few copies of its family or item' : '')),
    ...Object.keys(sinnohExclusives).map(game => 'Only in ' + game + ': ' + of(rows.filter(row => row.games.includes(game))) + ' obtainable'),
    'All listed Pokémon: ' + of(rows) + ' obtainable in one save',
    ...unmarked.map(places => 'Has maps but is not marked as built in the plan: ' + places),
    ...problems.map(problem => 'Problem: ' + problem),
  ].join('\n');
}

if (process.argv[1] && resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
  process.chdir(fileURLToPath(new URL('../..', import.meta.url)));
  const result = auditSinnoh();
  console.log(report(result));
  if (result.problems.length || (process.argv.includes('--strict') && result.gaps.length)) process.exitCode = 1;
}
