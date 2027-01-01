// Dumb NPCs without a server: lead bytes, the fixed AI and the shared view.
import { test } from 'node:test';
import assert from 'node:assert/strict';
import { encodeLead } from '../npc/lead.js';
import { checkAi, decide } from '../npc/ai.js';
import { commands, command } from '../npc/commands.js';
import { createView, received, sent, summary } from '../npc/view.js';
import { loadProfiles } from '../npc/profiles.js';

const ids = { SPECIES_NONE: 0, SPECIES_TORCHIC: 255, MOVE_SCRATCH: 10, MOVE_GROWL: 45, NATURE_ADAMANT: 3 };

test('a lead is the 28-byte host lead, little-endian', () => {
  const lead = encodeLead(
    { species: 'torchic', level: 5, moves: ['SCRATCH', 'MOVE_GROWL'], ivs: [1, 2, 3, 4, 5, 6], evs: [0, 0, 0, 0, 0, 252], nature: 'adamant', ability: 1, friendship: 70, personality: 0x12345678 },
    ids,
  );
  assert.equal(lead.length, 28);
  assert.deepEqual(lead.slice(0, 4), [0x78, 0x56, 0x34, 0x12]);
  const ivs = 1 | (2 << 5) | (3 << 10) | (4 << 15) | (5 << 20) | (6 << 25);
  assert.deepEqual(lead.slice(4, 8), [ivs & 255, (ivs >> 8) & 255, (ivs >> 16) & 255, ivs >>> 24]);
  assert.deepEqual(lead.slice(8, 10), [255, 0]);
  assert.deepEqual(lead.slice(10, 18), [10, 0, 45, 0, 0, 0, 0, 0]);
  assert.deepEqual(lead.slice(18, 28), [5, 1, 70, 0, 0, 0, 0, 0, 252, 3]);
  assert.throws(() => encodeLead({ species: 'MISSINGNO', level: 5, moves: ['SCRATCH'] }, ids), /Unknown species/);
  assert.throws(() => encodeLead({ species: 'TORCHIC', level: 5, moves: ['EMBER'] }, ids), /Unknown move/);
  assert.throws(() => encodeLead({ species: 'TORCHIC', level: 5, moves: ['SCRATCH'], evs: [255, 255, 1, 0, 0, 0] }, ids), /510/);
});

const field = { mode: 1, map: 9, x: 10, y: 10, facing: 1, ready: true };
const state = (more = {}) => ({ console: 'world', me: { id: 'me', ready: true }, field, players: [], invite: null, battle: null, ...more });
const choices = [0, 1, 2].map((option) => ({ option, label: 'MOVE ' + option }));

test('battle AI: first, cycle and random choose from the offered moves', () => {
  const battle = { id: 'm', host: false, choices };
  assert.deepEqual(decide({ ai: { battle: 'first' } }, state({ battle }), {}), [{ name: 'choose_move', args: { option: 0 } }]);
  const memory = {};
  const cycle = [0, 1, 2, 3].map(() => decide({ ai: { battle: 'cycle' } }, state({ battle }), memory)[0].args.option);
  assert.deepEqual(cycle, [0, 1, 2, 0]);
  assert.equal(decide({ ai: {} }, state({ battle }), {}, 0, () => 0.99)[0].args.option, 2);
  // A guest without a prompt waits; a browser host advances the text with A.
  assert.deepEqual(decide({}, state({ battle: { host: false, choices: [] } }), {}), []);
  assert.deepEqual(decide({}, state({ console: 'browser', battle: { host: true, choices: [] } }), {}), [{ name: 'press', args: { buttons: ['a'] } }]);
  // The game itself plays a Plaza battle to its end.
  assert.deepEqual(decide({}, state({ console: 'browser', battle: { host: true, mode: 'arena', choices: [], scene: 'move' } }), {}), []);
});

test('invites are accepted or declined by profile', () => {
  const invite = { id: 'p', name: 'MAY', mode: 'duel' };
  assert.deepEqual(decide({}, state({ invite }), {}), [{ name: 'accept' }]);
  assert.deepEqual(decide({ ai: { invites: 'decline' } }, state({ invite }), {}), [{ name: 'decline' }]);
});

test('challenges wait every_s, pick ready trainers of the target kind and never World NPCs', () => {
  const players = [
    { id: 'npc', ready: true, npc: true, agent: false },
    { id: 'busy', ready: true, busy: true, agent: false },
    { id: 'agent', ready: true, agent: true },
    { id: 'player', ready: true, agent: false },
  ];
  const profile = { ai: { challenge: { mode: 'coop', every_s: 10, targets: 'players' } } };
  const memory = {};
  assert.deepEqual(decide(profile, state({ players }), memory, 0), []);
  assert.deepEqual(decide(profile, state({ players }), memory, 10000), [{ name: 'invite', args: { player: 'player', mode: 'coop' } }]);
  assert.deepEqual(decide(profile, state({ players }), memory, 15000), []);
  const agents = { ai: { challenge: { mode: 'duel', every_s: 10, targets: 'agents' } } };
  assert.equal(decide(agents, state({ players }), { nextChallenge: 0 }, 1)[0].args.player, 'agent');
  assert.deepEqual(decide(profile, state({ players, me: { id: 'me', ready: false } }), { nextChallenge: 0 }, 1), []);
});

