import { test } from 'node:test';
import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';
import { execFileSync, spawn } from 'node:child_process';
import { once } from 'node:events';
import { chmodSync, cpSync, mkdirSync, mkdtempSync, readFileSync, readdirSync, realpathSync, rmSync, symlinkSync, unlinkSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { delimiter, join, resolve } from 'node:path';
import { setTimeout as sleep } from 'node:timers/promises';
import { gunzipSync } from 'node:zlib';
import WebSocket from 'ws';
import { adapter, hostLink, menuText, verifyHost } from '../adapters/emerald/client.js';
import { battlesPayload, dialog, matchPayload, menuCommands } from '../adapters/emerald/host.js';

import { matchClient, decision } from '../web/battle.js';
import { WORLD_PROTOCOL } from '../web/protocol.js';
import { createView, received } from '../npc/view.js';
import { buildKey } from '../scripts/game.js';
import { atRevision } from '../scripts/host-input.js';
import { claimPorts, releasePorts, self } from '../scripts/runs.js';

const sha = bytes => createHash('sha256').update(bytes).digest('hex');
const fixtureDir = new URL('./fixtures/host-v1/', import.meta.url);
const fixtures = JSON.parse(readFileSync(new URL('fixtures.json', fixtureDir)));
function fixture(name) {
  const bytes = readFileSync(new URL(name, fixtureDir));
  assert.deepEqual({ bytes: bytes.length, sha256: sha(bytes) }, fixtures[name]);
  return bytes;
}

// Synthetic image, independent of both build trees. The three raw buffers are
// the examples from Sync 01. Place the descriptor away from the region table.
const revision = 'ab'.repeat(20);
const d = 0x100, table = 0x180, start = 0x120;
function sample(capabilities = 75) {
  const regions = [["header",0,24,"engine"],["host",24,8,"host"],["command",32,256,"host"],["reply",288,160,"engine"],["session",448,128,"engine"],["appearance",576,64,"engine"],["pacing",640,64,"engine"],["control",704,64,"host"]];
  const rom = Buffer.alloc(0x300);
  rom.write('EXPHOSTIF-v1', d);
  const layoutSha256 = sha(JSON.stringify(regions));
  const mailboxAddress = 0x02000000 + start;
  [72, 1, 0, 8].forEach((n, i) => rom.writeUInt16LE(n, d + 16 + i * 2));
  [capabilities, mailboxAddress, 768, 0x08000000 + table].forEach((n, i) => rom.writeUInt32LE(n, d + 24 + i * 4));
  rom.write(layoutSha256, d + 40, 'hex');
  regions.forEach(([name, offset, size, writer], i) => {
    const entry = table + i * 20;
    rom.write(name, entry);
    rom.writeUInt16LE(offset, entry + 12);
    rom.writeUInt16LE(size, entry + 14);
    rom[entry + 16] = Number(writer === 'host');
  });
  const manifest = {
    major: 1, minor: 0, endianness: 'little', revision, romSha256: sha(rom), descriptorOffset: d,
    mailboxAddress, mailboxSize: 768, capabilities, layoutSha256, regions,
  };
  const ram = new Uint8Array(new SharedArrayBuffer(0x40000));
  ram.set(fixture('header.bin'), start);
  ram[start + 12] = capabilities;
  return { manifest, rom, ram };
}

test('v1 ping only changes owned bytes, accepts the agreed reply and detects a reset', async () => {
  const { manifest, rom, ram } = sample();
  const host = await verifyHost(manifest, rom, revision);
  const mailbox = host.bind(ram);
  // The caller cannot redirect a validated write by editing the source JSON.
  manifest.regions[2][1] = 448;
  const expected = ram.slice();
  expected[start + 24] = 75;
  expected.set(fixture('ping.bin'), start + 32);
  const seq = mailbox.ping();
  assert.equal(seq, 1);
  assert.deepEqual(ram, expected);
  assert.equal(mailbox.pingReply(seq), false);
  assert.throws(() => mailbox.ping(), /pending command/);
  assert.deepEqual(ram, expected);
  ram.set(fixture('reply.bin'), start + 288);
  assert.equal(mailbox.pingReply(seq), true);
  assert.equal(mailbox.pingReply(2), false);
  ram[start + 296] = 249;
  assert.throws(() => mailbox.pingReply(seq), /ping reply/);
  ram[start + 24] = 0;
  assert.equal(mailbox.pingReply(seq), false);
});

test('check every required manifest field and fail closed on altered versions, signatures or region ownership', async () => {
  for (const key of Object.keys(sample().manifest)) {
    const { manifest, rom } = sample();
    delete manifest[key];
    await assert.rejects(verifyHost(manifest, rom, revision), /Invalid Expansion host/, key);
  }
  const { manifest, rom } = sample();
  await assert.rejects(verifyHost(manifest, rom, 'cd'.repeat(20)), /revision/);
  await assert.rejects(verifyHost(manifest, rom.subarray(0, d + 71), revision), /descriptor offset/);
  for (const change of [
    m => m.major++, m => m.minor++, m => m.endianness = 'big', m => m.mailboxAddress++,
    m => m.mailboxAddress = 0x0203ffe0, m => m.mailboxSize--, m => m.capabilities = 128,
    m => m.descriptorOffset++, m => m.regions[1][1]--, m => m.regions[2][3] = 'engine',
    m => m.regions[0][2] = 0, m => m.regions[3][2]++, m => m.regions.pop(),
  ]) {
    const changed = structuredClone(manifest);
    change(changed);
    await assert.rejects(verifyHost(changed, rom, revision), /Invalid Expansion host/);
  }
  for (const position of [0, d, d + 12, d + 18, d + 24, d + 28, d + 40, table, table + 16, table + 17]) {
    const altered = Buffer.from(rom);
    altered[position] ^= 1;
    const m = position ? { ...manifest, romSha256: sha(altered) } : manifest;
    await assert.rejects(verifyHost(m, altered, revision), /Invalid Expansion host/);
  }
  for (const address of [0x08000000 + d, 0x07fffffc, 0x08000000 + rom.length - 4]) {
    const altered = Buffer.from(rom);
    altered.writeUInt32LE(address, d + 36);
    await assert.rejects(verifyHost({ ...manifest, romSha256: sha(altered) }, altered, revision), /region table/);
  }
});

test('missing optional capabilities are allowed and disabled commands cannot write', async () => {
  for (const mask of [9, 1]) {
    const { manifest, rom, ram } = sample(mask);
    const mailbox = (await verifyHost(manifest, rom, revision)).bind(ram);
    if (mask === 9) assert.equal(mailbox.ping(), 1);
    else {
      const before = ram.slice();
      assert.throws(() => mailbox.ping(), /command capability/);
      assert.deepEqual(ram, before);
    }
  }
});

test('a short, shifted or stale RAM view never receives a command', async () => {
  const { manifest, rom, ram } = sample();
  const host = await verifyHost(manifest, rom, revision);
  assert.throws(() => host.bind(ram.subarray(0, start + 767)), /EWRAM/);
  assert.throws(() => host.bind(new Uint8Array(0x40001).subarray(1)), /EWRAM/);
  const mailbox = host.bind(ram);
  for (const offset of [0, 4, 6, 8, 12, 16, 20]) {
    ram[start + offset] ^= 1;
    const before = ram.slice();
    assert.throws(() => mailbox.ping(), /live header/);
    assert.deepEqual(ram, before);
    ram[start + offset] ^= 1;
  }
});

test('the explicit host checker accepts an isolated artifact and never patches it', t => {
  const dir = mkdtempSync(join(tmpdir(), 'wg-host-'));
  t.after(() => rmSync(dir, { recursive: true, force: true }));
  const { manifest, rom } = sample();
  const file = join(dir, 'pokeemerald-host.gba');
  writeFileSync(file, rom);
  writeFileSync(join(dir, 'pokeemerald-host.manifest.json'), JSON.stringify(manifest));
  const check = () => execFileSync(process.execPath, ['scripts/build.js', '--check-host', dir, revision],
    { encoding: 'utf8', stdio: 'pipe', env: { ...process.env, ROM_PROFILE: join(dir, 'absent') } });
  assert.equal(JSON.parse(check()).romSha256, sha(rom));
  assert.deepEqual(readFileSync(file), rom);
  rom[0]++;
  writeFileSync(file, rom);
  assert.throws(check, /ROM digest/);
});

test('live lookup ignores decoys, rejects duplicate snapshots and never writes into a replacement', async () => {
  const { manifest, rom, ram } = sample();
  const host = await verifyHost(manifest, rom, revision);
  const heap = new Uint8Array(new SharedArrayBuffer(0x90020), 32);
  heap.set(fixture('header.bin'), 4); // no room for the start of EWRAM
  heap.set(fixture('header.bin').subarray(0, 4), 0x3000);
  assert.equal(host.locate(heap), undefined);
  heap.set(ram, 0x1000);
  const live = host.locate(heap);
  assert.equal(live.read(), undefined);
  heap.set(ram, 0x49000);
  assert.throws(() => host.locate(heap), /ambiguous/);
  const word = 0x1000 + start + 24;
  heap[word] = 1; // an enabled copy in an old save state
  assert(host.locate(heap, true));
  heap[word] = 0;
  live.retire();
  assert(host.locate(heap));
  const before = heap.slice();
  assert.throws(() => live.ping(), /live header/);
  assert.deepEqual(heap, before);
});

test('a restored checkpoint keeps its memory and is idle only once its own command is answered', async () => {
  const { manifest, rom, ram } = sample();
  const box = (await verifyHost(manifest, rom, revision)).locate(ram);
  assert(box.idle());
  const seq = box.ping();
  const again = box.rebind();
  assert(!again.idle());
  assert.throws(() => again.ping(), /pending command/);
  new DataView(ram.buffer, ram.byteOffset).setUint32(start + 288, seq, true);
  assert(again.idle());
  assert.equal(again.ping(), seq + 1);
});

test('read only published snapshots and decode signed tiles, party, saved look and portrait independently', async () => {
  const { manifest, rom, ram } = sample();
  const box = (await verifyHost(manifest, rom, revision)).locate(ram);
  const s = start + 448, a = start + 576;
  ram.set([2, 0, 0, 0, 1, 5, 0xfe, 0xff, 12, 0, 1, 1, 3, 6, 0, 1], s);
  ram.set([4, 0, 0, 0, 0x32, 1, 0x31, 1, 6, 0, 0x43, 2, 1, 0], a);
  assert.equal(box.read(), undefined);
  box.ping();
  const before = ram.slice();
  assert.deepEqual(box.read(), {
    session: { seq: 2, mapGroup: 1, mapNum: 5, x: -2, y: 12, plazaActive: 1, plazaDirty: 1,
      checkInCount: 3, partyCount: 6, inBattle: 0, staged: 1 },
    appearance: { seq: 4, trainerLook: 306, graphicsId: 305, lookIndex: 6, frontPic: 579,
      appearanceGender: 1, storyGender: 0 },
  });
  assert.deepEqual(ram, before);
  for (const offset of [s, a]) {
    for (const value of [0, 3]) {
      ram[offset] = value;
      assert.equal(box.read(), undefined);
    }
    ram[offset] = 6;
  }
  ram[start + 24] = 0;
  assert.equal(box.read(), undefined);
});

test('field-only hosts can publish without enabling commands or appearance', async () => {
  const { manifest, rom, ram } = sample(1);
  const box = (await verifyHost(manifest, rom, revision)).locate(ram);
  const before = ram.slice();
  box.enable();
  before[start + 24] = 1;
  assert.deepEqual(ram, before);
  ram[start + 448] = 2;
  assert.equal(box.read().session.seq, 2);
  assert.equal(box.read().appearance, undefined);
});

// What stage.js records beside the files of a build.
const stageRecord = (files, change = {}) => JSON.stringify({ key: { ...buildKey('pokeemerald-host', revision), compilerBuild: 'test', ...change },
  files: Object.fromEntries(Object.entries(files).map(([name, bytes]) => [name, { bytes: Buffer.from(bytes).length, sha256: sha(bytes) }])) });

test('packaging preserves the verified ROM and original manifest bytes in each lane', t => {
  const root = mkdtempSync(join(tmpdir(), 'wg-package-'));
  t.after(() => rmSync(root, { recursive: true, force: true }));
  const { manifest, rom } = sample();
  const bytes = Buffer.from(JSON.stringify(manifest, null, 2) + '\n');
  const dir = join(root, '.runs/handoffs', revision);
  const pins = join(root, 'test/fixtures/host-v1');
  mkdirSync(dir, { recursive: true });
  mkdirSync(pins, { recursive: true });
  const file = 'pokeemerald-host.manifest.json';
  writeFileSync(join(dir, file), bytes, { mode: 0o400 });
  writeFileSync(join(dir, 'pokeemerald-host.gba'), rom, { mode: 0o400 });
  writeFileSync(join(dir, 'pokeemerald-host.stage.json'), stageRecord({ 'pokeemerald-host.gba': rom, [file]: bytes }), { mode: 0o400 });
  writeFileSync(join(pins, 'builds.json'), JSON.stringify({ sample: {
    revision, romSha256: sha(rom), manifestSha256: sha(bytes),
  } }));
  const input = new URL('../scripts/host-input.js', import.meta.url);
  const writer = new URL('../scripts/host-package.js', import.meta.url);
  const packageLane = lane => {
    mkdirSync(join(root, lane));
    const metadata = execFileSync(process.execPath, ['--input-type=module', '-e', `
      import { hostInput } from '${input}';
      import { writeHostPackage } from '${writer}';
      console.log(JSON.stringify(writeHostPackage(process.argv[1], await hostInput('sample', { revision: '${revision}' }))));
    `, lane], { cwd: root });
    assert.deepEqual(JSON.parse(metadata), { revision, hash: sha(rom), size: rom.length });
    assert.deepEqual(gunzipSync(readFileSync(join(root, lane, 'game.gz'))), Buffer.from(rom));
    assert.deepEqual(readFileSync(join(root, lane, file)), bytes);
  };
  packageLane('first');
  writeFileSync(join(root, 'first', file), 'sentinel');
  packageLane('second');
  assert.equal(readFileSync(join(root, 'first', file), 'utf8'), 'sentinel');
});

test('host import accepts only pinned read-only copies inside the local handoff', t => {
  const root = mkdtempSync(join(tmpdir(), 'wg-input-'));
  t.after(() => rmSync(root, { recursive: true, force: true }));
  const { manifest, rom } = sample();
  const dir = join(root, '.runs/handoffs', revision), fixtures = join(root, 'test/fixtures/host-v1');
  mkdirSync(dir, { recursive: true });
  mkdirSync(fixtures, { recursive: true });
  const catalog = join(dir, 'pokeemerald-host.catalog.json');
  const copy = (file, data) => writeFileSync(file, data, { mode: 0o400 });
  copy(join(dir, 'pokeemerald-host.gba'), rom);
  const manifestText = JSON.stringify(manifest, null, 2), catalogText = JSON.stringify({ revision }, null, 2);
  copy(join(dir, 'pokeemerald-host.manifest.json'), manifestText);
  copy(catalog, catalogText);
  const names = ext => 'pokeemerald-host.' + ext, record = join(dir, names('stage.json'));
  const files = { [names('gba')]: rom, [names('manifest.json')]: manifestText, [names('catalog.json')]: catalogText };
  copy(record, stageRecord(files));
  copy(join(fixtures, 'builds.json'), JSON.stringify({ sample: {
    revision, romSha256: sha(rom), manifestSha256: sha(manifestText), catalogSha256: sha(catalogText),
  } }));
  const script = new URL('../scripts/host-input.js', import.meta.url);
  const load = () => execFileSync(process.execPath,
    ['--input-type=module', '-e', "import { hostInput } from '" + script + "'; await hostInput('sample', { revision: '" + revision + "' })"],
    { cwd: root, stdio: 'pipe' });
  load();
  // A stage of another commit, mode, compiler or flags is stale, and so is one whose files are not the built ones.
  for (const [change, error] of [
    [stageRecord(files, { revision: 'cd'.repeat(20) }), /Stale stage/], [stageRecord(files, { mode: 'default' }), /Stale stage/],
    [stageRecord(files, { compiler: '13.2.1' }), /Stale stage/], [stageRecord(files, { flags: ['HOST=1', 'DEBUG=1'] }), /Stale stage/],
    [stageRecord({ ...files, [names('gba')]: 'other' }), /not the file that was built/], [stageRecord({}), /not the file that was built/],
  ]) {
    unlinkSync(record);
    copy(record, change);
    assert.throws(load, error);
  }
  unlinkSync(record);
  copy(record, stageRecord(files));
  load();
  chmodSync(catalog, 0o600);
  assert.throws(load, /read-only copy/);
  writeFileSync(catalog, JSON.stringify({ revision, changed: true }, null, 2));
  chmodSync(catalog, 0o400);
  assert.throws(load, /catalog.json SHA-256/);
  unlinkSync(catalog);
  copy(join(root, 'other'), '{}');
  symlinkSync(join(root, 'other'), catalog);
  assert.throws(load, /read-only copy/);
});

test('only the one revision of a manifest may differ from its pin', () => {
  const recorded = 'ef'.repeat(20), text = change => Buffer.from(JSON.stringify({ revision, romBytes: 1, ...change }, null, 2) + '\n');
  assert.deepEqual(atRevision(text(), revision, recorded), text({ revision: recorded }));
  assert.notDeepEqual(atRevision(text({ romBytes: 2 }), revision, recorded), text({ revision: recorded }));
  // Another commit, the same one twice, or one that is not the revision.
  for (const bytes of [text({ revision: recorded }), text({ other: revision }), text({ revision: null, other: revision }),
    text({ revision: null, inner: { revision } }), Buffer.from([0xff, ...text()])])
    assert.throws(() => atRevision(bytes, revision, recorded));
});

// A repository with game/ and platform/, nothing staged and only synthetic pins: two ROMs of one commit, neither
// with a catalog, as a story cartridge without a Battle Plaza has. make and the compiler are stand-ins: make
// copies the ROM and writes its manifest at the commit it runs in, as the game's own tools do.
function storyCheckout(t) {
  const top = realpathSync(mkdtempSync(join(tmpdir(), 'wg-story-'))), root = join(top, 'platform');
  t.after(() => rmSync(top, { recursive: true, force: true }));
  const source = join(top, 'game'), fixtures = join(root, 'test/fixtures/host-v1'), bin = join(top, 'bin');
  for (const dir of [bin, fixtures, join(root, 'profiles'), join(source, 'graphics/object_events/pics/people')]) mkdirSync(dir, { recursive: true });
  writeFileSync(join(source, 'graphics/object_events/pics/people/trainer.png'), 'sheet');
  // The build copies web/ as it is, so a link would have it write into the real one.
  cpSync('web', join(root, 'web'), { recursive: true });
  for (const name of ['adapters', 'node_modules']) symlinkSync(resolve(name), join(root, name));
  symlinkSync(resolve('profiles/saves'), join(root, 'profiles/saves'));
  const tool = (name, text, dir = bin) => writeFileSync(join(dir, name), text, { mode: 0o755 });
  const compiler = (version, dir) => tool('arm-none-eabi-gcc', '#!/bin/sh\necho ' + version + '\n', dir);
  compiler('13.3.1');
  tool('make', `#!${process.execPath}
    const { copyFileSync, readFileSync, writeFileSync } = require('node:fs');
    if (process.env.CFLAGS || !process.argv.includes('HOST=1')) throw Error('Unexpected build inputs');
    const name = process.argv.includes('BUILD=firered') ? 'pokefirered-host' : 'pokeemerald-host';
    const revision = require('node:child_process').execFileSync('git', ['rev-parse', 'HEAD'], { encoding: 'utf8' }).trim();
    copyFileSync(name + '.rom', name + '.gba');
    writeFileSync(name + '.manifest.json', readFileSync(name + '.json', 'utf8').replace('REVISION', revision));
    if (name === 'pokeemerald-host') writeFileSync(name + '.catalog.json', '{}');
  `);
  const { layouts: [saveLayoutSha256], schema } = JSON.parse(readFileSync('profiles/saves/gen1-frlg-v3.json'));
  const pins = {}, roms = {};
  for (const [i, artifact] of ['pokefirered-host', 'pokeemerald-host'].entries()) {
    const { manifest, rom } = sample(7935);
    rom[rom.length - 1] = i;
    Object.assign(manifest, { romSha256: sha(rom), saveSchema: schema.value, saveLayoutSha256 });
    const text = change => JSON.stringify({ ...manifest, revision: change }, null, 2) + '\n';
    writeFileSync(join(source, artifact + '.rom'), rom);
    writeFileSync(join(source, artifact + '.json'), text('REVISION'));
    roms[artifact] = rom;
    pins[artifact] = { revision, romSha256: sha(rom), manifestSha256: sha(text(revision)), save: {} };
    writeFileSync(join(root, 'profiles', artifact + '.json'), JSON.stringify({
      id: 'gen1-frlg', saveId: 'gen1-frlg-v3', saveSchema: schema.value, title: 'FireRed and LeafGreen', world: 'Kanto', adapter: 'emerald',
      artifact, handoff: artifact,
    }));
  }
  const pin = changes => writeFileSync(join(fixtures, 'builds.json'), JSON.stringify({ ...pins, ...changes }));
  pin();
  const git = (...args) => execFileSync('git', ['-C', top, '-c', 'user.name=Test', '-c', 'user.email=test@localhost', '-c', 'commit.gpgsign=false', ...args], { encoding: 'utf8', stdio: 'pipe' }).trim();
  git('init', '--quiet');
  const commit = () => {
    git('add', 'game', 'platform/profiles/pokefirered-host.json', 'platform/profiles/pokeemerald-host.json');
    git('commit', '--quiet', '--allow-empty', '-m', 'Change');
    return git('rev-parse', 'HEAD');
  };
  commit();
  const run = (script, artifact, ...args) => execFileSync(process.execPath, [resolve('scripts', script), ...args], {
    cwd: root, stdio: 'pipe', encoding: 'utf8',
    // A home of its own, because a Mac builds with the compiler in its home folder and not the one on the path.
    env: { ...process.env, HOME: top, PATH: bin + delimiter + process.env.PATH, CFLAGS: '-DLEAKED', ROM_PROFILE: 'profiles/' + artifact + '.json',
      WG_DIST: join(root, 'dist'), WG_WORLD_GEN: join(root, 'world.gen.json'), WG_PLAZA_GEN: join(root, 'plaza.gen.json') },
  });
  return { top, root, source, roms, pins, pin, run, commit, compiler, head: () => git('rev-parse', 'HEAD') };
}
const story = 'pokefirered-host';

test('a story cartridge is built from game/ at this commit, and packaged without a Plaza', t => {
  const { root, roms, pins, pin, run, commit, head } = storyCheckout(t);
  const first = head(), staged = join(root, '.runs/handoffs', first);
  const read = (dir, ext) => readFileSync(join(dir, story + '.' + ext));
  assert.throws(() => run('build.js', story), /Nothing is staged/);
  run('stage.js', story);
  assert.deepEqual(readdirSync(staged).sort(), ['gba', 'manifest.json', 'stage.json'].map(ext => story + '.' + ext));
  assert.equal(JSON.parse(read(staged, 'manifest.json')).revision, first);
  const record = JSON.parse(read(staged, 'stage.json'));
  assert.deepEqual([record.key.revision, record.key.target, record.key.flags], [first, 'firered', ['HOST=1', 'BUILD=firered']]);
  assert.equal(record.files[story + '.manifest.json'].sha256, sha(read(staged, 'manifest.json')));
  assert.equal(record.pin.sha256[story + '.manifest.json'], pins[story].manifestSha256);
  run('stage.js', story); // staged already

  run('build.js', story);
  const build = JSON.parse(readFileSync(join(root, 'dist/build.json')));
  assert.deepEqual(gunzipSync(readFileSync(join(root, 'dist/game.gz'))), roms[story]);
  assert.deepEqual([build.hash, build.revision], [sha(roms[story]), first]);
  assert.ok(build.code.startsWith(first));
  assert.deepEqual([build.title, build.world, build.saveSchema, build.trainers], ['FireRed and LeafGreen', 'Kanto', 7, []]);
  assert.ok(!('plaza' in build) && !('catalogHash' in build));
  assert.equal(readFileSync(join(root, 'plaza.gen.json'), 'utf8'), 'null\n');
  assert.equal(readFileSync(join(root, 'world.gen.json'), 'utf8'), '[]\n');
  // One build cannot hold a cartridge twice.
  assert.throws(() => run('build.js', story + '.json,profiles/' + story), /Two cartridges have the same id/);
  // Sheets belong to a catalog, and a catalog the pin names is never optional.
  pin({ [story]: { ...pins[story], assets: { 'trainer-0.png': sha('') } } });
  assert.throws(() => run('build.js', story), /Unmatched trainer sheets/);
  pin({ [story]: { ...pins[story], catalogSha256: sha('{}') } });
  assert.throws(() => run('build.js', story), /ENOENT.*catalog\.json/);
  pin();

  // A later commit never takes the stage of an earlier one, and its manifest differs only in the revision.
  const second = commit();
  assert.throws(() => run('build.js', story), /Nothing is staged/);
  run('stage.js', story);
  const next = join(root, '.runs/handoffs', second);
  assert.deepEqual(read(next, 'gba'), read(staged, 'gba'));
  assert.deepEqual(atRevision(read(next, 'manifest.json'), second, first), read(staged, 'manifest.json'));
});

test('the packaged site holds the font and passkey library notices, and packaging fails without the passkey one', t => {
  const { root, run } = storyCheckout(t);
  const passkeys = 'node_modules/@simplewebauthn/browser', modules = join(root, 'node_modules');
  const served = file => readFileSync(join(root, 'dist', file));
  run('stage.js', story);
  run('build.js', story);
  assert.deepEqual(served('passkeys.js'), readFileSync(passkeys + '/dist/bundle/index.umd.min.js'));
  assert.deepEqual(served('passkeys-license.txt'), readFileSync(passkeys + '/LICENSE.md'));
  assert.match(served('passkeys-license.txt').toString(), /^MIT License\s+Copyright \(c\)/);
  assert.deepEqual(served('space-grotesk-license.txt'), readFileSync('node_modules/@fontsource/space-grotesk/LICENSE'));

  // The same packages, but the passkey library has lost its notice.
  unlinkSync(modules);
  mkdirSync(join(root, passkeys), { recursive: true });
  for (const name of ['@fontsource', '@thenick775']) symlinkSync(resolve('node_modules', name), join(modules, name));
  symlinkSync(resolve(passkeys, 'dist'), join(root, passkeys, 'dist'));
  assert.throws(() => run('build.js', story), /ENOENT.*LICENSE\.md/);
});

test('staging refuses changed games, other compilers, missing targets and altered builds', t => {
  const { root, source, roms, pins, pin, run, commit, compiler, head } = storyCheckout(t);
  const stage = () => run('stage.js', story), rom = join(source, story + '.rom'), manifest = join(source, story + '.json');
  const text = readFileSync(manifest, 'utf8');
  compiler('13.2.1');
  assert.throws(stage, /need GCC 13\.3\.1, not 13\.2\.1/);
  compiler('13.3.1');
  assert.throws(() => run('stage.js', story, source), /Expected no argument/);
  // The Emerald stand-in makes a catalog that its pin doesn't name.
  assert.throws(() => run('stage.js', 'pokeemerald-host'), /The pin has no .*catalog\.json/);

  writeFileSync(rom, 'changed');
  assert.throws(stage, /game\/ has uncommitted changes/);
  commit();
  assert.throws(stage, /gba is not the pinned build/);
  writeFileSync(rom, roms[story]);
  writeFileSync(join(source, 'new.c'), '');
  assert.throws(stage, /game\/ has uncommitted changes/);
  writeFileSync(manifest, text.replace('"minor": 0', '"minor": 1'));
  commit();
  assert.throws(stage, /manifest\.json is not the pinned build/);
  writeFileSync(manifest, text);
  unlinkSync(rom);
  commit();
  assert.throws(stage, /make .*failed/);
  writeFileSync(rom, roms[story]);
  const last = commit();
  pin({ [story]: { ...pins[story], romSha256: sha('other') } });
  assert.throws(stage, /gba is not the pinned build/);
  pin();
  // The finished build of this commit is kept, and refused once a file of it changes.
  const builds = join(root, '.runs/game', last), [record] = readdirSync(builds).filter(name => name.endsWith('.json'));
  const built = join(builds, record.slice(0, -5), 'game', story + '.gba');
  writeFileSync(built, 'altered');
  assert.throws(stage, /Stale game build/);
  writeFileSync(built, roms[story]);
  stage();
  assert.equal(head(), last);
});

test('a Mac builds with the compiler in its home folder, and any other system with the one on the path', t => {
  const { top, run, compiler } = storyCheckout(t);
  const cached = join(top, 'Library/Caches/pokeinfinity/arm-gnu-toolchain-13.3.rel1-darwin-arm64-arm-none-eabi/bin');
  mkdirSync(cached, { recursive: true });
  const [used, ignored] = process.platform === 'darwin' ? [cached] : [undefined, cached];
  const stage = () => run('stage.js', story);
  compiler('13.2.1', used);
  compiler('13.3.1', ignored);
  assert.throws(stage, /need GCC 13\.3\.1, not 13\.2\.1/);
  // The other way round. The refusal comes first, because a staged game isn't built again.
  compiler('13.3.1', used);
  compiler('13.2.1', ignored);
  stage();
});

test('a World without a catalog lists its trainers and puts none on a map', { timeout: 60000 }, async t => {
  const { root, run } = storyCheckout(t);
  run('stage.js', 'pokefirered-host');
  run('build.js', 'pokefirered-host');
  const claim = { ...self, id: 'story-' + process.pid, checkout: process.cwd(), lane: 'story' };
  const port = await claimPorts(claim), origin = 'http://localhost:' + port;
  const config = join(root, 'wrangler.json');
  writeFileSync(config, JSON.stringify({
    name: 'story', main: resolve('server.js'), compatibility_date: '2026-09-01', compatibility_flags: ['nodejs_compat'],
    assets: { directory: join(root, 'dist'), binding: 'ASSETS', run_worker_first: ['/world', '/api/*'] },
    durable_objects: { bindings: [{ name: 'WORLD', class_name: 'World' }] },
    migrations: [{ tag: 'v1', new_sqlite_classes: ['World'] }],
    alias: { './dist/build.json': join(root, 'dist/build.json'), './npc/world.gen.json': join(root, 'world.gen.json'), './npc/plaza.gen.json': join(root, 'plaza.gen.json') },
  }));
  let log = '';
  const worker = spawn(process.execPath, [resolve('node_modules/wrangler/bin/wrangler.js'), 'dev', '--config', config, '--port', String(port),
    '--inspector-port', String(port + 1), '--persist-to', join(root, 'state'), '--show-interactive-dev-session=false'],
  { stdio: ['ignore', 'pipe', 'pipe'] });
  for (const stream of [worker.stdout, worker.stderr]) stream.on('data', chunk => { log += chunk; });
  const sockets = [];
  try {
    let build;
    while (!(build = await fetch(origin + '/build.json').then(r => r.ok && r.json(), () => null))) {
      assert.equal(worker.exitCode, null, log);
      await sleep(200);
    }
    const enter = async name => {
      const socket = new WebSocket(origin.replace('http', 'ws') + '/world', { origin }), events = [];
      sockets.push(socket);
      socket.on('message', data => events.push(JSON.parse(data)));
      await once(socket, 'open');
      const send = data => socket.send(JSON.stringify(data));
      const next = async find => {
        for (;;) {
          const at = events.findIndex(find);
          if (at >= 0) return events.splice(0, at + 1).at(-1);
          assert.equal(socket.readyState, 1, log);
          await sleep(20);
        }
      };
      send({ type: 'join', protocol: WORLD_PROTOCOL, hash: build.hash, code: build.code, name });
      return { send, next, hello: await next(e => e.type === 'hello') };
    };
    const red = await enter('Red'), leaf = await enter('Leaf');
    assert.deepEqual(leaf.hello.players.map(p => [p.name, p.npc, p.mode]), [['Red', false, 0], ['Leaf', false, 0]]);
    // What FIELD_VIEW gives in the field, then in a battle, which others may still watch.
    red.send({ type: 'state', mode: 1, ready: true, x: 5, y: 4, map: 1, gender: 0, facing: 1, place: 'Pallet Town' });
    const { player } = await leaf.next(e => e.type === 'player' && e.player.name === 'Red');
    assert.equal(player.mode, 0);
    assert.ok(['map', 'x', 'y', 'place'].every(key => !(key in player)));
    leaf.send({ type: 'invite', id: red.hello.id, mode: 'duel' });
    assert.equal((await leaf.next(e => e.type === 'invite_result')).result, 'place');
    red.send({ type: 'state', mode: 2 });
    assert.equal((await leaf.next(e => e.type === 'player' && e.player.name === 'Red')).player.mode, 2);
  } finally {
    for (const socket of sockets) socket.terminate();
    if (worker.exitCode === null) {
      worker.kill();
      await once(worker, 'exit');
    }
    releasePorts(claim.id);
  }
});

test('E04 adds read-only exhibition fields without treating E03 reserved bytes as a match', async () => {
  for (const mask of [75, 203]) {
    const { manifest, rom, ram } = sample(mask);
    const box = (await verifyHost(manifest, rom, revision)).bind(ram);
    box.enable();
    const at = start + 448;
    ram[at] = ram[start + 576] = 2;
    ram.set([2, 3, 0, 3, 0x78, 0x56, 0x34, 0x12, 3], at + 16);
    const before = ram.slice();
    const state = box.read().session;
    if (mask === 203) {
      assert.deepEqual([state.exhibition, state.mode, state.localSide, state.stagedMask, state.matchId, state.opponentCount],
        [2, 3, 0, 3, 0x12345678, 3]);
    } else assert.ok(!('exhibition' in state) && !('matchId' in state));
    assert.deepEqual(ram, before);
  }
  const { manifest, rom } = sample(256);
  await assert.rejects(verifyHost(manifest, rom, revision), /capabilities/);
});

// Sync 04: the staged E04 session rows. Only the replies tell a finished or
// aborted match from a check-in that never started one.
test('E04 session rows decode with caps 203, staging included, and E03 rows stay unchanged', async () => {
  const dir = new URL('e04/', fixtureDir);
  const index = JSON.parse(readFileSync(new URL('fixtures.json', dir)));
  const row = file => {
    const bytes = readFileSync(new URL(file, dir));
    const { bytes: size, sha256 } = index.digests[file];
    assert.deepEqual({ bytes: bytes.length, sha256: sha(bytes) }, { bytes: size, sha256 }, file);
    return bytes;
  };
  const header = Buffer.from(fixture('header.bin'));
  header[12] = 203;
  assert.deepEqual(row('header.bin'), header);
  const { manifest, rom, ram } = sample(203);
  const box = (await verifyHost(manifest, rom, revision)).bind(ram);
  box.enable();
  ram[start + 576] = 2;
  const read = bytes => {
    ram.set(bytes, start + 448);
    return box.read().session;
  };
  assert.equal(hostLink(box), undefined);
  const zero = { exhibition: 0, mode: 0, localSide: 0, stagedMask: 0, matchId: 0, opponentCount: 0 };
  for (const expected of [...index.snapshots.session, ...index.match.session, ...index.match.guest.session]) {
    const bytes = row(expected.file);
    const state = read(bytes);
    for (const [key, value] of Object.entries({ ...zero, ...expected }))
      if (key in state) assert.equal(state[key], value, expected.file + ' ' + key);
    assert.deepEqual([state.mapGroup, state.mapNum], [1, 5]);
    // Bytes 16-24 are zero unless a lineup is staged (1) or a match is active (2).
    if (!state.exhibition) assert.ok(!bytes.subarray(16, 25).some(Boolean), expected.file);
    if (state.exhibition === 1) assert.deepEqual([state.mode, state.matchId, state.opponentCount], [0, 0, 0]);
    assert.ok(!bytes.subarray(25).some(Boolean), expected.file);
  }
  const staged = read(row('match_staged.bin'));
  assert.deepEqual([staged.exhibition, staged.stagedMask, staged.matchId], [1, 3, 0]);
  const active = read(row('match_start.bin'));
  assert.deepEqual([active.exhibition, active.mode, active.matchId, active.partyCount, active.opponentCount], [2, 3, 1, 3, 3]);
  // Nova's own ROM after START {3, duel, localSide 1}.
  const guest = read(row('match_guest_start.bin'));
  assert.deepEqual([guest.exhibition, guest.mode, guest.localSide, guest.matchId, guest.opponentCount], [2, 1, 1, 3, 3]);
  assert.deepEqual(row('match_guest_staged.bin'), row('match_staged.bin'));
  assert.deepEqual(row('match_guest_finish.bin'), row('match_finish.bin'));
  const ended = row('match_finish.bin');
  for (const file of ['match_abort.bin', 'match_ready.bin', 'session_start.bin']) assert.deepEqual(row(file), ended, file);
  assert.notDeepEqual(row('session_finish.bin'), ended);
  // Reset recovery: the court row keeps six rentals, the lobby row returns the originals.
  const resume = read(row('session_abort_resume.bin')), back = read(row('session_abort_return.bin'));
  assert.deepEqual([resume.plazaActive, resume.partyCount, resume.checkInCount, resume.staged, resume.x, resume.y], [1, 6, 2, 0, 15, 16]);
  assert.deepEqual([back.plazaActive, back.partyCount, back.checkInCount, back.staged, back.x, back.y], [0, 2, 0, 0, 15, 19]);
  // A caps-75 host never reads the staging bytes.
  const old = sample(75);
  const legacy = (await verifyHost(old.manifest, old.rom, revision)).bind(old.ram);
  legacy.enable();
  old.ram[start + 576] = 2;
  old.ram.set(row('match_staged.bin'), start + 448);
  assert.ok(!('exhibition' in legacy.read().session));
});

// Exercise the client over actual mailbox bytes. Use the E04 rematch and
// frozen R05 replies, changing only the sequence when replay order differs.

const e04 = name => readFileSync(new URL('e04/' + name + '.bin', fixtureDir));
const r05 = name => readFileSync(new URL('round05/r05_' + name + '.bin', fixtureDir));
async function replay() {
  const { manifest, rom, ram } = sample(219);
  const box = (await verifyHost(manifest, rom, revision)).bind(ram);
  const link = hostLink(box);
  const buf = Buffer.from(ram.buffer, start, 768);
  const cmd = buf.subarray(32, 288), reply = buf.subarray(288, 448);
  buf[576] = 2;
  // The rows were recorded in a duel (mode 1). A match is mode 3.
  const session = name => { buf.set(r05('session_' + name), 448); buf[448 + 17] = 3; };
  buf.set(e04('match_ready'), 448);
  cmd.writeUInt32LE(23);
  reply.writeUInt32LE(23);
  const rival = [...e04('cmd_lineup_nova_rematch').subarray(16, 184), 187, 255, ...Array(10).fill(0)];
  const offers = [[], []];
  let time = 0;
  const client = matchClient({ link, match: 'world', matchId: 2, rival, now: () => time,
    onPrompt: (seat, p) => offers[seat].push(p) });
  const tick = (ms = 1) => client.tick(time += ms);
  function answer(name, input = r05, edit = () => {}) {
    const seq = cmd.readUInt32LE();
    const expected = input('cmd_' + name), value = input('reply_' + name);
    edit(expected, value);
    expected.writeUInt32LE(seq);
    value.writeUInt32LE(seq);
    assert.deepEqual(cmd, expected, name);
    reply.set(value);
    tick();
  }
  tick();
  assert.throws(() => box.send('match', { matchId: 2, mode: 3, localSide: 0, rival }), /pending/);
  assert.equal(cmd.readUInt16LE(4), 0x29);
  assert.deepEqual([...cmd.subarray(8, 196)], [2, 0, 0, 0, 3, 0, 0, 0, ...rival]);
  reply.fill(0);
  reply.writeUInt32LE(cmd.readUInt32LE());
  reply.writeUInt16LE(0x29, 4);
  reply.writeUInt16LE(8, 8);
  reply.set([2, 0, 0, 0, 3, 0], 12);
  buf.set(e04('match_duel'), 448);
  buf[448 + 17] = 3;
  tick();
  assert.equal(client.phase, 'battle');
  const choose = (seat, i) => {
    const p = client.prompt(seat);
    assert.ok(p, JSON.stringify(client.done));
    const d = decision(p, p.options[i]);
    assert.equal(client.choose(seat, d), '');
    assert.ok(client.choose(seat, d));
    return d;
  };
  return { link, buf, cmd, reply, tick, session, answer, offers, client, choose };
}

test('D05 replay: lost ACTION, duplicate, delayed LEGAL, pivot, stale choice, Mega and verified FINISH', async () => {
  const { client, tick, session, answer, offers, choose, cmd, reply, buf, link } = await replay();
  session('turn1');
  tick();
  tick(1000);
  assert.equal(client.prompt(0), null);
  answer('legal_turn1_seat0');
  const previous = Buffer.from(reply);
  tick();
  assert.equal(client.prompt(1), null);
  answer('legal_turn1_seat1');
  const guest = offers[1][0];
  assert.deepEqual(Object.keys(guest).sort(), ['deadline', 'kind', 'match', 'options', 'request', 'seat', 'turn']);
  assert.ok(guest.options.every(o => Object.keys(o).sort().join() === 'arg,label,type'));
  const d = decision(guest, guest.options[3]);
  for (const bad of [{ match: 'old' }, { seat: 0 }, { request: 1 }, { arg: 8 }, { target: 1 }])
    assert.ok(client.choose(1, { ...d, ...bad }));
  const move = choose(0, 2);
  choose(1, 3);
  tick();
  const take = link.take;
  link.take = () => undefined;
  answer('action_uturn');
  const first = cmd.readUInt32LE();
  buf.writeUInt32LE(1, 448 + 44);
  tick(1501);
  assert.equal(cmd.readUInt32LE(), first + 1);
  link.take = take;
  reply.set(previous); // Late reply to a different sequence.
  tick();
  answer('action_uturn_duplicate');
  assert.ok(client.choose(0, move));
  answer('action_aqua_jet');
  session('after_uturn');
  tick();
  answer('legal_replace_seat0');
  assert.equal(client.prompt(0).kind, 'replacement');
  assert.ok(client.choose(0, move));
  assert.deepEqual(client.prompt(0).options.map(o => o.type), [4, 4]);
  choose(0, 0);
  tick();
  answer('action_switch_lopunny');
  session('turn2_mega');
  tick();
  answer('legal_turn2_mega_seat0');
  choose(0, 6);
  // No second-seat turn 2 LEGAL in the examples. Reuse its turn 1
  // choices under the open request 5 with turn 2.
  answer('legal_turn1_seat1', r05, (c, r) => {
    c.writeUInt32LE(5, 12); r.writeUInt32LE(5, 16); r.writeUInt16LE(2, 24);
  });
  session('outcome');
  answer('action_mega_close_combat');
  answer('finish_match');
  assert.deepEqual(client.done, { outcome: 1, endReason: 1, ranked: true });
  assert.deepEqual(client.trace.filter(e => e.command === 'ACTION').map(e => [e.requestId, e.status]),
    [[1, 5], [2, 0], [3, 0], [4, 0]]);
  assert.equal(offers[1].some(p => p && p.seat !== 1), false);
});

test('D05 Z, voluntary switch and Struggle send the selected LEGAL entry, trapped offers no switch', async () => {
  for (const [name, seat, index, type, arg] of [['turn1_z', 1, 5, 3, 3], ['turn1', 0, 4, 4, 1], ['struggle', 0, 0, 5, 0], ['trapped', 0, 1, 1, 1]]) {
    const { session, tick, answer, choose, cmd, client } = await replay();
    session(name);
    tick();
    if (name.startsWith('turn1')) {
      answer('legal_turn1_seat0');
      answer('legal_' + name + '_seat1');
    } else answer('legal_' + name + '_seat0');
    if (name === 'trapped') assert.ok(client.prompt(0).options.every(o => o.type !== 4));
    if (type === 5) tick(60000);
    else { choose(seat, index); tick(); }
    assert.equal(cmd.readUInt16LE(4), 0x31);
    assert.deepEqual([...cmd.subarray(16, 20)], [seat, type, arg, 0]);
  }
});

test('D05 guest and NPC see only their own prompt and forfeit only after World expiry', async () => {
  const { session, tick, answer, client, cmd } = await replay();
  session('turn2_mega');
  client.absent(1);
  tick();
  answer('legal_turn2_mega_seat0');
  assert.equal(cmd[17], 6);
  session('outcome_forfeit');
  answer('action_forfeit');
  answer('finish_match');
  assert.equal(client.done.endReason, 2);
  const v = createView();
  received(v, { type: 'match', id: 'world', host: false, mode: 'arena' });
  const show = prompt => received(v, { type: 'peer', match: 'world', payload: { prompt } });
  const prompt = client.trace[0];
  show({ match: 'world', seat: 0, options: [prompt] });
  assert.equal(v.prompt, null);
  const option = { type: 3, arg: 1, label: 'Z-Move 2' };
  show({ match: 'world', seat: 1, request: 5, records: [prompt], options: [{ ...option, hidden: 1 }] });
  assert.deepEqual(v.prompt, { match: 'world', seat: 1, request: 5, options: [option] });
});

test('D05 rejects mismatched replies and never scores an unacknowledged FINISH', async () => {
  const a = await replay();
  a.session('turn1');
  a.tick();
  a.answer('legal_turn1_seat0', r05, (_, r) => r[20] = 1);
  assert.equal(a.client.done.ranked, false);
  const b = await replay();
  b.session('outcome');
  b.tick();
  b.link.take = () => undefined;
  b.answer('finish_match');
  b.tick(1600);
  b.link.take = () => ({ seq: b.cmd.readUInt32LE(), status: 3 });
  b.tick();
  assert.equal(b.client.done.ranked, false);
});

test('D05 reconnect pauses deadlines, reoffers only unanswered prompts and respects a refusal', async () => {
  const { session, tick, answer, client, choose, cmd } = await replay();
  session('turn1');
  tick();
  answer('legal_turn1_seat0');
  answer('legal_turn1_seat1');
  const before = client.prompt(0);
  client.pause();
  tick(59999);
  assert.ok(client.choose(0, decision(before, before.options[0])));
  client.resume();
  assert.equal(client.prompt(0).deadline, before.deadline + 59999);
  choose(1, 3);
  tick();
  assert.equal(cmd[16], 1);
  answer('action_aqua_jet', r05, (_, r) => { r.fill(0, 6); r[6] = 4; });
  assert.equal(client.prompt(1).request, 2);
  choose(1, 3);
  tick();
  answer('action_aqua_jet');
  assert.equal(client.prompt(1), null);
});

test('D05 cancellation after the recorded outcome uses ABORT and reports no result', async () => {
  const { session, tick, answer, client } = await replay();
  session('outcome_forfeit');
  client.stop('cancelled');
  tick();
  answer('abort_no_contest');
  assert.deepEqual(client.done, { outcome: null, ranked: false, reason: 'cancelled' });
});

// Field examples from Expansion c79a99608d. The command and reply headers
// are reconstructed from f05 RAW. Only the sequence changes in this replay.
const fieldLead = Buffer.from('0300000000000000020137002100bd002d001400320000000000000302040000', 'hex');
const fieldStart = Buffer.from('050000000100010034120000ffffff3f05012c002100500100001200460000000000000dc8c9d0bbffffffff', 'hex');
const remote = { look: 1, lead: [...fieldStart.subarray(8, 36)], name: [200, 201, 208, 187, 255] };

async function fieldBox(caps = 219) {
  const { manifest, rom, ram } = sample(caps);
  const box = (await verifyHost(manifest, rom, revision)).bind(ram);
  const bytes = Buffer.from(ram.buffer, start, 768);
  const command = bytes.subarray(32, 288), reply = bytes.subarray(288, 448), session = bytes.subarray(448, 576);
  bytes[576] = 2;
  session[0] = 2;
  box.enable();
  function answer(id, payload, status = 0) {
    reply.fill(0);
    reply.writeUInt32LE(command.readUInt32LE());
    reply.writeUInt16LE(id, 4);
    reply.writeUInt16LE(status, 6);
    reply.writeUInt16LE(payload.length, 8);
    reply.set(payload, 12);
  }
  return { box, command, session, answer };
}

test('battles to act out are packed by slot, and a match names its spot', () => {
  const show = Array.from({ length: 40 }, (_, i) => i);
  const bytes = battlesPayload({ mapGroup: 1, mapNum: 5, battles: [null, { id: 7, spot: 2, show }] });
  assert.equal(bytes.length, 172);
  assert.deepEqual([...bytes.subarray(0, 46)], [1, 5, ...Array(44).fill(0)]);
  assert.deepEqual([...bytes.subarray(46, 88)], [7, 2, ...show]);
  assert.ok(!bytes.subarray(88).some(Boolean));
  for (const bad of [{ id: 0 }, { spot: 4 }, { show: show.slice(1) }, { show: show.with(3, 256) }])
    assert.equal(battlesPayload({ battles: [{ id: 7, spot: 2, show, ...bad }] }), undefined);
  assert.equal(battlesPayload({ battles: [{ id: 7, spot: 2, show }, { id: 8, spot: 2, show }] }), undefined);
  const rival = [...Array(168).fill(0), 0xbb, ...Array(9).fill(0xff), 0, 0];
  for (const [spot, byte] of [[undefined, 0], [0, 1], [3, 4]])
    assert.equal(matchPayload({ matchId: 1, mode: 3, localSide: 0, spot, rival })[7], byte);
  assert.equal(matchPayload({ matchId: 1, mode: 3, localSide: 0, spot: 4, rival }), undefined);
});

test('field lead and duel use native record bytes and require both capabilities', async () => {
  const { box, command, session, answer } = await fieldBox();
  const seq = box.send('fieldLead');
  assert.equal(command.readUInt16LE(4), 0x24);
  assert.ok(!command.subarray(6).some(Boolean));
  answer(0x24, fieldLead);
  const exported = box.take(seq);
  assert.deepEqual(exported.lead, [...fieldLead.subarray(0, 28)]);
  assert.equal(exported.slot, 2);
  assert.equal(exported.partyCount, 4);
  const start = box.send('fieldStart', { ...remote, mode: 1, matchId: 5, localSide: 0 });
  assert.equal(command.readUInt16LE(4), 0x25);
  assert.equal(command.readUInt16LE(6), 44);
  assert.deepEqual(command.subarray(8, 52), fieldStart);
  assert.ok(!command.subarray(52).some(Boolean));
  answer(0x25, Buffer.from('05000000010002000201050100000000', 'hex'));
  assert.deepEqual(box.take(start), { seq: start, id: 37, status: 0, matchId: 5, mode: 1, localSide: 0,
    slot: 2, pair: 0, species: [258, 261], cpu: [0, 0] });
  session[64] = 1;
  session[65] = 3;
  assert.equal(box.read().session.seatsAlive, 3);
  session[65] = 4;
  assert.throws(() => box.read(), /field session/);
  const old = await fieldBox(203);
  assert.throws(() => old.box.send('fieldLead'), /capability/);
  assert.throws(() => old.box.send('fieldStart', {}), /capability/);
});

test('bad leads, names and field starts cannot publish a command', async () => {
  const { box, command, answer } = await fieldBox();
  const fields = { ...remote, mode: 2, matchId: 6, localSide: 1 };
  const bad = [{ mode: 3 }, { localSide: 2 }, { matchId: 0 }, { look: 256 }, { lead: [] },
    ...[[], [255], [200], [200, 255, 0], [1, 255], [239, 255], [252, 255], [254, 255], Array(9).fill(200)].map(name => ({ name }))];
  for (const patch of [{ 7: 64 }, { 8: 0, 9: 0 }, { 10: 0 }, { 12: 44 }, { 12: 0 },
    { 18: 101 }, { 19: 3 }, { 21: 253 }, { 21: 200, 22: 200, 23: 111 }, { 27: 25 }])
    bad.push({ lead: Object.assign([...remote.lead], patch) });
  for (const patch of bad) assert.equal(box.send('fieldStart', { ...fields, ...patch }), undefined);
  assert.ok(!command.some(Boolean));
  const seq = box.send('fieldLead');
  answer(0x24, fieldLead.with(28, 4));
  assert.throws(() => box.take(seq), /field lead/);
  answer(0x24, [], 3);
  assert.equal(box.take(seq).status, 3);
});

test('co-op prompts only a surviving ally and omits private data from the client trace', async () => {
  const { box, command, session, answer } = await fieldBox();
  const client = matchClient({ match: 'field', matchId: 8, field: { ...remote, mode: 2 }, link: hostLink(box) });
  client.tick();
  assert.equal(command.readUInt16LE(4), 0x25);
  session.set([2, 2, 0, 0, 8, 0, 0, 0, 2], 16);
  session.set([1, 2], 64);
  answer(0x25, Buffer.from('08000000020002020201050135010501', 'hex'));
  client.tick();
  assert.equal(client.phase, 'battle');
  assert.ok(!('lead' in client.trace[0] || 'name' in client.trace[0]));
  session[14] = 1;
  session.set([5, 0, 0, 0, 1, 1, 0, 1], 36);
  client.tick();
  assert.equal(command.readUInt16LE(4), 0x30);
  answer(0x30, Buffer.from('0800000005000000010101000300010001000000', 'hex'));
  client.tick();
  assert.equal(client.prompt(0), null);
  const p = client.prompt(1);
  assert.equal(p.request, 5);
  const choice = decision(p, p.options[0]);
  assert.ok(client.choose(0, choice));
  assert.ok(client.choose(1, { ...choice, target: 1 }));
  assert.equal(client.choose(1, choice), '');
  client.tick();
  assert.equal(command.readUInt16LE(4), 0x31);
  assert.deepEqual([...command.subarray(16, 20)], [1, 1, 0, 0]);
  answer(0x31, command.subarray(8, 20));
  client.tick();
  session.fill(0, 36, 44);
  session.set([6, 0, 0, 0, 1, 1, 0, 0], 28);
  client.tick();
  assert.match(client.done.error, /fainted/);
});

// Round 06 synthetic examples. The real E05 ROM has no pacing capability.
async function pacingBox(caps = 223) {
  const { manifest, rom, ram } = sample(caps);
  const box = (await verifyHost(manifest, rom, revision)).bind(ram);
  const memory = Buffer.from(ram.buffer, start, 768);
  box.enable();
  return { box, client: adapter({}, box), memory, pacing: memory.subarray(640, 704), control: memory.subarray(704) };
}

test('pacing P1–P5 agree with the frozen examples and write only the control region', async () => {
  const spec = readFileSync(new URL('round06/pacing-examples.txt', fixtureDir));
  assert.equal(sha(spec), '2e6a191c07cb72e29849815a84e77dadb5ceaac0a1dbf7626ea9f66ef6f82c1b');
  const rows = spec.toString().match(/^P[1-5] .+$/gm).map(line => Buffer.from(line.slice(3).replaceAll(' ', ''), 'hex'));
  const { client, memory, pacing, control } = await pacingBox();
  assert.equal(client.pace(), undefined);
  const states = rows.map((row, i) => {
    const before = Buffer.from(memory);
    if (i === 1 || i === 2) {
      assert.ok(client.setSpeed(4));
      assert.deepEqual(control.subarray(0, 8), row.subarray(0, 8));
      assert.ok(!control.subarray(8).some(Boolean));
      assert.deepEqual(memory.subarray(0, 704), before.subarray(0, 704));
    }
    row.copy(pacing, 0, 8);
    const expected = Buffer.from(pacing);
    const state = client.pace();
    assert.deepEqual(pacing, expected);
    return state;
  });
  assert.deepEqual(states.map(s => [s.ack, s.requested, s.applied, s.reason]), [
    [0, 0, 1, 1], [1, 4, 4, 0], [1, 4, 4, 0], [2, 3, 1, 2], [3, 2, 1, 3],
  ]);
  const [, a, b] = states;
  assert.equal(b.passes - a.passes, 10);
  assert.equal((b.steps - a.steps) / (b.vblanks - a.vblanks), 4);
});

test('pacing P6–P9 keep the selection through shared battles, wrap and reset', async () => {
  const { box, client, memory, pacing, control } = await pacingBox();
  control.writeUInt32LE(3);
  assert.equal(box.requestSpeed(8), 4);
  pacing.set([2, 0, 0, 0, 4, 0, 0, 0, 8, 1, 4]);
  pacing.writeUInt32LE(0xffffffff, 12);
  const limited = client.pace();
  assert.equal(limited.applied, 1);
  assert.equal(limited.requested, 8);
  assert.equal(box.requestSpeed(8), 4);
  control[4] = 2;
  assert.equal(client.pace().requested, 8);
  pacing.writeUInt32LE(0, 12);
  pacing.writeUInt32LE(0, 0);
  pacing.set([8, 0], 9);
  assert.equal(client.pace().applied, 8);
  assert.equal((client.pace().passes - limited.passes) >>> 0, 1);
  pacing[0] = 3;
  assert.equal(client.pace(), undefined);
  memory.fill(0, 24, 32);
  memory.fill(0, 640);
  assert.equal(client.pace(), undefined);
  assert.ok(client.setSpeed(8));
  assert.equal(memory.readUInt32LE(24), 223);
  assert.equal(control.readUInt32LE(), 5);
  assert.equal(control[4], 8);
  pacing.writeUInt32LE(6, 4);
  control.writeUInt32LE(2);
  assert.equal(box.requestSpeed(8), 7);
});

test('unsupported or malformed pacing never falls through to legacy RAM', async () => {
  const old = await pacingBox(219);
  const before = Buffer.from(old.memory);
  assert.equal(old.client.setSpeed(4), false);
  assert.equal(old.client.pace(), undefined);
  assert.deepEqual(old.memory, before);
  const { box, pacing, control } = await pacingBox();
  for (const n of [0, 3, 16, NaN, '4']) assert.equal(box.requestSpeed(n), undefined);
  assert.ok(!control.some(Boolean));
  control.writeUInt32LE(0xffffffff);
  assert.equal(box.requestSpeed(2), 1);
  pacing.set([2, 0, 0, 0, 1, 0, 0, 0, 2, 1, 5]);
  assert.equal(box.pace().reason, 5);
  pacing[10] = 6;
  assert.equal(box.pace().reason, 6);
  pacing[10] = 7;
  assert.equal(box.pace().reason, 7);
  for (const [index, value] of [[10, 8], [9, 3], [11, 1], [63, 1], [4, 0]]) {
    const saved = pacing[index];
    pacing[index] = value;
    assert.equal(box.pace(), undefined);
    pacing[index] = saved;
  }
});

test('E06 native P1–P9 replay through the browser adapter matches the agreement', async () => {
  const native = readFileSync(new URL('round06/native.txt', fixtureDir));
  const pins = JSON.parse(readFileSync(new URL('builds.json', fixtureDir)));
  assert.equal(sha(native), pins.E06.pacingSha256);
  const spec = readFileSync(new URL('round06/pacing-examples.txt', fixtureDir), 'utf8');
  const agreed = spec.match(/^P[1-5] .+$/gm).map(line => line.slice(3).replaceAll(' ', ''));
  const { client, pacing, control } = await pacingBox();
  const samples = native.toString().trim().split('\n').map((line, i) => {
    const [, tag, c, p] = line.match(/^e06 (P\d(?: [\w-]+)?) control=([a-f0-9]{16}) pacing=([a-f0-9]{48})$/);
    if (i < 5) assert.equal(c + p, agreed[i], tag);
    control.set(Buffer.from(c, 'hex'));
    pacing.set(Buffer.from(p, 'hex'));
    const { ack, requested, applied, reason, passes, steps } = client.pace();
    return [tag, ack, requested, applied, reason, passes, steps];
  });
  assert.deepEqual(samples.slice(5), [
    ['P6 duel', 4, 8, 1, 4, 315, 355],
    ['P6 outcome', 4, 8, 8, 0, 319, 366],
    ['P7', 4, 8, 8, 0, 320, 374],
    ['P8', 4, 8, 8, 0, 0, 4],
    ['P9 re-enabled', 0, 0, 1, 1, 2, 2],
    ['P9 fresh', 1, 2, 2, 0, 3, 3],
  ]);
});

test('pacing re-enable remembers the last sequence but requires a fresh selection', async () => {
  const { box, pacing, control } = await pacingBox();
  assert.equal(box.requestSpeed(4), 1);
  pacing.set([2, 0, 0, 0, 1, 0, 0, 0, 0, 1, 1]);
  assert.equal(box.pace().ack, 1);
  assert.equal(box.pace().reason, 1);
  assert.equal(box.requestSpeed(4), 2);
  assert.equal(control.readUInt32LE(), 2);
  assert.equal(box.requestSpeed(4), 2);
  pacing[8] = 4;
  assert.equal(box.pace(), undefined);
});

test('MATCH carries the rival look and refuses one the game does not have', async () => {
  const { box, command } = await fieldBox(255);
  const rival = [...e04('cmd_lineup_nova_rematch').subarray(16, 184), 187, 255, ...Array(10).fill(0)];
  matchClient({ match: 'court', matchId: 2, rival, look: 7, link: hostLink(box) }).tick();
  assert.equal(command.readUInt16LE(4), 0x29);
  assert.deepEqual([...command.subarray(8, 16)], [2, 0, 0, 0, 3, 0, 7, 0]);
  const other = (await fieldBox(255)).box;
  assert.equal(other.send('match', { matchId: 1, localSide: 0, mode: 3, look: 8, rival }), undefined);
});

test('D07 serializes X1–X9 against the signed platform agreement and reads the X5 close', async () => {
  const native = readFileSync(new URL('round07/protocol.txt', fixtureDir));
  assert.equal(sha(native), '24a4a940843a9853c38dbb82a3c79533c8174648cfd939ab875db3e4c91c7061');
  const transcript = native.toString().split('\n');
  const bytes = prefix => Buffer.from(transcript.find(row => row.startsWith(prefix)).slice(prefix.length), 'hex');
  const spec = readFileSync(new URL('round06/platform-examples.txt', fixtureDir));
  assert.equal(sha(spec), 'b65db2ac87b91d3c6e21d89a5f9734d48f1a22ee33c87bb740768d15801aafd8');
  const rows = spec.toString().split('\n');
  function example(n, index = 0) {
    const line = rows.find(line => line.startsWith('- X' + n + (n === 3 ? ',' : ' ')));
    const hex = line.split('`')[1 + index * 2];
    return Buffer.from(hex.replaceAll(' ', ''), 'hex');
  }
  const { box, command, session, answer } = await fieldBox(255);
  const passkey = 'Waiting for your passkey...';
  const prompt = 'Type the code from your other\ndevice: ····-';
  const cases = [
    // id, action, step, state, kind, flags, display
    [1, 1, 0, 1, dialog.done, 0, ''],
    [2, 2, 0, 1, dialog.wait, 0, passkey],
    [2, 2, 1, 3, dialog.wait, 0, passkey],
    [2, 2, 1, 3, dialog.confirm, 1, 'This trainer has no key and will\fbe lost. Switch anyway?'],
    [2, 2, 3, 1, dialog.done, 2, ''],
    [3, 3, 0, 1, dialog.input, 0, prompt + '····'],
    [3, 3, 1, 2, dialog.input, 0, prompt + '·'],
    [4, 3, 1, 3, dialog.message, 0, 'Your code: 4F7K-92QX\nIt works for 5 minutes.'],
    [5, 4, 0, 1, dialog.done, 4, ''],
  ];
  for (const [i, [id, action, step, state, kind, flags, display]] of cases.entries()) {
    const n = i + 1;
    session.set([3, 0, 0, 0, id, 0, 0, 0, action, step, state, Number(n === 5)], 68);
    const { exchange } = box.read().session;
    const seq = box.send('platformReply', { exchange, kind, flags, text: menuText(display) });
    assert.equal(seq, n);
    assert.equal(command.readUInt16LE(4), menuCommands.platformReply);
    const expected = example(n === 3 ? 2 : n);
    if (n === 3) expected[8] = 1;
    assert.equal(command.readUInt16LE(6), expected.length);
    assert(command.subarray(8, 8 + expected.length).equals(expected), 'X' + n);
    assert(!command.subarray(8 + expected.length).some(Boolean));
    const key = 'e07 X' + n;
    assert(bytes(key + ' status=0 payload=').equals(expected), key);
    const reply = bytes(key + ' reply=');
    if (n === 5) assert.deepEqual(reply, example(5, 1));
    answer(0x41, reply);
    const next = [4, 3, 3, 2, 5, 2, 2, 2, 4][i];
    const expectedStep = step + Number(n !== 3 && n !== 7);
    assert.deepEqual(box.take(seq), { seq, id: 0x41, status: 0, generation: 3, exchangeId: id, step: expectedStep, state: next });
    session.set(bytes(key + ' session68='), 68);
    assert.deepEqual(box.exchange(), { ...exchange, step: expectedStep, state: next });
  }
  for (const [label, saveStatus, otId, trainerIdPending] of [['empty', 0, 0, 0], ['saved', 1, 0x12345678, 1]]) {
    const seq = box.send('identity');
    answer(0x43, bytes('e07 IDENTITY ' + label + ' reply='));
    const identity = box.take(seq);
    assert.deepEqual([identity.saveStatus, identity.otId, identity.trainerIdPending], [saveStatus, otId, trainerIdPending]);
  }
  session.set(bytes('e07 WAIT+B late ok session68='), 68);
  assert.equal(box.exchange().answer, 2);
  assert(transcript.includes('e07 WAIT+B late ok status=3 payload=030000000200000002050002ff'));
  const cancel = box.send('platformReply', { exchange: box.exchange(), kind: dialog.done, result: 1, text: menuText('') });
  assert(command.subarray(8, 21).equals(bytes('e07 WAIT+B canceled status=0 payload=')));
  answer(0x41, bytes('e07 WAIT+B canceled reply='));
  assert.equal(box.take(cancel).state, 4);
  assert.deepEqual(transcript.filter(line => line.startsWith('e07 state row')).map(line => line.split(': ')[1]),
    ['SSSSDDD', '33333DD', '33333DD', '33R33DD', 'SSSRDDD', '333R3DD', '5555555', '3333333']);
});

test('D07 gates menu commands, checks echoes and keeps trainer IDs unsigned', async () => {
  const old = await fieldBox(223);
  assert.equal(old.box.supportsMenu, false);
  assert.equal(old.box.exchange(), undefined);
  old.session.fill(255, 68, 80);
  assert.equal(old.box.read().session.exchange, undefined);
  assert.throws(() => old.box.send('identity'), /capability/);
  const { box, command, answer } = await fieldBox(255);
  assert.equal(box.supportsMenu, true);
  for (const [generation, actions] of [[0, 31], [1, 32], [1, 30], [1, 0x101]]) {
    assert.equal(box.send('offer', { generation, actions }), undefined);
  }
  let seq = box.send('offer', { generation: 3, actions: 31 });
  assert.equal(command.subarray(8, 16).toString('hex'), '030000001f000000');
  assert.throws(() => box.send('identity'), /pending command/);
  answer(0x40, [2, 0, 0, 0, 31, 0, 0, 0]);
  assert.throws(() => box.take(seq), /menu echo/);
  answer(0x40, command.subarray(8, 16));
  assert.deepEqual(box.take(seq), { seq, id: 0x40, status: 0, generation: 3, actions: 31 });
  const otId = 0x8a3f51c2;
  seq = box.send('trainerId', { otId });
  assert.equal(command.subarray(8, 16).toString('hex'), 'c2513f8a01000000');
  answer(0x42, command.subarray(8, 16));
  assert.equal(box.take(seq).otId, otId);
  seq = box.send('identity');
  assert(!command.subarray(6).some(Boolean));
  const name = Uint8Array.of(187, 255, 255, 255, 255, 255, 255, 255);
  answer(0x43, [194, 81, 63, 138, ...name, 1, 1, 0, 0]);
  assert.deepEqual(box.take(seq), { seq, id: 0x43, status: 0, otId, name, gender: 1, saveStatus: 1, trainerIdPending: 0 });
});

test('D07 reads TITLE before appearance and ignores a torn snapshot or reset', async () => {
  const { manifest, rom, ram } = sample(255);
  const box = (await verifyHost(manifest, rom, revision)).bind(ram);
  assert(box.resetReady());
  box.enable();
  assert(!box.resetReady());
  const session = ram.subarray(start + 448, start + 576);
  session.set([3, 0, 0, 0, 1, 0, 0, 0, 1, 0, 1, 0], 68);
  session[0] = 1;
  assert.equal(box.exchange(), null); // being written: not the end of it
  session[0] = 2;
  assert.equal(box.read(), undefined);
  const exchange = box.exchange();
  assert.deepEqual(exchange, { generation: 3, exchangeId: 1, action: 1, step: 0, state: 1, answer: 0 });
  ram[start + 24] = 0;
  assert.equal(box.exchange(), undefined);
  assert.equal(box.send('platformReply', { exchange, kind: dialog.done, text: menuText('') }), undefined);
});

test('D07 rejects a CLOSE acknowledgement with the wrong state or an unchanged step', async () => {
  const { box, session, answer } = await fieldBox(255);
  session.set([3, 0, 0, 0, 2, 0, 0, 0, 2, 3, 1, 1], 68);
  const seq = box.send('platformReply', { exchange: box.exchange(), kind: dialog.done, flags: 2, text: menuText('') });
  for (const [step, state] of [[3, 5], [4, 4]]) {
    answer(0x41, [3, 0, 0, 0, 2, 0, 0, 0, step, state, 0, 0]);
    assert.throws(() => box.take(seq), /menu reply/);
  }
});

test('D07 refuses stale exchanges, unsafe text and a late success after B during WAIT', async () => {
  const { box, session, command, answer } = await fieldBox(255);
  session.set(Buffer.from('030000000200000002020302', 'hex'), 68);
  const exchange = box.read().session.exchange;
  const send = fields => box.send('platformReply', { exchange, kind: dialog.done, text: menuText(''), ...fields });
  assert.equal(send({ flags: 2 }), undefined);
  for (const change of [{ generation: 2 }, { exchangeId: 1 }, { step: 1 }])
    assert.equal(send({ result: 1, exchange: { ...exchange, ...change } }), undefined);
  for (const text of [menuText('a\nb\nc'), menuText('▶'), menuText('a'.repeat(200)),
    Uint8Array.of(255, 255), Uint8Array.of(0), Uint8Array.of(0xfc, 255), Uint8Array.of(0xf7, 255)])
    assert.equal(send({ kind: dialog.wait, text }), undefined);
  assert(!command.some(Boolean));
  const refresh = send({ kind: dialog.wait, text: Uint8Array.of(0xf6, 255) });
  assert.equal(refresh, 1);
  answer(0x41, [3, 0, 0, 0, 2, 0, 0, 0, 2, 3, 0, 0]);
  assert.equal(box.take(refresh).step, 2);
  const seq = send({ result: 1 });
  assert.equal(seq, 2);
  answer(0x41, [3, 0, 0, 0, 2, 0, 0, 0, 3, 4, 0, 0]);
  assert.equal(box.take(seq).state, 4);
  session.fill(0, 68, 80);
  assert.equal(send({ result: 1 }), undefined);
});

test('E08 reads signed screen positions, rejects bad avatar flags and checks both roster chunks', async () => {
  const { manifest, rom, ram } = sample(255);
  const box = (await verifyHost(manifest, rom, revision)).bind(ram);
  box.enable();
  const bytes = new Uint8Array(160);
  const v = new DataView(bytes.buffer);
  v.setUint32(0, 1, true);
  v.setUint16(4, 0x26, true);
  v.setUint16(8, 48, true);
  bytes.set([31, 4, 2, 1, 248, 255, 36, 0, 16, 32], 12);
  const { exhibitionReply } = await import('../adapters/emerald/host.js');
  const player = exhibitionReply(bytes);
  assert.equal(player.sx, -8);
  assert.equal(player.sy, 36);
  assert(player.flip && player.court && player.free && player.duel);
  bytes[12] |= 32;
  assert.throws(() => exhibitionReply(bytes), /field view/);
  assert.equal(box.send('rentals', { first: 2 }), undefined);
  assert.equal(box.send('fieldView'), 1);
  bytes.fill(0, 12);
  v.setUint16(4, 0x11, true);
  v.setUint16(8, 92, true);
  bytes[13] = 3;
  const chunk = exhibitionReply(bytes);
  assert.equal(chunk.rows.length, 3);
  assert(chunk.rows.every(r => r.length === 28));
  bytes[12] = 2;
  assert.throws(() => exhibitionReply(bytes), /rental chunk/);
});
