// Records each release attempt as one GitHub Deployment. It never publishes and holds no provider access.
//   node tools/release/record.mjs show                every attempt on GitHub
//   node tools/release/record.mjs repair v1.2.3-1     add what GitHub is missing, from this machine's copy
// Every event is saved on this machine first. A lost GitHub request is repaired, never answered with a new attempt.
import { createHash } from 'node:crypto';
import { closeSync, fsyncSync, mkdirSync, openSync, readdirSync, readFileSync, renameSync, writeFileSync } from 'node:fs';
import { homedir } from 'node:os';
import { isAbsolute, join } from 'node:path';
import { pathToFileURL } from 'node:url';
import { auditTagPhase, checkTagRequest, tagPlan, verifiedTarget } from '../governance/tag-plan.mjs';
import * as github from '../governance/api.mjs';
import { checkProse, requireThat, validateIssue, versionPattern } from '../governance/policy.mjs';

const environment = 'production';
const states = { authorized: 'queued', started: 'in_progress', verified: 'success', failed: 'failure', unknown: 'error' };
const next = { authorized: ['started', 'failed'], started: ['verified', 'failed', 'unknown'],
  unknown: ['verified', 'failed'], verified: [], failed: [] };
export const recordsDir = join(homedir(), '.pokeinfinity', 'releases');

const sha256 = text => createHash('sha256').update(text).digest('hex');
const isCommit = value => /^[a-f0-9]{40}$/.test(value), isDigest = value => /^[a-f0-9]{64}$/.test(value);
const count = value => Number.isSafeInteger(value) && value >= 0;
const same = (a, b) => JSON.stringify(a) === JSON.stringify(b);
const order = version => version.slice(1).split('.').map(Number);
const newer = (a, b) => {
  const [x, y] = [order(a), order(b)], i = x.findIndex((n, at) => n !== y[at]);
  return i !== -1 && x[i] > y[i];
};

// The only fields that reach GitHub. Anything else that a caller passes is dropped here.
function publicAttempt({ id, kind, issue, version, commit, digest, preparation, approval, previous, planned, changes }) {
  const attempt = { record: 'release-attempt', format: 1, id, kind, issue, version, commit, digest, preparation, approval,
    previous: previous && { version: previous.version, commit: previous.commit, digest: previous.digest },
    planned: { files: planned?.files, bytes: planned?.bytes, sha256: planned?.sha256 }, changes };
  const before = attempt.previous;
  requireThat(versionPattern.test(version) && new RegExp('^' + version.replaceAll('.', '\\.') + '-[1-9]\\d*$').test(id) &&
    ['release', 'rollback'].includes(kind) && [issue, preparation].every(n => count(n) && n) && isCommit(commit) &&
    isDigest(digest) && isDigest(approval) && count(planned?.files) && count(planned.bytes) && isDigest(planned.sha256) &&
    Array.isArray(changes) && changes.length > 0 && changes.every(n => count(n) && n) && new Set(changes).size === changes.length &&
    (before === null || (isCommit(before?.commit) && (before.version === null || versionPattern.test(before.version)) &&
      (before.digest === null || isDigest(before.digest)))), 'Invalid release attempt');
  return attempt;
}

// GitHub allows 140 characters, so an event is one line of fixed fields. The evidence itself stays on this machine.
const line = event => [event.name, 'at=' + event.at, 'files=' + event.files, 'bytes=' + event.bytes,
  event.evidence && 'evidence=' + event.evidence, event.reason && 'reason=' + event.reason].filter(Boolean).join(' ');
function parseEvent(status) {
  const match = /^([a-z]+) at=(\d{4}-\d\d-\d\dT\d\d:\d\d:\d\dZ) files=(\d+) bytes=(\d+)(?: evidence=([a-f0-9]{32}))?(?: reason=([a-z][a-z-]{2,23}))?$/
    .exec(status.description ?? '');
  requireThat(match && states[match[1]] === status.state, 'Unexpected status on a release record. Compare it with the live site first');
  const [, name, at, files, bytes, evidence = null, reason = null] = match;
  return { name, at, files: Number(files), bytes: Number(bytes), evidence, reason };
}
const checkOrder = events => requireThat(events.every((event, i) => i ? next[events[i - 1].name].includes(event.name) : event.name === 'authorized'),
  'Release events are out of order. Compare them with the live site first');

