// Seals the built site and its service into one read-only package: npm run package
// The field list is in docs/contracts/release-package.md. The package stays on this machine, and nothing is published.
import { createHash } from 'node:crypto';
import { chmodSync, cpSync, existsSync, lstatSync, mkdirSync, mkdtempSync, readFileSync, readdirSync, renameSync, rmSync, writeFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';
import { isDeepStrictEqual } from 'node:util';
import { cartridges } from '../../platform/scripts/release-plan.js';
import { parseJsonc } from '../../platform/scripts/wrangler-config.js';
import { generatedFiles, listSite, measureGenerated } from '../site/files.mjs';

export const root = fileURLToPath(new URL('../../', import.meta.url));
const platform = join(root, 'platform');
export const read = file => JSON.parse(readFileSync(file, 'utf8'));
export const digest = value => createHash('sha256').update(typeof value === 'string' ? value : JSON.stringify(value)).digest('hex');
// The provider takes these with the settings of a version. It neither stores nor serves them as files.
const settingFiles = ['_headers', '_redirects'];
export const servedFiles = files => Object.fromEntries(Object.entries(files).filter(([name]) => !settingFiles.includes(name)));
const serviceDigest = ({ site, service: { files, settings } }) =>
  digest({ files, settings, site: Object.entries(site.files).filter(([name]) => settingFiles.includes(name)).map(([name, file]) => [name, file.sha256]) });
// The one rule for a package digest. It works everything out again from the file lists and the settings.
export const packageDigest = manifest => digest({ site: digest(manifest.site.files), service: serviceDigest(manifest) });
const isDigest = value => /^[0-9a-f]{64}$/.test(value ?? '');
const readContract = () => read(join(root, 'docs/contracts/targets.json')).targets;

// What the provider is told about the service, without anything that names a service, an address or a folder.
export function serviceSettings(config = parseJsonc(readFileSync(join(platform, 'wrangler.jsonc'), 'utf8'))) {
  const { name, main, vars, dev, workers_dev, preview_urls, assets: { directory, ...assets }, ...settings } = config;
  return { ...settings, assets };
}

// Links and other special files could change after sealing, so only plain files and folders may be inside.
function plainFiles(dir) {
  for (const entry of readdirSync(dir, { withFileTypes: true })) {
    if (entry.isDirectory()) plainFiles(join(dir, entry.name));
    else if (!entry.isFile()) throw Error('Not a plain file: ' + entry.name);
  }
}

// Reads the games from the files that players would get, and compares each with its contract.
function readGames(dir, site, commit, catalogs, targets) {
  const build = read(join(dir, 'site/build.json')), games = cartridges(build);
  const problems = [], expect = (ok, text) => ok || problems.push(text);
  const names = Object.keys(targets), byGame = new Map(names.map(name => [targets[name].game, name]));
  expect(build.code === commit, 'The site is not from commit ' + commit);
  for (const [game, name] of byGame) expect(games.filter(({ id }) => id === game).length === 1, 'Expected ' + name + ' once');
  for (const { id } of games) expect(byGame.has(id), 'Unsupported game ' + id);
  // The page and agents open the first game when nothing else is chosen.
  expect(games[0].id === targets[names[0]].game, 'The first game is ' + games[0].id);
  expect(new Set(games.map(({ saveId }) => saveId)).size === games.length, 'Two games share a save slot');
  const slots = Object.keys(build.saveProfiles ?? {}).sort();
  expect(isDeepStrictEqual(slots, games.map(({ saveId }) => saveId).sort()), 'The save profiles do not match the games');
  const files = games.map((game, i) => i ? game.file : 'game.gz');
  expect(new Set(files).size === files.length, 'Two games share a download');

  const list = games.filter(({ id }) => byGame.has(id)).map(game => {
    const at = games.indexOf(game), target = byGame.get(game.id), wanted = targets[target], file = files[at];
    const manifest = at ? game.id + '.manifest.json' : 'pokeemerald-host.manifest.json', rom = site.files[file]?.content;
    const check = (ok, text) => expect(ok, game.id + ': ' + text);
    check(rom && rom.sha256 === game.hash && rom.bytes === game.size, 'the download is not the game that the site names');
    if (site.files[manifest]) {
      const host = read(join(dir, 'site', manifest));
      check(host.romSha256 === game.hash && host.target === target && isDeepStrictEqual(host, game.manifest), 'the manifest belongs to another build');
    } else check(false, 'the manifest is missing');
    check(game.revision === commit, 'built from another commit');
    for (const field of ['saveId', 'saveSchema', 'saveLayoutSha256']) check(game[field] === wanted[field], field + ' is ' + game[field] + ', the contract has ' + wanted[field]);
    const profile = build.saveProfiles?.[game.saveId];
    check(profile?.schema?.value === wanted.saveSchema && profile.layouts?.includes(wanted.saveLayoutSha256), 'the save profile refuses its own saves');
    const catalogSha256 = catalogs[game.id] ?? null;
    check(wanted.catalog ? isDigest(catalogSha256) : catalogSha256 === null, 'the catalog does not match the contract');
    return { id: game.id, target, main: !at, title: game.title, rom: rom && { bytes: rom.bytes, sha256: rom.sha256 }, file, manifest,
      catalogSha256, saveId: game.saveId, saveSchema: game.saveSchema, saveLayoutSha256: game.saveLayoutSha256 };
  });
  if (problems.length) throw Error(problems.join('\n'));
  return list;
}

export function describe(dir, { commit, catalogs, settings }, targets = readContract()) {
  if (!/^[0-9a-f]{40}$/.test(commit ?? '')) throw Error('Expected one full commit');
  plainFiles(dir);
  const { sha256, contentSha256, files } = listSite(join(dir, 'site'));
  const site = { sha256, contentSha256, files }, games = readGames(dir, site, commit, catalogs, targets);
  const bundle = listSite(join(dir, 'service')).files;
  if (!isDeepStrictEqual(Object.keys(bundle), ['server.js'])) throw Error('The service is not one bundled file');
  const code = readFileSync(join(dir, 'service/server.js'), 'utf8');
  if (![commit, ...games.map(({ rom }) => rom.sha256)].every(text => code.includes(text))) throw Error('The service was bundled for another site');
  const service = { sha256: serviceDigest({ site, service: { files: bundle, settings } }), files: bundle, settings };
  return { format: 1, commit, digest: packageDigest({ site, service }), site, service, games };
}

// Reads and measures every file again, and returns package.json. One changed, missing or extra byte refuses the package.
export function verifyPackage(dir, targets) {
  const extra = readdirSync(dir).filter(name => !['package.json', 'service', 'site'].includes(name));
  if (extra.length) throw Error('Unexpected in the package: ' + extra.join(', '));
  if (!lstatSync(join(dir, 'package.json')).isFile()) throw Error('Not a plain file: package.json');
  const manifest = read(join(dir, 'package.json'));
  if (manifest.format !== 1) throw Error('Unknown package format ' + manifest.format);
  const catalogs = Object.fromEntries(manifest.games.map(({ id, catalogSha256 }) => [id, catalogSha256]));
  const found = describe(dir, { commit: manifest.commit, catalogs, settings: manifest.service.settings }, targets);
  if (!isDeepStrictEqual(found, manifest)) throw Error('The package changed after it was sealed');
  return manifest;
}

function setModes(dir, folder, file) {
  for (const entry of readdirSync(dir, { withFileTypes: true })) {
    const path = join(dir, entry.name);
    if (entry.isDirectory()) setModes(path, folder, file);
    else chmodSync(path, file);
  }
  chmodSync(dir, folder);
}

// Copies the site, bundles the service once and measures both. The same input always gives the same digest.
export async function sealPackage({ dist, commit, catalogs, out, bundle = bundleService, settings = serviceSettings(), targets }) {
  mkdirSync(out, { recursive: true });
  const work = mkdtempSync(join(out, '.sealing-'));
  try {
    cpSync(dist, join(work, 'site'), { recursive: true, verbatimSymlinks: true });
    mkdirSync(join(work, 'service'));
    writeFileSync(join(work, 'service/server.js'), await bundle(join(work, 'site')));
    const manifest = describe(work, { commit, catalogs, settings }, targets);
    writeFileSync(join(work, 'package.json'), JSON.stringify(manifest, null, 2) + '\n');
    const dir = join(out, manifest.digest);
    if (existsSync(dir)) verifyPackage(dir, targets);
    else {
      setModes(work, 0o700, 0o400);
      renameSync(work, dir);
      setModes(dir, 0o500, 0o400);
    }
    return { dir, manifest };
  } finally {
    if (existsSync(work)) rmSync(work, { recursive: true, force: true });
  }
}

// One plain module. The provider's own modules stay imports. Paths in the output are relative, so any checkout gives the same bytes.
export async function bundleService(site) {
  const { build } = await import(pathToFileURL(join(platform, 'node_modules/esbuild/lib/main.js')).href);
  const generated = { 'dist/build.json': join(site, 'build.json'), ...Object.fromEntries(generatedFiles.map(name => [name, join(platform, name)])) };
  const { outputFiles } = await build({
    absWorkingDir: platform, entryPoints: ['server.js'], bundle: true, write: false, format: 'esm', target: 'es2024', charset: 'utf8',
    conditions: ['workerd', 'worker', 'browser'], external: ['cloudflare:*', 'node:*'], logLevel: 'error',
    plugins: [{ name: 'generated', setup(b) {
      b.onLoad({ filter: /\.json$/ }, ({ path }) => {
        const source = Object.entries(generated).find(([name]) => join(platform, name) === path)?.[1];
        return source && { contents: readFileSync(source), loader: 'json' };
      });
    } }],
  });
  return outputFiles[0].contents;
}

// Everything that goes into a package and that Git ignores must still be what the build of the commit recorded.
export function checkBuild(folder, { site, generated }) {
  const same = (measure, wanted) => {
    try {
      return isDeepStrictEqual(measure(), wanted);
    } catch (error) {
      if (error.code === 'ENOENT') return false;
      throw error;
    }
  };
  if (!same(() => listSite(join(folder, 'dist')), site)) throw Error('platform/dist changed after the build. Run npm run build again.');
  if (!same(() => measureGenerated(folder), generated)) throw Error('The generated world data changed after the build. Run npm run build again.');
}

async function main() {
  const { sourceCommit } = await import('../../platform/scripts/game.js');
  process.chdir(platform);
  const commit = sourceCommit(), record = join(root, 'build/release-inputs', commit + '.json');
  if (!existsSync(record)) throw Error('Build this commit first: npm run build');
  const { games, ...built } = read(record);
  checkBuild(platform, built);
  const catalogs = Object.fromEntries(games.map(({ id, files }) =>
    [id, Object.entries(files).find(([name]) => name.endsWith('.catalog.json'))?.[1].sha256 ?? null]));
  // Measured again once the site is copied and the service is bundled, so a change in between seals nothing.
  const bundle = async site => {
    const service = await bundleService(site);
    checkBuild(platform, built);
    return service;
  };
  const { dir, manifest } = await sealPackage({ dist: 'dist', commit, catalogs, out: join(root, 'build/packages'), bundle });
  console.log('Sealed', manifest.digest, 'from', commit);
  console.log(Object.keys(manifest.site.files).length + ' site files, service ' + manifest.service.files['server.js'].bytes + ' bytes\n' + dir);
}

if (process.argv[1] && import.meta.url === pathToFileURL(resolve(process.argv[1])).href)
  await main().catch(error => {
    console.error(error.message);
    process.exitCode = 1;
  });
