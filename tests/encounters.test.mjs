import { test } from 'node:test';
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { mkdirSync, mkdtempSync, readFileSync, rmSync, symlinkSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { fileURLToPath } from 'node:url';

const game = fileURLToPath(new URL('../game/', import.meta.url));
const source = JSON.parse(readFileSync(join(game, 'src/data/wild_encounters.json'), 'utf8'));
const config = readFileSync(join(game, 'include/config/overworld.h'), 'utf8');

// Runs the real generator in a scratch folder, so that the checkout stays as it is.
function generate(data, settings = config) {
  const root = mkdtempSync(join(tmpdir(), 'encounters-'));
  try {
    for (const folder of ['src/data', 'include/config']) mkdirSync(join(root, folder), { recursive: true });
    for (const link of ['data', 'include/constants']) symlinkSync(join(game, link), join(root, link));
    writeFileSync(join(root, 'include/config/overworld.h'), settings);
    writeFileSync(join(root, 'src/data/wild_encounters.json'), JSON.stringify(data));
    execFileSync('python3', [join(game, 'tools/wild_encounters/wild_encounters_to_header.py')], { cwd: root });
    return readFileSync(join(root, 'src/data/wild_encounters.h'), 'utf8');
  } finally { rmSync(root, { recursive: true }); }
}

// What the compiler keeps of the header for a game with these defines, without spaces.
function keep(header, defines) {
  const open = [], lines = [];
  for (const line of header.split('\n')) {
    const [, word, rest] = /^#(ifdef|if|endif)\b\s*(.*)$/.exec(line.trim()) ?? [];
    if (word === 'endif') { assert.ok(open.length); open.pop(); }
    else if (word) open.push((word === 'ifdef' ? 'defined(' + rest + ')' : rest).split('||').some(part => {
      const [, name] = /^(?:defined\()?(\w+)\)?$/.exec(part.trim()) ?? assert.fail('Unexpected condition: ' + line);
      return defines.includes(name);
    }));
    else if (open.every(Boolean)) lines.push(line.replace(/\/\/.*/, '').replace(/\s+/g, ''));
  }
  assert.equal(open.length, 0);
  return lines.join('');
}
const games = { emerald: ['EMERALD'], firered: ['FIRERED'] };
const heartgold = ['EMERALD', 'IS_HGSS', 'OW_TIME_OF_DAY_ENCOUNTERS'];
const times = ['MORNING', 'DAY', 'EVENING', 'NIGHT'];

// { MORNING: { landMons: 'gTable' }, ... } for one map.
function tablesOf(kept, map) {
  const [, block] = new RegExp('\\.mapNum=MAP_NUM\\(' + map + '\\),\\.encounterTypes=\\{(.*?)\\},\\},').exec(kept) ?? assert.fail('No ' + map);
  return Object.fromEntries([...(block + '}').matchAll(/\[TIME_(\w+)\]=\{(.*?)\}/g)].map(([, time, body]) =>
    [time, Object.fromEntries([...body.matchAll(/\.(\w+)Info=&(\w+)Info/g)].map(([, area, table]) => [area, table]))]));
}
const header = generate(source);

// Taken from the generator and the data before games could choose by time of day. Update a digest only for a change that
// is meant to alter the wild Pokémon of that game. Its ROM pin changes too.
test('Emerald and FireRed keep the tables that they had without the setting', () => {
  const digests = { emerald: 'f86a15037d5ed1272fb38d1f040cd5fe73c1ca3a017f33b4beda66ae51b89a05', firered: '445457835379cf8c216182b651334ef35d1002c8f8088d074eed99602718a555' };
  for (const [name, defines] of Object.entries(games)) {
    const kept = keep(header, defines);
    assert.doesNotMatch(kept, /\[TIME_(DAY|EVENING|NIGHT)\]|Johto/, name);
    assert.equal(createHash('sha256').update(kept).digest('hex'), digests[name], name);
  }
});

test('HeartGold has three tables on Route 29, and its evening uses the day', () => {
  const night = 'gJohto_Route29_Night_LandMons', day = 'gJohto_Route29_Day_LandMons';
  assert.deepEqual(tablesOf(keep(header, heartgold), 'MAP_ROUTE29'), { MORNING: { landMons: 'gJohto_Route29_Morning_LandMons' },
    DAY: { landMons: day }, EVENING: { landMons: day }, NIGHT: { landMons: night } });
});

test('a map with one table has it at every hour', () => {
  const tables = tablesOf(keep(header, heartgold), 'MAP_NEW_BARK_TOWN');
  const only = { waterMons: 'gJohto_NewBarkTown_WaterMons', fishingMons: 'gJohto_NewBarkTown_FishingMons' };
  assert.deepEqual(tables, Object.fromEntries(times.map(time => [time, only])));
});

test('an hour without a table falls back for each kind of encounter, unless the fallback is off', () => {
  const data = structuredClone(source), { encounters } = data.wild_encounter_groups[0];
  const town = encounters.find(({ map }) => map === 'MAP_NEW_BARK_TOWN');
  encounters.push({ map: town.map, base_label: town.base_label + '_Night', water_mons: town.water_mons });
  const base = 'gJohto_NewBarkTown_', day = { waterMons: base + 'WaterMons', fishingMons: base + 'FishingMons' };
  const water = { waterMons: base + 'Night_WaterMons' };
  assert.deepEqual(tablesOf(keep(generate(data), heartgold), town.map),
    { MORNING: day, DAY: day, EVENING: day, NIGHT: { ...water, fishingMons: day.fishingMons } });
  const off = config.replace(/(#define OW_TIME_OF_DAY_DISABLE_FALLBACK +)FALSE/, '$1TRUE ');
  assert.notEqual(off, config);
  assert.deepEqual(tablesOf(keep(generate(data, off), heartgold), town.map), { MORNING: day, DAY: {}, EVENING: {}, NIGHT: water });
});

test('a game without the setting leaves out the tables of other hours', () => {
  const data = structuredClone(source), { encounters } = data.wild_encounter_groups[0];
  const route = encounters.find(({ map }) => map === 'MAP_ROUTE101');
  encounters.push({ ...route, base_label: route.base_label + '_Night' });
  const changed = generate(data);
  assert.equal(keep(changed, games.emerald), keep(header, games.emerald));
  assert.equal(tablesOf(keep(changed, heartgold), route.map).NIGHT.landMons, route.base_label + '_Night_LandMons');
});
