import { test } from 'node:test';
import assert from 'node:assert/strict';
import { readCatalog } from '../adapters/emerald/catalog.js';
import { trainerAssets } from '../scripts/candidate.js';
import { pinnedPlaza } from '../scripts/plaza.js';
import { checkProfile, worldProfiles } from '../npc/profiles.js';

const host = { revision: 'a'.repeat(40), romSha256: 'b'.repeat(64) };

function fixture() {
  const statOrder = ['hp', 'atk', 'def', 'spe', 'spa', 'spd'];
  const stats = arr => Object.fromEntries(statOrder.map((stat, i) => [stat, arr[i]]));
  const moves = ['MOVE_TACKLE', 'MOVE_GROWL', 'MOVE_TAIL_WHIP', 'MOVE_STRING_SHOT'];
  const species = { enabled: true, types: ['TYPE_NORMAL'], abilities: [{ slot: 2, ability: 'ABILITY_ONE' }] };
  return {
    ...host, catalog: { major: 1, minor: 0 }, saveSchema: 0, rulesDigest: '0x12345678',
    format: { battle: 'singles', level: 50, rentals: 6, bans: 0, picks: 3, pickOrder: 'ordered', leadFirst: true },
    constraints: { movesPerRental: 4, distinctMoves: true, statOrder, evPerStat: 252, evTotal: 510, ivMax: 31,
      natureCount: 25, abilitySlots: 3, itemOptional: true, reservedMustBeZero: true, duplicatesAcrossSlots: true,
      teamNameBytes: 10, savedTeamSlots: 6, wire: { rentalBytes: 28, teamBytes: 180, byteOrder: 'little' } },
    world: { species: ['SPECIES_ZIGZAGOON', 'SPECIES_WURMPLE'], moves: [...moves] },
    map: { id: 'MAP_TEST', value: 261, group: 1, num: 5, width: 32, height: 24,
      court: { x0: 0, y0: 0, x1: 31, y1: 16 }, lobby: { x0: 0, y0: 17, x1: 31, y1: 23 },
      courtEntry: { x: 12, y: 16 }, lobbyEntry: { x: 12, y: 17 } },
    looks: [{ graphicsId: 600, graphics: 'OBJ_EVENT_GFX_LOOK', trainerLook: 601, order: 0,
      frontPic: { id: 22, pic: 'TRAINER_PIC_LOOK' }, backPic: { id: 6, pic: 'TRAINER_BACK_PIC_LOOK' } }],
    species: {
      SPECIES_ZIGZAGOON: { ...species, id: 263, name: 'Zigzagoon', aliases: ['SPECIES_ALIAS'] },
      SPECIES_WURMPLE: { ...species, id: 265, name: 'Wurmple' },
    },
    moves: Object.fromEntries(moves.map((key, i) => [key, { id: 256 + i }])),
    natures: Object.fromEntries(Array.from({ length: 25 }, (_, id) => ['NATURE_' + id, { id }])),
    items: { ITEM_ONE: { id: 333 } }, types: { TYPE_NORMAL: { id: 0 } }, abilities: { ABILITY_ONE: { id: 7 } },
    rentals: [{ id: 5, species: 'SPECIES_ZIGZAGOON', enabled: true, legalMoves: [...moves],
      template: { moves, item: 'ITEM_ONE', nature: 'NATURE_4', abilitySlot: 2,
        evs: stats([0, 252, 0, 252, 0, 4]), ivs: stats([31, 31, 30, 31, 0, 31]) } }, { id: 0, enabled: false }],
    presets: [{ id: 2, name: 'Test', rentals: [5, 5, 5, 5, 5, 5], valid: true }, { id: 0, valid: false }],
  };
}

