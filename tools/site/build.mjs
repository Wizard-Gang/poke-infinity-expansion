// Build every game and the site from this commit: npm run build
// Stages the games from game/, packages platform/dist and records what went in, in the ignored build/ folder.
// The record holds full build evidence, so keep it off GitHub. Nothing is published.
import { execFileSync } from 'node:child_process';
import { existsSync, mkdirSync, readFileSync, writeFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';
import { listSite, measureFile, measureGenerated } from './files.mjs';

const root = fileURLToPath(new URL('../../', import.meta.url)), platform = join(root, 'platform');
const git = (...args) => execFileSync('git', args, { cwd: root, encoding: 'utf8', maxBuffer: 2 ** 28 }).trim();
function cleanCommit() {
  if (git('status', '--porcelain', '--untracked-files=all')) throw Error('Commit or remove every change first. The build comes from one clean commit.');
  return git('rev-parse', 'HEAD');
}

const commit = cleanCommit();
if (!existsSync(join(platform, 'node_modules'))) throw Error('Install the locked packages first: npm --prefix platform ci');
const { releaseProfiles } = await import('../../platform/scripts/candidate.js');
const run = script => execFileSync(process.execPath, [join('scripts', script)], { cwd: platform, stdio: 'inherit',
  env: { ...process.env, ROM_PROFILE: releaseProfiles.join(), WG_DIST: 'dist', WG_WORLD_GEN: 'npc/world.gen.json', WG_PLAZA_GEN: 'npc/plaza.gen.json' } });
run('stage.js');
run('build.js');
if (cleanCommit() !== commit) throw Error('The commit changed during the build');

const dist = join(platform, 'dist'), read = file => JSON.parse(readFileSync(file, 'utf8'));
const built = read(join(dist, 'build.json')), cartridges = [built, ...(built.others ?? [])];
const games = releaseProfiles.map(file => {
  const profile = read(join(platform, file)), { key, files, pin } = read(join(platform, '.runs/handoffs', commit, profile.artifact + '.stage.json'));
  const { hash, saveId, saveSchema, saveLayoutSha256 } = cartridges.find(({ id }) => id === profile.id);
  if (key.revision !== commit || hash !== files[profile.artifact + '.gba'].sha256) throw Error('Mixed revisions in ' + profile.id);
  return { id: profile.id, key, files, pin, profile: measureFile(join(platform, file)), save: { saveId, saveSchema, saveLayoutSha256 } };
});
if (built.code !== commit || cartridges.length !== games.length) throw Error('The site is not this build of every game');
const site = listSite(dist), generated = measureGenerated(platform);
const record = resolve(root, 'build/release-inputs', commit + '.json');
mkdirSync(join(root, 'build/release-inputs'), { recursive: true });
writeFileSync(record, JSON.stringify({ commit, node: process.version, games, site, generated }, null, 2) + '\n', { mode: 0o600 });
for (const { id, key, files } of games) console.log(id, key.target, Object.values(files)[0].sha256);
console.log('site', site.sha256, Object.keys(site.files).length, 'files');
console.log('site content', site.contentSha256, '(compare machines with this one)\nRecorded in', record);
