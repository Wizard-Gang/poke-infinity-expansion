// The host's choice relay (web/battle.js) on the real adapter over a fake mailbox. No dev server.
import { test } from 'node:test';
import assert from 'node:assert/strict';
import { adapter } from '../adapters/emerald/client.js';
import { hostChoices } from '../web/battle.js';

// A live mailbox with seat 1's prompt `request` open, offering slots 0 and 1.
function fixture(request = 7) {
  const heap = new Uint8Array(new SharedArrayBuffer(896));
  const words = new Uint32Array(heap.buffer);
  words[8] = 0x57474d50;
  words[9] = 16;
  words[29] = ~16;
  const mailbox = heap.subarray(32);
  mailbox[8] = 2;
  mailbox[88] = 1;
  new DataView(heap.buffer, 32 + 164, 2).setUint16(0, request, true);
  mailbox[166] = 1;
  mailbox[167] = 3;
  const rom = adapter({ worldMemory: () => heap });
  const offers = [];
  const relay = hostChoices(rom, (seat, prompt) => offers.push([seat, prompt.request]));
  // While the game rewrites its telemetry the sequence word is zero and every read misses.
  const updating = (on) => (words[9] = on ? 0 : 16);
  return { rom, relay, mailbox, offers, updating };
}

test('a choice that misses a read is taken on a later tick, once', () => {
  const { rom, relay, mailbox, offers, updating } = fixture();
  assert.equal(rom.read().prompts[1].request, 7);
  updating(true);
  relay.choose(1, 7, 1, rom.read());
  relay.tick(rom.read());
  assert.equal(mailbox[266], 0);
  updating(false);
  relay.tick(rom.read());
  assert.equal(mailbox[266], 2);
  relay.tick(rom.read());
  assert.equal(mailbox[266], 2);
  assert.deepEqual(offers, []);
});

test('the transient miss inside choose() itself is retried while the prompt stays open', () => {
  const { rom, relay, mailbox } = fixture();
  const state = rom.read();
  let misses = 1;
  const choose = rom.choose;
  rom.choose = (...args) => (misses-- > 0 ? false : choose(...args));
  relay.choose(1, 7, 0, state);
  assert.equal(mailbox[266], 0);
  relay.tick(rom.read());
  assert.equal(mailbox[266], 1);
});

test('stale and repeated choices never replace the move a prompt holds', () => {
  const { rom, relay, mailbox, offers } = fixture();
  relay.choose(1, 6, 0, rom.read());
  relay.tick(rom.read());
  assert.equal(mailbox[266], 0);
  relay.choose(1, 7, 1, rom.read());
  relay.choose(1, 7, 0, rom.read());
  relay.tick(rom.read());
  assert.equal(mailbox[266], 2);
  assert.equal(rom.read().prompts[1].chosen, true);
  assert.deepEqual(offers, []);
});

test('a move that is not on offer gets the open prompt offered again, and only then', () => {
  const { rom, relay, mailbox, offers } = fixture();
  relay.choose(1, 7, 3, rom.read());
  assert.deepEqual(offers, [[1, 7]]);
  relay.tick(rom.read());
  assert.deepEqual(offers, [[1, 7]]);
  relay.choose(1, 7, 0, rom.read());
  relay.choose(1, 7, 3, rom.read());
  assert.equal(mailbox[266], 1);
  assert.deepEqual(offers, [[1, 7]]);
});
