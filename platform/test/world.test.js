import { test, after } from 'node:test';
import assert from 'node:assert/strict';
import WebSocket from 'ws';
import { WORLD_PROTOCOL } from '../web/protocol.js';
import { once } from 'node:events';
import { readFileSync } from 'node:fs';
// npm test (scripts/local.js) sets WG_ORIGIN to its own server; run alone, it defaults to 8787.
const origin = process.env.WG_ORIGIN || 'http://localhost:8787';
const { hash, code, protocol } = await (await fetch(origin + '/build.json')).json();
const sockets = [];
after(() => sockets.forEach((s) => s.close()));
const send = (s, obj) => s.send(JSON.stringify(obj));
function wait(s, type, check = () => true, ms = 5000) {
  return new Promise((resolve, reject) => {
    const timer = setTimeout(() => reject(Error('Timed out waiting for ' + type)), ms);
    const listener = (bytes, binary) => {
      const e = binary ? { type: 'frame', bytes } : JSON.parse(bytes);
      if (e.type !== type || !check(e)) return;
      clearTimeout(timer);
      s.off('message', listener);
      resolve(e);
    };
    s.on('message', listener);
  });
}
async function connect(name, version = hash, extra = {}, path = '/world') {
  const s = new WebSocket(origin.replace('http', 'ws') + path, { origin });
  sockets.push(s);
  await once(s, 'open');
  s.on('message', (buf, binary) => {
    if (!binary) {
      const e = JSON.parse(buf);
      if (e.type === 'hello') s.hello = e;
    }
  });
  send(s, { type: 'join', hash: version, protocol: WORLD_PROTOCOL, code, name, ...extra });
  return new Promise((resolve, reject) => {
    const timer = setTimeout(() => reject(Error('No handshake')), 5000);
    function done() {
      clearTimeout(timer);
      resolve(s);
    }
    s.once('message', done);
    s.once('close', (code, reason) => {
      s.code = code;
      s.reason = String(reason);
      done();
    });
  });
}
const field = { type: 'state', mode: 1, ready: true, x: 5, y: 4, map: 1, gender: 0, facing: 1 };
const sleep = (ms) => new Promise((resolve) => setTimeout(resolve, ms));
const humans = (players) => players.filter((p) => !p.npc);
// World NPCs compiled by the build (npc/profiles, runs: world), matched by their spot.
const npcs = JSON.parse(readFileSync(process.env.WG_WORLD_GEN || new URL('../npc/world.gen.json', import.meta.url)));
const sparring = npcs.find((n) => n.file === 'sparring');
const dummy = npcs.find((n) => n.file === 'test-dummy');
const findNpc = (s, profile) =>
  s.hello.players.find((p) => p.npc && p.map === profile.spot.map && p.place === profile.spot.place && (p.x === profile.spot.x || profile.ai.patrol?.some(([x, y]) => p.x === x && p.y === y)));
async function closeAll(list) {
  await Promise.all(
    list.filter(s => s.readyState === 1).map((s) => {
      const closed = once(s, 'close');
      s.close();
      return closed;
    }),
  );
  await sleep(300);
}
test('rejects stale builds before admission', async () =>
  assert.equal((await connect('old', 'stale')).code, 4009));