test('patrol walks the listed tiles in turn and faces the way it goes', () => {
  const profile = { ai: { patrol: [[11, 10], [10, 9]] } };
  const memory = {};
  assert.deepEqual(decide(profile, state(), memory), [{ name: 'move', args: { x: 11, y: 10, facing: 4 } }]);
  assert.deepEqual(decide(profile, state(), memory), [{ name: 'move', args: { x: 10, y: 9, facing: 2 } }]);
});

test('profile AI settings are checked', () => {
  assert.throws(() => checkAi({ battle: 'smart' }), /ai.battle/);
  assert.throws(() => checkAi({ challenge: { mode: 'duel', every_s: 1 } }), /every_s/);
  assert.throws(() => checkAi({ patrol: [[1, 2]] }, 'runner'), /World NPCs only/);
  assert.doesNotThrow(() => checkAi({ patrol: [[1, 2]] }, 'world'));
});

test('every shipped profile loads, and commands say which consoles answer them', () => {
  const profiles = loadProfiles();
  assert.ok(profiles.some((p) => p.runs === 'world' && !p.local));
  assert.ok(profiles.every((p) => /^Agent[A-Za-z0-9]{1,2}$/.test(p.name)));
  assert.equal(new Set(profiles.map((p) => p.name)).size, profiles.length);
  assert.ok(commands.every((c) => c.on.length));
  assert.throws(() => command('press', 'world'), /not available to a World NPC/);
  assert.throws(() => command('move', 'browser'), /only for World NPCs/);
});

test('the view follows the world messages', () => {
  const v = createView();
  received(v, { type: 'hello', id: 'me', players: [{ id: 'me', name: 'AgentA', ready: true }, { id: 'n', name: 'AgentD', npc: true, mode: 1, map: 9 }] });
  sent(v, { type: 'state', ...field });
  received(v, { type: 'invite', id: 'n', name: 'AgentD', mode: 'duel' });
  assert.equal(v.invite.id, 'n');
  received(v, { type: 'match', id: 'm', host: true, mode: 'duel' });
  assert.equal(v.invite, null);
  received(v, { type: 'peer', match: 'm', payload: { prompt: { request: 3, options: [{ slot: 1, label: 'TACKLE · 35 PP' }] } } });
  assert.equal(v.prompt.request, 3);
  received(v, { type: 'peer', match: 'other', payload: { prompt: null } });
  assert.equal(v.prompt.request, 3);
  received(v, { type: 'end', message: 'The battle ended.', outcome: 1 });
  const s = summary(v);
  assert.deepEqual(s.me, { id: 'me', name: 'AgentA', ready: true });
  assert.equal(s.players[0].npc, true);
  assert.deepEqual(s.lastResult, { message: 'The battle ended.', outcome: 1 });
  assert.equal(s.field.map, 9);
});

test('a runner with a rival battles that World NPC again after a rest', () => {
  const profile = { ai: { challenge: { mode: 'arena', every_s: 10, rival: 'AgentB' } } };
  assert.doesNotThrow(() => checkAi(profile.ai, 'runner'));
  assert.throws(() => checkAi(profile.ai, 'world'), /runners only/);
  const npc = { ready: true, arena: true, npc: true };
  const players = [{ ...npc, id: 'c', name: 'AgentC' }, { ...npc, id: 'b', name: 'AgentB' }, { ...npc, npc: false, id: 'p', name: 'AgentB' }];
  const inside = (more) => state({ players, field: { ...field, arena: true }, ...more });
  const memory = {};
  assert.deepEqual(decide(profile, inside(), memory, 0), []);
  const invite = [{ name: 'invite', args: { player: 'b', mode: 'arena' } }];
  assert.deepEqual(decide(profile, inside(), memory, 10000), invite);
  decide(profile, inside({ battle: { choices: [] } }), memory, 60000);
  assert.deepEqual(decide(profile, inside(), memory, 65000), []);
  assert.deepEqual(decide(profile, inside(), memory, 66000), invite);
});

test('Plaza runners challenge only checked-in trainers', () => {
  const profile = { ai: { challenge: { mode: 'arena', every_s: 10 } } };
  const players = [{ id: 'town', ready: true }, { id: 'court', ready: true, arena: true }];
  const go = now => decide(profile, now, { nextChallenge: 0 }, 1, () => 0);
  assert.deepEqual(go(state({ players })), []);
  const inside = state({ players, field: { ...field, arena: true } });
  assert.deepEqual(go(inside), [{ name: 'invite', args: { player: 'court', mode: 'arena' } }]);
});
