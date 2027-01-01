import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { pathToFileURL } from 'node:url';
import * as github from '../governance/api.mjs';
import { intake } from '../governance/ledger.mjs';
import { idFor, requireThat } from '../governance/policy.mjs';
import { controls, eligible, next, repository, snapshot, stage } from './queue.mjs';

export { next };
const isBot = note => note.user?.login === 'github-actions[bot]' && note.user.type === 'Bot';
const board = '/issues/2';
const url = 'https://github.com/' + repository;

function validate(request, actor) {
  requireThat(actor?.type === 'User' && Number.isSafeInteger(actor.id) && actor.id > 0 &&
    /^[a-z\d-]+$/i.test(actor.login) && typeof request?.request === 'string' &&
    /^[a-f0-9]{32}$/.test(request.request) && typeof request.content === 'string' &&
    /^[a-f0-9]{16}$/.test(request.content) && typeof request.base === 'string' &&
    /^[a-f0-9]{40}$/.test(request.base) && typeof request.handle === 'string' &&
    /^[a-z\d]{1,20}$/.test(request.handle), 'Invalid claim request');
  return idFor(request.issue).toLowerCase() + '-work';
}

// A request identifies an attempt, never a credential or permission. Only the
// original actor may retry, with the same handle. The handle is a label for readers. The board is a pointer, never proof of ownership.
async function inspect(request, actor, gh) {
  const branch = validate(request, actor);
  const { issue: number, base, content, handle } = request;
  const path = '/issues/' + number;
  const access = await gh.api('/collaborators/' + actor.login + '/permission');
  requireThat(access.user.id === actor.id && ['write', 'admin', 'maintain'].includes(access.permission),
    'Writer permission required');
  const view = await snapshot(gh);
  requireThat(!view.hold && view.sha === base, 'Recheck main and both push runs');
  const [issue, comments, boardIssue, messages] = await Promise.all([
    gh.api(path), gh.list(path + '/comments'), gh.api(board), gh.list(board + '/comments'),
  ]);
  requireThat(issue.number === number && view.issues.some(i => i.number === number) &&
    boardIssue.state === 'open' && !boardIssue.assignees.length, 'Recheck the work issue and board');
  const { record, comment } = controls(issue, comments);
  requireThat(content === record.content, 'Changed requirements');
  const plan = await eligible(gh, view, issue, comments);
  const key = createHash('sha256').update([actor.id, handle, number, base, content, request.request].join('/')).digest('hex');
  const intent = '<!-- agent-claim:v1 ' + key + ' -->\n' +
    handle + '-' + actor.login + ' claimed it\n\n' +
    'Claim request for `' + branch + '` at `' + base + '`. Paths `' + plan.paths.join('`, `') +
    '`. Dependencies ' + (plan.needs.map(n => '#' + n).join(', ') || 'none') + '. Verify the assignment and #2 before editing.';
  const extras = comments.filter(c => c.id !== comment.id);
  const source = extras[0];
  requireThat(!extras.length || (extras.length === 1 && isBot(source) && source.body === intent),
    'Competing request or discussion. Coordinate on the issue');
  const owners = issue.assignees;
  const owned = owners.length === 1 && owners[0].id === actor.id;
  const status = stage(issue);
  const taking = '**TAKING** #' + number + ' · base `' + base + '` · [claim](' + url + '/issues/' +
    number + '#issuecomment-' + source?.id + ') · Writer to verify the claim before editing `' + branch + '`.';
  const posts = messages.filter(m => m.body?.startsWith('**TAKING** #' + number + ' ') && m.body.includes(base));
  requireThat(!messages.some(m => /^\*\*(BLOCKED|HANDOFF|REVIEW|MERGED|DONE)\*\* /.test(m.body) &&
    m.body.split(' ')[1] === '#' + number && (!posts.length || m.id > posts[0].id)),
    'Reconcile the later board transition manually');
  requireThat(!posts.length || (posts.length === 1 && source && isBot(posts[0]) && posts[0].body === taking),
    'Conflicting board pointer. Reconcile manually');
  requireThat((status === 'ready' && !record.active && (!owners.length || owned)) ||
    (status === 'in-progress' && owned), 'Unexpected owner or status');
  if (!source) {
    requireThat(!owners.length && status === 'ready', 'Claim already exists');
    const choice = await next(gh, actor, view);
    requireThat(choice?.action === 'candidate' && choice.issue === number && choice.content === content,
      'Another action has priority');
  }
  const complete = status === 'in-progress' && owned && record.active;
  requireThat(!posts.length || complete, 'A previous handoff cannot be replayed');
  requireThat((await gh.api('/commits/main')).sha === base, 'Main advanced during the read');
  return { path, branch, issue, intent, source, owned, complete, taking, posted: posts.length === 1 };
}

