// What the owner reads before approving a package: npm run package:report -- <package> [destination.json]
// Compares the package with what is live, and says what would be sent, what happens to saves and what is unknown.
// It reads files only. A report is no approval, and it stays on this machine.
import { readFileSync, writeFileSync, existsSync } from 'node:fs';
import { extname, resolve } from 'node:path';
import { pathToFileURL } from 'node:url';
import { cartridges, releasePlans } from '../../platform/scripts/release-plan.js';
import { requiredChecks } from './check-package.mjs';
import { digest, read, servedFiles, verifyPackage } from './package.mjs';

// The provider's free plan, read on 28 December 2026. A destination file can name the limit of another plan.
//   https://developers.cloudflare.com/workers/platform/limits/
//   https://developers.cloudflare.com/durable-objects/platform/limits/
const MiB = 2 ** 20;
export const freeLimits = {
  siteFiles: 20000, largestFileBytes: 25 * MiB, serviceBytes: 64 * MiB, dailyRequests: 100000, storedAccountBytes: 5e9,
};

// The first three count for one version alone. The others share an allowance with the players, so they need the present usage.
// A delivery stores nothing for accounts. The requests are a generous estimate for the checks after it.
function readUsage({ site, service }, given = {}) {
  const sizes = Object.values(site.files).map(({ bytes }) => bytes);
  const needed = { siteFiles: sizes.length, largestFileBytes: Math.max(...sizes),
    serviceBytes: Object.values(service.files).reduce((sum, { bytes }) => sum + bytes, 0), dailyRequests: 1000, storedAccountBytes: 0 };
  return Object.entries(needed).map(([name, need]) => {
    const shared = ['dailyRequests', 'storedAccountBytes'].includes(name), limit = given[name]?.limit ?? freeLimits[name];
    const used = shared ? given[name]?.used ?? null : 0;
    const known = [used, limit].every(value => Number.isFinite(value) && value >= 0);
    return { name, needed: need, used, limit, state: !known ? 'unknown' : used + need > limit ? 'over' : 'ok' };
  });
}

// A file is reused only when its bytes were seen at the destination. The provider also tells files apart by extension.
export function planFiles(manifest, destination) {
  const live = servedFiles(destination?.site?.files ?? {}), next = servedFiles(manifest.site.files), seen = new Set();
  const key = (name, { sha256 }) => sha256 + extname(name);
  for (const name of destination?.confirmed ?? []) if (Object.hasOwn(live, name)) seen.add(key(name, live[name]));
  const files = Object.entries(next), kept = ([name, file]) => seen.has(key(name, file));
  const upload = files.filter(entry => !kept(entry)).map(([name]) => name), reuse = files.filter(kept).map(([name]) => name);
  const remove = Object.keys(live).filter(name => !Object.hasOwn(next, name)).sort();
  // A version holds the service and the list of site files together, so a changed list sends the service again.
  const renamed = reuse.some(name => live[name]?.sha256 !== next[name].sha256);
  const same = destination?.service?.sha256 === manifest.service.sha256 && !upload.length && !remove.length && !renamed;
  const service = same ? 'reuse' : 'upload', bundle = same ? [] : Object.values(manifest.service.files);
  const bytes = [...upload.map(name => next[name]), ...bundle].reduce((sum, file) => sum + file.bytes, 0);
  const lists = { upload, reuse, remove, service, bytes };
  const { address = null, version = null } = destination ?? {};
  return { ...lists, sha256: digest({ address, version, digest: manifest.digest, ...lists }) };
}