test('same ROM with a missing or stale protocol or another release is refused', async () => {
  assert.equal(protocol, WORLD_PROTOCOL);
  for (const extra of [{ protocol: undefined }, { protocol: WORLD_PROTOCOL - 1 }, { code: 'stale' }]) {
    const s = await connect('stale', hash, extra);
    assert.equal(s.code, 4009);
    assert.equal(s.hello, undefined);
  }
});
test('World NPCs come with the first trainer, outside the 16 places, and go with the last', async () => {
  const s = await connect('first');
  assert.equal(s.hello.protocol, WORLD_PROTOCOL);
  assert.equal(s.hello.hash, hash);
  assert.equal(s.hello.code, code);
  const present = s.hello.players.filter((p) => p.npc);
  assert.equal(present.length, npcs.filter((n) => n.enabled).length);
  assert.ok(present.every((p) => p.agent === false && p.ready === true && p.mode === 1));
  assert.deepEqual(present.map((p) => p.name).sort(), npcs.filter((n) => n.enabled).map((n) => n.name).sort());
  assert.equal(present.length, 4);
  assert.ok(present.every(p => p.arena && p.map === 261 && !p.rentals));
  await closeAll([s]);
  const t = await connect('second');
  const again = t.hello.players.filter((p) => p.npc);
  assert.equal(again.length, present.length);
  assert.ok(again.every((p) => !present.some((q) => q.id === p.id)), 'NPCs are spawned anew');
  await closeAll([t]);
});
test('a player duels the sparring NPC: the player hosts, gets its lead and its moves', async () => {
  const s = await connect('host', hash, {}, '/world?fixtures');
  const ready = wait(s, 'player', (e) => e.player.id === s.hello.id && e.player.ready);
  send(s, field);
  await ready;
  const npc = findNpc(s, sparring);
  const match = wait(s, 'match');
  send(s, { type: 'invite', mode: 'duel', id: npc.id });
  const m = await match;
  assert.equal(m.host, true);
  const lead = await wait(s, 'peer', (e) => e.payload?.lead);
  assert.deepEqual(lead.payload.lead, sparring.lead);
  const options = [
    { slot: 0, label: 'TACKLE · 35 PP' },
    { slot: 2, label: 'TAIL WHIP · 30 PP' },
  ];
  send(s, { type: 'peer', match: m.id, payload: { started: true } });
  send(s, { type: 'peer', match: m.id, payload: { prompt: { request: 7, options } } });
  const choice = await wait(s, 'peer', (e) => Number.isInteger(e.payload?.choice));
  assert.equal(choice.payload.request, 7);
  assert.ok([0, 2].includes(choice.payload.choice));
  const frees = wait(s, 'player', (e) => e.player.id === npc.id && !e.player.busy);
  const end = wait(s, 'end');
  send(s, { type: 'leave', match: m.id, outcome: 1 });
  assert.equal((await end).outcome, 1);
  await frees;
  await closeAll([s]);
});
test('the local test NPC challenges a ready trainer, who then hosts', async () => {
  const s = await connect('target', hash, {}, '/world?fixtures');
  const ready = wait(s, 'player', (e) => e.player.id === s.hello.id && e.player.ready);
  send(s, field);
  await ready;
  const npc = findNpc(s, dummy);
  const invite = await wait(s, 'invite', (e) => e.id === npc.id, (dummy.ai.challenge.every_s + 5) * 1000);
  assert.equal(invite.mode, dummy.ai.challenge.mode);
  const match = wait(s, 'match');
  send(s, { type: 'accept', id: npc.id });
  const m = await match;
  assert.equal(m.host, true, 'a World NPC never hosts');
  assert.deepEqual((await wait(s, 'peer', (e) => e.payload?.lead)).payload.lead, dummy.lead);
  send(s, { type: 'peer', match: m.id, payload: { prompt: { request: 1, options: [{ slot: 3, label: 'STRING SHOT · 40 PP' }, { slot: 0, label: 'TACKLE · 35 PP' }] } } });
  // ai.battle first: the first option offered.
  assert.equal((await wait(s, 'peer', (e) => Number.isInteger(e.payload?.choice))).payload.choice, 3);
  const end = wait(s, 'end');
  send(s, { type: 'leave', match: m.id });
  await end;
  await closeAll([s]);
});
const catalog = JSON.parse(readFileSync(process.env.WG_PLAZA_GEN || new URL('../npc/plaza.gen.json', import.meta.url)));
async function checkIn(s, team) {
  const seen = wait(s, 'player', e => e.player.id === s.hello.id && e.player.arena);
  send(s, { ...field, ...catalog.map.courtEntry, map: catalog.map.value, arena: true, graphicsId: 134,
    rentals: catalog.teams[team].map(id => catalog.sets[id]) });
  assert.equal((await seen).player.rentals, undefined, 'a team stays private');
}
test('a trainer with rentals is seen in the vendors\' room, never in the lobby, and cannot be challenged there', async t => {
  const [a, b] = await Promise.all(['AgentJ', 'AgentK'].map(name => connect(name)));
  t.after(() => closeAll([a, b]));
  const report = async (s, state, check) => {
    const seen = wait(b, 'player', e => e.player.id === s.hello.id && check(e.player));
    send(s, { ...field, ...state });
    return (await seen).player;
  };
  const vendors = { map: 262, x: 11, y: 5, arena: true };
  const shopping = await report(a, vendors, p => p.mode === 1);
  assert.deepEqual([shopping.map, shopping.x, shopping.y, shopping.arena, shopping.court, shopping.ready], [262, 11, 5, true, false, false]);
  await report(b, { ready: true }, p => p.ready);
  for (const [from, to] of [[a, b], [b, a]]) for (const mode of ['duel', 'arena']) {
    const refused = wait(from, 'invite_result');
    send(from, { type: 'invite', mode, id: to.hello.id });
    assert.equal((await refused).result, 'place');
  }
  const lobby = { map: catalog.map.value, ...catalog.map.lobbyEntry };
  assert.equal((await report(a, { ...lobby, arena: true }, p => p.mode === 0)).map, undefined);
  assert.equal((await report(a, lobby, p => p.mode === 1)).ready, true);
});
test('after a No the same trainer cannot challenge again, others still can', async t => {
  const [a, b, c] = await Promise.all(['AgentJ', 'AgentK', 'AgentM'].map(name => connect(name)));
  t.after(() => closeAll([a, b, c]));
  const ready = [a, b, c].map(s => wait(s, 'player', e => e.player.id === s.hello.id && e.player.ready));
  for (const s of [a, b, c]) send(s, field);
  await Promise.all(ready);
  const ask = async (from, reply) => {
    const seen = wait(b, 'invite'), result = wait(from, 'invite_result');
    send(from, { type: 'invite', mode: 'duel', id: b.hello.id });
    await seen;
    send(b, { type: 'decline', id: from.hello.id, ...reply });
    return (await result).result;
  };
  assert.equal(await ask(a, { busy: true }), 'busy');
  await sleep(2600);
  assert.equal(await ask(a), 'declined');
  const again = wait(a, 'invite_result');
  send(a, { type: 'invite', mode: 'duel', id: b.hello.id });
  assert.equal((await again).result, 'refused');
  assert.equal(await ask(c), 'declined');
});
// Two players checked in on the court, and their link battle under way.
async function linked(t, names) {
  const pair = await Promise.all(names.map(name => connect(name)));
  t.after(() => closeAll(pair));
  await Promise.all(pair.map(checkIn));
  const [a, b] = pair, asked = wait(b, 'invite'), starts = Promise.all(pair.map(s => wait(s, 'match')));
  send(a, { type: 'invite', mode: 'arena', id: b.hello.id });
  await asked;
  send(b, { type: 'accept', id: a.hello.id });
  const [m, n] = await starts, match = m.id;
  const keys = pair.map(s => wait(s, 'native'));
  for (const s of pair) send(s, { type: 'native', match });
  return { pair, a, b, m, n, match, keys: (await Promise.all(keys)).map(k => k.key) };
}
test('two players on the court each get the other’s team, and the World carries the cable between them', async t => {
  const { pair, a, b, m, n, match, keys } = await linked(t, ['AgentG', 'AgentH']);
  assert.deepEqual([m.link, n.link, m.host, n.host], [true, true, true, false]);
  const team = i => catalog.teams[i].flatMap(id => catalog.sets[id]);
  assert.deepEqual([m.team, n.team], [team(1), team(0)]);
  assert.ok(keys[0] !== keys[1]);
  for (const [from, to] of [pair, [b, a]]) {
    const carried = wait(to, 'cable');
    send(from, { type: 'cable', match, at: 0, ack: 16, bytes: 'AAAA' });
    assert.deepEqual(await carried, { type: 'cable', match, at: 0, ack: 16, bytes: 'AAAA' });
  }
  // The first to finish is free at once. The other plays on to its own end.
  const [done, still] = [wait(a, 'end'), []];
  b.on('message', data => still.push(JSON.parse(data).type));
  send(a, { type: 'leave', match, outcome: 1 });
  assert.equal((await done).outcome, 1);
  const last = wait(b, 'end');
  send(b, { type: 'leave', match, outcome: 1 });
  assert.equal((await last).outcome, 1);
  assert.ok(still.includes('gone')); // its game is told, in case only one of them has seen the end
});
test('a player who leaves a link battle gives it up, and one who drops can come back to it', async t => {
  const { a, b, match, keys } = await linked(t, ['AgentG', 'AgentH']);
  const waiting = wait(a, 'connection', e => e.until > 0);
  b.close();
  assert.ok(Math.abs((await waiting).until - Date.now() - 60000) < 2000);
  const resumed = wait(a, 'connection', e => !e.until), back = await connect('AgentH', hash, { resume: keys[1] });
  t.after(() => closeAll([back]));
  assert.equal(back.hello.resumed, match);
  await resumed;
  const gone = wait(a, 'gone'), end = wait(back, 'end');
  send(back, { type: 'leave', match });
  assert.equal((await gone).match, match);
  await end;
  const won = wait(a, 'end');
  send(a, { type: 'leave', match, outcome: 1 });
  assert.equal((await won).outcome, 1);
});
test('a Plaza NPC hands its whole team to the host, and its battle is open to watch', async t => {
  const [s, viewer] = await Promise.all(['AgentP', 'AgentI'].map(name => connect(name)));
  t.after(() => closeAll([s, viewer].filter(c => c.readyState === 1)));
  await checkIn(s, 0);
  const npc = s.hello.players.find(p => p.arena);
  const start = wait(s, 'match'), seen = wait(viewer, 'battle');
  const placed = [s.hello.id, npc.id].map(id => wait(viewer, 'player', e => e.player.id === id && e.player.match));
  send(s, { type: 'invite', mode: 'arena', id: npc.id });
  const m = await start;
  // Both trainers stand on one spot, face to face, and the others get what happens in the battle.
  const { spot } = await seen, sides = catalog.map.spots[spot];
  assert.deepEqual([m.spot, m.place], [spot, sides[0]]);
  for (const [seat, { player: { x, y, facing } }] of (await Promise.all(placed)).entries())
    assert.deepEqual({ x, y, facing }, sides[seat]);
  const show = Array(40).fill(0);
  [show[0], show[4], show[5], show[8], show[9], show[24]] = [1, 25, 0x40, 25, 0x40, 1];
  const acted = wait(viewer, 'battle', e => e.show);
  send(s, { type: 'show', match: m.id, show: show.with(24, 9) }); // refused
  send(s, { type: 'show', match: m.id, show });
  assert.deepEqual(await acted, { type: 'battle', id: m.id, spot, show });
  const late = await connect('AgentL');
  assert.deepEqual(late.hello.battles, [{ id: m.id, spot, show }]);
  await closeAll([late]);
  assert.equal(m.host, true);
  const teams = catalog.teams.filter(Boolean).map(team => team.flatMap(id => catalog.sets[id]).join());
  assert.ok(teams.includes(m.team.join()), 'one of the presets');
  const shared = wait(viewer, 'player', e => e.player.id === s.hello.id && e.player.sharing);
  send(s, { type: 'native', match: m.id });
  await shared;
  const watching = wait(viewer, 'player', e => e.player.id === viewer.hello.id && e.player.busy);
  send(viewer, { type: 'watch', id: s.hello.id });
  await watching;
  const frame = wait(viewer, 'frame');
  s.send(Buffer.from([7, 3]));
  assert.deepEqual((await frame).bytes, Buffer.from([7, 3]));
  const ended = Promise.all([wait(s, 'end'), wait(viewer, 'stop'), wait(viewer, 'battle', e => e.spot === undefined)]);
  send(s, { type: 'leave', match: m.id, outcome: 1 });
  assert.equal((await ended)[0].outcome, 1);
  // Its end of the link is inside the player's game, so nobody plays on when the player gives up.
  send(s, { ...field, ...catalog.map.courtEntry, map: catalog.map.value, arena: true, graphicsId: 134,
    rentals: catalog.teams[0].map(id => catalog.sets[id]) });
  await sleep(2600); // between two challenges
  const again = wait(s, 'match'), key = wait(s, 'native');
  send(s, { type: 'invite', mode: 'arena', id: npc.id });
  const { id: match, link } = await again;
  assert.equal(link, true);
  send(s, { type: 'native', match });
  await key;
  const over = wait(s, 'end'), streak = wait(viewer, 'player', e => e.player.id === npc.id && e.player.streak === 1);
  send(s, { type: 'leave', match });
  assert.equal((await over).outcome, 2);
  await streak;
});

