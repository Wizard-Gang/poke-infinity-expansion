import test from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync, readdirSync, existsSync } from 'node:fs';

const game = new URL('../game/', import.meta.url);
const text = file => readFileSync(new URL(file, game), 'utf8');
const json = file => JSON.parse(text(file));
const layouts = new Map(json('data/layouts/layouts.json').layouts.map(layout => [layout.id, layout]));

// Color and number of each tree, from two public lists of the HeartGold and SoulSilver trees.
const expected = {
  APRICORN_TREE_ROUTE29: ['Route29', 'GREEN'], APRICORN_TREE_ROUTE30_SOUTH: ['Route30', 'GREEN'],
  APRICORN_TREE_ROUTE30_NORTH: ['Route30', 'PINK'], APRICORN_TREE_ROUTE31: ['Route31', 'BLACK'],
  APRICORN_TREE_VIOLET_CITY: ['VioletCitySouth', 'YELLOW'],
};
const maps = readdirSync(new URL('data/maps/', game)).filter(name => existsSync(new URL('data/maps/' + name + '/map.json', game)))
  .map(name => ({ name, ...json('data/maps/' + name + '/map.json') }));
const isTree = object => object.graphics_id === 'OBJ_EVENT_GFX_APRICORN_TREE';
const trees = maps.flatMap(map => (map.object_events ?? []).filter(isTree).map(tree => ({ map, tree })));

// The tiles that can be walked to from the edges and doors of a map. Ledges, water and other objects count as closed.
function reachable(map, closed) {
  const { width, height, blockdata_filepath } = layouts.get(map.layout), blocks = readFileSync(new URL(blockdata_filepath, game));
  const open = (x, y) => x >= 0 && y >= 0 && x < width && y < height && !closed.has(x + ',' + y)
    && (blocks.readUInt16LE((y * width + x) * 2) >> 10 & 3) === 0 && blocks.readUInt16LE((y * width + x) * 2) >> 12 === 3;
  const queue = map.warp_events.flatMap(({ x, y }) => [[x, y + 1], [x - 1, y], [x + 1, y]]);
  const sides = new Set((map.connections ?? []).map(({ direction }) => direction));
  for (let x = 0; x < width; x++) queue.push(...sides.has('up') ? [[x, 0]] : [], ...sides.has('down') ? [[x, height - 1]] : []);
  for (let y = 0; y < height; y++) queue.push(...sides.has('left') ? [[0, y]] : [], ...sides.has('right') ? [[width - 1, y]] : []);
  const seen = new Set();
  for (let at; (at = queue.pop());) {
    const [x, y] = at, key = x + ',' + y;
    if (seen.has(key) || !open(x, y)) continue;
    seen.add(key);
    queue.push([x + 1, y], [x - 1, y], [x, y + 1], [x, y - 1]);
  }
  return seen;
}

test('every tree of the built Johto maps stands on its map once, with the shared script', () => {
  assert.deepEqual(trees.map(({ map, tree }) => [tree.trainer_sight_or_berry_tree_id, map.name]).sort(),
    Object.entries(expected).map(([id, [map]]) => [id, map]).sort());
  for (const { map, tree } of trees) {
    assert.equal(map.region, 'REGION_JOHTO', map.name);
    assert.equal(tree.script, 'Johto_EventScript_ApricornTree', map.name);
  }
});

test('every tree has its own number and the color of the two games', () => {
  const numbers = new Map([...text('include/constants/apricorn_tree.h').matchAll(/^#define (APRICORN_TREE_(?!NONE|COUNT|VARS)\w+) +(\d+)$/gm)].map(([, name, id]) => [name, Number(id)]));
  assert.deepEqual([...numbers.keys()].sort(), Object.keys(expected).sort());
  assert.deepEqual([...numbers.values()].sort((a, b) => a - b), Object.keys(expected).map((_, i) => i + 1));
  const colors = new Map([...text('src/data/apricorns.h').matchAll(/\[(\w+)\] =\s*\{\s*\.minimum = 1,\s*\.maximum = 1,\s*\.apricornType = APRICORN_(\w+),/g)].map(([, name, color]) => [name, color]));
  for (const [name, [, color]] of Object.entries(expected)) assert.equal(colors.get(name), color, name);
});

test('a tree asks for the Apricorn Box first', () => {
  const [, script] = /^Johto_EventScript_ApricornTree::\n((?:\t.*\n)+)/m.exec(text('data/maps/Route29/scripts.inc'));
  assert.deepEqual(script.trim().split(/\n\t/), ['goto_if_set FLAG_RECEIVED_APRICORN_BOX, ApricornTreeScript',
    'msgbox Johto_Text_ApricornTreeWithoutBox, MSGBOX_SIGN', 'end']);
});

test('the player can walk up to every tree, and no tree closes a way', () => {
  for (const { map, tree } of trees) {
    const at = ({ x, y }) => x + ',' + y, others = map.object_events.filter(object => object !== tree).map(at);
    const before = reachable(map, new Set(others)), after = reachable(map, new Set([...others, at(tree)]));
    const name = tree.trainer_sight_or_berry_tree_id;
    assert.ok(before.has(at(tree)), name + ' stands on a closed tile');
    assert.ok([[0, 1], [0, -1], [1, 0], [-1, 0]].some(([x, y]) => after.has(at({ x: tree.x + x, y: tree.y + y }))), name);
    assert.equal(after.size, before.size - 1, name + ' closes a way');
    assert.ok(![...map.warp_events, ...map.bg_events, ...map.coord_events].some(event => at(event) === at(tree)), name);
  }
});
