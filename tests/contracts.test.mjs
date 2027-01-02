// The save and identity contract (docs/contracts/saves.md), checked against the files that hold each value
// and against disposable saves that are made here. No game build and no real save is needed.
import { test } from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync, readdirSync } from 'node:fs';
import { flashProblem, inspect, pack, sealSector, unpack, writeFooter } from '../platform/web/save-check.js';
import { releaseProfiles } from '../platform/scripts/candidate.js';
import { buildKey } from '../platform/scripts/game.js';

const read = file => readFileSync(file, 'utf8'), json = file => JSON.parse(read(file));
const { targets } = json('docs/contracts/targets.json'), names = Object.keys(targets);
const saveProfiles = Object.fromEntries(Object.values(targets).map(({ saveId }) => [saveId, json('platform/profiles/saves/' + saveId + '.json')]));

// Games share one save format, but never one of these.
function duplicates(entries) {
  return ['game', 'cartridge', 'saveId'].filter(field =>
    new Set(Object.values(entries).map(entry => entry[field])).size !== Object.keys(entries).length);
}

// One finished save of a target: every sector there, sealed, from the same SAVE, with the target's header.
function flash({ saveId, saveSchema, cartridge }, header = {}) {
  const profile = saveProfiles[saveId], bytes = new Uint8Array(profile.flashSize).fill(0xff), view = new DataView(bytes.buffer);
  for (let id = 0; id < profile.sectors; id++) {
    const at = id * profile.sectorSize;
    bytes.fill(id + 1, at, at + profile.checksumSize);
    if (id === profile.schema.sector) {
      view.setUint16(at + profile.schema.offset, header.saveSchema ?? saveSchema, true);
      view.setUint16(at + profile.cartridge.offset, header.cartridge ?? cartridge, true);
    }
    writeFooter(view, at, profile, id, 7);
  }
  return bytes;
}
const buildOf = ({ saveId, saveSchema, saveLayoutSha256 }) => ({ hash: 'a'.repeat(64), saveId, saveSchema, saveLayoutSha256 });
const checkpoint = (build, sav) => pack(build, 'Lobby', sav, Uint8Array.of(1, 2, 3));
const store = async (build, sav, saveId) => inspect(await checkpoint(build, sav).arrayBuffer(), saveId, saveProfiles[saveId]);

test('each shipped game has one contract, one save profile and one accepted layout', () => {
  const header = read('game/include/constants/save.h'), accepted = json('game/tools/host/save_layouts.json');
  const claimed = new Map([...read('game/docs/contracts/id-registry.md').matchAll(/^\| (\d+) \| (.+?) \| Claimed \|$/gm)].map(([, id, name]) => [Number(id), name]));
  const constant = { emerald: 'CARTRIDGE_EMERALD', firered: 'CARTRIDGE_FRLG', heartgold: 'CARTRIDGE_HGSS' };
  const shipped = releaseProfiles.map(file => json('platform/' + file));
  assert.deepEqual(shipped.map(({ artifact }) => buildKey(artifact, 'a'.repeat(40)).target).sort(), [...names].sort());
  for (const profile of shipped) {
    const name = buildKey(profile.artifact, 'a'.repeat(40)).target, target = targets[name], saves = saveProfiles[target.saveId];
    assert.deepEqual([profile.id, profile.saveId, profile.saveSchema], [target.game, target.saveId, target.saveSchema], name);
    assert.deepEqual([saves.schema.value, saves.cartridge.value, saves.layouts], [target.saveSchema, target.cartridge, [target.saveLayoutSha256]], name);
    assert.deepEqual([accepted[name].saveSchema, accepted[name].saveLayoutSha256], [target.saveSchema, target.saveLayoutSha256], name);
    assert.equal(Number(new RegExp('^#define SAVE_SCHEMA (\\d+)$', 'm').exec(header)[1]), target.saveSchema, name);
    assert.equal(Number(new RegExp('^#define ' + constant[name] + ' +(\\d+)', 'm').exec(header)[1]), target.cartridge, name);
    assert.ok(claimed.has(target.cartridge), name + ' has no claimed cartridge ID');
  }
  // A leftover profile would name a slot that no game owns.
  assert.deepEqual(readdirSync('platform/profiles/saves').sort(), Object.keys(saveProfiles).map(id => id + '.json').sort());
});

test('every target has the same save format', () => {
  const layouts = json('game/tools/host/save_layouts.json'), recorded = Object.values(layouts);
  assert.deepEqual(Object.keys(layouts), ['emerald', 'firered', 'heartgold', 'platinum']);
  for (const layout of recorded) assert.deepEqual(layout, recorded[0]);
  for (const { saveSchema, saveLayoutSha256 } of Object.values(targets))
    assert.deepEqual([saveSchema, saveLayoutSha256], [recorded[0].saveSchema, recorded[0].saveLayoutSha256]);
});