test('build a rental and existing World leads by catalog key with stable IDs and known byte order', () => {
  const catalog = fixture();
  const { ids, plaza } = readCatalog(host, catalog);
  assert.equal(ids.SPECIES_ALIAS, 263);
  assert.deepEqual(plaza.sets[5], [77, 1, 0, 1, 1, 1, 2, 1, 3, 1, 5, 4, 2, 0, 252, 0, 252, 0, 4, 31, 31, 30, 31, 0, 31, 0, 0, 0]);
  assert.equal(plaza.sets[0], undefined);
  assert.equal(plaza.teams[0], undefined);
  assert.equal(plaza.names[5], 'Zigzagoon');
  assert.equal(plaza.teams[2].length, 6);
  const leads = worldProfiles(ids).filter(p => p.lead).map(p => p.lead.slice(8, 12));
  assert.deepEqual(leads, [[7, 1, 0, 1], [9, 1, 0, 1]]);
  catalog.rentals.reverse();
  catalog.presets.reverse();
  assert.deepEqual(readCatalog(host, catalog).plaza.sets, plaza.sets);
  assert.deepEqual(readCatalog(host, catalog).plaza.teams, plaza.teams);
});

test('reject mixed artifacts, unsupported saves, unpaired sprites, bad bounds and invalid builds', () => {
  for (const change of [
    c => c.romSha256 = 'f'.repeat(64), c => c.revision = 'e'.repeat(40), c => c.catalog.minor++,
    c => c.saveSchema++, c => delete c.saveSchema, c => c.constraints.wire.rentalBytes++,
    c => c.constraints.statOrder.reverse(), c => c.world.moves.push('MOVE_UNKNOWN'),
    c => c.map.lobby.y0--, c => c.map.courtEntry.x = 32, c => c.map.num++, c => c.format.picks++,
    c => c.looks.push(c.looks[0]), c => c.looks[0].frontPic = null, c => c.looks[0].backPic = null,
    c => c.species.SPECIES_ZIGZAGOON.aliases = ['SPECIES_WURMPLE'], c => c.moves.MOVE_GROWL.id++,
    c => c.rentals[0].template.moves[0] = 'MOVE_GROWL', c => c.rentals[0].template.abilitySlot = 1,
    c => c.rentals[0].template.evs.hp = 4, c => c.rentals[0].template.ivs.hp++,
    c => c.rentals[0].template.item = 'ITEM_UNKNOWN', c => c.rentals[0].legalMoves.pop(),
    c => c.presets[0].rentals[1] = 0, c => c.presets[0].rentals.pop(), c => c.rentals[1].id = 5,
  ]) {
    const catalog = fixture();
    change(catalog);
    assert.throws(() => readCatalog(host, catalog), /Invalid Expansion catalog/, String(change));
  }
});

test('profiles resolve the map key and graphics ID independently of presentation order', () => {
  const catalog = pinnedPlaza();
  const profile = { name: 'AgentA', runs: 'world', purpose: 'Test', arena: true,
    spot: { map: catalog.map.id, x: 0, y: 0, graphicsId: 134, facing: 1, gender: 0, place: 'Plaza' },
    ai: { patrol: [[0,0],[31,16]] } };
  const resolve = p => checkProfile('test', p, catalog).spot;
  const find = () => trainerAssets(catalog.looks).find(t => t.graphicsId === 134);
  const trainer = find();
  assert.equal(trainer.file, 'trainer-134.png');
  catalog.looks.reverse().forEach((look, i) => look.order = i);
  assert.deepEqual(find(), trainer);
  catalog.map.value = 510;
  assert.deepEqual(resolve(profile), { ...profile.spot, map: 510 });
  for (const patch of [{ map: 261 }, { x: -1 }, { y: 17 }, { graphicsId: 7 }])
    assert.throws(() => resolve({ ...profile, spot: { ...profile.spot, ...patch } }), /Plaza agents/);
  catalog.map.court.x1 = 30;
  assert.throws(() => resolve(profile), /Plaza agents/);
  catalog.looks[0].backPic = null;
  assert.throws(find, /paired trainer/);
});