test('World clears readiness on invalid court positions, missing looks, illegal teams or a lobby leak', async t => {
  const s = await connect('AgentJ');
  t.after(() => closeAll([s]));
  const state = { ...field, map: catalog.map.value, ...catalog.map.courtEntry, arena: true,
    graphicsId: 134, rentals: catalog.teams[0].map(id => catalog.sets[id]) };
  const update = async patch => {
    // A join also broadcasts the initial mode-0 presence. Wait for the
    // first field packet before checking rejections that withdraw it.
    const entering = !Object.keys(patch).length;
    const event = wait(s, 'player', e => e.player.id === s.hello.id && (!entering || e.player.mode === 1));
    send(s, { ...state, ...patch });
    const { player } = await event;
    assert.ok(!('rentals' in player));
    return player;
  };
  const invalid = structuredClone(state.rentals);
  invalid[0].splice(2, 2, ...invalid[0].slice(4, 6));
  for (const bad of [{ x: -1 }, { x: catalog.map.width }, { y: -1 }, { y: catalog.map.height },
    { ...catalog.map.lobbyEntry }, { map: 1 }, { graphicsId: 7 }, { arena: false }, { rentals: invalid }]) {
    const ready = await update({});
    assert.ok(ready.ready && ready.arena);
    assert.equal(ready.graphicsId, 134);
    const rejected = await update(bad);
    assert.ok(!rejected.ready && !rejected.arena, JSON.stringify(bad));
  }
  const lobby = await update({ ...catalog.map.lobbyEntry, arena: false, rentals: undefined });
  assert.ok(lobby.ready && !lobby.arena);
});

