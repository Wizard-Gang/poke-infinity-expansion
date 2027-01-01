// The fixed AI of dumb NPCs. It reads the same state an LLM agent reads and answers with the
// same commands (npc/commands.js), so it can drive a World NPC or a browser console alike.
//
// profile.ai:
//   battle    'first' | 'random' | 'cycle'   which offered move to choose (default random), or
//             'game'                          the game's own trainer AI plays its Plaza battles (runners only)
//   invites   'accept' | 'decline'           what to do with an invite (default accept)
//   challenge { mode, every_s, targets }     invite a ready player now and then; targets is
//                                             'players' | 'agents' | 'all'
//                                             (never World NPCs); near: only one within n tiles;
//                                             rival: always this World NPC, by name (runners only)
//   roam      { route, pause: [min, max] }  walk a loop of [x, y] corners, each leg straight,
//                                             resting min to max seconds at a corner. Stops to face
//                                             a trainer who comes close (World NPCs only)
//   patrol    [[x, y], ...]                  tiles to walk between (World NPCs only)
//   think_ms  pause between decisions (default 1500)

export const battleKinds = ['first', 'random', 'cycle', 'game'];
export const targetKinds = ['players', 'agents', 'all'];
export const MIN_CHALLENGE_S = 10;

export function checkAi(ai = {}, runs) {
  if (ai.battle !== undefined && !battleKinds.includes(ai.battle)) throw Error('ai.battle is ' + battleKinds.join(', '));
  if (ai.battle === 'game' && runs !== 'runner') throw Error('ai.battle game is for runners only');
  if (ai.invites !== undefined && !['accept', 'decline'].includes(ai.invites)) throw Error('ai.invites is accept or decline');
  if (ai.challenge !== undefined && ai.challenge !== null) {
    const { mode, every_s, targets = 'players', near, rival } = ai.challenge;
    if (!['duel', 'coop', 'arena'].includes(mode)) throw Error('ai.challenge.mode is duel, coop or arena');
    if (!Number.isInteger(every_s) || every_s < MIN_CHALLENGE_S) throw Error('ai.challenge.every_s is at least ' + MIN_CHALLENGE_S);
    if (!targetKinds.includes(targets)) throw Error('ai.challenge.targets is ' + targetKinds.join(', '));
    if (rival !== undefined && (runs !== 'runner' || typeof rival !== 'string')) throw Error('ai.challenge.rival is a World NPC’s name, for runners only');
    if (near !== undefined && !(Number.isInteger(near) && near > 0)) throw Error('ai.challenge.near is a number of tiles');
  }
  if (ai.roam !== undefined) {
    if (runs !== 'world') throw Error('ai.roam is for World NPCs only');
    const { route, pause } = ai.roam;
    if (!Array.isArray(route) || route.length < 2 || !route.every((t) => Array.isArray(t) && t.length === 2 && t.every(Number.isInteger)) ||
        !route.every(([x, y], i) => { const [a, b] = route[(i + 1) % route.length]; return (x === a) !== (y === b); }))
      throw Error('ai.roam.route is a loop of [x, y] corners joined by straight legs');
    if (!Array.isArray(pause) || pause.length !== 2 || !pause.every(Number.isInteger) || pause[0] < 0 || pause[1] < pause[0])
      throw Error('ai.roam.pause is [min, max] seconds');
  }
  if (ai.patrol !== undefined) {
    if (runs !== 'world') throw Error('ai.patrol is for World NPCs only');
    if (!Array.isArray(ai.patrol) || !ai.patrol.every((t) => Array.isArray(t) && t.length === 2 && t.every(Number.isInteger)))
      throw Error('ai.patrol is a list of [x, y] tiles');
  }
  if (ai.think_ms !== undefined && !(Number.isInteger(ai.think_ms) && ai.think_ms >= 200 && ai.think_ms <= 60000))
    throw Error('ai.think_ms is 200 to 60000');
}

function pick(kind, n, memory, random) {
  if (kind === 'first') return 0;
  if (kind === 'cycle') return (memory.cycle = ((memory.cycle ?? -1) + 1) % n);
  return Math.floor(random() * n) % n;
}

const HOP = 3; // tiles per move: short, so the game walks it and never has to catch up
const HOP_MS = 780; // the game walks a tile in 16 frames
const REST_MS = 6000; // between a battle and the next challenge
const GREET = 2, FORGET = 5; // tiles
const distance = (a, b) => Math.abs(a.x - b.x) + Math.abs(a.y - b.y);
const toward = (from, to) => {
  const dx = to.x - from.x, dy = to.y - from.y;
  return Math.abs(dx) > Math.abs(dy) ? (dx > 0 ? 4 : 3) : dy < 0 ? 2 : 1;
};

