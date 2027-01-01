import { test } from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { sha256 } from '../scripts/host-input.js';
import { abortPayload, actionPayload, battleSession, commandRegion, exhibitionReply, finishPayload, legalPayload } from '../adapters/emerald/host.js';

// Sync 04 freezes the Round 05 examples (Expansion 81e17da, synthetic: no
// engine produced these bytes yet). This test reads them at the agreed
// offsets with its own decoder, so D05 can build the client against them.
const dir = new URL('./fixtures/host-v1/round05/', import.meta.url);
const specBytes = readFileSync(new URL('round05.json', dir));
const r05 = JSON.parse(specBytes);
const e04 = new URL('./fixtures/host-v1/e04/', import.meta.url);
const catalog = JSON.parse(readFileSync(process.env.WG_PLAZA_GEN || 'npc/plaza.gen.json'));
function bin(file) {
  const bytes = readFileSync(new URL(file, dir));
  const { bytes: size, sha256: digest } = r05.digests[file];
  assert.deepEqual({ size: bytes.length, digest: sha256(bytes) }, { size, digest }, file);
  return bytes;
}
const LEGAL = 0x30, ACTION = 0x31, ids = { LEGAL, ACTION, FINISH: 0x22, ABORT: 0x23 };
const zero = (b, from, to) => !b.subarray(from, to).some(Boolean);

function prompt(s, seat) {
  const at = 28 + 8 * seat;
  if (zero(s, at, at + 8)) return null;
  return { requestId: s.readUInt32LE(at), kind: s[at + 4], count: s[at + 5], flags: s[at + 6], active: s[at + 7] };
}
function outcome(s) {
  if (zero(s, 52, 64)) return null;
  assert.ok(zero(s, 58, 60), 'outcome pad');
  return { outcome: s[52], remaining0: s[53], remaining1: s[54], endReason: s[55],
    turns: s.readUInt16LE(56), lastRequestId: s.readUInt32LE(60) };
}
function legalReply(b) {
  const n = b[22];
  assert.equal(b.readUInt16LE(8), 16 + 4 * n);
  assert.equal(b[27], 0);
  const entries = Array.from({ length: n }, (_, i) => b.subarray(28 + 4 * i, 32 + 4 * i));
  assert.ok(entries.every(e => e[2] === 0 && e[3] === 0), 'target and pad');
  assert.ok(zero(b, 28 + 4 * n, b.length), 'past the entries');
  return { matchId: b.readUInt32LE(12), requestId: b.readUInt32LE(16), seat: b[20], kind: b[21], count: n,
    flags: b[23], turn: b.readUInt16LE(24), active: b[26], entries: entries.map(e => [e[0], e[1]]) };
}

test('Round 05 rows are the pinned staged copies and cover every D05 case', () => {
  const pins = JSON.parse(readFileSync(new URL('../builds.json', dir)));
  assert.equal(sha256(specBytes), pins.E04.round05Sha256);
  assert.equal(Object.keys(r05.digests).length, 51);
  for (const file of Object.keys(r05.digests)) bin(file);
  const header = Buffer.from(readFileSync(new URL('header.bin', e04)));
  header[12] = 219;
  assert.deepEqual(bin('r05_header.bin'), header);
  assert.equal(r05.base.matchId, 2);
  assert.equal(r05.rows.length, 29);
});

test('session rows decode at the frozen offsets: prompts 28-43, lastAccepted 44-51, outcome 52-63', () => {
  for (const row of r05.rows.filter(r => r.region === 'session')) {
    const s = bin(row.file);
    assert.equal(s.length, 128);
    // E04 fields: the duel match 2 stays active until FINISH or ABORT.
    assert.deepEqual([s[14], s[16], s[17], s[18], s.readUInt32LE(20), s[24]], [row.inBattle, 2, 1, 0, 2, 3], row.file);
    assert.ok(zero(s, 25, 28) && zero(s, 64, 128), row.file);
    assert.deepEqual([prompt(s, 0), prompt(s, 1)], row.prompts, row.file);
    assert.deepEqual([s.readUInt32LE(44), s.readUInt32LE(48)], row.lastAccepted, row.file);
    assert.deepEqual(outcome(s), row.outcome, row.file);
    const decoded = battleSession(s);
    assert.deepEqual(decoded.prompts, row.prompts);
    assert.deepEqual(decoded.lastAccepted, row.lastAccepted);
    if (row.outcome) {
      const { remaining0, remaining1, ...rest } = row.outcome;
      assert.deepEqual(decoded.outcome, { ...rest, remaining: [remaining0, remaining1] });
    } else assert.equal(decoded.outcome, null);
    for (const p of row.prompts.filter(Boolean)) {
      assert.ok([1, 2].includes(p.kind) && p.active < 3 && p.count <= 16, row.file);
      if (p.kind === 2) assert.equal(p.flags, 0, row.file);
    }
  }
});

