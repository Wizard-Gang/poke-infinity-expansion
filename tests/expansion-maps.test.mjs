import { after, before, test } from 'node:test';
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { copyFileSync, mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';

// See docs/contracts/expansion-maps.md for pins and intentional differences.
const root = mkdtempSync(join(tmpdir(), 'expansion-maps-'));
const compiler = join(root, 'mapjson');
after(() => rmSync(root, { recursive: true, force: true }));
before(() => {
  execFileSync('c++', ['-std=c++17', 'mapjson.cpp', 'json11.cpp', '-o', compiler],
    { cwd: 'game/tools/mapjson', stdio: 'pipe' });
});

const names = ['West', 'East', 'North'];
const targets = {
  emerald: ['West'],
  firered: ['East'],
  heartgold: ['East', 'North'],
};

function fixture() {
  return names.map((name, i) => {
    const key = name.toUpperCase();
    const overrides = name === 'East' ? { in_heartgold: true } : {};
    return {
      map: {
        name, id: 'MAP_' + key, layout: 'LAYOUT_' + key,
        region: ['REGION_HOENN', 'REGION_KANTO', 'REGION_JOHTO'][i], ...overrides,
        music: 'MUS_DAY', night_music: 'MUS_NIGHT', region_map_section: 'MAPSEC_TEST',
        weather: 'WEATHER_SUNNY', map_type: 'MAP_TYPE_TOWN', battle_scene: 'MAP_BATTLE_SCENE_NORMAL',
        requires_flash: false, allow_cycling: true, allow_escaping: false,
        allow_running: true, show_map_name: true, connections: null,
        object_events: [], bg_events: [],
        warp_events: [{ x: 1, y: 2, elevation: 3, dest_warp_id: 0,
          dest_map: name === 'North' ? 'MAP_EAST' : 'MAP_' + key }],
        coord_events: [{ type: 'trigger', x: 2, y: 1, elevation: 3,
          var: 'VAR_TEST', var_value: 1, script: name + '_Trigger' }],
      },
      layout: {
        name: name + '_Layout', id: 'LAYOUT_' + key, width: 4, height: 3,
        primary_tileset: 'gPrimary', secondary_tileset: 'gSecondary',
        border_filepath: 'border.bin', blockdata_filepath: 'map.bin',
        border_width: 2, border_height: 2,
        layout_version: ['emerald', 'frlg', 'johto'][i], ...overrides,
      },
    };
  });
}

function build(target, rows, groups = { group_order: ['gFixture'], gFixture: names }) {
  // groups writes heal locations and map counts relative to its working directory.
  const cwd = mkdtempSync(join(root, 'game-'));
  const write = (file, data) => writeFileSync(join(cwd, file), data);
  const json = (file, data) => write(file, JSON.stringify(data));
  for (const path of ['src/data', 'tools/mapjson', 'include/constants', 'data/layouts',
    ...names.map(name => 'data/maps/' + name)]) mkdirSync(join(cwd, path), { recursive: true });
  const defs = 'tools/mapjson/required_map_defines.json';
  copyFileSync('game/' + defs, join(cwd, defs));
  copyFileSync('game/map_data_rules.mk', join(cwd, 'map_data_rules.mk'));
  json('src/data/heal_locations.json', []);
  json('data/maps/map_groups.json', groups);
  json('data/layouts/layouts.json', { layouts_table_label: 'gMapLayouts', layouts: rows.map(r => r.layout) });
  write('border.bin', Buffer.alloc(8));
  write('map.bin', Buffer.alloc(24));
  for (const { map } of rows) json('data/maps/' + map.name + '/map.json', map);

  // Run the real target selector and generation rules without the ROM toolchain.
  const makefile = readFileSync('game/Makefile', 'utf8');
  const end = makefile.indexOf('# GBA rom header');
  assert.ok(end > 0, 'locate target selection before building');
  write('Makefile', makefile.slice(0, end) + `
DATA_SRC_SUBDIR = src/data
DATA_ASM_SUBDIR = data
DATA_ASM_BUILDDIR = build/data
MAPJSON = ../mapjson
include map_data_rules.mk
fixture: include/constants/map_groups.h include/constants/layouts.h $(MAP_HEADERS)
`);
  execFileSync('make', ['-s', 'BUILD=' + target, 'fixture'], { cwd, stdio: 'pipe' });
  return file => readFileSync(join(cwd, file), 'utf8');
}

function compare(target, read) {
  const active = targets[target];
  const slots = names.map(name => active.includes(name) ? name : 'NULL');
  const pointers = file => [...read(file).matchAll(/^\s*\.4byte (\w+)$/gm)].map(m => m[1]);
  assert.equal(read('.map_version').trim(), target);
  assert.deepEqual(pointers('data/maps/groups.inc'), [...slots, 'gFixture'], 'map membership');
  assert.deepEqual(pointers('data/layouts/layouts_table.inc'),
    // A later region's rows at the end are left out of a game that does not build it.
    (active.includes('North') ? slots : slots.slice(0, -1)).map(name => name === 'NULL' ? name : name + '_Layout'), 'layout membership');
  for (const [list, part] of [['headers', 'header'], ['events', 'events']]) {
    const includes = [...read('data/maps/' + list + '.inc').matchAll(/\.include "([^"]+)"/g)];
    assert.deepEqual(includes.map(m => m[1]), active.map(name => 'data/maps/' + name + '/' + part + '.inc'));
  }
  const ids = read('include/constants/map_groups.h').split('\n').map(line => line.trim().replace(/ +/g, ' '));
  const layouts = read('include/constants/layouts.h').split('\n');
  const bodies = read('data/layouts/layouts.inc');
  for (const [i, name] of names.entries()) {
    const key = name.toUpperCase();
    const suffix = active.includes(name) ? '' : ' // not built';
    assert.ok(ids.includes(`MAP_${key} = (${i} | (0 << 8)),${suffix}`), name + ' map ID');
    assert.ok(layouts.includes(`#define LAYOUT_${key} ${i + 1}`));
    assert.equal(bodies.includes(name + '_Layout::\n'), active.includes(name), name + ' layout body');
    if (!active.includes(name)) continue;
    const dir = 'data/maps/' + name + '/';
    const header = read(dir + 'header.inc');
    assert.deepEqual(pointers(dir + 'header.inc').slice(0, 3),
      [name + '_Layout', name + '_MapEvents', name + '_MapScripts']);
    assert.ok(header.includes('.2byte LAYOUT_' + key + '\n'));
    assert.ok(header.includes('.2byte MUS_DAY\n'));
    assert.ok(header.includes('.2byte MUS_NIGHT\n'), 'night music');
    const events = read(dir + 'events.inc');
    const destination = name === 'North' ? 'EAST' : key;
    const records = events.split('\n').map(line => line.trim());
    assert.deepEqual(records.filter(line => line.startsWith('warp_def ')),
      ['warp_def 1, 2, 3, 0, MAP_' + destination], 'warp destination');
    assert.deepEqual(records.filter(line => line.startsWith('coord_event ')),
      ['coord_event 2, 1, 3, VAR_TEST, 1, ' + name + '_Trigger'], 'trigger script');
    assert.ok(records.includes(`map_events NULL, ${name}_MapWarps, ${name}_MapCoordEvents, NULL`));
  }
}

test('a region group keeps its numbers in every ROM and adds nothing to a ROM without its maps', () => {
  const grouped = { group_order: ['gHoenn'], region_groups: ['gKanto', 'gJohto'], gHoenn: ['West'], gKanto: ['East'], gJohto: ['North'] };
  const table = read => read('data/maps/groups.inc').split('gMapGroups::\n')[1].match(/(?<=\.4byte )\w+/g);
  const counts = read => /\{(.*)\}/.exec(read('src/data/map_group_count.h'))[1];
  const plain = build('emerald', fixture().map((row, i) => i ? { ...row, map: { ...row.map, region: 'REGION_JOHTO' } } : row),
    { group_order: ['gHoenn'], gHoenn: ['West'] });
  const emerald = build('emerald', fixture(), grouped);
  for (const file of ['data/maps/groups.inc', 'data/maps/headers.inc', 'data/maps/events.inc', 'src/data/map_group_count.h'])
    assert.equal(emerald(file), plain(file), file);
  const firered = build('firered', fixture(), grouped), heartgold = build('heartgold', fixture(), grouped);
  assert.deepEqual([counts(emerald), counts(firered), counts(heartgold)], ['1, 0', '1, 1, 0', '1, 1, 1, 0']);
  assert.deepEqual(table(firered), ['NULL', 'gKanto']);
  assert.deepEqual(table(heartgold), ['NULL', 'gKanto', 'gJohto']);
  for (const [read, count] of [[emerald, 1], [firered, 2], [heartgold, 3]]) {
    const ids = read('include/constants/map_groups.h');
    assert.match(ids, /MAP_EAST = \(0 \| \(1 << 8\)\)/);
    assert.match(ids, /MAP_NORTH = \(0 \| \(2 << 8\)\)/);
    assert.match(ids, new RegExp('MAP_GROUPS_COUNT ' + count + '\\n'));
  }
});

for (const target of Object.keys(targets)) {
  test('expansion map records for ' + target, () => compare(target, build(target, fixture())));
}

for (const [label, mutate, expected] of [
  ['wrong region', rows => { rows[0].map.region = 'REGION_JOHTO'; }, /map membership/],
  ['missing layout override', rows => { delete rows[1].layout.in_heartgold; }, /layout membership/],
  ['filtered warp destination', rows => { rows[2].map.warp_events[0].dest_map = 'MAP_WEST'; }, /warp destination/],
  ['missing night music', rows => { delete rows[2].map.night_music; }, /night music/],
  ['dropped trigger', rows => { rows[2].map.coord_events = []; }, /trigger script/],
]) {
  test('comparison rejects ' + label, () => {
    const rows = fixture();
    mutate(rows);
    const read = build('heartgold', rows);
    assert.throws(() => compare('heartgold', read), expected);
  });
}

test('mapjson rejects an unknown layout', () => {
  const rows = fixture();
  rows[0].map.layout = 'LAYOUT_MISSING';
  assert.throws(() => build('emerald', rows), /Failed to find matching layout for LAYOUT_MISSING/);
});
