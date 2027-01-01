import { createHash } from 'node:crypto';
import { liveAttempt } from '../release/record.mjs';
import { mergedTitle, releaseNotes, requireThat, sections, subject, validateIssue, versionPattern } from './policy.mjs';

export const base = '6694804778164af50bf6ac7722c0af03a1655240';
export const repository = 'Wizard-Gang/pokeinfinity-expansion';
// The accounts whose approval counts for a High risk change, by GitHub account ID, because a name can change hands.
// GitHub's own label for a reviewer depends on who asks: a private member of the organization looks like any contributor.
export const reviewers = new Set([133987671, 268703024]);
const gates = [['verify.yml', 470444369], ['games.yml', 470885371]];

export function authorize(run, issue, actor) {
  requireThat(run.event === 'workflow_dispatch' && run.head_branch === 'main' &&
    run.workflow_id === 470782671 && run.path === '.github/workflows/release.yml' && run.run_attempt === 1 &&
    run.repository.id === 1520818646 && run.repository.full_name === repository && run.head_repository.id === run.repository.id &&
    run.actor.id === actor && run.triggering_actor.id === actor &&
    Number.isSafeInteger(actor) && actor > 0, 'Invalid dispatch');
  const record = validateIssue(issue);
  requireThat(record.type === 'RELEASE' && issue.state === 'open' &&
    issue.assignees?.length === 1 && issue.assignees[0].id === actor &&
    !issue.labels.some(label => label.name === 'status:blocked'), 'Open assigned release required');
  return record.summary;
}

export async function select(history, cutoff, get) {
  const excluded = [];
  for (const sha of history) {
    const checks = [];
    for (const [file, id] of gates) {
      const path = '/actions/workflows/' + file + '/runs?event=push&branch=main&head_sha=' + sha;
      const { workflow_runs: [run] } = await get(path);
      if (!run || run.workflow_id !== id || run.event !== 'push' || run.head_branch !== 'main' ||
          run.head_sha !== sha || run.status !== 'completed' || run.conclusion !== 'success' ||
          !(Date.parse(run.updated_at) <= Date.parse(cutoff))) break;
      checks.push({ file, run: run.id, completed: run.updated_at });
    }
    if (checks.length === gates.length) return { sha, checks, excluded };
    excluded.push(sha);
  }
  throw new Error('No verified main revision at dispatch');
}

export async function entry(hash, body, get, list) {
  const pulls = await get('/commits/' + hash + '/pulls');
  const message = mergedTitle(body, hash, pulls);
  const pr = pulls.find(p => p.merged_at && p.base.ref === 'main' && p.merge_commit_sha === hash);
  const { number } = subject(message);
  const issue = await get('/issues/' + number);
  const fields = sections(pr.body);
  const { risk } = validateIssue(issue);
  requireThat(fields('Issue') === 'Closes #' + number && fields('Risk') === risk, 'Issue evidence mismatch');
  if (risk === 'High') {
    fields('Recovery', 12);
    const reviews = await list('/pulls/' + pr.number + '/reviews');
    requireThat(reviews.some(r => r.state === 'APPROVED' &&
      reviewers.has(r.user?.id) && r.user.id !== pr.user.id &&
      r.commit_id === pr.head.sha && Date.parse(r.submitted_at) <= Date.parse(pr.merged_at)),
    'Missing independent review of high-risk recovery');
  }
  return { message, issue, hash, pull: pr.number };
}

// The previous version needs its tag, so preparation stops while the records know a release that no tag shows.
// Otherwise the next release would count as the first one. `tags` has the version and commit of each version tag, newest first.
function checkRecords(attempts, tags) {
  for (const { id, version, commit, state } of attempts) {
    requireThat(['verified', 'failed'].includes(state), 'Release attempt ' + id + ' has no final result. Settle it first');
    if (state !== 'verified') continue;
    const tag = tags.find(tag => tag.version === version);
    requireThat(tag, 'The tag of the verified release ' + version + ' is pending. Create it before preparing another release. See docs/tag-safeguards.md');
    requireThat(tag.sha === commit, 'The tag ' + version + ' names another commit than its verified release');
  }
}

export async function freeze({ run, issue, actor, history, tags, attempts, live, get, list, message }) {
  const version = authorize(run, issue, actor);
  checkRecords(attempts, tags);
  // The version that is live, also when a rollback made an earlier one live again. checkRecords has compared its commit.
  const current = liveAttempt(attempts);
  const previous = current ? tags.find(tag => tag.version === current.version) : tags[0];
  requireThat(history[0] === run.head_sha && history.at(-1) === base, 'Incomplete dispatch history');
  const boundary = previous ? history.indexOf(previous.sha) : history.length - 1;
  requireThat(boundary >= 0 && (previous ? versionPattern.test(previous.version) && live === previous.version :
    /^live-[a-f0-9]{16}$/.test(live)), 'Previous live record does not match the live version');
  const request = { run: run.id, requested: run.created_at, dispatch: run.head_sha,
    releaseIssue: issue.number, version, previous: live, published: false,
    issueDigest: createHash('sha256').update(issue.title + '\n' + issue.body).digest('hex') };
  if (previous) {
    if (version === live) return { ...request, sha: previous.sha, action: 'noop' };
    // Above every earlier version, including one that was rolled back.
    const before = tags[0].version.slice(1).split('.').map(BigInt);
    const after = version.slice(1).split('.').map(BigInt);
    const i = after.findIndex((n, pos) => n !== before[pos]);
    requireThat(i >= 0 && after[i] > before[i], 'Version must advance');
  }
  const selected = await select(history.slice(0, boundary), run.created_at, get);
  const changes = [];
  for (const hash of history.slice(selected.excluded.length, boundary).reverse())
    changes.push(await entry(hash, message(hash), get, list));
  return { ...request, ...selected, action: 'prepare', notes: releaseNotes(issue, changes),
    changes: changes.map(c => ({ issue: c.issue.number, pull: c.pull, sha: c.hash })),
    rollback: 'Retain the verified live package for ' + live + '. Invalidate this request on mismatch.',
    omissions: 'Package, browser and delivery checks are separate. No publication.' };
}
