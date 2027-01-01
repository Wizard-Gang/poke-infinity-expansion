// The World console: a server-side NPC inside the World Durable Object. It has no ROM and no
// browser. It gets the world messages a client gets, through a socket stand-in, and answers the
// shared commands with the messages the web client sends, through World.receive(), so they pass
// the same checks. Like the client's beginBattle, a guest sends its lead when a match starts.
// The other trainer's ROM hosts every battle (server.js makes the non-NPC side the host).
import { decision } from '../web/battle.js';
import { command } from './commands.js';
import { battleName, closed, createView, received, sent, summary } from './view.js';
import { drive } from './drive.js';

const INVITE_MS = 30000;

export function spawn(world, profile, log) {
  const v = createView();
  const controller = new AbortController();
  let wake; // ends the current pause, so an invitation is answered promptly
  const p = {
    id: crypto.randomUUID(),
    npc: true,
    profile: profile.file,
    name: profile.name,
    location: { mode: 0 },
    stop: () => controller.abort(),
  };
  const send = (msg) => {
    sent(v, msg);
    if (world.players.has(p.id)) world.receive(p, msg);
  };
  // Messages arrive after the World finishes what it is doing, as a socket's would.
  p.socket = {
    readyState: 1,
    send(data) {
      if (typeof data !== 'string') return;
      const e = JSON.parse(data);
      queueMicrotask(() => {
        if (controller.signal.aborted) return;
        received(v, e);
        if (e.type === 'invite') wake?.();
        // The World moved it to a battle spot: it walks on from there afterwards.
        if (e.type === 'match' && e.place && v.field) v.field = { ...v.field, ...e.place };
        if (e.type === 'match' && !e.host && e.mode !== 'arena') send({ type: 'peer', match: e.id, payload: { lead: profile.lead } });
      });
    },
    close() {
      controller.abort();
    },
  };
  controller.signal.addEventListener('abort', () => {
    p.socket.readyState = 3;
    closed(v);
  });

  const where = (x, y, facing) => ({
    type: 'state',
    mode: 1,
    map: profile.spot.map,
    x,
    y,
    gender: profile.spot.gender,
    graphicsId: profile.spot.graphicsId,
    arena: !!profile.arena,
    facing,
    place: profile.spot.place,
    ready: true,
  });
  const agent = {
    async call(name, args = {}) {
      command(name, 'world');
      if (name === 'state') {
        return {
          console: 'world',
          profile: profile.file,
          ...summary(v),
          invite: v.invite ? { id: v.invite.id, name: v.invite.name, mode: v.invite.mode } : null,
          battle: v.match && {
            ...v.match,
            name: battleName(v.match.mode),
            choices: (v.prompt?.options ?? []).map((o, option) => ({ option, label: o.label, score: o.score, slot: o.slot })),
          },
        };
      }
      if (name === 'move') {
        if (v.match) throw Error('Not while in a shared battle.');
        return send(where(args.x, args.y, args.facing ?? v.field?.facing ?? profile.spot.facing));
      }
      if (name === 'invite') {
        if (!v.players.has(args.player)) throw Error('No player with that id is in the world.');
        return send({ type: 'invite', id: args.player, mode: args.mode });
      }
      if (name === 'accept' || name === 'decline') {
        if (!v.invite || Date.now() - v.invite.at > INVITE_MS) {
          v.invite = null;
          throw Error('No invite is open.');
        }
        const { id } = v.invite;
        v.invite = null;
        return send({ type: name, id });
      }
      if (name === 'choose_move') {
        const o = v.prompt?.options?.[args.option];
        if (!v.match || !o) throw Error('That move is not on offer now.');
        const payload = v.prompt.seat === 1
          ? { action: decision(v.prompt, o) }
          : { choice: o.slot, request: v.prompt.request };
        v.prompt = null;
        return send({ type: 'peer', match: v.match.id, payload });
      }
      if (name === 'leave_battle') {
        if (!v.match) throw Error('Not in a shared battle.');
        return send({ type: 'leave', match: v.match.id });
      }
    },
  };
  // The World inserts the player and sends hello, as for a client's join; start() then sends the
  // first field state and starts the AI.
  return {
    player: p,
    start() {
      sent(v, { type: 'join', name: profile.name });
      send(where(profile.spot.x, profile.spot.y, profile.spot.facing));
      void drive(agent, profile, controller.signal, log, (fn) => (wake = fn));
    },
    console: agent,
  };
}
