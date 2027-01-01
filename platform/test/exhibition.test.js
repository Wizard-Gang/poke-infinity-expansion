import { test } from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { sha256 } from '../scripts/host-input.js';
import { abortPayload, commandRegion, exhibitionCommands as ids, exhibitionReply, finishPayload,
  matchPayload } from '../adapters/emerald/host.js';

// Sync 04 against the staged E04 fixtures (Expansion 25130ee, fixtures.json pinned in builds.json).
const dir = new URL('./fixtures/host-v1/e04/', import.meta.url);
const indexBytes = readFileSync(new URL('fixtures.json', dir));
const index = JSON.parse(indexBytes);
const catalog = JSON.parse(readFileSync(process.env.WG_PLAZA_GEN || 'npc/plaza.gen.json'));
function bin(file) {
  const bytes = readFileSync(new URL(file, dir));
  const { bytes: size, sha256: digest } = index.digests[file];
  assert.deepEqual({ size: bytes.length, digest: sha256(bytes) }, { size, digest }, file);
  return new Uint8Array(bytes);
}
const steps = new Map(index.match.steps.map(step => [step.case, step]));
const kept = list => list.filter(step => ['FINISH', 'ABORT'].includes(step.command)); // MATCH replaced LINEUP and START

test('pinned E04 fixtures are the staged handoff copies', () => {
  const pins = JSON.parse(readFileSync(new URL('../builds.json', dir)));
  assert.equal(sha256(indexBytes), pins.E04.fixturesSha256);
  assert.equal(index.binding.romSha256, pins.E04.romSha256);
  assert.equal(index.binding.rulesDigest, '0xc77372a0'); // E04's own rules, before the lead-pick format
  assert.equal(index.match.steps.length, 29);
  assert.deepEqual([index.match.commands.FINISH, index.match.commands.ABORT], [ids.finish, ids.abort]);
});

test('MATCH carries the rival team byte for byte and refuses a malformed one', () => {
  const rival = [...catalog.teams[1].flatMap(n => catalog.sets[n]), 187, 188, 255, ...Array(7).fill(0), 0, 0];
  const fields = { matchId: 0x01020304, mode: 3, localSide: 1, look: 7, rival };
  const bytes = matchPayload(fields);
  assert.deepEqual([...bytes], [4, 3, 2, 1, 3, 1, 7, 0, ...rival]);
  assert.equal(commandRegion(9, ids.match, bytes)[4], 0x29);
  const edit = (i, n) => rival.map((b, at) => at === i ? n : b);
  for (const bad of [{ matchId: 0 }, { mode: 2 }, { localSide: 2 }, { look: 8 }, { rival: rival.slice(1) },
    { rival: edit(0, 256) }, { rival: edit(168, 255) }, { rival: edit(170, 187) }, { rival: edit(179, 1) }])
    assert.equal(matchPayload({ ...fields, ...bad }), undefined, JSON.stringify(Object.keys(bad)));
  assert.throws(() => commandRegion(0, ids.match, bytes), /exhibition command/);
  assert.throws(() => commandRegion(1, ids.finish, bytes), /exhibition command/);
});

test('FINISH and ABORT keep the agreed bytes and leave state checks to the ROM', () => {
  const steps = kept(index.match.steps);
  assert.ok(steps.some(step => step.status === 3) && steps.some(step => step.status === 5));
  for (const step of steps) {
    const bytes = step.command === 'FINISH' ? finishPayload(step.fields) : abortPayload(step.fields);
    assert.deepEqual(commandRegion(step.seq, step.id, bytes), bin(step.file), step.case);
  }
});

test('E04 replies decode and make finish and abort recovery explicit', () => {
  for (const step of kept(index.match.steps)) {
    const reply = exhibitionReply(bin(step.replyFile));
    assert.deepEqual([reply.seq, reply.id, reply.status], [step.seq, step.id, step.status], step.case);
    assert.deepEqual([...bin(step.replyFile).subarray(12, 12 + step.replyLen)], step.reply, step.case);
    if (step.status) assert.deepEqual(Object.keys(reply), ['seq', 'id', 'status'], step.case);
  }
  const at = name => exhibitionReply(bin(steps.get(name).replyFile));
  // FINISH returns all six rentals on the court with the originals still stored. A repeat is 3.
  assert.deepEqual(at('finish_match'), { seq: 21, id: ids.finish, status: 0, matchId: 1, outcome: 1, partyCount: 6, checkInCount: 2 });
  assert.equal(at('finish_repeated').status, 3);
  // ABORT names the aborted match. Repeating it, or aborting with none active, is OK with match 0.
  assert.deepEqual(at('abort_match'), { seq: 28, id: ids.abort, status: 0, matchId: 2, restored: 1, partyCount: 6, checkInCount: 2, reason: 2 });
  assert.deepEqual(at('abort_repeated'), { seq: 29, id: ids.abort, status: 0, matchId: 0, restored: 0, partyCount: 6, checkInCount: 2, reason: 2 });
  assert.deepEqual(at('abort_idle'), { seq: 23, id: ids.abort, status: 0, matchId: 0, restored: 0, partyCount: 6, checkInCount: 2, reason: 1 });
  for (const name of ['finish_stale_id', 'abort_stale_id']) assert.equal(at(name).status, 5, name);
  // Malformed replies fail closed.
  const noisy = bin(steps.get('finish_stale_id').replyFile).slice();
  noisy[12] = 1;
  assert.throws(() => exhibitionReply(noisy), /exhibition reply/);
});

// Nova's own ROM (localSide 1).
test('guest-side FINISH keeps the absolute outcome', () => {
  const steps = kept(index.match.guest.steps);
  assert.ok(steps.length);
  for (const step of steps) assert.deepEqual(commandRegion(step.seq, step.id, finishPayload(step.fields)), bin(step.file), step.case);
  const finish = exhibitionReply(bin(steps.find(s => s.case === 'guest_finish_local_won').replyFile));
  assert.deepEqual([finish.matchId, finish.outcome, finish.partyCount, finish.checkInCount], [3, 2, 6, 2]);
});
