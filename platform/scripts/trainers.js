// Disposable test trainers, made when a check needs them: npm run trainers
// Each one starts a new game in this commit's Emerald, gets one Pokémon and a place in the Battle Plaza from the
// game's own scripts (trainer-script.s), and saves in the game. They stay in .runs/trainers/, never in Git.
//   1, 2  AgentG and AgentH on the court, checked in with the first team
//   3, 4  AgentG and AgentH in the lobby with their own Treecko
// `npm run trainers -- --check` also loads, saves and reloads each one, and gives it to the other game, which must refuse it.
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { existsSync, mkdirSync, mkdtempSync, readFileSync, renameSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join, resolve } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';
import { gzipSync } from 'node:zlib';
import { flashProblem } from '../web/save-check.js';
import { digest, gameBuild, sourceCommit } from './game.js';
import { withHostPage } from './host-browser.js';
import { lock } from './runs.js';

const root = fileURLToPath(new URL('../', import.meta.url)), here = file => join(root, 'scripts', file);
const store = join(root, '.runs/trainers'), LOBBY_Y = 17; // PLAZA_LOBBY_Y
export const trainers = { 1: { name: 'AgentG', court: true }, 2: { name: 'AgentH', court: true }, 3: { name: 'AgentG' }, 4: { name: 'AgentH' } };
const readJson = file => JSON.parse(readFileSync(file, 'utf8'));
const saveProfile = file => { const { id, saveId } = readJson(join(root, file)); return readJson(join(root, 'profiles/saves', (saveId || id) + '.json')); };

// The script as the game's Makefile builds its own, at `address` and against the symbols of the ROM.
function assemble(dir, artifact, address) {
  const temp = mkdtempSync(join(tmpdir(), 'wg-trainer-')), source = here('trainer-script.s'), out = join(temp, 'script');
  const run = (command, args, input) => execFileSync(command, args, { cwd: dir, input, maxBuffer: 1 << 26 });
  try {
    const cpp = ['-iquote', 'include', '-Wno-trigraphs', '-DMODERN=1', '-DTESTING=0', '-DEMERALD', '-DHOST_INTERFACE=1', '-std=gnu17', '-I', 'include', '-'];
    const text = run('arm-none-eabi-cpp', cpp, run('tools/preproc/preproc', [source, 'charmap.txt']));
    run('arm-none-eabi-as', ['-mcpu=arm7tdmi', '-march=armv4t', '-meabi=5', '--defsym', 'MODERN=1', '--defsym', 'EMERALD=1', '-o', out + '.o', '-'],
      run('tools/preproc/preproc', ['-ie', source, 'charmap.txt'], text));
    run('arm-none-eabi-ld', ['-R', artifact + '.elf', '-Ttext=0x' + address.toString(16), '-e', '0', '-o', out + '.elf', out + '.o']);
    run('arm-none-eabi-objcopy', ['-O', 'binary', '-j', '.text', out + '.elf', out + '.bin']);
    return { scripts: readFileSync(out + '.bin').toString('base64'), entries: symbols(out + '.elf', ['MakeTrainer', 'SaveTrainer']) };
  } finally {
    rmSync(temp, { recursive: true, force: true });
  }
}

function symbols(elf, names) {
  const found = {};
  for (const line of execFileSync('arm-none-eabi-nm', [elf], { encoding: 'utf8', maxBuffer: 1 << 28 }).split('\n')) {
    const [address, , name] = line.split(' ');
    if (names.includes(name)) found[name] = parseInt(address, 16);
  }
  for (const name of names) if (found[name] === undefined) throw Error('The game has no symbol ' + name);
  return found;
}

// A built game with what trainer-page.js needs to drive it.
function game(artifact, revision) {
  const { dir } = gameBuild({ artifact }, revision), rom = readFileSync(join(dir, artifact + '.gba')), manifest = readJson(join(dir, artifact + '.manifest.json'));
  const at = symbols(join(dir, artifact + '.elf'), ['gMain', 'gSaveBlock1Ptr', 'gSaveBlock2Ptr', 'gPartiesCount', 'gBlockRecvBuffer', 'CB2_Overworld',
    'sGlobalScriptContext', 'sGlobalScriptContextStatus', 'sLockFieldControls']);
  return { dir, artifact, at, zipped: gzipSync(rom, { level: 1 }), manifest, build: { id: 'trainer', hash: digest(rom), size: rom.length, hostProbe: manifest } };
}

function play({ zipped, build, at, scripts }, save, run) {
  return withHostPage(zipped, async page => {
    await page.evaluate(async setup => { const { open } = await import('/trainer-page.js'); await open(setup); }, { build, at, scripts, save });
    const call = (name, ...args) => page.evaluate(([name, args]) => window.trainer[name](...args), [name, args]);
    try {
      return await run(call);
    } catch (error) {
      mkdirSync(store, { recursive: true });
      writeFileSync(join(store, 'failed.png'), Buffer.from(await call('shot'), 'base64'));
      throw error;
    }
  }, [['/trainer-page.js', readFileSync(here('trainer-page.js'))]]);
}

