import { test } from 'node:test';
import assert from 'node:assert/strict';
import { adapter } from '../adapters/emerald/client.js';

function fixture() {
  const heap = new Uint8Array(new SharedArrayBuffer(896));
  const words = new Uint32Array(heap.buffer);
  words[0] = 0x57474d50; // A literal in the code is not a live mailbox.
  words[8] = words[0];
  words[9] = 16;
  words[29] = ~16;
  const mailbox = heap.subarray(32);
  mailbox[8] = mailbox[21] = 1;
  return { rom: adapter({ worldMemory: () => heap }), mailbox, heap };
}
test('only a fixed length offer can reach the guest mailbox', () => {
  const { rom, mailbox, heap } = fixture();
  const lead = Array(28).fill(3);
  const original = heap.slice();
  assert.equal(rom.start('coop', lead.slice(1)), false);
  assert.equal(rom.start('coop', [...lead.slice(1), 256]), false);
  assert.deepEqual(heap, original);
  assert.equal(rom.start('coop', lead), true);
  assert.deepEqual([...mailbox.slice(236, 264)], lead);
  assert.equal(mailbox[264], 2);
  assert.deepEqual(heap.slice(0, 32 + 236), original.slice(0, 32 + 236));
});
test('stale, disabled and duplicate choices never overwrite a pending move', () => {
  const { rom, mailbox } = fixture();
  mailbox[88] = 1;
  mailbox[164] = 7;
  mailbox[166] = 1;
  mailbox[167] = 3;
  assert.equal(rom.choose(1, 6, 0), false);
  assert.equal(rom.choose(1, 7, 3), false);
  assert.equal(rom.choose(0, 7, 0), false);
  assert.equal(rom.choose(1, 7, 1), true);
  assert.equal(rom.choose(1, 7, 0), false);
  assert.equal(mailbox[266], 2);
});
test('the reader stays bound to live RAM while a snapshot contains an older valid frame', () => {
  const { rom, mailbox, heap } = fixture();
  assert.equal(rom.read().mode, 1);
  heap.set(mailbox.slice(0, 90), 360);
  mailbox[4] = 0;
  assert.equal(rom.read(), undefined);
  assert.equal(rom.start('duel', Array(28).fill(1)), false);
  mailbox[4] = 16;
  mailbox[8] = 2;
  assert.equal(rom.read().mode, 2);
});

test('only a valid title reply can fill an empty reply byte', () => {
  const { rom, mailbox, heap } = fixture();
  mailbox[90] = 3;
  const before = heap.slice();
  assert.equal(rom.titleRequest(), 3);
  assert.equal(rom.replyToTitle(255), false);
  assert.deepEqual(heap, before);
  assert.equal(rom.replyToTitle(1), true);
  assert.equal(rom.replyToTitle(2), false);
  assert.equal(mailbox[91], 1);
  mailbox[91] = 0;
  assert.equal(rom.replyToTitle(2), true);
  assert.equal(mailbox[90], 3);
  assert.equal(mailbox[91], 2);
});

test('the speed control accepts only the supported multipliers', () => {
  const { rom, mailbox, heap } = fixture();
  const before = heap.slice();
  assert.equal(rom.setSpeed(16), false);
  assert.deepEqual(heap, before);
  for (const speed of [2, 4, 8, 1]) {
    assert.equal(rom.setSpeed(speed), true);
    assert.equal(mailbox[380], speed);
  }
});

test('the pacing counters are read from their own bytes and never written', () => {
  const { rom, mailbox, heap } = fixture();
  mailbox[380] = 8;
  mailbox.set([255, 3, 250], 848);
  const before = heap.slice();
  assert.deepEqual(rom.pace(), { speed: 8, passes: 255, vblanks: 3, steps: 250 });
  assert.deepEqual(heap, before);
  mailbox[4] = 0;
  assert.equal(rom.pace(), undefined);
});