function roam({ route, pause }, state, memory, now, random) {
  const at = state.field;
  const around = state.players.filter((p) => p.mode === 1 && p.map === at.map);
  const [close] = around.filter((p) => !p.npc).sort((a, b) => distance(a, at) - distance(b, at));
  const gap = close ? distance(close, at) : Infinity;
  const look = (facing) => (facing === at.facing ? [] : [{ name: 'move', args: { x: at.x, y: at.y, facing } }]);
  if (gap > FORGET) memory.met = null;
  if (gap <= GREET && memory.met !== close.id) {
    memory.met = close.id;
    memory.rest = now + 3000 + random() * 3000;
  }
  if (now < (memory.rest ?? 0)) {
    memory.wait = 400;
    if (gap <= FORGET && gap > 0) return look(toward(at, close));
    // Idle: look around now and then.
    return random() < 0.08 ? look(1 + (Math.floor(random() * 4) % 4)) : [];
  }
  memory.turn ??= 1;
  memory.corner ??= 1 % route.length;
  if (at.x === route[memory.corner][0] && at.y === route[memory.corner][1]) {
    if (random() < 0.3) memory.turn = -memory.turn;
    memory.corner = (memory.corner + memory.turn + route.length) % route.length;
    memory.rest = now + (pause[0] + random() * (pause[1] - pause[0])) * 1000;
    return [];
  }
  const [x, y] = route[memory.corner];
  // Off its route it stands on a battle spot: it leaves the row first, not across the battles on it.
  const dy = Math.sign(y - at.y), dx = dy ? 0 : Math.sign(x - at.x);
  const hop = Math.min(HOP, dx ? Math.abs(x - at.x) : Math.abs(y - at.y));
  const to = { x: at.x + dx * hop, y: at.y + dy * hop };
  for (let i = 1; i <= hop; i++)
    if (around.some((p) => p.x === at.x + dx * i && p.y === at.y + dy * i)) {
      // Someone stands in the way: go back the way it came after a moment.
      memory.turn = -memory.turn;
      memory.corner = (memory.corner + memory.turn + route.length) % route.length;
      memory.rest = now + 1000 + random() * 2000;
      return look(toward(at, to));
    }
  memory.wait = (HOP_MS * hop) / HOP;
  return [{ name: 'move', args: { ...to, facing: toward(at, to) } }];
}

// One decision: the commands to run now, in order (often none).
export function decide(profile, state, memory, now = Date.now(), random = Math.random) {
  const ai = profile.ai ?? {};
  const battle = state.battle;
  if (battle) {
    if (memory.nextChallenge) memory.nextChallenge = Math.max(memory.nextChallenge, now + REST_MS);
    if (battle.choices?.length) return [{ name: 'choose_move', args: { option: battle.choices[pick(ai.battle, battle.choices.length, memory, random)].option } }];
    // The host advances battle text with A; a guest waits for its prompt. A Plaza battle needs no A.
    return battle.host && battle.mode !== 'arena' && state.console === 'browser' ? [{ name: 'press', args: { buttons: ['a'] } }] : [];
  }
  if (state.invite) return [{ name: ai.invites === 'decline' ? 'decline' : 'accept' }];
  const ready = !!state.me?.ready;
  const out = [];
  if (ai.challenge && ready && (ai.challenge.mode === 'arena') === !!state.field?.arena) {
    memory.nextChallenge ??= now + ai.challenge.every_s * 1000;
    if (now >= memory.nextChallenge) {
      const { targets = 'players', rival } = ai.challenge;
      const free = state.players.filter(
        (p) => p.ready && !p.busy && !!p.arena === !!state.field?.arena &&
          (rival ? p.npc && p.name === rival : !p.npc && (targets === 'all' || (targets === 'agents') === !!p.agent)) &&
          (!ai.challenge.near || (p.map === state.field.map && distance(p, state.field) <= ai.challenge.near)),
      );
      if (free.length) {
        memory.nextChallenge = now + ai.challenge.every_s * 1000;
        out.push({ name: 'invite', args: { player: free[Math.floor(random() * free.length) % free.length].id, mode: ai.challenge.mode } });
      }
    }
  }
  if (ai.roam && state.field?.mode === 1) out.push(...roam(ai.roam, state, memory, now, random));
  if (ai.patrol?.length && state.field?.mode === 1) {
    memory.step = ((memory.step ?? -1) + 1) % ai.patrol.length;
    const [x, y] = ai.patrol[memory.step];
    const facing = x > state.field.x ? 4 : x < state.field.x ? 3 : y < state.field.y ? 2 : 1;
    out.push({ name: 'move', args: { x, y, facing } });
  }
  return out;
}