test('LEGAL and ACTION commands and replies decode, and each LEGAL matches its prompt', () => {
  let prompts = new Map(), decoded = 0;
  const legal = new Map();
  for (const row of r05.rows) {
    if (row.region === 'session') {
      const s = bin(row.file);
      prompts = new Map([0, 1].map(seat => [seat, prompt(s, seat)]));
      continue;
    }
    if (row.command === 'LINEUP') continue; // MATCH replaced it
    const cmd = bin(row.file), reply = bin(row.replyFile);
    const id = ids[row.command];
    assert.deepEqual([cmd.readUInt32LE(0), cmd.readUInt16LE(4)], [row.seq, id], row.file);
    assert.deepEqual([reply.readUInt32LE(0), reply.readUInt16LE(4), reply.readUInt16LE(6)], [row.seq, id, row.status], row.replyFile);
    if (row.status) assert.ok(reply.readUInt16LE(8) === 0 && zero(reply, 10, reply.length), row.replyFile);
    const decodedReply = exhibitionReply(reply);
    assert.deepEqual([decodedReply.id, decodedReply.seq, decodedReply.status], [id, row.seq, row.status]);
    if (row.command === 'LEGAL') {
      assert.deepEqual(commandRegion(row.seq, id, legalPayload({ matchId: 2, ...row })), new Uint8Array(cmd));
      assert.deepEqual(decodedReply.entries.map(e => [e.type, e.arg]), row.entries);
      assert.equal(cmd.readUInt16LE(6), 12);
      assert.deepEqual([cmd.readUInt32LE(8), cmd.readUInt32LE(12), cmd[16]], [2, row.requestId, row.seat], row.file);
      assert.ok(zero(cmd, 17, 256), row.file);
      const got = legalReply(reply);
      assert.deepEqual(got, { matchId: 2, requestId: row.requestId, seat: row.seat, kind: row.kind, count: row.entries.length,
        flags: row.flags, turn: row.turn, active: row.active, entries: row.entries }, row.replyFile);
      // The prompt row in front of it opens the same request with the same shape.
      const open = prompts.get(row.seat);
      if (open) assert.deepEqual([open.requestId, open.kind, open.count, open.flags, open.active],
        [got.requestId, got.kind, got.count, got.flags, got.active], row.file);
      // Ordered by type, then arg. Forfeit (6) is never listed. Switches never name the active slot.
      const keys = got.entries.map(([t, a]) => t * 256 + a);
      assert.deepEqual(keys, [...keys].sort((a, b) => a - b), row.file);
      for (const [type, arg] of got.entries) {
        assert.ok(type >= 1 && type <= 5, row.file);
        if (type <= 3) assert.ok(arg < 4, row.file);
        if (type === 4) assert.ok(arg < 3 && arg !== got.active, row.file);
        if (type === 5) assert.equal(arg, 0, row.file);
      }
      if (got.kind === 2) assert.ok(got.entries.every(([t]) => t === 4), 'a replacement lists only switches');
      assert.equal(got.entries.some(([t]) => t === 2), !!(got.flags & 1), row.file);
      assert.equal(got.entries.some(([t]) => t === 3), !!(got.flags & 2), row.file);
      if (got.flags & 4) assert.ok(got.entries.every(([t]) => t !== 4), 'trapped lists no switch');
      legal.set(row.requestId + '/' + row.seat, got);
      decoded++;
    } else if (row.command === 'ACTION') {
      assert.deepEqual(commandRegion(row.seq, id, actionPayload({ matchId: 2, ...row })), new Uint8Array(cmd));
      assert.equal(cmd.readUInt16LE(6), 16);
      const sent = [cmd.readUInt32LE(8), cmd.readUInt32LE(12), cmd[16], cmd[17], cmd[18], cmd[19]];
      assert.deepEqual(sent, [2, row.requestId, row.seat, row.type, row.arg, 0], row.file);
      assert.ok(zero(cmd, 20, 256), row.file);
      if (!row.status) {
        assert.equal(reply.readUInt16LE(8), 12);
        assert.deepEqual([reply.readUInt32LE(12), reply.readUInt32LE(16), reply[20], reply[21], reply[22], reply[23]], sent, row.replyFile);
        assert.ok(zero(reply, 24, reply.length), row.replyFile);
        // An accepted choice is one the engine listed, or forfeit, which is never listed.
        const offered = legal.get(row.requestId + '/' + row.seat);
        if (row.type === 6) assert.equal(row.arg, 0);
        else if (offered) assert.ok(offered.entries.some(([t, a]) => t === row.type && a === row.arg), row.file);
      }
    } else if (row.command === 'FINISH') {
      assert.deepEqual(commandRegion(row.seq, id, finishPayload(row)), new Uint8Array(cmd), row.file);
      if (!row.status) assert.deepEqual(exhibitionReply(new Uint8Array(reply)).outcome, row.outcome);
    } else if (row.command === 'ABORT') {
      assert.deepEqual(commandRegion(row.seq, id, abortPayload(row)), new Uint8Array(cmd), row.file);
      const done = exhibitionReply(new Uint8Array(reply));
      assert.deepEqual([done.status, done.matchId, done.restored, done.reason], [0, 2, 1, 2]);
    }
  }
  // Every LEGAL reply in the trace was decoded.
  assert.equal(decoded, r05.rows.filter(r => r.command === 'LEGAL').length);
});