test('two games never share an identity', () => {
  assert.deepEqual(duplicates(targets), []);
  const [first, second] = names;
  for (const field of ['game', 'cartridge', 'saveId'])
    assert.deepEqual(duplicates({ ...targets, [second]: { ...targets[second], [field]: targets[first][field] } }), [field]);
});

test('each game stores and reloads its own save, also after a rebuild', async () => {
  for (const name of names) {
    const target = targets[name], build = buildOf(target), sav = flash(target);
    assert.equal(flashProblem(sav, saveProfiles[target.saveId]), null, name);
    const stored = await store(build, sav, target.saveId);
    assert.deepEqual([stored.problem, stored.schema, stored.layout], [undefined, target.saveSchema, target.saveLayoutSha256], name);
    const loaded = await unpack(checkpoint(build, sav), { ...build, hash: 'b'.repeat(64) });
    assert.deepEqual([loaded.sav, loaded.state], [sav, Uint8Array.of(1, 2, 3)], name);
  }
});

test('a save of another game is refused by slot and by its own bytes, though the layout is the same', async () => {
  for (const from of names) for (const to of names.filter(name => name !== from)) {
    const theirs = targets[from], ours = targets[to], sav = flash(theirs), label = from + ' in ' + to;
    await assert.rejects(unpack(checkpoint(buildOf(theirs), sav), buildOf(ours)), /namespace/, label);
    assert.match((await store(buildOf(theirs), sav, ours.saveId)).problem, /another cartridge/, label);
    // Relabelled for this slot: only the cartridge ID inside the save still tells.
    assert.match((await store(buildOf(ours), sav, ours.saveId)).problem, /another cartridge/, label);
  }
});

test('another schema is refused in the label and inside the save, and so is an unclaimed cartridge', async () => {
  for (const name of names) {
    const target = targets[name], build = buildOf(target);
    for (const saveSchema of [target.saveSchema - 1, target.saveSchema + 1]) {
      await assert.rejects(unpack(checkpoint({ ...build, saveSchema }, flash(target)), build), /schema/, name);
      assert.match((await store({ ...build, saveSchema }, flash(target), target.saveId)).problem, /schema/, name);
      assert.match((await store(build, flash(target, { saveSchema }), target.saveId)).problem, /schema/, name);
    }
    assert.match((await store(build, flash(target, { cartridge: 0 }), target.saveId)).problem, /another cartridge/, name);
  }
});

test('saves of earlier formats stay apart from the new ones', async () => {
  // Schema 4 is from before a save held its cartridge ID. In schema 5 each game had a layout of its own.
  // Schema 6 is the shared layout before it held the calls.
  const formats = [
    ['emerald', 'emerald-v5', 4, 0, '3162119ec2b855d936c91066e54822a762cd82ae9053ed25649e10cf61f66025'],
    ['emerald', 'emerald-v6', 5, targets.emerald.cartridge, 'b666598f00fa7e0e4ca5d4a5132255749f1b47838ee3a52b616affe6edd21d13'],
    ['firered', 'gen1-frlg', 5, targets.firered.cartridge, '169a74055d633bf42a157ac640b33933bb0851ba79ef26c8b08f0ed0a482b7a2'],
    ['emerald', 'emerald-v7', 6, targets.emerald.cartridge, 'a9a16cb048331ac029de03b8e129d2efe6caba2703827c490d5b3b541c310019'],
    ['firered', 'gen1-frlg-v2', 6, targets.firered.cartridge, 'a9a16cb048331ac029de03b8e129d2efe6caba2703827c490d5b3b541c310019'],
  ];
  for (const [name, slot, saveSchema, cartridge, saveLayoutSha256] of formats) {
    const now = targets[name], { saveId } = now, earlier = { hash: 'c'.repeat(64), saveId: slot, saveSchema, saveLayoutSha256 };
    const sav = flash(now, { saveSchema, cartridge });
    assert.ok(Object.values(targets).every(target => target.saveId !== slot && target.saveLayoutSha256 !== saveLayoutSha256), slot);
    await assert.rejects(unpack(checkpoint(earlier, sav), buildOf(now)), /namespace/, slot);
    assert.match((await store(earlier, sav, saveId)).problem, /another cartridge/, slot);
    // Relabelled step by step, until only the bytes still tell.
    assert.match((await store({ ...earlier, saveId }, sav, saveId)).problem, /schema/, slot);
    assert.match((await store({ ...earlier, saveId, saveSchema: now.saveSchema }, sav, saveId)).problem, /layout/, slot);
    assert.match((await store(buildOf(now), sav, saveId)).problem, /schema/, slot);
  }
});