test('16 simultaneous joins, overflow and slot release', async () => {
  const clients = await Promise.all(Array.from({ length: 17 }, (_, i) => connect('test' + i)));
  const admitted = clients.filter((c) => c.hello);
  assert.equal(admitted.length, 16);
  assert.ok(admitted.every((c) => c.hello.limit === 16));
  assert.equal(clients.filter((c) => c.code === 4004).length, 1);
  const left = wait(admitted[1], 'left', (e) => e.id === admitted[0].hello.id);
  admitted[0].close();
  await left;
  assert.equal(humans((await connect('replacement')).hello.players).length, 16);
  await Promise.all(
    admitted.slice(3).map((s) => {
      const closed = once(s, 'close');
      s.close();
      return closed;
    }),
  );
});
test('battle packets are scoped to the accepted pair and disconnect ends the match', async () => {
  const [a, b, c] = sockets.filter((s) => s.readyState === 1);
  for (const s of [a, b]) {
    const updated = wait(a, 'player', (e) => e.player.id === s.hello.id && e.player.ready);
    send(s, field);
    await updated;
  }
  const invite = wait(b, 'invite', (e) => e.id === a.hello.id);
  send(a, { type: 'invite', mode: 'coop', id: b.hello.id });
  await invite;
  const pair = Promise.all([wait(a, 'match'), wait(b, 'match')]);
  send(b, { type: 'accept', id: a.hello.id });
  const [host, guest] = await pair;
  assert.ok(host.host && !guest.host);
  assert.equal(host.id, guest.id);
  const incoming = wait(a, 'peer');
  for (const s of [c, b]) send(s, { type: 'peer', match: host.id, payload: s.hello.id });
  assert.equal((await incoming).payload, b.hello.id);
  const frame = wait(b, 'frame');
  a.send(Buffer.from([7, 8]));
  assert.deepEqual((await frame).bytes, Buffer.from([7, 8]));
  const end = wait(a, 'end');
  b.close();
  await end;
});
test('CPU sharing stops on returning to field', async () => {
  const [a, c] = sockets.filter((s) => s.readyState === 1);
  const sharing = wait(c, 'player', (e) => e.player.sharing);
  send(a, { type: 'state', mode: 2 });
  send(a, { type: 'share', enabled: true });
  await sharing;
  const watching = wait(a, 'player', (e) => e.player.id === c.hello.id && e.player.busy);
  send(c, { type: 'watch', id: a.hello.id });
  await watching;
  const frame = wait(c, 'frame');
  a.send(Buffer.from([1, 2]));
  await frame;
  const stop = wait(c, 'stop');
  send(a, field);
  await stop;
});
test('a trainer who joined at Press Start takes the field name later', async () => {
  const [a, c] = sockets.filter((s) => s.readyState === 1);
  const renamed = wait(c, 'player', (e) => e.player.id === a.hello.id && e.player.name === 'MAY');
  send(a, { type: 'name', name: 'MAY' });
  await renamed;
});
test('agents are tagged, capped at four, and give their places to players, idle ones first', async () => {
  const present = sockets.filter((s) => s.readyState === 1).length;
  const agents = [];
  for (let i = 0; i < 4; i++) agents.push(await connect('agent' + i, hash, { agent: true }));
  const self = (s) => s.hello.players.find((p) => p.id === s.hello.id);
  assert.ok(agents.every((s) => self(s).agent === true));
  const extra = await connect('agent4', hash, { agent: true });
  assert.equal(extra.code, 4004);
  assert.equal(extra.reason, 'All 4 agent places are taken.');

  // Two agents in a match, two idle.
  const [x, y, ...idle] = agents;
  for (const s of [x, y]) {
    const updated = wait(x, 'player', (e) => e.player.id === s.hello.id && e.player.ready);
    send(s, field);
    await updated;
  }
  const invite = wait(y, 'invite', (e) => e.id === x.hello.id);
  send(x, { type: 'invite', mode: 'duel', id: y.hello.id });
  await invite;
  const pair = Promise.all([wait(x, 'match'), wait(y, 'match')]);
  send(y, { type: 'accept', id: x.hello.id });
  await pair;

  const players = [];
  for (let i = present + agents.length; i < 16; i++) players.push(await connect('player' + i));
  assert.ok(players.every((s) => s.hello && self(s).agent === false));
  const gone = (group) =>
    Promise.race(group.map((s) => once(s, 'close').then(([code, reason]) => ({ s, code, reason: String(reason) }))));

  for (let i = 0; i < 2; i++) {
    const evicted = gone(idle);
    assert.ok((await connect('late' + i)).hello);
    const { s, code, reason } = await evicted;
    assert.equal(code, 4004);
    assert.equal(reason, 'World full. A player needed this place.');
    idle.splice(idle.indexOf(s), 1);
  }
  const busy = gone([x, y]);
  const ended = Promise.race([wait(x, 'end'), wait(y, 'end')]);
  assert.ok((await connect('late2')).hello);
  const { s: first } = await busy;
  const partner = first === x ? y : x;
  assert.equal((await ended).message, 'The other trainer disconnected.');
  const last = gone([partner]);
  assert.ok((await connect('late3')).hello);
  await last;
  const refused = await connect('late4');
  assert.equal(refused.code, 4004);
  assert.equal(refused.reason, 'World full. All 16 places are taken.');
});

