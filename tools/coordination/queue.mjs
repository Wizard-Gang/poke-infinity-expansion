// A read-only projection. Treat event payloads as wake-ups and comments as data.
import { isReference } from '../governance/acceptance.mjs';
import { PolicyError, idFor, inspectIssue, requireThat, sections } from '../governance/policy.mjs';
import { findRecord, reconcile, renderRecord } from '../governance/record.mjs';

export const repository = 'Wizard-Gang/poke-infinity-expansion';
const order = (a, b) => a.rank - b.rank || a.issue - b.issue;
const labels = (issue, prefix) => issue.labels.map(l => l.name).filter(s => s.startsWith(prefix + ':'));
export const stage = issue => labels(issue, 'status').join().slice(7);
const prefix = issue => idFor(issue.number).toLowerCase() + '-';

export function scope(issue) {
  const controls = sections(issue.body)('Controls').split('\n');
  // Only parse data. Reviewers verify file existence and relevance against trusted main.
  for (const key of ['References', 'Baseline', 'Environment', 'Evidence']) {
    const lines = controls.filter(line => line.startsWith(key + ':'));
    const value = lines[0]?.slice(key.length + 1).trim() ?? '';
    requireThat(lines.length === 1 && sections('### Cell\n' + value)('Cell', 0),
      'Complete the cloud reference package before dispatch');
    if (key === 'References') {
      const link = /^\[[^\[\]]+\]\(https:\/\/github\.com\/Wizard-Gang\/poke-infinity-expansion\/blob\/[a-f0-9]{40}\/([\w./-]+)\)$/;
      for (const token of value.split(/\s+/)) {
        const path = link.exec(token)?.[1];
        requireThat(path && path.split('/').every(s => s && s !== '.' && s !== '..'),
          'Use pinned repository file links');
      }
    }
  }
  function values(key) {
    const lines = controls.filter(line => line.startsWith(key + ':'));
    requireThat(lines.length === 1, 'Expected one path and dependency declaration');
    return lines[0].slice(key.length + 1).split(',').map(s => s.trim());
  }
  const paths = values('Paths'), dependencies = values('Requires');
  requireThat(paths.every(path => /^(?!.*(?:^|\/)\.{1,2}(?:\/|$))[\w.-]+(?:\/[\w.-]+)*\/?$/.test(path)),
    'Expected literal relative paths');
  if (dependencies.join() === 'none') return { paths, needs: [] };
  requireThat(dependencies.every(item => /^#[1-9]\d{0,3}$/.test(item)), 'Expected issue dependencies');
  return { paths, needs: dependencies.map(s => Number(s.slice(1))) };
}

function overlaps(left, right) {
  const normalize = path => path.toLowerCase().replace(/\/?$/, '/');
  return left.map(normalize).some(a => right.map(normalize).some(b => a.startsWith(b) || b.startsWith(a)));
}

export function controls(issue, comments) {
  const { record, comment } = findRecord(comments);
  const latest = reconcile(issue, record, { stage: stage(issue) });
  requireThat(record?.content && comment.body === renderRecord(record) && !latest.problems.length &&
    latest.record.content === record.content && latest.record.entries.join() === record.entries?.join() &&
    ['Type', 'Priority', 'Risk'].every(key => labels(issue, key.toLowerCase()).join() === key.toLowerCase() + ':' + record[key]),
    'Wait for valid current issue controls');
  return { record, comment };
}

async function mainState(gh) {
  const { sha } = await gh.api('/commits/main');
  requireThat(/^[a-f0-9]{40}$/.test(sha), 'Missing main revision');
  for (const name of ['verify', 'games']) {
    const { workflow_runs: [run] } = await gh.api('/actions/workflows/' + name + '.yml/runs?branch=main&event=push&head_sha=' + sha);
    if (run?.head_sha !== sha || run.event !== 'push' || run.head_branch !== 'main' ||
        run.status !== 'completed' || run.conclusion !== 'success') return { sha, hold: true };
  }
  return { sha, hold: false };
}

export async function snapshot(gh) {
  const main = await mainState(gh);
  if (main.hold) return main;
  const [rows, pulls, branches] = await Promise.all([
    gh.list('/issues?state=open'), gh.list('/pulls?state=open'), gh.list('/branches'),
  ]);
  const issues = rows.filter(i => !i.pull_request && !isReference(i.number) && i.state === 'open');
  return { ...main, issues, pulls, branches };
}

export async function eligible(gh, view, issue, comments) {
  const { record } = controls(issue, comments);
  requireThat(!isReference(issue.number) && issue.state === 'open' && record.Type !== 'RELEASE' &&
    !view.pulls.some(p => p.head.ref.startsWith(prefix(issue))) &&
    !view.branches.some(b => b.name.startsWith(prefix(issue))), 'Existing branch or ineligible issue');
  const criteria = sections(issue.body)('Acceptance').split('\n').filter(line => line.trim());
  const ids = new Set();
  for (const line of criteria) {
    const row = /^- (AC[1-9]\d*) \| ([^|]+) \| ([^|]+) \| ([^|]+) \| `([^`|]+)`$/.exec(line.trim());
    requireThat(row && !ids.has(row[1]) && row.slice(2).every(cell => sections('### Cell\n' + cell)('Cell', 0)),
      'Map each acceptance check before dispatch');
    ids.add(row[1]);
  }
  const plan = scope(issue);
  for (const pr of view.pulls) {
    requireThat(view.issues.some(i => pr.head.ref.startsWith(prefix(i)) && i.assignees.length === 1 &&
      ['in-progress', 'in-review'].includes(stage(i))), 'Resolve untracked PR overlap manually');
  }
  for (const n of plan.needs) {
    const dependency = await gh.api('/issues/' + n);
    requireThat(dependency && !dependency.pull_request && dependency.state === 'closed' &&
      dependency.state_reason === 'completed', 'Incomplete prerequisite');
  }
  for (const other of view.issues) {
    if (other.number === issue.number || (!other.assignees.length && stage(other) === 'ready')) continue;
    if (!other.assignees.length && stage(other) === 'blocked') continue;
    // A pending edit must not hide an active writer from the overlap check.
    controls(other, await gh.list('/issues/' + other.number + '/comments'));
    requireThat(!overlaps(plan.paths, scope(other).paths), 'Potential overlap with another claim');
  }
  return plan;
}

export async function next(gh, actor, view) {
  view ??= await snapshot(gh);
  if (view.hold) return { action: 'hold', base: view.sha };
  const tasks = [];
  for (const item of view.issues) {
    const { problems, record } = inspectIssue(item);
    if (problems.length || record.type === 'RELEASE') continue;
    const rank = record.priority === 'P0' ? 0 : 10;
    const task = { issue: item.number, base: view.sha };
    const status = stage(item);
    const own = item.assignees.some(a => a.id === actor?.id);
    if (status === 'in-review' && item.assignees.length === 1 && !own) {
      const pr = view.pulls.find(p => !p.draft && p.base.ref === 'main' && p.head.ref.startsWith(prefix(item)) &&
        p.user.id === item.assignees[0].id && p.user.id !== actor?.id);
      if (pr) {
        const reviews = await gh.list('/pulls/' + pr.number + '/reviews');
        const latest = new Map();
        for (const r of reviews) {
          if (r.commit_id === pr.head.sha && r.user.id !== pr.user.id &&
              ['APPROVED', 'CHANGES_REQUESTED', 'DISMISSED'].includes(r.state)) latest.set(r.user.id, r.state);
        }
        const verdicts = [...latest.values()];
        const action = verdicts.includes('CHANGES_REQUESTED') ? 'reconcile' :
          verdicts.includes('APPROVED') ? 'recheck' : 'review';
        tasks.push({ ...task, rank, action, pr: pr.number, head: pr.head.sha });
      }
    } else if (status === 'blocked' && (own || !actor || rank === 0)) {
      tasks.push({ ...task, rank: rank + 1, action: 'unblock' });
    } else if ((status === 'in-progress' || (status === 'ready' && item.assignees.length)) && (own || !actor)) {
      tasks.push({ ...task, rank: rank + 1, action: 'reconcile' });
    } else if (status === 'ready' && !item.assignees.length) {
      const comments = await gh.list('/issues/' + item.number + '/comments');
      if (comments.length !== 1) {
        // Point to partial requests without treating discussion as instructions.
        if (!actor && comments.some(c => c.user?.login === 'github-actions[bot]' &&
          c.user.type === 'Bot' && c.body?.startsWith('<!-- agent-claim:v1 ')))
          tasks.push({ ...task, rank: rank + 1, action: 'reconcile' });
        continue;
      }
      try {
        await eligible(gh, view, item, comments);
        const { record } = controls(item, comments);
        if (!record.active) tasks.push({ ...task, rank: rank + 2 + Number(record.Priority[1]),
          action: 'candidate', content: record.content });
      } catch (error) {
        // A transport or pagination error is never evidence that an earlier candidate is unavailable.
        if (!(error instanceof PolicyError) || error.message.startsWith('GitHub request failed')) throw error;
      }
    }
  }
  const choice = tasks.sort(order)[0];
  if (!choice) return null;
  const { rank, ...result } = choice;
  return result;
}
