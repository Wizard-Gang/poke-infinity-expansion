// What does the live site serve? Reads the provider's active versions and every site file, and compares
// them with a sealed package. Nothing here writes, publishes or retries. recover.mjs decides what comes next.
// The formats of the package and of the destination are in the package report.
import { createHash, randomUUID } from 'node:crypto';
import { gunzipSync } from 'node:zlib';

const digest = bytes => createHash('sha256').update(bytes).digest('hex');
const measure = bytes => ({ bytes: bytes.length, sha256: digest(bytes) });
// Cloudflare takes these with the version's settings. It stores no such file and serves none.
export const servedFiles = files => Object.fromEntries(Object.entries(files).filter(([name]) => !['_headers', '_redirects'].includes(name)));
// Cloudflare adds its own script to the end of a page, with another request ID and time on every answer. This removes
// exactly that script, known by its digest with both values blanked. Any other addition stays and fails the comparison.
// If Cloudflare rewrites the script, compare the new one by hand and replace the digest.
const addedScript = '1170f5d2604a6983f4d781be539c6a7354a00771232a4f03bc73cdc7ef36137f';
export function withoutAddedScript(name, bytes) {
  if (!name.endsWith('.html')) return bytes;
  const page = bytes.toString('latin1'), start = page.lastIndexOf('<script>'), end = page.lastIndexOf('</script></body>');
  if (start < 0 || end < start) return bytes;
  const stop = end + '</script>'.length, script = page.slice(start, stop);
  const id = /\{r:'([0-9a-f]{16})',t:'[A-Za-z0-9+/]+=*'\}/.exec(script);
  if (!id) return bytes;
  const blank = script.replace(id[0], '{}').replace('main.js?ray=' + id[1], 'main.js');
  return digest(blank) === addedScript ? Buffer.from(page.slice(0, start) + page.slice(stop), 'latin1') : bytes;
}
export function measureServed(name, bytes) {
  const file = measure(bytes);
  if (name.endsWith('.gz')) try { file.content = measure(gunzipSync(bytes)); } catch { /* the digest already differs */ }
  return file;
}

// Reads one file of the public site past every cache. It returns null for a file that the site does not have
// and throws for any other answer, because an error page says nothing about the file.
export function siteReader(address, { fetch = globalThis.fetch, timeout = 60000 } = {}) {
  const origin = new URL(address).origin;
  return async name => {
    const url = new URL(origin);
    // The site answers /index.html with a redirect to the folder.
    url.pathname = '/' + (/(^|\/)index\.html$/.test(name) ? name.slice(0, -'index.html'.length) : name);
    url.searchParams.set('check', randomUUID());
    const response = await fetch(url, { cache: 'no-store', redirect: 'error', signal: AbortSignal.timeout(timeout),
      headers: { 'Cache-Control': 'no-cache' } });
    if (response.status === 404) return null;
    if (response.status !== 200) throw Error('answered ' + response.status);
    return Buffer.from(await response.arrayBuffer());
  };
}

// The provider lists its active versions as { version, percentage, digest }. The digest is the package digest
// that the publisher attached to the version, or null.
async function activeVersions(provider) {
  const active = (await provider.active()).filter(({ percentage }) => percentage !== 0);
  const total = active.reduce((sum, { percentage }) => sum + percentage, 0);
  if (!active.length || active.some(v => typeof v.version !== 'string' || !v.version) || Math.abs(total - 100) > 0.01)
    throw Error('the active versions do not add up to 100 %');
  return active.map(({ version, percentage, digest = null }) => ({ version, percentage, digest }));
}
const sameVersions = (a, b) => JSON.stringify(a.map(v => [v.version, v.percentage]).sort()) ===
  JSON.stringify(b.map(v => [v.version, v.percentage]).sort());

