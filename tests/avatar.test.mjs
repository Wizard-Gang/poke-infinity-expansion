import test from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';

const read = file => readFileSync(file, 'utf8');
const { targets } = JSON.parse(read('docs/contracts/targets.json'));
const catalog = read('game/src/data/trainer_looks.h');
const looks = [...catalog.matchAll(/\{OBJ_EVENT_GFX_(\w+), TRAINER_PIC_(\w+), (MALE|FEMALE),/g)];
const header = read('game/include/constants/event_objects.h');
const movement = read('game/src/field_player_avatar.c');

test('the default pairs and unique graphics keys identify all stylist rows', () => {
  assert.equal(looks.length, catalog.match(/COMPOUND_STRING/g).length);
  assert.equal(new Set(looks.map(row => row[1])).size, looks.length);
  assert.deepEqual(looks.slice(0, 4).map(row => row.slice(1)), [
    ['BRENDAN_NORMAL', 'BRENDAN', 'MALE'], ['MAY_NORMAL', 'MAY', 'FEMALE'],
    ['RED', 'RED', 'MALE'], ['LEAF', 'LEAF', 'FEMALE'],
  ]);
});

for (const [name, pair] of Object.entries({ emerald: ['BRENDAN', 'MAY'], firered: ['RED', 'GREEN'] })) {
  test(name + ' supplies movement art for both appearances and runs the native Avatar matrix', () => {
    assert.ok(targets[name].tests.includes('Avatar'));
    const states = ['NORMAL', 'MACH_BIKE', 'ACRO_BIKE', 'SURFING', 'UNDERWATER', 'FIELD_MOVE', 'FISHING', 'WATERING', 'VSSEEKER'];
    for (const state of states) {
      const row = movement.split('\n').find(line => line.includes('[PLAYER_AVATAR_STATE_' + state + ']') && line.includes('PLAYER_AVATAR_GFX_'));
      for (const [i, gender] of ['MALE', 'FEMALE'].entries()) {
        const key = 'PLAYER_AVATAR_GFX_' + gender + '_' + state;
        assert.ok(row?.includes(key), key);
        const choices = header.split('\n').find(line => line.startsWith('#define ' + key + ' '))?.match(/OBJ_EVENT_GFX_\w+/g);
        assert.equal(choices?.length, 2, key);
        const alias = name === 'firered'
          ? { MACH_BIKE: 'BIKE', ACRO_BIKE: 'BIKE', SURFING: 'SURF', UNDERWATER: 'SURF', FISHING: 'FISH', WATERING: 'FIELD_MOVE', VSSEEKER: 'VS_SEEKER' }
          : { VSSEEKER: 'FIELD_MOVE' };
        assert.equal(choices[name === 'firered' ? 0 : 1], 'OBJ_EVENT_GFX_' + pair[i] + '_' + (alias[state] ?? state));
      }
    }
  });
}
