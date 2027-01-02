import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import { readFileSync } from 'node:fs';
import test from 'node:test';
import { auditSinnoh, plan, planTables, report, reviewPlan, sinnohDex, sinnohExclusives, wanted } from '../tools/checks/sinnoh-exclusives.mjs';

const disk = path => readFileSync('game/' + path, 'utf8');
const wildFile = 'src/data/wild_encounters.json', route = 'data/maps/Route201/scripts.inc', town = 'data/maps/SandgemTown/scripts.inc';
// The edits start from the first part of Sinnoh, up to Sandgem Town, so that a new part never changes their results.
const firstPart = /\/(TwinleafTown|Route201|VerityLakefront|LakeVerity|SandgemTown)(_\w+)?\/map\.json$/;
const start = path => path.endsWith('/map.json') && !firstPart.test(path) ? disk(path).replace('"REGION_SINNOH"', '"REGION_NONE"') : disk(path);
// Every edit works on a copy of the text that the check reads.
const changed = edits => path => {
  const text = start(path), edited = edits[path] ? edits[path](text) : text;
  if (edits[path]) assert.notEqual(edited, text, 'The edit changed nothing');
  return edited;
};
const tables = edit => text => {
  const data = JSON.parse(text);
  edit(data.wild_encounter_groups[0].encounters);
  return JSON.stringify(data);
};
const table = (field, species, { label = 'gSinnoh_Test', map = 'MAP_ROUTE201', slot = 0 } = {}) => tables(list => {
  const mons = Array.from({ length: slot + 1 }, () => ({ min_level: 2, max_level: 2, species: 'SPECIES_STARLY' }));
  mons[slot].species = 'SPECIES_' + species;
  list.push({ map, base_label: label, [field]: { encounter_rate: 20, mons } });
});
const lines = (...added) => text => text + added.map(line => '\t' + line + '\n').join('');
const row = (name, edits = {}, slices = plan) => auditSinnoh(changed(edits), slices).rows.find(entry => entry.name === name);
const source = (name, edits) => row(name, edits).source;

test('the lists are complete and the plan reaches every listed Pokémon once', () => {
  assert.deepEqual(Object.values(sinnohExclusives).map(list => list.length), [20, 20, 6]);
  assert.deepEqual([sinnohDex.length, new Set(sinnohDex).size, wanted.length], [210, 210, 235]);
  const { missing, planned, items, needed } = reviewPlan();
  assert.deepEqual(missing, []);
  assert.equal(new Set(planned).size, planned.length);
  assert.deepEqual(planned.filter(name => !wanted.includes(name)), []);
  assert.equal(new Set(items).size, items.length);
  assert.deepEqual([...items].sort(), [...needed].sort());
  const names = new Set([...disk('include/constants/species.h').matchAll(/\bSPECIES_(\w+)/g)].map(match => match[1]));
  assert.deepEqual(wanted.filter(name => !names.has(name)), []);
});

test('the build has no problem today, and its gaps are named', () => {
  const result = auditSinnoh();
  assert.deepEqual(result.problems, []);
  assert.equal(result.rows.length, wanted.length);
  for (const { name, source, next } of result.rows) assert.ok(source || (next && next !== 'no plan'), name);
  for (const name of ['STARLY', 'STARAPTOR', 'BIBAREL', 'KRICKETUNE']) assert.ok(result.rows.find(entry => entry.name === name).source, name);
});

test('the command reports gaps without failing, and fails on them in strict mode', () => {
  const run = (...flags) => spawnSync(process.execPath, ['tools/checks/sinnoh-exclusives.mjs', ...flags], { encoding: 'utf8' });
  const normal = run(), strict = run('--strict'), result = auditSinnoh();
  assert.equal(normal.status, 0, normal.stderr);
  assert.equal(normal.stdout.trim(), report(result));
  assert.equal(strict.stdout, normal.stdout);
  assert.equal(strict.status, result.gaps.length ? 1 : 0);
});

test('a Pokémon that a built place loses is named with the place', () => {
  const gone = tables(list => {
    for (const { base_label: label, land_mons: land } of list) if (label.startsWith('gSinnoh_'))
      for (const mon of land?.mons ?? []) if (mon.species === 'SPECIES_KRICKETOT') mon.species = 'SPECIES_STARLY';
  });
  const { problems, gaps } = auditSinnoh(changed({ [wildFile]: gone }), plan.slice(0, 1));
  assert.deepEqual(problems, ['Kricketot is missing on Route 201, Lake Verity']);
  assert.ok(gaps.some(({ name }) => name === 'KRICKETUNE'));
  const noSeel = tables(list => {
    for (const { land_mons: land } of list) for (const mon of land?.mons ?? []) if (mon.species === 'SPECIES_SEEL') mon.species = 'SPECIES_STARLY';
  });
  assert.deepEqual(auditSinnoh(path => path === wildFile ? noSeel(disk(path)) : disk(path)).problems, ['Seel is missing on Saltmere Path, Tidebell Cave, Saltmere']);
});