// Everything seen of the destination. Whatever could not be read is in `unread`, and never counts as unchanged.
export async function observe({ address, provider, read = siteReader(address), names, now = () => new Date(), parallel = 6 }) {
  const seen = { address, observedAt: now().toISOString(), active: null, service: null, build: null, files: {}, missing: [], unread: [], cleaned: [] };
  const failed = (what, error) => { seen.unread.push({ what, reason: error.message }); return null; };
  seen.active = await activeVersions(provider).catch(error => failed('active version', error));
  if (seen.active?.length === 1)
    seen.service = await provider.service(seen.active[0].version).then(sha256 => {
      if (!/^[a-f0-9]{64}$/.test(sha256 ?? '')) throw Error('no digest');
      return { sha256 };
    }).catch(error => failed('service', error));
  const queue = [...new Set(['build.json', ...Object.keys(servedFiles(Object.fromEntries(names.map(name => [name, null]))))])].sort();
  await Promise.all(Array.from({ length: parallel }, async () => {
    for (let name; (name = queue.shift()) !== undefined;) {
      try {
        const served = await read(name);
        if (!served) { seen.missing.push(name); continue; }
        const bytes = withoutAddedScript(name, served);
        if (bytes !== served) seen.cleaned.push(name);
        if (name === 'build.json') try { seen.build = JSON.parse(bytes.toString('utf8')); } catch { /* the digest already differs */ }
        seen.files[name] = measureServed(name, bytes);
      } catch (error) { failed(name, error); }
    }
  }));
  // A release in the middle of the reading would mix two versions in one observation.
  if (seen.active) {
    const after = await activeVersions(provider).catch(error => failed('active version', error));
    if (after && !sameVersions(seen.active, after)) failed('active version', Error('changed while the site was read'));
  }
  seen.missing.sort();
  seen.files = Object.fromEntries(Object.entries(seen.files).sort(([a], [b]) => a < b ? -1 : 1));
  return seen;
}

// destination.json for the package report. `known` holds { version, commit, digest } of verified attempts.
export function destination(seen, known = []) {
  if (seen.active?.length !== 1 || seen.unread.some(({ what }) => what === 'active version'))
    throw Error('One settled active version is needed');
  const [{ version }] = seen.active, record = known.find(k => k.version === version), commit = seen.build?.code ?? null;
  if (record && commit !== record.commit) throw Error('The live site names another commit than the record of its version');
  // The publisher can only reuse files that it stored itself. The one before it names them by another rule at the provider.
  return { format: 1, address: seen.address, version, commit, digest: record?.digest ?? null, build: seen.build,
    site: { files: seen.files }, service: seen.service, confirmed: record ? Object.keys(seen.files) : [], usage: {} };
}

const games = build => [build, ...(build?.others ?? [])].map((game, i) => ({ id: game?.id, main: i === 0, hash: game?.hash,
  saveId: game?.saveId, saveSchema: game?.saveSchema, saveLayoutSha256: game?.saveLayoutSha256 }));
// The facts that players depend on, in words. The file digests already cover them.
function buildProblems(build, pkg) {
  const problems = [], live = games(build);
  if (build.code !== pkg.commit) problems.push('The site names another commit');
  for (const game of pkg.games) {
    const found = live.filter(({ id }) => id === game.id);
    if (found.length !== 1) { problems.push(game.id + (found.length ? ' is listed twice' : ' is missing')); continue; }
    if (found[0].hash !== game.rom.sha256) problems.push(game.id + ' has another ROM');
    if (found[0].main !== game.main) problems.push(game.id + ' has another place in the list');
    for (const key of ['saveId', 'saveSchema', 'saveLayoutSha256'])
      if (found[0][key] !== game[key]) problems.push(game.id + ' has another ' + key);
  }
  for (const { id } of live) if (!pkg.games.some(game => game.id === id)) problems.push('Unexpected game ' + id);
  return problems;
}

