import { checkEvidence } from './acceptance.mjs';
import * as github from './api.mjs';
import { checkPusher, requireThat, subject, validatePull } from './policy.mjs';
import { findRecord, reconcile, staleApproval } from './record.mjs';

const { api, event } = github;

// GitHub lists at most 3,000 files of a pull request. A larger import is compared by Git tree instead.
export const listLimit = 3000;
// Git gives every empty tree this ID. GitHub answers 404 for it, although the first commit of main can have it.
export const emptyTree = '4b825dc642cb6eb9a060e54bf8d69288fbee4904';
export async function treePaths(before, after, get = api) {
  const paths = [];
  async function entries(sha) {
    if (!sha || sha === emptyTree) return new Map();
    const tree = await get('/git/trees/' + sha);
    requireThat(!tree.truncated, 'Incomplete Git tree');
    return new Map(tree.tree.map(item => [item.path, item]));
  }
  async function added(sha, prefix) {
    const all = await get('/git/trees/' + sha + '?recursive=1');
    if (!all.truncated) {
      for (const item of all.tree) if (item.type !== 'tree') paths.push(prefix + item.path);
    } else await walk(null, sha, prefix);
  }
  async function walk(left, right, prefix) {
    const [a, b] = await Promise.all([entries(left), entries(right)]);
    for (const name of new Set([...a.keys(), ...b.keys()])) {
      const [x, y] = [a.get(name), b.get(name)];
      if (x?.sha === y?.sha && x?.mode === y?.mode) continue;
      for (const item of [x, y]) if (item && item.type !== 'tree') paths.push(prefix + name);
      const [from, to] = [x, y].map(item => (item?.type === 'tree' ? item.sha : null));
      if (from && to) await walk(from, to, prefix + name + '/');
      else if (from || to) await added(from || to, prefix + name + '/');
    }
  }
  await walk(before, after, '');
  return [...new Set(paths)];
}

async function changedPaths(pr, { api, list }) {
  if (pr.changed_files < listLimit) return (await list('/pulls/' + pr.number + '/files')).map(f => f.filename);
  const { merge_base_commit: base } = await api('/compare/' + pr.base.sha + '...' + pr.head.sha + '?per_page=1');
  const head = await api('/git/commits/' + pr.head.sha);
  return treePaths(base.commit.tree.sha, head.tree.sha, api);
}

export const linkedIssue = pr => subject(pr.title).number;

// The trusted workflow is strict: it needs the issue controls record. The read-only check of a
// proposed branch accepts a missing one, because only the trusted workflow can create it.
export async function verify(pr, { gh = github, strict = false } = {}) {
  const { api, list } = gh;
  const number = linkedIssue(pr);
  const [issue, commits, paths, comments, reviews] = await Promise.all([
    api('/issues/' + number),
    list('/pulls/' + pr.number + '/commits'),
    changedPaths(pr, gh),
    list('/issues/' + number + '/comments'),
    list('/pulls/' + pr.number + '/reviews'),
  ]);
  const record = validatePull(pr, issue, commits, paths);
  checkEvidence(issue, pr);
  const { record: accepted } = findRecord(comments);
  requireThat(accepted || !strict, 'Missing issue controls record. Rerun the live issue validation');
  if (accepted) {
    const stage = issue.labels.map(l => l.name).find(n => n.startsWith('status:'))?.slice(7);
    const { problems, record: latest } = reconcile(issue, accepted, { stage });
    requireThat(!problems.length, problems[0]);
    requireThat(!staleApproval(latest, reviews),
      'The issue changed after an approval. Get a new review or dismiss the old one, then rerun this check');
  }
  const source = pr.head.repo?.full_name;
  requireThat(source, 'Missing PR source repository');
  const ref = encodeURIComponent('refs/heads/' + pr.head.ref);
  const activity = await api('/activity?direction=desc&per_page=100&ref=' + ref, 'GET', undefined, source);
  checkPusher(pr, activity, process.env.TRUSTED_PUSHER_IDS);
  return record;
}

// The title and text come from GitHub at this moment and not from the event. Several events can run at once,
// and each run has to give the answer for the pull request as it is now.
export async function verifyEvent(payload = event(), gh = github) {
  const pr = await gh.api('/pulls/' + payload.number);
  requireThat(pr.head.sha === payload.pull_request.head.sha, 'PR changed during validation');
  const result = await verify(pr, { gh });
  console.log(result.id, result.type, result.priority, result.risk, 'verified at', pr.head.sha);
}