test('timing and Plaza state coexist across a wrap and an arena start', () => {
  const { rom, mailbox } = fixture();
  mailbox.set([8, 6, 0, 0], 380);
  mailbox.set([99, 101, 206], 848);
  assert.equal(rom.read().arena, false);
  mailbox[382] = 1;
  mailbox[384] = 42;
  const lineup = [0, 1].map(() => [0, 1, 2].map(() => Array(28).fill(0)));
  assert.ok(rom.startArena({ lineup, look: 3, opponent: 'AgentB' }));
  assert.deepEqual(rom.pace(), { speed: 8, passes: 99, vblanks: 101, steps: 206 });
  mailbox.set([0, 0, 1], 848);
  assert.equal(rom.read().arena, true);
  assert.equal(rom.read().look, 6);
  assert.equal(rom.read().rentals[0][0], 42);
  assert.equal(mailbox[383], 3);
  assert.deepEqual(rom.pace(), { speed: 8, passes: 0, vblanks: 0, steps: 1 });
});

test('a truncated legacy mailbox cannot be used for commands', () => {
  const heap = new Uint8Array(new SharedArrayBuffer(848));
  heap.set(fixture().mailbox.subarray(0, 848));
  const rom = adapter({ worldMemory: () => heap });
  assert.equal(rom.setSpeed(8), false);
  assert.equal(rom.pace(), undefined);
  assert.equal(heap[380], 0);
});

test('a dialog waits until the game drew the last one, and answers belong to the dialog on screen', () => {
  const { rom, mailbox } = fixture();
  assert.equal(rom.dialog(9, 'Hi'), false);
  assert.equal(rom.dialog(2, 'x'.repeat(96)), false);
  assert.equal(rom.dialog(3, 'Use this device?'), true);
  assert.equal(mailbox[275], 3);
  assert.equal(mailbox[277], 1);
  assert.deepEqual(Array.from(mailbox.subarray(284, 287)), [0xcf, 0xe7, 0xd9]);
  assert.equal(mailbox[284 + 16], 0xff);
  assert.equal(rom.dialog(2, 'Next'), false);
  mailbox[278] = 1; // The game drew serial 1.
  assert.equal(rom.dialogAnswer(), 0);
  mailbox[276] = 2;
  assert.equal(rom.dialogAnswer(), 2);
  assert.equal(rom.dialog(5), true);
  assert.equal(mailbox[277], 2);
  assert.equal(rom.dialogAnswer(), 0);
});

test('only a 32-bit Trainer ID reaches the mailbox', () => {
  const { rom, mailbox } = fixture();
  assert.equal(rom.setTrainerId(-1), false);
  assert.equal(rom.setTrainerId(2 ** 32), false);
  assert.equal(rom.setTrainerId(0x12345678), true);
  assert.deepEqual(Array.from(mailbox.subarray(280, 284)), [0x78, 0x56, 0x34, 0x12]);
});
test('autosave sees whether the player can walk in the field', () => {
  const { rom, mailbox } = fixture();
  assert.equal(rom.read().free, false);
  mailbox[279] = 1;
  assert.equal(rom.read().free, true);
  mailbox[8] = 2;
  assert.equal(rom.read().free, undefined);
});

test('arena writes two ordered trios once and honors legal switches, gimmicks and forced replacements', () => {
  const { rom, mailbox } = fixture();
  const lineup = [0, 1].map(i => [0, 1, 2].map(j => Array(28).fill(3 * i + j)));
  const packet = { lineup, look: 3, opponent: 'AgentB' };
  assert.equal(rom.startArena(packet), false);
  mailbox[382] = 1;
  assert.equal(rom.startArena({ ...packet, lineup: lineup.slice(1) }), false);
  assert.equal(rom.startArena(packet), true);
  assert.deepEqual([...mailbox.slice(552, 720)], lineup.flat(2));
  assert.equal(mailbox[383], 3);
  assert.equal(mailbox[264], 3);
  assert.equal(rom.startArena(packet), false);
  mailbox[88] = 3;
  mailbox[92] = 7;
  mailbox[94] = 1;
  mailbox[95] = 2;
  mailbox[720] = 4;
  mailbox[721] = 2;
  const slots = () => rom.read().prompts[0].options.map(o => o.slot);
  assert.deepEqual(slots(), [1, 8, 6]);
  assert.equal(rom.choose(0, 7, 5), false);
  assert.equal(rom.choose(0, 7, 8), true);
  assert.equal(mailbox[265], 9);
  mailbox[95] = mailbox[721] = 0;
  mailbox[723] = 2;
  assert.deepEqual(slots(), [6]);
  mailbox[723] = 0;
  assert.deepEqual(slots(), [11, 6]);
});