// Every attempt with its events, oldest first, from GitHub alone. `state` is null for a record that broke off
// before its first event. Only accounts with write access can create a Deployment.
export async function readAttempts({ list } = github) {
  const attempts = [];
  for (const row of (await list('/deployments?environment=' + environment)).sort((a, b) => a.id - b.id)) {
    const payload = typeof row.payload === 'string' && row.payload ? JSON.parse(row.payload) : row.payload;
    requireThat(payload?.record === 'release-attempt' && payload.format === 1, 'Unknown entry in the release records');
    const attempt = publicAttempt(payload);
    requireThat(row.sha === attempt.commit, 'A release record names another commit than its attempt');
    requireThat(!attempts.some(other => other.id === attempt.id), 'Two release records have the same attempt ID');
    const events = (await list('/deployments/' + row.id + '/statuses')).sort((a, b) => a.id - b.id).map(parseEvent);
    checkOrder(events);
    attempts.push({ ...attempt, deployment: row.id, creator: row.creator?.id ?? null, events, state: events.at(-1)?.name ?? null });
  }
  return attempts;
}

// What the records say is live. Compare it with the site before acting on it.
export const liveAttempt = attempts => attempts.filter(({ state }) => state === 'verified').at(-1) ?? null;

// The version before the first release, while that release is the only one that was ever verified. Otherwise null.
// No record can show a way back to it by hand (docs/publishing.md). A fix that starts from there ends this, like any later release.
export function beforeFirst(attempts) {
  const [first, ...later] = attempts.filter(({ state }) => state === 'verified');
  return !later.length && first?.previous?.version === null ? first.previous : null;
}

const fileOf = (dir, id) => {
  requireThat(/^v\d+\.\d+\.\d+-[1-9]\d*$/.test(id), 'Name an attempt such as v1.2.3-1');
  return join(dir, id + '.json');
};
function load(dir, id) {
  try { return JSON.parse(readFileSync(fileOf(dir, id), 'utf8')); } catch (error) {
    if (error.code === 'ENOENT') throw Error('This machine has no copy of ' + id);
    throw error;
  }
}
function save(dir, copy) {
  mkdirSync(dir, { recursive: true, mode: 0o700 });
  const path = fileOf(dir, copy.attempt.id), file = openSync(path + '.new', 'w', 0o600);
  try {
    writeFileSync(file, JSON.stringify(copy, null, 2) + '\n');
    fsyncSync(file);
  } finally { closeSync(file); }
  renameSync(path + '.new', path);
}
const localIds = dir => {
  try { return readdirSync(dir).filter(name => name.endsWith('.json')).map(name => name.slice(0, -5)); } catch (error) {
    if (error.code === 'ENOENT') return [];
    throw error;
  }
};

// The release that was live when this repository began, by attempt, commit and package. Its commit is not in this history, so
// GitHub cannot hold its record here. The copy on the publishing machine stays as it is, and the next version follows it.
const earlier = { id: 'v1.0.0-1', commit: '062117ba77d2caaf9aaf34056e483acd536c8f88', digest: '2b549ae87a7972683f5a30db00cc1379fdc3bc29cfe80595b6642d34ee16ebfb' };
const isEarlier = ({ attempt, events }) => Object.keys(earlier).every(key => attempt[key] === earlier[key]) && events.at(-1)?.name === 'verified';

// The lines that this machine has and GitHub lacks. Anything else that differs is a disagreement, and nothing is written.
function missing(copy, remote) {
  const expected = copy.events.map(line);
  if (!remote) return expected;
  const { deployment, creator, events, state, ...attempt } = remote;
  requireThat(same(attempt, copy.attempt) && events.length <= expected.length && events.every((event, i) => line(event) === expected[i]),
    'GitHub and this machine disagree about ' + copy.attempt.id + '. Compare both with the live site. Nothing was written');
  return expected.slice(events.length);
}
export async function recordGaps(id, { gh = github, dir = recordsDir } = {}) {
  return missing(load(dir, id), (await readAttempts(gh)).find(attempt => attempt.id === id));
}

