import { test } from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { flashProblem, inspect, pack, sealSector, unpack } from '../web/save-check.js';
import { trainerSave } from '../scripts/trainers.js';

const profiles = Object.fromEntries(['emerald-v7', 'gen1-frlg-v2'].map(id => [id, JSON.parse(readFileSync('profiles/saves/' + id + '.json'))]));
test('keeps native cartridge bytes, resume data, location and build separate', async () => {
  const build = { hash: 'b'.repeat(64) };
  const state = Uint8Array.of(255, 0, 42, 73);
  // An in-game SAVE: 128 KiB flash and mGBA's 16-byte RTC footer.
  const sav = new Uint8Array(131072 + 16);
  sav[8000] = 19;
  const decoded = await unpack(pack(build, 'Oldale Town', sav, state));
  assert.equal(decoded.rom, build.hash);
  assert.equal(decoded.place, 'Oldale Town');
  assert.deepEqual(decoded.sav, sav);
  assert.deepEqual(decoded.state, state);
});
test('a malformed saved checkpoint is rejected before handing it to the emulator', async () => {
  await assert.rejects(unpack(new Blob([Uint8Array.of(0, 255, 255, 255)])));
  await assert.rejects(
    unpack(pack({ hash: 'test' }, 'Oldale Town', new Uint8Array(131072 + 17), new Uint8Array(20))),
  );
});

test('can resume a cartridge-only save written from the in-game menu', async () => {
  const sav = Uint8Array.of(10, 20, 30);
  const decoded = await unpack(pack({ hash: 'menu' }, 'Hoenn', sav, new Uint8Array()));
  assert.deepEqual(decoded.sav, sav);
  assert.equal(decoded.state.length, 0);
});

test('save schema and account slot are independent of ROM identity and byte length', async () => {
  const build = { hash: 'a'.repeat(64), saveId: 'emerald-v3', saveSchema: 0 };
  const data = pack(build, 'Plaza', Uint8Array.of(1), Uint8Array.of(2));
  for (const hash of [build.hash, 'b'.repeat(64)]) {
    assert.equal((await unpack(data, { ...build, hash })).saveSchema, 0);
    await assert.rejects(unpack(data, { ...build, hash, saveSchema: 1 }), /schema/);
    await assert.rejects(unpack(data, { ...build, hash, saveId: 'other' }), /namespace/);
  }
  for (const saveSchema of [null, '0', -1, 1.5])
    assert.throws(() => pack({ ...build, saveSchema }, 'Plaza', Uint8Array.of(1), []), /schema/);
  // Existing format-1 headers have no schema or namespace field.
  const meta = JSON.stringify({ format: 1, rom: build.hash, place: 'Plaza', size: 1 });
  const legacy = new Blob([Uint8Array.of(0, 0, 0, meta.length), meta, Uint8Array.of(7)]);
  assert.equal((await unpack(legacy, build)).saveSchema, 0);
  await assert.rejects(unpack(legacy, { ...build, saveSchema: 1 }), /schema/);
});

const profile = profiles['emerald-v7'], sector = profile.sectorSize;
const trainer = await trainerSave(3);
const changed = change => {
  const copy = Uint8Array.from(trainer);
  change(copy, new DataView(copy.buffer));
  return copy;
};
test('a save is whole only when all 17 sectors are there, unbroken, from one SAVE and of its schema', () => {
  assert.equal(flashProblem(trainer, profile), null);
  assert.equal(flashProblem(changed(() => {}), profile), null);
  assert.equal(flashProblem(Uint8Array.from([...trainer, ...Array(16).fill(1)]), profile), null);
  assert.match(flashProblem(trainer.subarray(0, 16 * sector), profile), /size/);
  assert.match(flashProblem(changed(b => b.fill(0xff, 16 * sector, 17 * sector)), profile), /missing/);
  assert.match(flashProblem(changed(b => b.copyWithin(5 * sector, 4 * sector, 5 * sector)), profile), /missing/);
  assert.match(flashProblem(changed((b, v) => v.setUint16(3 * sector + 4084, 17, true)), profile), /missing/);
  assert.match(flashProblem(changed(b => b[9 * sector]++), profile), /broken/);
  assert.match(flashProblem(changed((b, v) => {
    for (let id = 0; id < 9; id++) v.setUint32(id * sector + 4092, v.getUint32(id * sector + 4092, true) + 1, true);
  }), profile), /two saves/);
  // The checksum covers each sector's slice of SaveBlock3 too.
  for (let id = 0; id < 17; id++)
    assert.match(flashProblem(changed(b => b[id * sector + 3968]++), profile), /broken/);
  const header = (offset, value) => changed((b, v) => { v.setUint16(offset, value, true); sealSector(v, 0, profile); });
  assert.match(flashProblem(header(0x90, 5), profile), /schema/);
  for (const cartridge of [0, 1, 2]) assert.match(flashProblem(header(0x92, cartridge), profile), /another cartridge/);
});
test('a flash the game never saved to is no save yet', () => {
  for (const flash of [undefined, new Uint8Array(), new Uint8Array(131072), new Uint8Array(131072).fill(255)])
    assert.equal(flashProblem(flash, profile), null);
  // Only mGBA's clock is set.
  const clock = new Uint8Array(131072 + 16).fill(255);
  clock[131072] = 15;
  assert.equal(flashProblem(clock, profile), null);
});
test('a slot takes only its own cartridge and layouts, whatever the ROM hash', async () => {
  const look = async (build, saveId, flash = trainer) =>
    inspect(await pack({ saveSchema: 6, ...build }, 'Lobby', flash, new Uint8Array(9)).arrayBuffer(), saveId, profiles[saveId]);
  const [emerald, kanto] = Object.keys(profiles).map(saveId => ({ hash: 'a'.repeat(64), saveId, saveLayoutSha256: profiles[saveId].layouts[0] }));
  const first = await look(emerald, 'emerald-v7'), rebuilt = await look({ ...emerald, hash: 'b'.repeat(64) }, 'emerald-v7');
  assert.equal(first.problem, undefined);
  assert.equal(rebuilt.problem, undefined);
  assert.equal(first.flash, rebuilt.flash);
  assert.notEqual(first.digest, rebuilt.digest);
  const red = changed((b, v) => { v.setUint16(0x92, 1, true); sealSector(v, 0, profile); });
  assert.equal((await look(kanto, 'gen1-frlg-v2', red)).problem, undefined);
  // The bytes decide, whatever the header says.
  assert.match((await look(kanto, 'gen1-frlg-v2')).problem, /another cartridge/);
  assert.match((await look(emerald, 'emerald-v7', red)).problem, /another cartridge/);
  assert.match((await look(kanto, 'emerald-v7')).problem, /another cartridge/);
  // Both games share a layout, so a label with this slot is refused by the cartridge ID inside the save.
  assert.match((await look({ ...kanto, saveId: 'emerald-v7' }, 'emerald-v7', red)).problem, /another cartridge/);
  assert.match((await look({ ...emerald, saveLayoutSha256: 'f'.repeat(64) }, 'emerald-v7')).problem, /layout/);
  assert.match((await look({ ...emerald, saveLayoutSha256: undefined }, 'emerald-v7')).problem, /layout/);
  assert.match((await look({ ...emerald, saveSchema: 3 }, 'emerald-v7')).problem, /schema/);
  assert.match((await look(emerald, 'emerald-v7', trainer.subarray(0, 5000))).problem, /size/);
  assert.equal((await look(emerald, 'emerald-v7', new Uint8Array())).flash, null);
  assert.match((await inspect(Uint8Array.of(1), 'emerald-v7', profile)).problem, /read/);
});
