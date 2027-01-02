import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import test from 'node:test';
import { auditJohto, johtoExclusives } from '../tools/checks/johto-exclusives.mjs';

const read = path => readFileSync('game/' + path, 'utf8');
const change = edit => path => {
  if (path !== 'src/data/wild_encounters.json') return read(path);
  const data = JSON.parse(read(path));
  edit(data.wild_encounter_groups[0].encounters);
  return JSON.stringify(data);
};
const table = (map, species, label = 'gJohto_Test') => ({
  map, base_label: label, land_mons: { encounter_rate: 25, mons: [{ min_level: 2, max_level: 2, species: 'SPECIES_' + species }] },
});

test('each place with a Johto table has the exclusives of both games', () => {
  const { rows, problems } = auditJohto();
  assert.deepEqual(problems, []);
  assert.deepEqual(Object.values(johtoExclusives).map(list => Object.keys(list).length), [21, 19]);
  assert.equal(new Set(rows.map(row => row.name)).size, 40);
});

test('Spinarak and Ledyba share Routes 30 and 31, and their evolutions follow', () => {
  const here = Object.fromEntries(auditJohto().rows.map(row => [row.name, row.here]));
  assert.equal(here.Spinarak, 'Route 30, Route 31');
  assert.equal(here.Ledyba, 'Route 30, Route 31');
  assert.equal(here.Ariados, 'Evolves from Spinarak');
  assert.equal(here.Ledian, 'Evolves from Ledyba');
});

test('a removed exclusive is named with its place', () => {
  const { problems } = auditJohto(change(tables => {
    for (const { map, land_mons } of tables) if (map === 'MAP_ROUTE31')
      for (const mon of land_mons?.mons ?? []) if (mon.species === 'SPECIES_SPINARAK') mon.species = 'SPECIES_RATTATA';
  }));
  assert.deepEqual(problems, ['HeartGold: SPINARAK is missing on Route 31']);
});

test('a later place is checked as soon as it has a Johto table', () => {
  const before = auditJohto().rows.find(row => row.name === 'Delibird');
  assert.equal(before.here, 'Not yet');
  const missing = auditJohto(change(tables => tables.push(table('MAP_ICE_PATH_1F', 'ZUBAT'), table('MAP_ROUTE45', 'GLIGAR'))));
  assert.deepEqual(missing.problems, ['HeartGold: PHANPY is missing on Route 45', 'SoulSilver: TEDDIURSA is missing on Route 45',
    'SoulSilver: DELIBIRD is missing on Ice Path', 'SoulSilver: SKARMORY is missing on Route 45']);
  const floors = auditJohto(change(tables => tables.push(table('MAP_ICE_PATH_1F', 'ZUBAT'), table('MAP_ICE_PATH_B1F', 'DELIBIRD'))));
  assert.deepEqual(floors.problems, []);
  assert.equal(floors.rows.find(row => row.name === 'Delibird').here, 'Ice Path');
});

test('a table of another game or of a longer route number counts for nothing', () => {
  const { problems, rows } = auditJohto(change(tables => tables.push(
    table('MAP_ROUTE45', 'RATTATA', 'gRoute45_FireRed'), table('MAP_ROUTE300', 'RATTATA'), table('MAP_ROUTE20', 'RATTATA'))));
  assert.deepEqual(problems, []);
  assert.equal(rows.find(row => row.name === 'Gligar').here, 'Not yet');
});

test('the guide page lists the same Pokémon and places', () => {
  const page = read('docs/hgss-exclusives.md');
  for (const game of Object.keys(johtoExclusives)) {
    const part = page.split('## Only in ' + game + '\n')[1].split('\n## ')[0];
    const listed = [...part.matchAll(/^\| (\w+) \| (.+) \| (.+) \|$/gm)].map(([, name, original, here]) => ({ game, name, original, here }));
    assert.deepEqual(listed, auditJohto().rows.filter(row => row.game === game));
  }
  assert.match(read('docs/SUMMARY.md'), /\(hgss-exclusives\.md\)/);
});