test('retry, stale and outcome rules: one accepted action per prompt and FINISH follows the record', () => {
  const by = file => r05.rows.find(r => r.file === file);
  const status = name => by('r05_cmd_' + name + '.bin').status;
  assert.equal(status('action_uturn'), 0);
  assert.equal(status('action_uturn_duplicate'), 5);
  assert.equal(status('action_switch_to_active'), 4);
  assert.equal(status('action_stale_request'), 5);
  assert.equal(status('action_no_match'), 3);
  assert.equal(status('finish_unplayed'), 3);
  assert.equal(status('finish_wrong_outcome'), 4);
  assert.equal(status('finish_match'), 0);
  assert.equal(status('action_forfeit'), 0);
  const knockout = by('r05_session_outcome.bin').outcome, forfeit = by('r05_session_outcome_forfeit.bin').outcome;
  assert.deepEqual([knockout.outcome, knockout.endReason, by('r05_cmd_finish_match.bin').outcome], [1, 1, 1]);
  assert.deepEqual([forfeit.outcome, forfeit.endReason, forfeit.remaining0, forfeit.remaining1], [1, 2, 3, 3]);
});

test('D05 refuses malformed decisions before encoding and malformed LEGAL lists before display', () => {
  const fields = { matchId: 2, requestId: 2, seat: 1, type: 1, arg: 0 };
  for (const invalid of [{ matchId: 0 }, { requestId: 0 }, { requestId: 2 ** 32 }, { seat: -1 },
    { seat: '1' }, { type: '1' }, { type: 1.1 }, { arg: 4 }, { target: 1 }, { type: 4, arg: 3 },
    { type: 5, arg: 1 }, { type: 6, arg: 1 }, { type: 0 }, { type: 7 }])
    assert.equal(actionPayload({ ...fields, ...invalid }), undefined);
  for (const [offset, value] of [[20, 2], [21, 2], [22, 17], [23, 4], [26, 3], [28, 6], [30, 1], [33, 0]]) {
    const reply = bin('r05_reply_legal_turn1_seat1.bin');
    reply[offset] = value;
    assert.throws(() => exhibitionReply(reply), /Invalid Expansion host/);
  }
});
