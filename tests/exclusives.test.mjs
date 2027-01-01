import assert from 'node:assert/strict';
import { existsSync, readFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import test from 'node:test';
import { audit, exclusives } from '../tools/checks/exclusives.mjs';

const read = path => readFileSync('game/' + path, 'utf8');
const change = (file, edit) => path => {
  if (path !== file) return read(path);
  const edited = edit(read(path));
  assert.notEqual(edited, read(path), 'The edit changed nothing');
  return edited;
};
const wild = edit => change('src/data/wild_encounters.json', text => {
  const data = JSON.parse(text);
  for (const table of data.wild_encounter_groups[0].encounters) edit(table);
  return JSON.stringify(data);
});
const has = (table, species) => JSON.stringify(table).includes('"' + species + '"');

test('every FireRed and LeafGreen exclusive has a source in the combined build', () => {
  const { rows, problems } = audit();
  assert.deepEqual(problems, []);
  assert.deepEqual([exclusives.FireRed.length, exclusives.LeafGreen.length, rows.length], [22, 23, 45]);
  assert.equal(new Set(rows.map(row => row.name)).size, 45);
});

test('a missing exclusive is named, with the evolutions that need it', () => {
  const { problems } = audit(wild(table => {
    for (const field of Object.values(table))
      for (const mon of field?.mons ?? []) if (mon.species === 'SPECIES_VULPIX') mon.species = 'SPECIES_RATTATA';
  }));
  assert.deepEqual(problems, ['LeafGreen: VULPIX has no source', 'LeafGreen: NINETALES has no source']);
});

test('a table that the Kanto build leaves out is no source', () => {
  const relabel = audit(wild(table => {
    if (has(table, 'SPECIES_SKARMORY')) table.base_label = table.base_label.replace('FireRed', 'LeafGreen');
  }));
  assert.deepEqual(relabel.problems, ['FireRed: SKARMORY has no source']);
  const elsewhere = audit(wild(table => {
    if (has(table, 'SPECIES_MANTINE') && table.base_label.includes('FireRed')) table.map = 'MAP_ROUTE101';
  }));
  assert.ok(elsewhere.problems.includes('LeafGreen: MANTINE has no source'));
});

test('an evolution needs its item in the same build', () => {
  const { problems } = audit(change('data/scripts/item_ball_scripts_frlg.inc', text => text.replaceAll('ITEM_METAL_COAT', 'ITEM_POTION')));
  assert.deepEqual(problems, ['FireRed: SCIZOR has no source']);
});

test('Deoxys needs its ticket, the Meteorite and every form change', () => {
  const forms = audit(change('src/data/pokemon/form_change_tables.h',
    text => text.replace('SPECIES_DEOXYS_DEFENSE,  ITEM_METEORITE', 'SPECIES_DEOXYS_NORMAL,  ITEM_METEORITE')));
  assert.deepEqual(forms.problems, ['DEOXYS cannot change to DEFENSE', 'DEOXYS cannot change to SPEED']);
  const ticket = audit(change('data/maps/OneIsland_PokemonCenter_1F_Frlg/scripts.inc', text => text.replace('ITEM_AURORA_TICKET', 'ITEM_POTION')));
  assert.deepEqual(ticket.problems, ['DEOXYS has no ticket']);
  const meteorite = audit(change('data/maps/TwoIsland_JoyfulGameCorner_Frlg/scripts.inc', text => text.replaceAll('ITEM_METEORITE', 'ITEM_POTION')));
  assert.deepEqual(meteorite.problems, ['The METEORITE is not given back']);
});

test('the guide page lists the same sources and its links work', () => {
  const page = read('docs/frlg-exclusives.md');
  for (const game of Object.keys(exclusives)) {
    const table = page.split('## Only in ' + game + '\n')[1].split('\n## ')[0];
    const listed = [...table.matchAll(/^\| (\w+) \| (.+) \|$/gm)].map(([, name, source]) => ({ game, name, source }));
    assert.deepEqual(listed, audit().rows.filter(row => row.game === game));
  }
  for (const file of ['docs/SUMMARY.md', 'docs/tutorials/how_to_frlg.md']) {
    const links = [...read(file).matchAll(/\]\(([^)\s]*frlg[^)\s/]*\.md)\)/g)].map(match => match[1]);
    assert.ok(links.length > 0);
    for (const link of links) assert.ok(existsSync(join('game', dirname(file), link)), file + ' links to ' + link);
  }
});