const marker = '<!-- release-attempts:v1 -->';
const tagNotes = { pending: 'pending, because release tags are locked', created: 'at this commit', conflict: 'at another commit. Stop and compare it with the live site' };
function summary(attempts, tag) {
  const cell = ({ version, commit } = {}) => commit ? (version ?? 'Before these records') + ' at `' + commit.slice(0, 8) + '`' : 'Nothing';
  const rows = attempts.map(({ id, kind, digest, preparation, previous, planned, events, state }) => {
    const last = events.at(-1), run = '[' + preparation + '](../actions/runs/' + preparation + ')';
    return '| ' + [id, kind, (state ?? 'incomplete') + (last?.reason ? ' (' + last.reason + ')' : ''), last?.at ?? '', '`' + digest.slice(0, 12) + '`',
      run, cell(previous ?? {}), (last?.files ?? 0) + ' of ' + planned.files, last?.bytes ?? 0].join(' | ') + ' |';
  });
  const done = attempts.find(({ state }) => state === 'verified');
  return [marker, '### Release attempts', '', 'Commit: `' + attempts[0].commit + '`', '',
    '| Attempt | Kind | State | Time (UTC) | Package | Preparation | Live before, and recovery target | Files sent | Bytes sent |',
    '| --- | --- | --- | --- | --- | --- | --- | --- | --- |', ...rows, '',
    ...(done ? ['Verified live. Included changes: ' + done.changes.map(n => '#' + n).join(', ') + '.', '', 'Tag: ' + tagNotes[tag] + '.']
      : ['No attempt of this version is verified.']),
    '', 'The deployment records of this repository are the source. This comment only repeats them.'].join('\n');
}

async function sync(copy, { gh }) {
  const { attempt } = copy, { api } = gh;
  const find = async () => (await readAttempts(gh)).find(({ id }) => id === attempt.id);
  let remote = await find();
  const lines = missing(copy, remote);
  if (!remote) {
    // No status checks are named here, because preparation and the publisher have already verified this commit.
    const row = await api('/deployments', 'POST', { ref: attempt.commit, task: attempt.kind === 'rollback' ? 'deploy:rollback' : 'deploy',
      auto_merge: false, required_contexts: [], environment, production_environment: true, transient_environment: false,
      description: 'Release attempt ' + attempt.id, payload: attempt });
    requireThat(row?.sha === attempt.commit, 'GitHub recorded another commit');
    remote = await find();
    requireThat(remote, 'GitHub does not show the new record yet');
    missing(copy, remote);
  }
  // auto_inactive would replace the final state of the version before this one.
  for (const text of lines) await api('/deployments/' + remote.deployment + '/statuses', 'POST',
    { state: states[text.split(' ')[0]], description: text, environment, auto_inactive: false });
  const attempts = await readAttempts(gh);
  const [left] = missing(copy, attempts.find(({ id }) => id === attempt.id));
  requireThat(!left, 'GitHub does not show the whole record yet');
  await comment(attempt, attempts, gh);
}

// Anyone can comment on a public repository, so only a comment by an account that recorded an attempt of this issue is updated.
// GitHub's own label for the author depends on who asks: a private member of the organization can look like a stranger.
async function comment({ issue, version, commit }, attempts, { api, list }) {
  const path = '/issues/' + issue + '/comments';
  const mine = attempts.filter(attempt => attempt.issue === issue), writers = mine.map(({ creator }) => creator).filter(Boolean);
  const old = (await list(path)).find(c => c.body?.startsWith(marker) && writers.includes(c.user?.id));
  const body = summary(mine, await tagState(version, commit, { list }));
  if (!old) await api(path, 'POST', { body });
  else if (old.body !== body) await api('/issues/comments/' + old.id, 'PATCH', { body });
}

// A tag never says anything about what is live, and a missing one never changes an attempt.
async function tagState(version, commit, { list }) {
  const tag = (await list('/git/matching-refs/tags/' + version)).find(({ ref }) => ref === 'refs/tags/' + version);
  if (!tag) return 'pending';
  return tag.object?.type === 'commit' && tag.object.sha === commit ? 'created' : 'conflict';
}

// One durable marker per version in a pre-provisioned, repository-specific private folder.
// Even an interrupted write leaves the name reserved for manual investigation.
function reserveTag(dir, version, target) {
  requireThat(typeof dir === 'string' && isAbsolute(dir), 'A private tag reservation folder is required');
  let file;
  try { file = openSync(join(dir, version + '.reserved'), 'wx', 0o600); } catch (error) {
    if (error.code === 'EEXIST') throw Error('Version already reserved');
    throw error;
  }
  try {
    writeFileSync(file, JSON.stringify(target) + '\n');
    fsyncSync(file);
  } finally { closeSync(file); }
  const folder = openSync(dir, 'r');
  try { fsyncSync(folder); } finally { closeSync(folder); }
}