for (const mode of ['duel', 'coop']) test(mode + ' native seats resume privately, with no peer decisions or resume keys sent to observers', async t => {
  const path = '/world?fixtures';
  const join = (name, resume) => connect(name, hash, { resume }, path);
  const clients = await Promise.all(['AgentD', 'AgentE', 'AgentF'].map(name => join(name)));
  t.after(() => closeAll(clients));
  let [host, guest, observer] = clients;
  const seen = [];
  observer.on('message', bytes => seen.push(JSON.parse(bytes)));
  for (const s of [host, guest]) {
    const ready = wait(host, 'player', event => event.player.id === s.hello.id && event.player.ready);
    send(s, field);
    await ready;
  }
  const invite = wait(guest, 'invite');
  send(host, { type: 'invite', mode, id: guest.hello.id });
  await invite;
  const pair = wait(host, 'match');
  send(guest, { type: 'accept', id: host.hello.id });
  const { id: match } = await pair;
  const keys = Promise.all([wait(host, 'native'), wait(guest, 'native')]);
  send(host, { type: 'native', match });
  const [h, g] = await keys;
  assert.ok(h.key && g.key && h.key !== g.key);
  const prompt = { seat: 1, match, request: 2, options: [{ label: 'Move 1', type: 1, arg: 0 }] };
  const offered = wait(guest, 'peer');
  send(host, { type: 'peer', match, payload: { prompt } });
  assert.deepEqual((await offered).payload, { prompt });
  for (const [lost, other, key] of [[guest, host, g.key], [host, null, h.key]]) {
    const remaining = other ?? guest;
    const waiting = wait(remaining, 'connection', e => e.until > 0);
    lost.close();
    const { until } = await waiting;
    assert.ok(Math.abs(until - Date.now() - 60000) < 2000, JSON.stringify({ until, now: Date.now() }));
    const imposter = await join('AgentX', lost.hello.id);
    clients.push(imposter);
    assert.ok(!imposter.hello.resumed && !imposter.hello.players.some(p => p.id === lost.hello.id));
    const resumed = wait(remaining, 'connection', e => !e.until);
    const back = await join('AgentY', key);
    clients.push(back);
    assert.equal(back.hello.id, lost.hello.id);
    assert.equal(back.hello.resumed, match);
    await resumed;
    if (other) guest = back;
    else host = back;
  }
  assert.ok(!seen.some(e => ['native', 'peer', 'connection'].includes(e.type)));
  assert.ok(!JSON.stringify(seen).includes(h.key) && !JSON.stringify(seen).includes(g.key));
  if (process.env.WG_TEST_GRACE === 'host') {
    const result = wait(guest, 'end', () => true, 65000);
    const start = Date.now();
    host.close();
    assert.equal((await result).outcome, 2);
    assert.ok(Date.now() - start >= 59900);
  } else if (process.env.WG_TEST_GRACE === 'guest') {
    const result = wait(host, 'forfeit', () => true, 65000);
    const start = Date.now();
    guest.close();
    assert.deepEqual(await result, { type: 'forfeit', match, seat: 1 });
    assert.ok(Date.now() - start >= 59900);
    const end = wait(host, 'end');
    // A conflicting late report cannot reverse a forfeit.
    send(host, { type: 'leave', match, outcome: mode === 'coop' ? 1 : 2 });
    assert.equal((await end).outcome, mode === 'coop' ? 2 : 1);
  } else {
    const end = wait(guest, 'end');
    send(host, { type: 'leave', match, outcome: 1 });
    assert.equal((await end).outcome, 1);
  }
});
