import { isReference } from './acceptance.mjs';
// Runs only from trusted default-branch code. Never checkout a PR or execute event content.
import { pathToFileURL } from 'node:url';
import * as github from './api.mjs';
import { canonicalTitle, numberedTitle, requireThat, stages, PolicyError } from './policy.mjs';
import { findRecord, reconcile, renderRecord, startingPoint } from './record.mjs';
import { linkedIssue, verify } from './pull.mjs';

const claimAdvice = 'Assign exactly one account, keep one status label and then set `status:in-progress`.';

export async function intake(number, payload = {}, { api, list } = github) {
  const path = '/issues/' + number;
  const issue = await api(path);
  if (issue.pull_request) return;
  const { comment, record: stored } = findRecord(await list(path + '/comments'));
  const before = payload.action === 'edited' ? payload.changes?.body?.from : undefined;
  let title = numberedTitle(issue);
  try { title = canonicalTitle(issue); } catch (err) {
    if (!(err instanceof PolicyError)) throw err; // reconcile reports it
  }
  const accepted = stored ?? (payload.action === 'opened' ? null : startingPoint({ ...issue, title }, before));
  const existing = issue.labels.map(l => l.name);
  const labels = existing.filter(l => !/^(?:type|priority|risk|status):/.test(l));
  const claims = existing.filter(n => n.startsWith('status:'));
  const current = claims[0]?.slice(7);
  const working = claims.some(n => ['status:in-review', 'status:in-progress'].includes(n));
  const owned = issue.assignees.length === 1;
  const reference = isReference(number);
  const stage = reference ? 'blocked' :
    claims.length === 1 && stages.includes(current) && (owned || !working) ? current : 'ready';
  const { problems, record } = reconcile({ ...issue, title }, accepted, { stage });
  if (problems.length) {
    if (issue.state === 'open') labels.push('status:blocked');
    // Messages are fixed text. Never log a submitted value.
    for (const text of problems) console.error(text);
  } else {
    labels.push('risk:' + record.Risk, 'type:' + record.Type, 'priority:' + record.Priority);
    if (issue.state === 'open') labels.push('status:' + stage);
  }

  const fresh = await api(path);
  requireThat(fresh.updated_at === issue.updated_at, 'Issue changed during intake. Retry.');
  // Save the record before the labels, because the labels are the fallback for a missing record.
  const notice = reference ? 'Keep this reference unassigned. Open a separate issue for implementation.' :
    !problems.length && issue.state === 'open' && working && stage === 'ready' ? claimAdvice : undefined;
  const body = renderRecord(record, problems, notice);
  if (!comment) await api(path + '/comments', 'POST', { body });
  else if (comment.body !== body) await api('/issues/comments/' + comment.id, 'PATCH', { body });
  const changed = JSON.stringify([...existing].sort()) !== JSON.stringify([...labels].sort());
  const clear = reference && issue.state === 'open' && issue.assignees.length > 0;
  if (clear || changed || title !== issue.title)
    await api(path, 'PATCH', { ...(clear && { assignees: [] }), ...(title !== issue.title && { title }), ...(changed && { labels }) });
  requireThat(!problems.length, 'Incomplete issue. Correct the fields and set status:ready after validation.');
}

export async function refresh(number, gh = github) {
  const { api, list } = gh;
  const pr = await api('/pulls/' + number);
  if (pr.state !== 'open' || pr.base.ref !== 'main') return;
  const post = (state, description) => api('/statuses/' + pr.head.sha, 'POST', {
    state, description, context: 'issue-policy',
    target_url: process.env.GITHUB_SERVER_URL + '/' + process.env.GITHUB_REPOSITORY + '/actions/runs/' + process.env.GITHUB_RUN_ID,
  });
  await post('pending', 'Rechecking the live issue and pull request');
  try {
    // An issue from before the controls comment gets its record here.
    const linked = linkedIssue(pr);
    if (!findRecord(await list('/issues/' + linked + '/comments')).record) await intake(linked, {}, gh);
    await verify(pr, { gh, strict: true });
    await post('success', 'Issue, PR and commits agree');
  } catch (err) {
    await post('failure', 'Change record is invalid or incomplete');
    throw err;
  }
}

export async function run(payload, gh = github) {
  if (payload.pull_request) return refresh(payload.number, gh);
  const number = payload.issue.number;
  let error;
  try { await intake(number, payload, gh); } catch (err) { error = err; }
  for (const pr of await gh.list('/pulls?state=open&base=main')) {
    // A branch can only be valid for its own ID. Recheck it even after a title edit.
    const prefix = 'id-' + String(number).padStart(4, '0') + '-';
    if (!pr.head.ref.startsWith(prefix)) continue;
    try { await refresh(pr.number, gh); } catch (err) { error = err; }
  }
  if (error) throw error;
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) await run(github.event());