test('a save with one changed byte is refused until it is sealed again', () => {
  for (const name of names) {
    const target = targets[name], profile = saveProfiles[target.saveId], sav = flash(target);
    sav[3 * profile.sectorSize + 40] ^= 1;
    assert.match(flashProblem(sav, profile), /broken/, name);
    sealSector(new DataView(sav.buffer), 3 * profile.sectorSize, profile);
    assert.equal(flashProblem(sav, profile), null, name);
  }
});

// The mapping from schema 5 to the shared format, in docs/contracts/save-compatibility.md.
const plan = read('docs/contracts/save-compatibility.md');
const rows = [...plan.matchAll(/^\| ([^|]+) \| (-|B[13] \d+\+\d+) \| (-|B[13] \d+\+\d+) \| (B[13] \d+\+\d+) \| ([^|]+) \|$/gm)]
  .map(([, field, emerald, firered, common, rule]) => ({ field, rule, emerald: place(emerald), firered: place(firered), common: place(common) }));
function place(text) {
  const [, block, at, size] = /^B([13]) (\d+)\+(\d+)$/.exec(text) ?? [];
  return block && { block: Number(block), at: Number(at), size: Number(size) };
}
// Schema 5 had these sizes. The shared format is measured.
const recorded = json('game/tools/host/save_layouts.json');
const sizes = { emerald: { 1: 18112, 3: 1412 }, firered: { 1: 15880, 3: 1272 },
  common: { 1: recorded.emerald.saveBytes.SaveBlock1, 3: recorded.emerald.saveBytes.SaveBlock3 } };
const capacity = { 1: 7 * 3968, 3: 17 * 116 };

test('the shared format gives every stored byte of both games one place', () => {
  assert.equal(rows.length, 10);
  for (const name of ['emerald', 'firered', 'common']) for (const block of [1, 3]) {
    let end = 0;
    for (const { at, size } of rows.map(row => row[name]).filter(part => part?.block === block).sort((a, b) => a.at - b.at)) {
      assert.equal(at, end, name + ' SaveBlock' + block);
      end += size;
    }
    assert.equal(end, sizes[name][block], name + ' SaveBlock' + block);
    assert.ok(end <= capacity[block], name);
  }
  for (const { field, rule, emerald, firered, common } of rows) {
    for (const old of [emerald, firered].filter(Boolean)) assert.ok(old.size <= common.size, field);
    assert.equal(rule, !emerald && !firered ? 'New in schema 7, zeros' : !emerald ? 'New for Emerald, zeros' : emerald.size !== firered.size ? 'Larger for FireRed' : 'Same field', field);
  }
});

test('games that share a layout still load only their own save', async () => {
  // A made-up game beside the real ones, with its own slot and cartridge ID.
  const synthetic = { ...targets.emerald, game: 'synthetic', cartridge: 65535, saveId: 'synthetic' };
  const rules = saveProfiles[targets.emerald.saveId], profile = { ...rules, cartridge: { ...rules.cartridge, value: synthetic.cartridge } };
  const games = [...Object.values(targets).map(target => [target, saveProfiles[target.saveId]]), [synthetic, profile]];
  const saveOf = ([target]) => flash(targets.emerald, { cartridge: target.cartridge });
  const put = async (build, sav, [target, rules]) => inspect(await checkpoint(build, sav).arrayBuffer(), target.saveId, rules);
  assert.deepEqual(duplicates(Object.fromEntries(games.map(([target]) => [target.game, target]))), []);
  for (const own of games) {
    const sav = saveOf(own), build = buildOf(own[0]), stored = await put(build, sav, own);
    assert.deepEqual([stored.problem, stored.layout], [undefined, own[0].saveLayoutSha256], own[0].saveId);
    assert.deepEqual((await unpack(checkpoint(build, sav), { ...build, hash: 'b'.repeat(64) })).sav, sav, own[0].saveId);
    for (const other of games.filter(entry => entry !== own)) {
      const label = own[0].saveId + ' in ' + other[0].saveId;
      await assert.rejects(unpack(checkpoint(build, sav), buildOf(other[0])), /namespace/, label);
      assert.match((await put(build, sav, other)).problem, /another cartridge/, label);
      // A forged label matches the slot, the schema and the layout. The save itself still tells.
      assert.match((await put(buildOf(other[0]), sav, other)).problem, /another cartridge/, label);
    }
  }
});