const whole = (flash, profile) => {
  const problem = flashProblem(flash, profile);
  if (problem) throw Error('The new trainer\'s save is not whole: ' + problem);
  return flash;
};

// The four saves, from two new games.
async function make(emerald, profile) {
  Object.assign(emerald, assemble(emerald.dir, emerald.artifact, emerald.at.gBlockRecvBuffer));
  const { MakeTrainer, SaveTrainer } = emerald.entries, saves = {};
  await Promise.all([3, 4].map(n => play(emerald, null, async call => {
    await call('play', 180000);
    await call('name', trainers[n].name);
    await call('run', MakeTrainer);
    for (const kept of [n, n - 2]) {
      if (trainers[kept].court) await call('checkIn', LOBBY_Y);
      await call('run', SaveTrainer);
      saves[kept] = whole(Buffer.from(await call('saved'), 'base64'), profile);
    }
  })));
  return saves;
}

// The folder of this game's trainers. The key names the ROM, its save layout and the code that makes them, so a
// commit that changes neither uses the same ones.
let ready;
async function prepare() {
  process.chdir(root);
  const pin = readJson('test/fixtures/host-v1/builds.json')[readJson('profiles/emerald.json').handoff], profile = saveProfile('profiles/emerald.json');
  const key = digest(JSON.stringify([pin.romSha256, profile, ...['trainers.js', 'trainer-page.js', 'trainer-script.s'].map(file => digest(readFileSync(here(file))))]));
  const dir = join(store, key.slice(0, 16)), unlock = await lock(join(store, 'lock'), 'The test trainers');
  try {
    if (!existsSync(dir)) {
      const emerald = game('pokeemerald-host', sourceCommit());
      if (emerald.build.hash !== pin.romSha256) throw Error('The built Emerald is not the pinned one. If game/ changed on purpose, run npm run pin.');
      if (!profile.layouts.includes(emerald.manifest.saveLayoutSha256)) throw Error('profiles/saves does not list the save layout ' + emerald.manifest.saveLayoutSha256);
      console.error('Making the test trainers (about half a minute)');
      const temp = dir + '.' + process.pid, saves = await make(emerald, profile);
      mkdirSync(temp, { recursive: true });
      for (const [n, flash] of Object.entries(saves)) writeFileSync(join(temp, 'agent' + n + '.sav'), flash, { mode: 0o400 });
      renameSync(temp, dir);
    }
    return { dir, profile };
  } finally {
    unlock();
  }
}

// The 128 KiB flash of trainer 1 to 4. It makes them first if this build has none.
export async function trainerSave(n) {
  if (!Object.hasOwn(trainers, n)) throw Error('Unknown test trainer ' + n);
  const { dir, profile } = await (ready ??= prepare());
  return whole(readFileSync(join(dir, 'agent' + n + '.sav')), profile);
}

// Loads, saves and reloads every trainer in its own game. The other game must not continue it.
async function check() {
  const revision = sourceCommit(), emerald = game('pokeemerald-host', revision), other = game('pokefirered-host', revision);
  Object.assign(emerald, assemble(emerald.dir, emerald.artifact, emerald.at.gBlockRecvBuffer));
  const theirs = saveProfile('profiles/gen1-frlg.json'), profile = saveProfile('profiles/emerald.json');
  for (const n of Object.keys(trainers)) {
    const flash = await trainerSave(n), text = bytes => Buffer.from(bytes).toString('base64');
    const [first, saved] = await play(emerald, text(flash), async call => {
      const at = await call('play', 60000);
      await call('run', emerald.entries.SaveTrainer);
      return [at, Buffer.from(await call('saved'), 'base64')];
    });
    assert.deepEqual([first.y < LOBBY_Y, first.party], trainers[n].court ? [true, 6] : [false, 1]);
    assert.notDeepEqual(whole(saved, profile), flash, 'the game saved nothing');
    assert.deepEqual(await play(emerald, text(saved), call => call('play', 60000)), first);
    assert.match(flashProblem(flash, theirs), /another cartridge/);
    const refused = await play(other, text(flash), call => call('play', 180000));
    assert.notEqual(refused.map, first.map, 'the other game continued trainer ' + n);
    assert.equal(refused.party, 0);
    console.log('Trainer', n, trainers[n].name, 'loads, saves and reloads at', first.x, first.y, 'with', first.party, 'Pokémon. The other game refuses it.');
  }
}

if (process.argv[1] && import.meta.url === pathToFileURL(resolve(process.argv[1])).href) {
  const [option, ...extra] = process.argv.slice(2);
  if (extra.length || ![undefined, '--check'].includes(option)) throw Error('Usage: npm run trainers [-- --check]');
  for (const n of Object.keys(trainers)) await trainerSave(n);
  console.log('The test trainers are in', (await ready).dir);
  if (option) await check();
}
