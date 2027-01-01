import { test } from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { pickSpot, rollRental, validRoster } from '../npc/arena.js';

const catalog = JSON.parse(readFileSync(process.env.WG_PLAZA_GEN || 'npc/plaza.gen.json'));
const roster = i => catalog.teams[i].map(n => catalog.sets[n].slice());

test('all presets validate and the same set may fill six different slots', () => {
  for (let i = 0; i < 6; i++) assert.ok(validRoster(roster(i), catalog));
  assert.ok(validRoster(Array(6).fill(roster(0)[0]), catalog));
  for (const [index, value] of [[10, 254], [11, 25], [12, 3], [13, 253], [19, 32], [26, 1], [27, -1]]) {
    const team = roster(0);
    team[0][index] = value;
    assert.equal(validRoster(team, catalog), false);
  }
  const team = roster(0);
  team[0].fill(100, 13, 19);
  assert.equal(validRoster(team, catalog), false);
});

test('four idle agents draw distinct presets and rotate after matches', () => {
  const bots = Array.from({ length: 4 }, () => ({ npc: true }));
  for (const bot of bots) rollRental(bot, bots, catalog);
  for (let i = 0; i < 24; i++) {
    const bot = bots[i % 4], old = bot.preset;
    rollRental(bot, bots, catalog);
    assert.notEqual(bot.preset, old);
    assert.equal(new Set(bots.map(b => b.preset)).size, 4);
    assert.deepEqual(bot.rentals, roster(bot.preset));
  }
});

test('custom builds use the rental’s legal moves and slots, with repeats across the team allowed', () => {
  const team = roster(0);
  const set = team[0];
  const move = catalog.rules[set[10]].moves.find(n => !set.slice(2,10).some((v,i,a) =>
    i % 2 === 0 && (v | a[i+1] << 8) === n));
  set[0] = set[1] = 0;
  set[2] = move & 255;
  set[3] = move >>> 8;
  set[12] = 0;
  assert.ok(validRoster(Array.from({ length: 6 }, () => set.slice()), catalog));
  for (const change of [
    team => team[0].splice(4, 2, ...team[0].slice(2,4)), // duplicate move
    team => team[0].splice(2, 2, 0, 0), team => team[0].splice(2, 2, 147, 0),
    team => team[2][12] = 1, team => team[0][0] = 28,
    team => delete team[0][8], team => delete team[1],
  ]) {
    const invalid = structuredClone(team);
    change(invalid);
    assert.equal(validRoster(invalid, catalog), false);
  }
});

test('retired presets and rental IDs never enter an agent rotation', () => {
  const changed = structuredClone(catalog);
  changed.teams[1] = null;
  const bot = { npc: true, preset: 0 };
  rollRental(bot, [bot], changed, () => 0);
  assert.equal(bot.preset, 2);
  changed.rules[bot.rentals[0][10]] = null;
  assert.equal(validRoster(bot.rentals, changed), false);
});

test('a battle takes the nearest spot that no other battle or bystander is on', () => {
  const { map } = catalog, at = (x, y) => ({ location: { map: map.value, x, y } });
  const near = map.spots.map(([a, b]) => [at(a.x, a.y - 1), at(b.x, b.y - 1)]);
  for (const [i, trainers] of near.entries()) {
    assert.equal(pickSpot(map, trainers, [], []), i);
    assert.notEqual(pickSpot(map, trainers, [], [i]), i);
    const [a] = map.spots[i];
    assert.notEqual(pickSpot(map, trainers, [at(a.x + 2, a.y)], []), i);
  }
  assert.equal(pickSpot(map, near[0], [], map.spots.map((_, i) => i)), -1);
});
