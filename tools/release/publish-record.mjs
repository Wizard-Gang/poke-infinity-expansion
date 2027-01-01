// Ties one publish to the RELEASE issue, to the preparation run that froze the commit (#21) and to its GitHub record (#23).
import { execFileSync } from 'node:child_process';
import { readdirSync, readFileSync } from 'node:fs';
import { join } from 'node:path';
import * as github from '../governance/api.mjs';
import { base } from '../governance/freeze.mjs';
import { subject, validateIssue, versionPattern } from '../governance/policy.mjs';
import { need, readPackage, sha256 } from './publish-package.mjs';
import { beforeFirst, liveAttempt, noteAttempt, openAttempt, readAttempts, recordsDir, repairAttempt } from './record.mjs';

const git = (...args) => execFileSync('git', args, { encoding: 'utf8' }).trimEnd();

// One request of the Mac queue in its private folder, such as 1234-1. The watcher keeps what it validated in status.json. What
// happened to it afterwards is in requests/, and only a request that was built, tested and never invalidated can be published.
export function queuedRequest(dir, key) {
  need(/^[1-9]\d*-1$/.test(key), 'Name a request of the queue, such as 1234-1');
  const read = name => JSON.parse(readFileSync(join(dir, name), 'utf8'));
  const { state } = read('requests/' + key + '.json'), prepared = read('status.json').candidates?.[key];
  need(state === 'awaiting owner approval', 'The request ' + key + ' is not ready: ' + state);
  need(prepared?.run + '-1' === key, 'The queue does not know the request ' + key);
  return prepared;
}

// `prepared` is the request that the Mac queue validated.
export function checkPreparation(prepared, { commit }, issue) {
  const { sha, issue: number, version, digest, run, attempt, action } = prepared ?? {};
  need(action === 'prepare' && attempt === 1 && Number.isSafeInteger(run) && run > 0 && versionPattern.test(version ?? '') && /^[0-9a-f]{64}$/.test(digest ?? ''),
    'The preparation of this release is incomplete');
  need(sha === commit, 'The package is not from the commit that was frozen');
  need(number === issue, 'The preparation belongs to another release issue');
  return prepared;
}

// Reads the issue again each time. An edit after the preparation makes the request invalid.
// Only the Mac queue checks who is assigned.
export const releaseRequest = (prepared, { api } = github) => async number => {
  const issue = await api('/issues/' + number), { type, summary } = validateIssue(issue);
  need(!issue.pull_request && summary === prepared.version && sha256(issue.title + '\n' + issue.body) === prepared.digest,
    'The release issue changed after the preparation');
  need(!issue.labels?.some(({ name }) => name === 'status:blocked'), 'The release issue is blocked');
  return { number: issue.number, state: issue.state, type };
};

// The issues in this version: every commit on main since the version before it, or since the empty first commit.
export function includedChanges(commit, live, run = git) {
  const from = live?.commit ?? base;
  run('merge-base', '--is-ancestor', from, commit);
  const subjects = run('log', '--first-parent', '--reverse', '--format=%s', from + '..' + commit).split('\n').filter(Boolean);
  return [...new Set(subjects.map(text => subject(text.replace(/ \(#\d+\)$/, '')).number))];
}

// `finish` and `unclear` need nothing but the attempt, so they also work after a crash.
export function attemptRecord({ prepared, gh = github, dir = recordsDir, now = () => new Date(), changes = includedChanges } = {}) {
  const deps = { gh, dir, now };
  // Found by the digest of its approval, because a crash can come before anything else about the record is known.
  function saved({ approval }) {
    let names;
    try { names = readdirSync(dir).filter(name => name.endsWith('.json')); } catch (error) {
      if (error.code === 'ENOENT') return null;
      throw error;
    }
    return names.map(name => JSON.parse(readFileSync(join(dir, name), 'utf8'))).find(({ attempt }) => attempt.approval === sha256(approval)) ?? null;
  }
  async function note(attempt, name, more) {
    const copy = saved(attempt), last = copy?.events.at(-1).name;
    // Nothing was recorded and nothing was sent.
    if (!copy) return need(attempt.sent.files === 0 && attempt.sent.bytes === 0, 'This machine has lost the record of the attempt');
    const id = copy.attempt.id;
    if (last === name) return void await repairAttempt(id, deps);
    // A failed GitHub request can leave the start unrecorded. Nothing is sent then.
    await noteAttempt(id, { name, ...attempt.sent, ...more }, deps);
  }
  return {
    // Read before the approval is spent. `returned` says that the version before the first release is live again, by hand.
    async history({ kind, commit, digest }, prior, returned = false) {
      const attempts = await readAttempts(gh), live = liveAttempt(attempts), first = beforeFirst(attempts), { previous } = prepared;
      if (kind === 'rollback') {
        // The way back belongs to the release that was live before, with its issue, its preparation and its changes.
        const earlier = attempts.find(attempt => attempt.state === 'verified' && attempt.version === prepared.version && attempt.commit === commit && attempt.digest === digest);
        need(earlier?.preparation === prepared.run, 'The records do not show that this version was live');
        need(live.commit === prior.commit && live.digest === prior.digest, 'The live version is not the last recorded one');
        return { version: live.version, changes: earlier.changes };
      }
      // The preparation covers the changes since its own previous version, so that has to be the live one still.
      // The first release has no record before it: the queue then names the live site by its digest.
      need(live ? previous === live.version : /^live-[0-9a-f]{16}$/.test(previous ?? ''), 'The live version changed since the preparation');
      // No record shows that way back, so the last one still names the version that was live before it. Players get every change again.
      if (returned && first?.commit === prior.commit && first.digest === prior.digest)
        return { version: null, changes: changes(commit, null), returned };
      need(!live || (live.commit === prior.commit && live.digest === prior.digest), 'The live version is not the last recorded one');
      return { version: live?.version ?? null, changes: changes(commit, live) };
    },
    // If it throws, nothing may be sent.
    async start(attempt, { version, changes, returned }) {
      const { commit, digest } = attempt.prior;
      const { id } = await openAttempt({ kind: attempt.kind, issue: attempt.issue, version: prepared.version, commit: attempt.commit, digest: attempt.digest,
        preparation: prepared.run, approval: attempt.approval, previous: { version, commit, digest },
        planned: { ...attempt.planned, sha256: attempt.plan }, changes, returned }, deps);
      await noteAttempt(id, { name: 'started' }, deps);
    },
    unclear: (attempt, evidence = null) => note(attempt, 'unknown', { reason: 'result-unclear', evidence }),
    // `evidence` is what was seen at the provider and on the site. It stays on this machine.
    finish: (attempt, evidence) => attempt.outcome === 'live'
      ? note(attempt, 'verified', { observed: { commit: attempt.commit, digest: attempt.digest }, evidence })
      : note(attempt, 'failed', { reason: 'stopped', observed: attempt.prior, evidence }),
  };
}

// Everything about one release that the publisher takes from this machine and from GitHub.
export function loadRelease(dir, prepared, issue, { gh = github, verify, ...deps } = {}) {
  const report = JSON.parse(readFileSync(dir + '.report.json', 'utf8')), candidate = readPackage(dir, report, verify);
  checkPreparation(prepared, candidate, issue);
  return { candidate, report, issue, request: releaseRequest(prepared, gh), record: attemptRecord({ prepared, gh, ...deps }) };
}