export async function verifyWriter(request, actor, gh = github) {
  const state = await inspect(request, actor, gh);
  requireThat(state.complete && state.source && state.posted, 'Incomplete claim. Do not edit');
  return state.branch;
}

// Called only by the serialized default-branch job. A lost response stops this
// attempt. The next delivery reads every receipt before considering a write.
export async function claim(event, gh = github) {
  requireThat(event.action === 'agent-claim' && event.repository?.id === 1520818646 &&
    event.repository.full_name === repository && event.repository.default_branch === 'main',
    'Unexpected dispatch source');
  const { sender, client_payload: request } = event;
  const read = () => inspect(request, sender, gh);
  let state = await read();
  if (!state.source) {
    await gh.api(state.path + '/comments', 'POST', { body: state.intent });
    state = await read();
  }
  requireThat(state.source, 'Claim request not visible');
  if (!state.owned) {
    // Add rather than replace, so a racing manual writer is never removed.
    await gh.api(state.path + '/assignees', 'POST', { assignees: [sender.login] });
    state = await read();
  }
  requireThat(state.owned && state.source, 'Missing sole writer');
  if (stage(state.issue) === 'ready') {
    const labels = state.issue.labels.map(l => l.name === 'status:ready' ? 'status:in-progress' : l.name);
    await gh.api(state.path, 'PATCH', { labels });
    state = await read();
  }
  requireThat(stage(state.issue) === 'in-progress' && state.source, 'Claim status not visible');
  if (!state.complete) {
    // Writes from the workflow token need not trigger a separate issue event.
    await intake(request.issue, {}, gh);
    state = await read();
  }
  requireThat(state.complete && state.source, 'Wait for intake');
  if (!state.posted) await gh.api(board + '/comments', 'POST', { body: state.taking });
  return verifyWriter(request, sender, gh);
}

async function run() {
  const env = process.env;
  requireThat(env.GITHUB_REPOSITORY === repository, 'Unexpected repository');
  if (['next', 'verify'].includes(process.argv[2])) {
    const response = await fetch('https://api.github.com/user', { redirect: 'error',
      headers: { Authorization: 'Bearer ' + env.GITHUB_TOKEN }, signal: AbortSignal.timeout(20000) });
    requireThat(response.ok, 'Cannot verify actor');
    const actor = await response.json();
    if (process.argv[2] === 'next') {
      const choice = await next(github, actor);
      if (choice) console.log(JSON.stringify(choice));
      return;
    }
    const request = JSON.parse(process.argv[3]);
    const branch = await verifyWriter(request, actor);
    const git = (...args) => execFileSync('git', args, { encoding: 'utf8' }).trim();
    requireThat(git('branch', '--show-current') === branch && git('rev-parse', 'HEAD') === request.base &&
      !git('status', '--porcelain'), 'Use a clean worktree at the claimed base');
    console.log('Verified sole claim for', branch, 'at', request.base);
    return;
  }
  requireThat(env.GITHUB_REF === 'refs/heads/main', 'Only trusted main can coordinate');
  if (env.GITHUB_EVENT_NAME === 'workflow_run') {
    const action = await next(github);
    if (action) console.log(JSON.stringify(action));
    return;
  }
  const payload = github.event();
  requireThat(env.GITHUB_EVENT_NAME === 'repository_dispatch' && env.GITHUB_RUN_ATTEMPT === '1' &&
    env.GITHUB_ACTOR === env.GITHUB_TRIGGERING_ACTOR && String(payload.sender.id) === env.GITHUB_ACTOR_ID &&
    payload.client_payload?.base === env.GITHUB_SHA, 'Use a fresh dispatch from the writer at current main');
  await claim(payload);
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
  run().catch(() => {
    console.error('No verified action. Recheck live main, issue controls, claim, dependencies and #2. Follow the walkthrough #3.');
    process.exitCode = 1;
  });
}
