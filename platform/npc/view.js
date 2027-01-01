// What an agent knows about the world, kept from the same world messages the web client gets
// and sends. Browser consoles feed it from the page's socket frames, World NPCs from the
// messages the World sends them; both build their state from it.

export function createView() {
  return { me: null, name: null, players: new Map(), invite: null, match: null, prompt: null, result: null, field: null };
}

// A message the world sent to this agent.
export function received(v, e) {
  if (e?.type === 'hello') {
    v.me = e.id;
    v.players = new Map(e.players.map((p) => [p.id, p]));
  } else if (e?.type === 'player') v.players.set(e.player.id, e.player);
  else if (e?.type === 'left') v.players.delete(e.id);
  else if (e?.type === 'invite') v.invite = { id: e.id, name: e.name, mode: e.mode, at: Date.now() };
  else if (e?.type === 'invite_end' && v.invite?.id === e.id) v.invite = null;
  else if (e?.type === 'match') {
    v.match = { id: e.id, host: e.host, mode: e.mode };
    v.prompt = null;
    v.result = null;
    v.invite = null;
  } else if (e?.type === 'peer' && v.match && e.match === v.match.id && e.payload && typeof e.payload === 'object') {
    if (e.payload.started) v.match.started = true;
    if ('prompt' in e.payload) {
      const p = e.payload.prompt;
      if (p?.seat === undefined) v.prompt = p ?? null;
      else if (!v.match.host && p.match === v.match.id && p.seat === 1 &&
          Number.isInteger(p.request) && p.request > 0 && Array.isArray(p.options) && p.options.length <= 16 &&
          p.options.every(o => typeof o?.label === 'string' && Number.isInteger(o.type) && Number.isInteger(o.arg))) {
        v.prompt = { match: p.match, seat: 1, request: p.request,
          options: p.options.map(({ type, arg, label, score }) => ({ type, arg, label, ...(Number.isInteger(score) && { score }) })) };
      }
    }
  } else if (e?.type === 'end') {
    v.match = null;
    v.prompt = null;
    v.result = { message: e.message, outcome: e.outcome ?? null };
  }
}

// A message this agent sent to the world.
export function sent(v, e) {
  if (e?.type === 'state') v.field = e;
  else if (e?.type === 'join' || e?.type === 'name') v.name = e.name;
  else if (e?.type === 'accept') v.invite = null;
  else if (e?.type === 'leave') {
    v.match = null;
    v.prompt = null;
  }
}

export function closed(v) {
  v.me = null;
  v.players = new Map();
  v.match = null;
  v.prompt = null;
}

// The world part of state, the same for every console.
export function summary(v) {
  const f = v.field;
  const self = v.players.get(v.me);
  return {
    me: v.me ? { id: v.me, name: self?.name ?? v.name, ready: !!self?.ready } : null,
    // ROM telemetry as the client publishes it: mode 0 menus or title, 1 field, 2 CPU battle.
    field: f
      ? f.mode === 1
        ? { mode: 1, map: f.map, x: f.x, y: f.y, facing: f.facing, place: f.place, arena: !!f.arena, ready: f.ready, free: f.free }
        : { mode: f.mode }
      : null,
    players: Array.from(v.players.values())
      .filter((p) => p.id !== v.me)
      .map((p) => ({
        id: p.id,
        name: p.name,
        agent: !!p.agent,
        npc: !!p.npc,
        arena: !!p.arena,
        mode: p.mode,
        map: p.map,
        x: p.x,
        y: p.y,
        place: p.place,
        ready: !!p.ready,
        busy: p.busy,
        rival: p.rival,
        sharing: p.sharing,
      })),
    lastResult: v.result ?? null,
  };
}

export const battleName = (mode) => (mode === 'arena' ? 'Battle Plaza' : mode === 'coop' ? 'Team battle' : 'Duel');