// Only a trusted caller can supply the separate administrative and App clients.
// No CLI or workflow supplies these capabilities. The normal path remains read-only.
export async function completeRelease(version, notes, { gh = github, authority } = {}) {
  const attempts = await readAttempts(gh);
  const attempt = attempts.find(row => row.version === version && row.state === 'verified');
  requireThat(attempt, 'Only a verified version gets a tag and a release');
  const tag = await tagState(version, attempt.commit, gh);
  requireThat(tag !== 'conflict', 'The tag ' + version + ' names another commit. Nothing was written');
  if (!authority) return tag;
  requireThat(typeof notes === 'string' && notes.includes(version), 'Use the prepared release notes');
  checkProse(notes);
  const { admin, app } = authority, pins = Object.freeze({ ...authority.pins });
  const inventory = async () => (await gh.list('/git/matching-refs/tags/')).map(row => row.ref);
  const refs = await inventory();
  const existing = 'refs/tags/' + version;
  requireThat(refs.filter(ref => ref === existing).length === (tag === 'created' ? 1 : 0), 'Tag inventory changed');
  const plan = tagPlan(pins, attempts, tag === 'created' ? refs.filter(ref => ref !== existing) : refs);
  requireThat(version === pins.version && attempt.commit === pins.commit && app.id === pins.appId,
    'Release or App does not match the reviewed pins');
  await auditTagPhase(admin, plan.locked);
  if (tag === 'pending') {
    // Reserve once before opening anything. A lost response must never trigger another POST.
    reserveTag(authority.reservations, version, plan.target);
    try {
      await admin.stage(structuredClone(plan.staged));
      await auditTagPhase(admin, plan.staged);
      await admin.open(structuredClone(plan.window));
      const request = { method: 'POST', path: '/git/refs', body: plan.target };
      const details = await auditTagPhase(admin, plan.window);
      checkTagRequest(pins, await readAttempts(gh), await inventory(), details, request);
      try {
        await app.api(request.path, request.method, request.body);
      } catch (error) {
        if (await tagState(version, attempt.commit, gh) !== 'created') throw error;
      }
    } finally {
      await admin.restore(structuredClone(plan.locked));
      await auditTagPhase(admin, plan.locked);
    }
  }
  // GitHub can implicitly create a missing tag when creating a Release.
  requireThat(await tagState(version, attempt.commit, gh) === 'created', 'Tag readback failed');
  verifiedTarget(pins, await readAttempts(gh));
  if (!(await gh.list('/releases')).some(({ tag_name }) => tag_name === version))
    await gh.api('/releases', 'POST', { tag_name: version, target_commitish: attempt.commit, name: version, body: notes, draft: false, prerelease: false });
  await comment(attempt, attempts, gh);
  return 'created';
}

async function record(copy, deps, advice) {
  try { await sync(copy, deps); } catch (cause) {
    throw Error(copy.attempt.id + ' is saved on this machine, but its GitHub record is incomplete: ' + cause.message + '. ' + advice +
      ' Then run: npm run release:record -- repair ' + copy.attempt.id, { cause });
  }
  return copy.attempt;
}
const stamp = now => now().toISOString().replace(/\.\d+Z$/, 'Z');