export function buildReport({ manifest, build, checks, destination = null, now = new Date() }) {
  const problems = [], warnings = [];
  const results = checks?.digest === manifest.digest ? checks.checks : [];
  if (!checks) problems.push('The package was not checked');
  else if (checks.digest !== manifest.digest) problems.push('The checks belong to another package');
  for (const name of requiredChecks) {
    const result = results.find(check => check.name === name);
    if (checks?.digest === manifest.digest && !(result?.total > 0 && result.passed === result.total))
      problems.push(name + ': ' + (result ? result.passed + ' of ' + result.total + ' passed' : 'not run'));
  }

  let saves = [];
  const live = destination?.build;
  if (!destination) problems.push('No destination was given, so the live version is unknown');
  else {
    if (destination.format !== 1) problems.push('Unknown destination format');
    for (const field of ['address', 'version']) if (!destination[field]) problems.push('The live ' + field + ' is unknown');
    if (!live) problems.push('The live games and save slots are unknown');
    else if (destination.commit !== live.code) problems.push('The live commit and the live site disagree');
    if (!destination.digest) warnings.push('The live version was not sealed here, so a rollback cannot be compared with a package');
    if (!destination.site?.files) warnings.push('The live files are unknown, so every file would be sent');
    if (!destination.service?.sha256) warnings.push('The live service is unknown, so it would be sent');
  }
  if (live) try {
    const before = new Map(cartridges(live).map(game => [game.id, game.saveId || game.id]));
    saves = releasePlans(live, build).map(([game, effect]) => ({ id: game.id, from: before.get(game.id) ?? null, to: game.saveId, effect }));
    for (const { id, from, to, effect } of saves)
      if (effect === 'fresh') warnings.push('Every ' + id + ' trainer starts a new game: slot ' + from + ' becomes ' + to);
  } catch (error) {
    problems.push(error.message);
  }

  const usage = readUsage(manifest, destination?.usage);
  for (const { name, state } of usage) {
    if (state === 'over') problems.push('Over the allowance: ' + name);
    if (state === 'unknown') warnings.push('Unknown usage: ' + name);
  }
  const hashes = new Map(live ? cartridges(live).map(({ id, hash }) => [id, hash]) : []);
  const same = ({ id, rom }) => hashes.get(id) === rom.sha256;
  const { address, version, commit = null, digest: sealed = null } = destination ?? {};
  return {
    format: 1, commit: manifest.commit, digest: manifest.digest, createdAt: now.toISOString(),
    destination: destination && { address, version, commit, digest: sealed },
    rollback: version ? { version, commit, digest: sealed } : null,
    checks: results, omissions: checks?.omissions ?? [], saves, plan: planFiles(manifest, destination),
    games: { changed: manifest.games.filter(game => !same(game)).map(({ id }) => id), reused: manifest.games.filter(same).map(({ id }) => id) },
    usage, problems, warnings, ready: !problems.length,
  };
}

export function summary({ commit, digest, destination, checks, omissions, saves, plan, games, usage, problems, warnings, ready }) {
  const list = (title, lines) => lines.length ? [title, ...lines.map(line => '  ' + line)] : [];
  return [
    'Package ' + digest, 'Commit  ' + commit,
    'Live    ' + (destination ? destination.address + ', commit ' + destination.commit : 'unknown'),
    ...list('Checks', checks.map(({ name, passed, total }) => name + ': ' + passed + ' of ' + total + ' passed')),
    ...list('Not checked', omissions.map(({ name, reason }) => name + ': ' + reason)),
    ...list('Saves', saves.map(({ id, from, to, effect }) => id + ': ' + effect + ' (' + (from ?? 'none') + ' to ' + to + ')')),
    'Games changed: ' + (games.changed.join(', ') || 'none') + '. Unchanged: ' + (games.reused.join(', ') || 'none'),
    'To send: ' + plan.upload.length + ' files' + (plan.service === 'upload' ? ' and the service' : '') + ', ' + plan.bytes + ' bytes. Reused: ' +
      plan.reuse.length + ' files. Removed: ' + plan.remove.length + ' files', 'Plan    ' + plan.sha256,
    ...list('Allowances', usage.map(({ name, needed, used, limit, state }) => name + ': ' + state + ', needs ' + needed + ', used ' + (used ?? 'unknown') + ' of ' + limit)),
    ...list('Read first', warnings), ...list('Not ready', problems),
    ready ? 'Ready for the owner\'s decision. This is no approval.' : 'This package cannot be approved.',
  ].join('\n');
}

if (process.argv[1] && import.meta.url === pathToFileURL(resolve(process.argv[1])).href) try {
  const [given, destinationFile, ...extra] = process.argv.slice(2);
  if (!given || extra.length) throw Error('Usage: npm run package:report -- <package> [destination.json]');
  const dir = resolve(given), manifest = verifyPackage(dir);
  const results = dir + '.checks.json', out = dir + '.report.json';
  const report = buildReport({ manifest, build: JSON.parse(readFileSync(resolve(dir, 'site/build.json'), 'utf8')),
    checks: existsSync(results) ? read(results) : null, destination: destinationFile ? read(resolve(destinationFile)) : null });
  writeFileSync(out, JSON.stringify(report, null, 2) + '\n', { mode: 0o600 });
  console.log(summary(report) + '\n' + out);
  if (!report.ready) process.exitCode = 1;
} catch (error) {
  console.error(error.message);
  process.exitCode = 1;
}
