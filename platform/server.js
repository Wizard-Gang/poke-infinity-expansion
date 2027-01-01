import { playerApi } from './api/index.js';
export { IdentityShard, PlayerAccount } from './api/storage.js';
import build from './dist/build.json';
import { RECONNECT_MS } from './web/battle.js';
import { WORLD_PROTOCOL } from './web/protocol.js';
import npcProfiles from './npc/world.gen.json';
import catalog from './npc/plaza.gen.json';
import { inside, pickSpot, rollRental, validRoster, validShow } from './npc/arena.js';
import { spawn } from './npc/world.js';

// A cartridge without a Battle Plaza has no catalog (null). Its trainers are in the world, on no map.
if (build.catalogHash !== catalog?.romSha256 || (catalog && build.saveSchema !== catalog.saveSchema))
  throw Error('World catalog and browser build disagree');

// Every cartridge of the build plays in the one World. Only the first has a catalog.
const hashes = [build, ...(build.others ?? [])].map(({ hash }) => hash);

const LIMIT = 16;
const AGENT_LIMIT = 4;
// World NPCs (npc/profiles, runs: world) have their own places outside the 16.
const NPC_LIMIT = 4;
const INVITE_MS = 30000;
// After a No the same trainer cannot challenge that player again for this long.
const REFUSED_MS = 5 * 60000;
// After an accept both trainers finish their step. Longer than this and nobody starts.
const SETTLE_MS = 4000;
// A link battle ends itself: 90 seconds of preview, 20 minutes on the game's clock, and the time either
// player was away. This only frees two games that never get there.
const LINK_MS = 40 * 60000;
const LOCAL = ['localhost', '127.0.0.1', '[::1]'];
const label = (text) =>
  typeof text === 'string'
    ? text
        .replace(/[^a-zA-Z0-9 _-]/g, '')
        .trim()
        .slice(0, 32)
    : '';
export default {
  fetch(request, env) {
    const url = new URL(request.url);
    if (url.pathname.startsWith('/api/v1/')) return playerApi(request, env, build.saveProfiles);
    if (url.pathname !== '/world') return env.ASSETS.fetch(request);
    if (request.headers.get('Upgrade')?.toLowerCase() !== 'websocket')
      return new Response('WebSocket required', { status: 426 });
    if (request.headers.get('Origin') !== url.origin) return new Response('Forbidden', { status: 403 });
    // Existing sockets may pin the last Durable Object version. Only the
    // deployed build chooses this key, so clients cannot create extra worlds.
    const fixtures = LOCAL.includes(url.hostname) && url.searchParams.has('fixtures');
    const release = [WORLD_PROTOCOL, ...hashes, build.code].join('-');
    return env.WORLD.getByName((fixtures ? 'fixtures-' : 'world-') + release).fetch(request);
  },
};

function send(player, data) {
  if (player.socket.readyState === 1)
    player.socket.send(typeof data === 'string' ? data : JSON.stringify(data));
}
// A match is watched through its host's stream, so either trainer is a way in.
const shared = (p) => !!(p.sharing || (p.match?.mode === 'arena' && p.match.host.sharing));
const rivalOf = (p) => p.match.host === p ? p.match.guest : p.match.host;
function presence(p) {
  const { match } = p;
  return {
    id: p.id,
    name: p.name,
    ...p.location,
    sharing: shared(p),
    busy: !!(p.match || p.watching),
    agent: !!p.agent,
    npc: !!p.npc,
    court: !!p.court,
    ...(p.best && { streak: p.streak, best: p.best }),
    ...(match && { match: match.id, rival: rivalOf(p).name }),
  };
}

// Battle Plaza wins in a row. A client's word, like its position. As in the game, a World NPC's
// own streak ends with anything but a win.
const wins = (n) => Number.isInteger(n) && n > 0 && n < 10000 ? n : 0;

export class World {
  players = new Map();
  npcs = new Set();