// Call this after the approval and before the first provider write. If it throws, send nothing.
// `approval` is any reference to the approval. Only its digest leaves this machine.
export async function openAttempt(input, { gh = github, dir = recordsDir, now = () => new Date() } = {}) {
  requireThat(typeof input.approval === 'string' && input.approval.length > 0, 'An attempt needs the reference of its approval');
  const { kind, issue, version, commit, digest } = input;
  const release = validateIssue(await gh.api('/issues/' + issue));
  requireThat(release.type === 'RELEASE' && release.summary === version, 'The RELEASE issue names another version');
  const attempts = await readAttempts(gh);
  let origin = null;
  for (const id of localIds(dir)) {
    const copy = load(dir, id), remote = attempts.find(attempt => attempt.id === id);
    if (!remote && isEarlier(copy)) origin = copy.attempt;
    else requireThat(!missing(copy, remote).length, 'Repair the record of ' + id + ' first');
  }
  const open = attempts.find(({ state }) => !['verified', 'failed'].includes(state));
  requireThat(!open, 'Attempt ' + open?.id + ' has no final result. Check the live site and settle it first');
  const live = liveAttempt(attempts), mine = attempts.filter(attempt => attempt.version === version);
  requireThat(attempts.every(attempt => (attempt.version === version) === (attempt.issue === issue)),
    'One RELEASE issue belongs to one version');
  requireThat(mine.every(attempt => attempt.commit === commit && attempt.digest === digest), 'A changed candidate needs a new version and RELEASE issue');
  requireThat(live?.version !== version, 'This version is already live');
  const before = mine.some(({ state }) => state === 'verified');
  requireThat(kind !== 'rollback' || before, 'Only a version that was verified before can be restored');
  requireThat(kind === 'rollback' || !before, 'Restore an earlier version as a rollback');
  const highest = attempts.filter(({ state }) => state === 'verified').map(attempt => attempt.version)
    .reduce((a, b) => a && newer(a, b) ? a : b, origin?.version ?? null);
  requireThat(kind === 'rollback' || !highest || newer(version, highest), 'Version must advance');
  const from = (...known) => known.some(record => record && input.previous && ['version', 'commit', 'digest'].every(name => input.previous[name] === record[name]));
  // `returned` says that the caller saw exactly the version before the first release live again.
  requireThat(!live || from(live, input.returned === true && kind === 'release' && beforeFirst(attempts)),
    'The live version differs from the last verified record');
  requireThat(live || !origin || input.previous?.commit === origin.commit, 'The live version differs from the release before this repository');
  const approval = sha256(input.approval);
  requireThat(!attempts.some(attempt => attempt.approval === approval), 'Every attempt needs its own approval');
  const number = Math.max(0, ...mine.map(({ id }) => Number(id.split('-')[1]))) + 1;
  const attempt = publicAttempt({ ...input, approval, previous: input.previous ?? null, id: version + '-' + number });
  const copy = { attempt, events: [{ name: 'authorized', at: stamp(now), files: 0, bytes: 0, evidence: null, reason: null }],
    local: [{ approval: input.approval }] };
  save(dir, copy);
  return record(copy, { gh }, 'Send nothing.');
}

// `event` is { name, files, bytes, reason, observed: { commit, digest }, providerVersion, evidence }.
// The totals count everything sent so far in this attempt.
export async function noteAttempt(id, event, { gh = github, dir = recordsDir, now = () => new Date() } = {}) {
  const copy = load(dir, id), { attempt, events } = copy, last = events.at(-1);
  const { name, files = last.files, bytes = last.bytes, reason = null, observed = null, providerVersion = null, evidence = null } = event;
  requireThat(next[last.name].includes(name), 'A release attempt cannot go from ' + last.name + ' to this event');
  requireThat(count(files) && count(bytes) && files >= last.files && bytes >= last.bytes, 'Transfer totals cannot shrink');
  requireThat(reason === null || /^[a-z][a-z-]{2,23}$/.test(reason), 'Use a short reason code');
  requireThat(name === 'verified' || name === 'started' || reason, 'Give the reason');
  if (last.name === 'authorized') requireThat(!files && !bytes, 'Record the start before the first write');
  const shows = target => observed !== null && target !== null && observed.commit === target.commit && observed.digest === target.digest;
  if (name === 'verified') requireThat(shows(attempt) && evidence, 'Only a live site that serves this commit and digest is a success');
  if (name === 'failed' && last.name !== 'authorized')
    requireThat(shows(attempt.previous) && evidence, 'A failure needs proof that the previous version is still live. Otherwise record it as unknown');
  copy.events.push({ name, at: stamp(now), files, bytes, evidence: evidence && sha256(JSON.stringify(evidence)).slice(0, 32), reason });
  copy.local.push({ observed, providerVersion, evidence });
  save(dir, copy);
  return record(copy, { gh }, name === 'started' ? 'Send nothing.' : 'Do not deploy again.');
}

// Adds only what GitHub lacks. It never starts an attempt and never contacts the provider.
export async function repairAttempt(id, { gh = github, dir = recordsDir } = {}) {
  const copy = load(dir, id);
  requireThat(!isEarlier(copy), id + ' was released before this repository began. Its record stays on this machine only');
  await sync(copy, { gh });
  return copy.attempt;
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
  const [command, id, ...rest] = process.argv.slice(2);
  if (command === 'show' && !id) {
    const attempts = await readAttempts();
    for (const { id, kind, state, commit, events } of attempts) console.log([id, kind, state ?? 'incomplete', commit, events.at(-1)?.at].join(' '));
    if (!attempts.length) console.log('No release attempts are recorded');
  } else if (command === 'repair' && id && !rest.length) {
    await repairAttempt(id);
    console.log('The GitHub record of ' + id + ' is complete');
  } else throw Error('Use: show, or repair <version>-<attempt>');
}
