import { resolve } from 'node:path';
import { execFileSync } from 'node:child_process';
import { existsSync, readFileSync, writeFileSync, copyFileSync, cpSync, rmSync, openSync, closeSync } from 'node:fs';
import { createHash } from 'node:crypto';
import { emulatorAsset, emulatorFiles } from './emulator.js';
import { nativeSchema } from '../web/save-policy.js';
import { WORLD_PROTOCOL } from '../web/protocol.js';
import { candidate, profiles } from './candidate.js';
import { sourceCommit } from './game.js';
import { writeHostPackage } from './host-package.js';

// Verify a host build as supplied. Do not patch, package or replace the playable ROM.
if (process.argv[2] === '--check-host') {
  const [, , , directory, revision, artifact = 'pokeemerald-host', ...extra] = process.argv;
  if (!directory || !revision || extra.length) throw Error('Usage: npm run check:host -- <directory> <expected-commit> [artifact]');
  const { verifyHost } = await import('../adapters/emerald/client.js');
  const manifest = JSON.parse(readFileSync(resolve(directory, artifact + '.manifest.json'), 'utf8'));
  const result = await verifyHost(manifest, readFileSync(resolve(directory, artifact + '.gba')), revision);
  console.log(JSON.stringify(result));
  process.exit(0);
}

// Isolated runs set WG_DIST, WG_WORLD_GEN and WG_PLAZA_GEN together.
const out = process.env.WG_DIST || 'dist';
// The games and the site come from this one commit.
const commit = sourceCommit();

// One cartridge's part of build.json: what the page and the Worker need to play and save it.
async function cartridge(profile) {
  const { id, title, world, artifact, adapter } = profile;
  if (
    ![id, artifact, adapter].every((key) => typeof key === 'string' && /^[a-z0-9_-]+$/.test(key)) ||
    ![title, world].every((s) => typeof s === 'string' && /^[a-zA-Z0-9 _.-]+$/.test(s))
  )
    throw Error('Invalid ROM profile');
  const { input, plaza, npcs, trainers, assets, save } = await candidate(profile, commit);
  // Without a catalog there is no Battle Plaza (candidate.js).
  const { saveSchema } = input.manifest;
  if (saveSchema !== nativeSchema(profile)) throw Error('Incompatible host save schema');
  if (plaza && plaza.saveSchema !== saveSchema) throw Error('Incompatible catalog save schema');
  // The page and the Worker judge every save by this profile (web/save-check.js).
  const saveId = profile.saveId || id, saveLayoutSha256 = input.manifest.saveLayoutSha256;
  if (!/^[a-z0-9-]+$/.test(saveId)) throw Error('Invalid save ID');
  const saveProfile = JSON.parse(readFileSync('profiles/saves/' + saveId + '.json', 'utf8'));
  if (!saveProfile.layouts.includes(saveLayoutSha256)) throw Error('Save layout ' + saveLayoutSha256 + ' is not in profiles/saves/' + saveId + '.json');
  if (saveProfile.schema.value !== nativeSchema(profile)) throw Error('Incompatible save profile schema');
  return { input, plaza, npcs, trainers, assets, saveProfile, adapter, info: {
    handoff: profile.handoff, id, saveId, saveSchema, saveLayoutSha256, title, world, revision: commit,
    save, manifest: input.manifest,
  } };
}
const [main, ...others] = await Promise.all(profiles().map(cartridge));
const { plaza, npcs, trainers, assets, adapter } = main;
// The World has one Plaza, and the page has one adapter.
if (others.some((other) => other.plaza)) throw Error('Only the first cartridge can have a Battle Plaza');
if (others.some((other) => other.adapter !== adapter)) throw Error('The cartridges of one build share an adapter');
for (const key of ['id', 'saveId'])
  if (new Set([main, ...others].map(({ info }) => info[key])).size !== others.length + 1) throw Error('Two cartridges have the same ' + key);
rmSync(out, { recursive: true, force: true });
cpSync('web', out, { recursive: true });
Object.assign(main.info, writeHostPackage(out, main.input));
for (const { info, input } of others) {
  const file = info.id + '.gz';
  Object.assign(info, { file }, writeHostPackage(out, input, { file, manifestFile: info.id + '.manifest.json' }));
}
writeFileSync(process.env.WG_WORLD_GEN || 'npc/world.gen.json', JSON.stringify(npcs) + '\n');
writeFileSync(process.env.WG_PLAZA_GEN || 'npc/plaza.gen.json', JSON.stringify(plaza ?? null) + '\n');
for (const [file, bytes] of assets) writeFileSync(out + '/' + file, bytes);
if (sourceCommit() !== commit) throw Error('The commit changed during the build');
// Include the reviewed profile when identifying the deployed code.
const code =
  commit +
  (execFileSync('git', ['status', '--porcelain', '--untracked-files=no'], { encoding: 'utf8', maxBuffer: 2 ** 28 }).trim()
    ? '+dirty'
    : '');
// The main cartridge's fields are at the top. Every other one repeats those that differ, and has no Plaza.
writeFileSync(out + '/build.json', JSON.stringify({
  ...main.info, saveProfiles: Object.fromEntries([main, ...others].map(({ info, saveProfile }) => [info.saveId, saveProfile])),
  code, trainers, catalogHash: plaza?.romSha256, protocol: WORLD_PROTOCOL,
  plaza: plaza && { map: plaza.map.value, names: plaza.names, format: plaza.format, wire: plaza.constraints.wire },
  ...(others.length && { others: others.map(({ info }) => ({ ...info, plaza: null })) }),
}));
for (const file of emulatorFiles) writeFileSync(out + '/' + file, emulatorAsset(file));
const font = 'node_modules/@fontsource/space-grotesk';
for (const weight of [500, 700]) {
  copyFileSync(
    font + '/files/space-grotesk-latin-' + weight + '-normal.woff2',
    out + '/space-grotesk' + weight + '.woff2',
  );
}
copyFileSync(font + '/LICENSE', out + '/space-grotesk-license.txt');

const adapterDir = 'adapters/' + adapter + '/';
copyFileSync(adapterDir + 'client.js', out + '/adapter.js');
if (existsSync(adapterDir + 'host.js')) copyFileSync(adapterDir + 'host.js', out + '/host.js');
// A cached module from an earlier deployment may use a different mailbox.
function version(file) {
  return createHash('sha256')
    .update(readFileSync(out + '/' + file))
    .digest('hex')
    .slice(0, 16);
}
const passkeys = 'node_modules/@simplewebauthn/browser';
copyFileSync(passkeys + '/dist/bundle/index.umd.min.js', out + '/passkeys.js');
copyFileSync(passkeys + '/LICENSE.md', out + '/passkeys-license.txt');
const app = readFileSync('web/app.js', 'utf8').replace(
  /from '\.\/(bridge|scene|adapter|account|progress|battle|protocol|platform|host|field|save-check|cartridges)\.js'/g,
  (_, name) => "from './" + name + '.js?v=' + version(name + '.js') + "'",
);
writeFileSync(out + '/app.js', app);
writeFileSync(
  out + '/index.html',
  readFileSync('web/index.html', 'utf8')
    .replace('/passkeys.js', '/passkeys.js?v=' + version('passkeys.js'))
    .replace('/app.js', '/app.js?v=' + version('app.js'))
    .replace('/style.css', '/style.css?v=' + version('style.css')),
);
for (const { info, npcs } of [main, ...others]) console.log('Packaged', info.revision, info.hash, npcs.length, 'World NPC profiles');