// One outcome for an attempt to serve `pkg`:
//   verified   only the new version is active, and every byte is the package's
//   unchanged  only the earlier version is active, and the site is as it was
//   partial    two versions share the traffic, or the new one serves files that belong to neither
//   stale      only the new version is active, but some answers are still the earlier ones
//   other      a version is active that is neither of the two
//   unknown    something could not be read, or the provider and the site disagree
// `before` is the destination.json from just before the attempt, and `attempt` is its record. `version` is the provider's
// name for the new version, or null when the provider never answered. `activatedAt` is the time in milliseconds at which
// the activation was sent, or null when it never was. A lost activation can still arrive, so `unchanged` waits for it.
export const activationWait = 60 * 60000;
export function judge({ pkg, attempt, version = null, activatedAt = null, before, seen }) {
  if (attempt.digest !== pkg.digest || attempt.commit !== pkg.commit) throw Error('The attempt was for another package');
  if (attempt.previous?.commit !== before.commit || attempt.previous.digest !== before.digest)
    throw Error('The attempt started from another version');
  if (version && version === before.version) throw Error('The attempt names the earlier version as its own');
  // The record accepts an outcome only with what was observed. Anything unsettled stays unknown there.
  const observed = { verified: pkg, unchanged: before };
  const done = (outcome, problems = []) => ({ outcome, event: { verified: 'verified', unchanged: 'failed' }[outcome] ?? 'unknown',
    digest: pkg.digest, observed: observed[outcome] ? { commit: observed[outcome].commit, digest: observed[outcome].digest } : null,
    checkedAt: seen.observedAt, problems });
  const known = [...new Set([...Object.keys(servedFiles(pkg.site.files)), ...Object.keys(servedFiles(before.site.files))])].sort();
  const read = known.filter(name => seen.files[name] || seen.missing.includes(name));
  const unread = [...seen.unread.map(({ what, reason }) => 'Not read: ' + what + ' (' + reason + ')'),
    ...known.filter(name => !read.includes(name) && !seen.unread.some(({ what }) => what === name)).map(name => 'Not read: ' + name)];
  if (!seen.active || seen.unread.some(({ what }) => what === 'active version')) return done('unknown', unread);

  const role = ({ version: active, digest }) => active === before.version ? 'earlier'
    : version ? (active === version ? 'new' : 'other')
    : digest === pkg.digest ? 'new' : digest ? 'other' : 'unnamed';
  const roles = seen.active.map(role);
  if (roles.includes('other')) return done('other', ['A version that this attempt did not make is active', ...unread]);
  if (roles.includes('unnamed')) return done('unknown', ['The active version carries no package digest, and the provider never named the new one', ...unread]);
  if (roles.length > 1) return done('partial', ['More than one version is active', ...unread]);

  // A file is right when it is the wanted one, or absent because the package does not have it.
  const live = name => seen.files[name]?.sha256, wanted = name => pkg.site.files[name]?.sha256, earlier = name => before.site.files[name]?.sha256;
  const list = (label, names) => names.length ? [label + ': ' + names.join(', ')] : [];
  if (roles[0] === 'earlier') {
    const changed = read.filter(name => live(name) !== earlier(name));
    // The version before the first sealed release carries no service digest. Its name already identifies its service.
    const open = before.service ? unread : unread.filter(text => !text.startsWith('Not read: service ('));
    if (changed.length || open.length)
      return done('unknown', [...list('The earlier version is active, but these files changed', changed), ...open]);
    if (activatedAt !== null && !(Date.parse(seen.observedAt) - activatedAt >= activationWait))
      return done('unknown', ['The earlier version is active, but the activation may still arrive. Look again an hour after it was sent']);
    return done('unchanged', ['The new version never became active']);
  }
  const wrong = read.filter(name => live(name) !== wanted(name));
  const old = wrong.filter(name => live(name) === earlier(name)), foreign = wrong.filter(name => !old.includes(name));
  if (foreign.length) return done('partial', [...list('Missing or unexpected files', foreign), ...list('Earlier files', old), ...unread]);
  if (unread.length) return done('unknown', [...unread, ...list('Earlier files', old)]);
  if (old.length) return done('stale', list('Earlier files', old));
  const facts = seen.build ? buildProblems(seen.build, pkg) : ['build.json is not readable'];
  if (seen.service.sha256 !== pkg.service.sha256) facts.push('The service is not the one in the package');
  return facts.length ? done('partial', facts) : done('verified');
}