test('a place marked as built needs its own Pokémon and items', () => {
  const slices = [{ places: ['Sandgem Town'], pokemon: ['SEEL', 'BAGON'], items: ['DAWN_STONE'], built: true }];
  const problems = edits => auditSinnoh(changed(edits), slices).problems;
  assert.deepEqual(problems({ [wildFile]: table('land_mons', 'SEEL') }),
    ['Seel is missing on Sandgem Town', 'Bagon is missing on Sandgem Town', 'Dawn Stone is missing, planned for Sandgem Town']);
  assert.deepEqual(problems({ [wildFile]: table('land_mons', 'SEEL', { map: 'MAP_SANDGEM_TOWN' }),
    [town]: lines('givemon SPECIES_BAGON, 5', 'giveitem ITEM_DAWN_STONE') }), []);
  assert.deepEqual(auditSinnoh(disk, [{ ...slices[0], built: false }]).unmarked, ['Sandgem Town']);
});

test('only a wild table that the Sinnoh build uses is a source', () => {
  assert.equal(source('SEEL', { [wildFile]: table('land_mons', 'SEEL') }), 'Wild');
  assert.equal(source('DEWGONG', { [wildFile]: table('land_mons', 'SEEL') }), 'Evolves from Seel');
  for (const more of [{ label: 'gTest_FireRed' }, { label: 'gJohto_Test' }, { label: 'gSinnoh_Test_Night' }, { map: 'MAP_ROUTE101' }])
    assert.equal(source('SEEL', { [wildFile]: table('land_mons', 'SEEL', more) }), undefined, JSON.stringify(more));
});

test('fishing, surfing and Rock Smash need their tool', () => {
  for (const [field, slot, tool, name] of [['fishing_mons', 1, 'ITEM_OLD_ROD', 'Old Rod'], ['fishing_mons', 4, 'ITEM_GOOD_ROD', 'Good Rod'],
    ['fishing_mons', 5, 'ITEM_SUPER_ROD', 'Super Rod'], ['water_mons', 0, 'ITEM_HM_SURF', 'Surf'], ['rock_smash_mons', 0, 'ITEM_HM_ROCK_SMASH', 'Rock Smash']]) {
    const edits = { [wildFile]: table(field, 'SEEL', { slot }) };
    assert.equal(row('SEEL', edits).source, undefined);
    assert.match(report(auditSinnoh(changed(edits))), new RegExp('^Seel .*, needs ' + name + '$', 'm'));
    assert.equal(source('SEEL', { ...edits, [town]: lines('giveitem ' + tool) }), 'Wild');
  }
});

test('an evolution needs its item, its partner and a place in this region', () => {
  const edits = { [wildFile]: table('land_mons', 'EEVEE'), [route]: lines('givemon SPECIES_SCYTHER, 5', 'givemon SPECIES_MANTYKE, 5', 'givemon SPECIES_MAGNETON, 5') };
  assert.equal(row('SCIZOR', edits).lacks, 'METAL_COAT');
  for (const name of ['SCIZOR', 'MANTINE', 'LEAFEON', 'MAGNEZONE']) assert.equal(source(name, edits), undefined, name);
  assert.equal(source('ESPEON', edits), 'Evolves from Eevee');
  const asked = { ...edits, [town]: lines('checkitem ITEM_METAL_COAT', 'removeitem ITEM_METAL_COAT', '@ giveitem ITEM_METAL_COAT') };
  assert.equal(source('SCIZOR', asked), undefined);
  const given = { ...edits, [town]: lines('.2byte ITEM_METAL_COAT', 'giveitem ITEM_LEAF_STONE', 'givemon SPECIES_REMORAID, 5') };
  for (const name of ['SCIZOR', 'MANTINE', 'LEAFEON']) assert.ok(source(name, given), name);
});