  // Plaza battles others can see, but not one's own: that game is playing it.
  battles(p) {
    return Array.from(this.players.values()).map(v => v.match).filter((m, i, all) =>
      m?.spot !== undefined && m !== p?.match && all.indexOf(m) === i);
  }
  // With no spot, the battle is over. Whoever watches gets the whole record each time, so a late
  // or lost message never leaves the court wrong.
  showBattle({ id, spot, show, host, guest }) {
    const encoded = JSON.stringify({ type: 'battle', id, spot, show });
    for (const v of this.players.values()) if (v !== host && v !== guest) send(v, encoded);
  }

  fetch(request) {
    // Profiles marked local (test fixtures) only spawn in a world served from this machine.
    this.local ??= LOCAL.includes(new URL(request.url).hostname);
    this.fixtures ??= this.local && new URL(request.url).searchParams.has('fixtures');
    const [client, socket] = Object.values(new WebSocketPair());
    socket.binaryType = 'arraybuffer';
    socket.accept();
    let p = { id: crypto.randomUUID(), socket, location: { mode: 0 }, quota: 40, since: Date.now() };
    const timeout = setTimeout(() => {
      if (!p.name) socket.close(1008, 'Join timeout');
    }, 10000);
    socket.addEventListener('message', ({ data }) => {
      if (socket.readyState !== 1 || p.socket !== socket || p.away) return;
      if (Date.now() - p.since > 1000) {
        p.quota = 40;
        p.since = Date.now();
      }
      if (--p.quota < 0) return;
      if (typeof data !== 'string') {
        if (!p.name || data.byteLength > 48000) return;
        if (p.match?.host === p) {
          if (p.sharing && p.match.mode === 'arena')
            for (const viewer of this.players.values())
              if (viewer.watching === p.id && viewer.socket.readyState === 1) viewer.socket.send(data);
          if (p.match.guest.npc || p.match.link) return;
          const guest = p.match.guest.socket;
          if (guest.readyState === 1) guest.send(data);
        } else if (p.sharing && p.location.mode === 2) {
          for (const viewer of this.players.values())
            if (viewer.watching === p.id && viewer.socket.readyState === 1) viewer.socket.send(data);
        }
        return;
      }
      if (data.length > 4096) return;
      let msg;
      try {
        msg = JSON.parse(data);
      } catch {
        return;
      }
      if (!msg?.type) return;
      if (!p.name) {
        if (msg.type !== 'join') return;
        clearTimeout(timeout);
        if (build.protocol !== WORLD_PROTOCOL || msg.protocol !== WORLD_PROTOCOL ||
            !hashes.includes(msg.hash) || msg.code !== build.code)
          return socket.close(4009, 'Reload to get the current game and World protocol.');
        // Another cartridge numbers its maps for itself, so its trainers stand on none of the catalog's.
        p.mapped = !!catalog && msg.hash === build.hash;
        // Agents say so at join. The flag only lowers their claim on a place, so it is taken as given.
        p.agent = msg.agent === true;
        // Only a tab still holding its private match key can resume the
        // reserved seat. Neither names nor public player IDs grant access.
        const prior = typeof msg.resume === 'string' && Array.from(this.players.values()).find(v =>
          v.away && v.key === msg.resume && v.away.until > Date.now() && v.agent === p.agent);
        if (prior) {
          clearTimeout(prior.away.timer);
          prior.away = null;
          p = prior;
          p.socket = socket;
        } else {
          const refused = this.room(p);
          if (refused) return socket.close(4004, refused);
          p.name = label(msg.name).slice(0, 14) || 'Trainer';
          if (!this.npcs.size) this.spawnNpcs();
          this.players.set(p.id, p);
        }
        send(p, {
          type: 'hello',
          protocol: WORLD_PROTOCOL,
          hash: msg.hash,
          code: build.code,
          id: p.id,
          limit: LIMIT,
          players: Array.from(this.players.values()).filter(v => !v.away).map(presence),
          battles: this.battles(p).map(({ id, spot, show }) => ({ id, spot, show })),
          ...(prior && { resumed: p.match.id }),
        });
        this.update(p);
        if (prior && rivalOf(p).match !== p.match) send(p, { type: 'gone', match: p.match.id });
        else if (prior) {
          const { host, guest, id } = p.match;
          const waiting = host.away || guest.away;
          host.moved = guest.moved = Date.now();
          for (const v of [host, guest]) send(v, { type: 'connection', match: id, until: waiting?.until ?? 0 });
        }
      } else if (this.players.has(p.id)) this.receive(p, msg);
    });
    const leave = () => {
      clearTimeout(timeout);
      if (p.socket !== socket || p.away || !this.players.has(p.id)) return;
      if (!p.key || !p.match || p.match.forfeit) return this.remove(p);
      const { id } = p.match, other = rivalOf(p);
      const until = Date.now() + RECONNECT_MS;
      p.away = { until, timer: setTimeout(() => this.expire(p), RECONNECT_MS) };
      this.stopSharing(p);
      this.broadcast({ type: 'left', id: p.id });
      if (other.match === p.match) send(other, { type: 'connection', match: id, until });
    };
    socket.addEventListener('close', leave);
    socket.addEventListener('error', leave);
    return new Response(null, { status: 101, webSocket: client });
  }
  // Agents use spare places only: a player who finds the world full takes an idle agent's place
  // (or a busy one's). Returns why the joiner is refused, or '' once there is room.
  room(p) {
    const present = Array.from(this.players.values()).filter((v) => !v.npc);
    const agents = present.filter((v) => v.agent);
    if (p.agent && agents.length >= AGENT_LIMIT) return 'All ' + AGENT_LIMIT + ' agent places are taken.';
    if (present.length < LIMIT) return '';
    const agent = !p.agent && (agents.find((v) => !v.match && !v.watching) || agents[0]);
    if (!agent) return 'World full. All 16 places are taken.';
    this.remove(agent);
    agent.socket.close(4004, 'World full. A player needed this place.');
    return '';
  }
  expire(p) {
    const match = p.match;
    if (!p.away || !match) return;
    if (match.link) return this.remove(p);
    const { host, guest, id } = match;
    // Both co-op trainers are allies. Either forfeit gives the CPU the win.
    const outcome = match.mode === 'coop' || p === host ? 2 : 1;
    if (p === host || host.away) {
      // No host ROM remains to run ACTION. The first seat to expire forfeits.
      return this.end(p, 'Disconnected trainer forfeited.', outcome);
    }
    // Give the host a chance to run ACTION and FINISH. A closed prompt
    // or a stalled ROM must not reverse the World decision or hold a seat.
    match.forfeit = outcome;
    guest.key = null;
    send(host, { type: 'forfeit', match: id, seat: 1 });
    match.cleanup = setTimeout(() => this.end(host, 'Disconnected trainer forfeited.'), 10000);
  }
  remove(p) {
    if (!this.players.delete(p.id)) return;
    this.dropInvites(p, 'gone');
    for (const v of this.players.values()) v.refused?.delete(p.id);
    if (p.match?.link) this.depart(p);
    else this.end(p, 'The other trainer disconnected.');
    this.stopSharing(p);
    this.broadcast({ type: 'left', id: p.id });
    if (p.npc) {
      p.stop();
      this.npcs.delete(p);
    } else if (this.npcs.size && !Array.from(this.players.values()).some((v) => !v.npc))
      // Nobody is left to meet them: the NPCs go too, so the Durable Object can sleep.
      for (const npc of this.npcs) this.remove(npc);
  }
  // NPCs are in the world whenever anyone else is. Synchronous, like the join that calls it.
  spawnNpcs() {
    const profiles = npcProfiles.filter((n) => this.fixtures ? ['sparring', 'test-dummy'].includes(n.file) : n.enabled && (!n.local || this.local)).slice(0, NPC_LIMIT);
    for (const profile of profiles) {
      const npc = spawn(this, profile, (who, name, args, error) =>
        console.log('npc', who.file, name, JSON.stringify(args), error ?? ''),
      );
      const p = npc.player;
      if (profile.arena) rollRental(p, this.npcs, catalog);
      this.npcs.add(p);
      this.players.set(p.id, p);
      send(p, { type: 'hello', id: p.id, limit: LIMIT, players: Array.from(this.players.values(), presence) });
      npc.start();
    }
  }
  broadcast(data) {
    const encoded = JSON.stringify(data);
    for (const p of this.players.values()) send(p, encoded);
  }
  update(p) {
    this.broadcast({ type: 'player', player: presence(p) });
  }
  setSharing(p, enabled) {
    if (enabled) p.sharing = true;
    else this.stopSharing(p);
    this.update(p);
    if (p.match) this.update(p.match.guest);
  }
  // An invitation ends once, with a result the inviter sees: accepted, declined, busy, gone,
  // moved (someone was not standing in the field in time) or expired.
  endInvite(p, result) {
    const invite = p.invite;
    if (!invite) return;
    clearTimeout(invite.timer);
    p.invite = null;
    send(p, { type: 'invite_result', invite: invite.id, id: invite.to, name: invite.name, result });
    const other = this.players.get(invite.to);
    if (other) send(other, { type: 'invite_end', invite: invite.id, id: p.id, name: p.name, result });
  }
  dropInvites(p, result) {
    this.endInvite(p, result);
    for (const v of this.players.values()) if (v.invite?.to === p.id) this.endInvite(v, result);
  }
  invite(p, other, mode) {
    if (!['duel', 'coop', 'arena'].includes(mode)) return;
    // Two World NPCs have no ROM between them to run a battle.
    if (other === p || (p.npc && other?.npc)) return;
    const refuse = (result) => send(p, { type: 'invite_result', id: other?.id ?? null, name: other?.name ?? 'That trainer', result });
    if (!other) return refuse('gone');
    if (other.match || other.watching) return refuse('busy');
    if (p.location.mode !== 1 || other.location.mode !== 1 ||
        (mode === 'arena' ? !(p.court && other.court) : [p, other].some(v => v.court || v.location.arena))) return refuse('place');
    if (Array.from(this.players.values()).some(v => v !== p && v.invite?.to === other.id)) return refuse('pending');
    if (other.refused?.get(p.id) > Date.now()) return refuse('refused');
    if (p.nextInvite > Date.now()) return refuse('wait');
    p.nextInvite = Date.now() + 2500;
    this.endInvite(p, 'replaced');
    const id = crypto.randomUUID();
    p.invite = { id, to: other.id, name: other.name, mode, accepted: false,
      timer: setTimeout(() => this.endInvite(p, 'expired'), INVITE_MS) };
    send(p, { type: 'invited', invite: id, id: other.id, name: other.name, mode, ms: INVITE_MS });
    send(other, { type: 'invite', invite: id, id: p.id, name: p.name, mode, ms: INVITE_MS });
  }
  // Someone mid-step is not ready yet. Both clients hold still until the match starts.
  accept(p, other) {
    const invite = other?.invite;
    if (invite?.to !== p.id || invite.accepted) return;
    invite.accepted = true;
    clearTimeout(invite.timer);
    invite.timer = setTimeout(() => this.endInvite(other, 'moved'), SETTLE_MS);
    if (this.settle(other)) return;
    for (const v of [p, other]) send(v, { type: 'starting', invite: invite.id, ms: SETTLE_MS });
  }
  settle(inviter) {
    const { invite } = inviter, p = invite?.accepted && this.players.get(invite.to);
    if (!p || !p.location.ready || !inviter.location.ready) return false;
    const { mode } = invite;
    if (mode === 'arena' ? !(p.location.arena && inviter.location.arena) : p.location.arena || inviter.location.arena) return false;
    this.endInvite(inviter, 'accepted');
    this.dropInvites(p, 'busy');
    this.dropInvites(inviter, 'busy');
    // The inviter hosts, except that a World NPC has no ROM: then the other trainer's game does.
    const host = inviter.npc ? p : inviter;
    // A battle on the court is a link battle. Two players each have their own game, and the World carries
    // the cable between them. A World NPC's end of the cable is inside the other trainer's game.
    const match = { id: crypto.randomUUID(), mode, host, guest: host === p ? inviter : p, link: mode === 'arena' };
    match.timer = setTimeout(() => this.end(p, 'Battle timed out.'), match.link ? LINK_MS : 20 * 60 * 1000);
    if (mode === 'arena') {
      // The trainers face each other where the battle is acted out. If every spot is in use they
      // stay where they are.
      const spot = pickSpot(catalog.map, [p, inviter],
        Array.from(this.players.values()).filter(v => v !== p && v !== inviter), this.battles().map(m => m.spot));
      if (spot >= 0) {
        match.spot = spot;
        [host, match.guest].forEach((v, seat) => { v.location = { ...v.location, ...catalog.map.spots[spot][seat] }; });
      }
    }
    p.match = inviter.match = match;
    p.moved = inviter.moved = Date.now();
    if (match.spot !== undefined) this.showBattle(match);
    for (const player of [p, inviter]) {
      send(player, { type: 'match', id: match.id, host: player === host, mode, rival: player === host ? match.guest.id : host.id,
        ...(match.link && { link: true }),
        ...(match.link && !player.npc && { team: rivalOf(player).rentals.flat() }),
        ...(match.spot !== undefined && { spot: match.spot, place: catalog.map.spots[match.spot][player === host ? 0 : 1] }) });
      this.update(player);
    }
    return true;
  }
  stopSharing(p) {
    p.sharing = false;
    for (const v of this.players.values())
      if (v.watching === p.id) {
        v.watching = null;
        send(v, { type: 'stop', message: 'The battle ended.' });
        this.update(v);
      }
  }
  // A player's part in a link battle is over: played to the end, with an outcome, or given up, without
  // one. The other plays on alone, to its own end or as the winner, and has a minute for that.
  depart(p, outcome) {
    const { match } = p, other = rivalOf(p);
    // Nobody plays on for a World NPC: it has won a battle that its rival gave up.
    if (other.npc) return this.end(p, 'The battle ended.', outcome ?? (p.key ? 2 : undefined));
    if (other.match !== match || (outcome === undefined && !(p.key && other.key)))
      return this.end(p, 'The battle ended.', outcome);
    p.match = p.key = null;
    // A game that has seen the end as well ignores this.
    if (!other.away) send(other, { type: 'gone', match: match.id });
    clearTimeout(match.timer);
    match.timer = setTimeout(() => this.end(other, 'The battle ended.'), RECONNECT_MS);
    if (p.away) clearTimeout(p.away.timer);
    else if (this.players.has(p.id)) {
      send(p, { type: 'end', message: 'The battle ended.', outcome });
      this.update(p);
    }
  }
  end(p, message, outcome) {
    const match = p.match;
    if (!match) return;
    clearTimeout(match.timer);
    clearTimeout(match.cleanup);
    if (match.forfeit) outcome = match.forfeit;
    if (match.host.sharing) this.stopSharing(match.host);
    if (match.spot !== undefined) this.showBattle({ ...match, spot: undefined, show: undefined });
    for (const v of [match.host, match.guest]) {
      if (v.match !== match) continue; // left before, and may be in another one
      v.match = null;
      v.key = null;
      if (v.away) {
        clearTimeout(v.away.timer);
        v.away = null;
        this.remove(v);
        continue;
      }
      if (v.npc && match.mode === 'arena') {
        rollRental(v, this.npcs, catalog);
        if (outcome) {
          v.streak = outcome === 2 ? wins((v.streak ?? 0) + 1) : 0;
          v.best = Math.max(v.best ?? 0, v.streak);
        }
      }
      if (!this.players.has(v.id)) continue;
      send(v, { type: 'end', message, outcome });
      this.update(v);
    }
  }
  // What the two games of a link battle send. True when that was all of it.
  link(p, data) {
    const { match } = p, other = rivalOf(p);
    if (data.type === 'leave') this.depart(p, [1, 2, 3].includes(data.outcome) ? data.outcome : undefined);
    else if (data.type === 'native') {
      if (p.key) return true;
      send(p, { type: 'native', match: match.id, key: p.key = crypto.randomUUID() });
      // One game shows all of a battle against a World NPC, so it is open to everyone.
      if (other.npc) this.setSharing(p, true);
    } else if (data.type === 'cable') {
      // Numbered, so whatever an absent player misses is sent again (web/battle.js cableEnd).
      const { at, ack, bytes } = data;
      if (data.live === true) p.moved = Date.now();
      if (other.match === match && !other.away && Date.now() - other.moved > RECONNECT_MS) this.depart(other);
      if (other.match === match && !other.away && [at, ack].every(Number.isSafeInteger) && typeof bytes === 'string')
        send(other, { type: 'cable', match: match.id, at, ack, bytes });
    } else return false;
    return true;
  }
  receive(p, data) {
    // A trainer joins at Press Start, before the field shows the in-game name.
    if (data.type === 'name') {
      p.name = label(data.name).slice(0, 14) || 'Trainer';
      return this.update(p);
    }
    const other = this.players.get(data.id);
    if (p.match) {
      const { match } = p, { host, guest, id } = match;
      if (data.match !== id) return;
      if (match.link && this.link(p, data)) return;
      if (data.type === 'leave')
        return this.end(
          p,
          'The battle ended.',
          p === host && Number.isInteger(data.outcome) ? data.outcome : undefined,
        );
      if (data.type === 'native' && p === host && !host.key) {
        for (const v of [host, guest]) {
          if (v.npc) continue;
          v.key = crypto.randomUUID();
          send(v, { type: 'native', match: id, key: v.key });
        }
        return;
      }
      if (data.type === 'show') {
        if (p !== host || match.spot === undefined || !validShow(data.show)) return;
        match.show = data.show;
        return this.showBattle(match);
      }
      if (host.away || guest.away) return;
      // Opaque adapter messages only travel between the two consenting peers.
      if (data.type === 'peer')
        send(p === host ? guest : host, { type: 'peer', match: id, payload: data.payload });
      return;
    }
    if (data.type === 'watch' && !p.sharing) {
      const host = other?.match?.host ?? other;
      p.watching = host?.sharing && host !== p ? host.id : null;
      if (p.watching) this.dropInvites(p, 'busy');
      else if (data.id !== undefined) send(p, { type: 'stop', message: 'That battle is not shared.' });
      else send(p, { type: 'stop' });
      this.update(p);
      return;
    }
    if (p.watching) return;
    if (data.type === 'state') {
      const { mode, map, x, y, gender, facing, ready } = data;
      if (![0, 1, 2].includes(mode)) return;
      if (mode !== 2 && p.sharing) this.stopSharing(p);
      if (!p.npc) p.rentals = null;
      if (!p.npc && mode === 1) [p.streak, p.best] = [wins(data.streak), wins(data.best)];
      // Withdraw stale readiness on malformed positions, inactive rental
      // sessions and attempts to carry a roster through the turnstile.
      // Rentals also stay with a trainer in the vendors' room, on a map of its own: the others see
      // them there, but nobody can challenge them.
      p.location = { mode: mode === 2 ? 2 : 0 };
      p.court = false;
      if ((p.mapped || p.npc) && mode === 1 && [map, x, y, facing].every(n => Number.isInteger(n) && Math.abs(n) < 65536) &&
          (gender === 0 || gender === 1)) {
        const onMap = map === catalog.map.value;
        const court = onMap && inside(catalog.map.court, x, y), rented = data.arena === true;
        const inBounds = !onMap || court || inside(catalog.map.lobby, x, y);
        const look = data.graphicsId === undefined
          ? catalog.looks.find(l => l.gender === (gender ? 'FEMALE' : 'MALE'))
          : catalog.looks.find(l => l.graphicsId === data.graphicsId);
        if (inBounds && look && (court === rented || !onMap) && (court || data.rentals == null)) {
          if (court && !p.npc && validRoster(data.rentals, catalog)) p.rentals = data.rentals;
          p.court = court;
          const arena = court ? !!p.rentals : rented;
          p.location = {
            mode, map, x, y, gender, arena, graphicsId: look.graphicsId, facing,
            place: label(data.place),
            ready: ready === true && court === arena,
          };
        }
      }
      this.update(p);
      if (!p.location.ready) return;
      for (const v of [p, ...this.players.values()])
        if (v.invite?.accepted && (v === p || v.invite.to === p.id) && this.settle(v)) break;
      return;
    }
    if (data.type === 'share' && p.location.mode === 2) return this.setSharing(p, data.enabled === true);
    if (data.type === 'invite') return this.invite(p, other, data.mode);
    if (data.type === 'accept') return this.accept(p, other);
    if (data.type === 'decline' && other?.invite?.to === p.id && !other.invite.accepted) {
      if (data.busy !== true) (p.refused ??= new Map()).set(other.id, Date.now() + REFUSED_MS);
      this.endInvite(other, data.busy === true ? 'busy' : 'declined');
    }
  }
}