test('gifts, scenes, trades and eggs count, and a choice of several does not', () => {
  const from = (name, ...added) => source(name, { [route]: lines(...added) });
  assert.equal(source('TURTWIG'), undefined);
  assert.equal(from('SHELLOS', 'givemon SPECIES_SHELLOS_EAST, 5'), 'Gift');
  assert.equal(from('GIRATINA', 'setwildbattle SPECIES_GIRATINA_ALTERED, 47'), 'Scene');
  assert.equal(from('PALKIA', 'playmoncry SPECIES_PALKIA, CRY_MODE_ENCOUNTER', '@ seteventmon SPECIES_PALKIA, 47'), undefined);
  assert.equal(from('CRANIDOS', 'givemon SPECIES_CRANIDOS, 20 @ One of several', 'givemon SPECIES_SHIELDON, 20 @ One of several'), undefined);
  assert.equal(from('CRANIDOS', 'givemon SPECIES_CRANIDOS, 20 @ The Skull Fossil'), 'Gift');
  // The Seedot trade asks for a Ralts.
  const trade = text => text.replace('.species = SPECIES_SEEDOT', '.species = SPECIES_ABSOL');
  const swap = more => source('ABSOL', { 'src/data/trade.h': trade, [route]: lines('ingame_trade INGAME_TRADE_SEEDOT, A, B, C, D'), ...more });
  assert.equal(swap(), undefined);
  assert.equal(swap({ [wildFile]: table('land_mons', 'RALTS') }), 'Trade for Ralts');
  const label = disk('data/scripts/day_care.inc').match(/^(\w+)::/m)[1];
  assert.equal(from('GIBLE', 'givemon SPECIES_GARCHOMP, 50'), undefined);
  assert.equal(from('GIBLE', 'givemon SPECIES_GARCHOMP, 50', 'call ' + label), 'Egg of Gabite');
});

test('one gift, item or trade serves one evolution, unless the region can repeat it', () => {
  const lake = 'data/maps/LakeVerity/scripts.inc', dayCare = 'call ' + disk('data/scripts/day_care.inc').match(/^(\w+)::/m)[1];
  const got = (names, edits) => {
    const { rows } = auditSinnoh(changed(edits));
    return names.filter(name => rows.find(entry => entry.name === name).source).length;
  };
  const slow = ['SLOWBRO', 'SLOWKING'], gift = ['givemon SPECIES_SLOWPOKE, 5', 'giveitem ITEM_KINGS_ROCK', 'giveitem ITEM_LINKING_CORD'];
  assert.equal(got(slow, { [route]: lines(...gift) }), 1);
  assert.equal(got(slow, { [route]: lines(...gift, gift[0]) }), 1, 'Two branches of one script repeat one gift');
  assert.equal(got(slow, { [route]: lines(...gift), [lake]: lines(gift[0]) }), 2);
  assert.equal(got(slow, { [route]: lines(...gift), [wildFile]: table('land_mons', 'SLOWPOKE') }), 2);
  assert.equal(got(slow, { [route]: lines(...gift, dayCare) }), 2);
  assert.match(report(auditSinnoh(changed({ [route]: lines(...gift) }))), /^Slow(bro|king) \(only in Pearl\): .* too few copies/m);
  const metal = ['SCIZOR', 'STEELIX'], base = ['givemon SPECIES_SCYTHER, 5', 'givemon SPECIES_ONIX, 5'];
  assert.equal(got(metal, { [route]: lines(...base, 'giveitem ITEM_METAL_COAT') }), 1);
  assert.equal(got(metal, { [route]: lines(...base, 'giveitem ITEM_METAL_COAT'), [lake]: lines('giveitem ITEM_METAL_COAT') }), 2);
  assert.equal(got(metal, { [route]: lines(...base, '.2byte ITEM_METAL_COAT') }), 2);
  assert.equal(got(metal, { [route]: lines(...base, 'giveitem ITEM_METAL_COAT @ One of several') }), 0);
  const ralts = ['RALTS', 'KIRLIA', 'GARDEVOIR', 'GALLADE'];
  assert.equal(got(ralts, { [route]: lines('givemon SPECIES_RALTS, 5', 'giveitem ITEM_DAWN_STONE') }), 3);
  // A Pokémon that is traded away evolves no more.
  assert.equal(got([...ralts, 'ABSOL'], { 'src/data/trade.h': text => text.replace('.species = SPECIES_SEEDOT', '.species = SPECIES_ABSOL'),
    [route]: lines('givemon SPECIES_RALTS, 5', 'ingame_trade INGAME_TRADE_SEEDOT, A, B, C, D') }), 3);
  assert.equal(got(['GIBLE'], { [route]: lines('/*', 'givemon SPECIES_GIBLE, 5', '*/') }), 0);
});

test('the guide page shows the same plan', () => {
  const page = disk('docs/dppt-exclusives.md');
  const listed = heading => page.split('## ' + heading + '\n')[1].split('\n## ')[0].split('\n').filter(line => line.startsWith('| ')).slice(2);
  const { places, ...games } = planTables();
  assert.deepEqual(listed('Where each family is planned'), places);
  for (const [game, rows] of Object.entries(games)) assert.deepEqual(listed('Only in ' + game), rows);
  assert.match(page, new RegExp('Together that is ' + wanted.length + ' Pokémon'));
  assert.match(disk('docs/SUMMARY.md'), /\(dppt-exclusives\.md\)/);
});
