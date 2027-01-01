import test from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { reconcile, renderRecord } from '../tools/governance/record.mjs';
import { claim, next, verifyWriter } from '../tools/coordination/dispatch.mjs';
import { scope } from '../tools/coordination/queue.mjs';

const base = 'a'.repeat(40);
const writer = { id: 24, login: 'writer', type: 'User' };
const bot = { login: 'github-actions[bot]', type: 'Bot' };
const repo = { full_name: 'Wizard-Gang/pokeinfinity-expansion', id: 1520818646, default_branch: 'main' };

function fixture() {
  const issues = [], notes = new Map(), pulls = [], branches = [], writes = [];
  function add(number, paths = 'docs/guide.md', priority = 'P1', requires = 'none', type = 'AI') {
    const issue = { number, title: '[ID-' + String(number).padStart(5, '0') + '] [' + type + '] Example change',
      state: 'open', assignees: [], updated_at: '2030-01-01T00:00:00Z',
      labels: ['priority:' + priority, 'risk:High', 'type:' + type, 'status:ready'].map(name => ({ name })),
      body: ['### Type', type, '### Priority', priority, '### Impact', 'Cloud agent startup',
        '### Risk', 'High', '### Risk rationale', 'Misleading an agent', '### Scope', 'One scoped improvement',
        '### Acceptance', '- AC1 | Clean checkout | run checks | pass safely | `npm run check`',
        '### Controls', 'Paths: ' + paths, 'Requires: ' + requires,
        'References: [guide](https://github.com/Wizard-Gang/pokeinfinity-expansion/blob/' + base + '/AGENTS.md)',
        'Baseline: Missing source context', 'Environment: Node 22 with Git',
        'Evidence: Verify safe refusal with offline tests', '### Recovery', 'Restore the last good tree.'].join('\n') };
    if (type === 'RELEASE') issue.title = issue.title.split(' Example')[0] + ' v1.2.3';
    issues.push(issue);
    const { record } = reconcile(issue, null, { stage: 'ready' });
    notes.set(number, [{ id: number, user: bot, body: renderRecord(record) }]);
    return issue;
  }
  add(2);
  add(3);
  const work = add(42);
  const request = { issue: 42, base, handle: 'claude1', request: 'b'.repeat(32), content: reconcile(work, null, { stage: 'ready' }).record.content };
  const event = { action: 'agent-claim', repository: repo, sender: writer, client_payload: request };
  const state = { reviews: [], main: base, permission: 'write', result: 'success', failAfter: 0 };
  const find = n => issues.find(i => i.number === Number(n));
  const gh = {
    async list(path) {
      if (path === '/issues?state=open') return structuredClone(issues.filter(i => i.state === 'open'));
      if (path === '/pulls?state=open') return structuredClone(pulls);
      if (path === '/pulls/29/reviews') return structuredClone(state.reviews);
      if (path === '/branches') return structuredClone(branches);
      const match = /^\/issues\/(\d+)\/comments$/.exec(path);
      if (match) return structuredClone(notes.get(Number(match[1])));
      throw Error('Unexpected list');
    },
    async api(path, method = 'GET', data) {
      if (method === 'GET') {
        if (path === '/commits/main') return { sha: state.main };
        if (path.startsWith('/actions/workflows/')) return { workflow_runs: [{ status: 'completed',
          event: 'push', head_sha: base, head_branch: 'main', conclusion: state.result }] };
        if (path === '/collaborators/writer/permission') return { permission: state.permission, user: writer };
        if (/^\/issues\/\d+$/.test(path)) return structuredClone(find(path.split('/').at(-1)));
        throw Error('Unexpected read');
      }
      writes.push([path, method]);
      if (path === '/issues/42/assignees' && method === 'POST') {
        assert.deepEqual(data.assignees, [writer.login]);
        work.assignees.push(writer);
      } else if (path === '/issues/42' && method === 'PATCH') {
        assert.deepEqual(Object.keys(data), ['labels']);
        work.labels = data.labels.map(name => ({ name }));
      } else if (path === '/issues/comments/42' && method === 'PATCH') {
        notes.get(42)[0].body = data.body;
      } else if (['/issues/42/comments', '/issues/2/comments'].includes(path) && method === 'POST') {
        notes.get(Number(path.split('/')[2])).push({ id: 200 + writes.length, user: bot, body: data.body });
      } else throw Error('Unexpected write');
      state.after?.(writes.length);
      if (writes.length === state.failAfter) throw Error('Lost response');
    },
  };
  return { gh, request, event, state, work, notes, pulls, branches, writes, add, issues };
}

test('quiet empty queue, immutable references, release and ready ordering', async () => {
  const f = fixture();
  for (const n of [4, 5, 6, 7, 8, 9, 10]) f.add(n, 'a', 'P0');
  f.add(50, 'a', 'P0', 'none', 'RELEASE');
  f.add(60);
  assert.equal((await next(f.gh)).issue, 42);
  f.work.state = 'closed';
  f.issues.find(i => i.number === 60).state = 'closed';
  assert.equal(await next(f.gh), null);
  assert.equal(f.writes.length, 0);
});

test('prioritize main, P0 and existing streams without granting review or merge authority', async () => {
  const f = fixture();
  const active = f.add(28, 'other/');
  active.assignees = [writer];
  active.labels.at(-1).name = 'status:in-review';
  f.pulls.push({ number: 29, draft: false, user: writer, head: { ref: 'id-00028-work', sha: base }, base: { ref: 'main' } });
  assert.equal((await next(f.gh)).action, 'review');
  f.state.reviews.push({ user: { id: 99 }, commit_id: 'old', state: 'APPROVED' });
  assert.equal((await next(f.gh)).action, 'review');
  f.state.reviews[0].commit_id = base;
  assert.equal((await next(f.gh)).action, 'recheck');
  f.state.reviews[0].state = 'CHANGES_REQUESTED';
  assert.equal((await next(f.gh)).action, 'reconcile');
  assert.notEqual((await next(f.gh, writer))?.action, 'review');
  f.add(12, 'guide', 'P0');
  assert.equal((await next(f.gh)).issue, 12);
  f.state.result = 'failure';
  assert.equal((await next(f.gh)).action, 'hold');
  await assert.rejects(claim(f.event, f.gh));
  assert.equal(f.writes.length, 0);
});

test('same-account sessions cannot share a claim or steal overlapping paths', async () => {
  const f = fixture();
  await claim(f.event, f.gh);
  assert.equal(await verifyWriter(f.request, writer, f.gh), 'id-00042-work');
  const other = { ...f.request, request: 'c'.repeat(32) };
  await assert.rejects(claim({ ...f.event, client_payload: other }, f.gh));
  await assert.rejects(verifyWriter(other, writer, f.gh));
  f.add(75, 'docs/');
  assert.notEqual((await next(f.gh))?.issue, 75);
  assert.deepEqual(f.work.assignees, [writer]);
  assert.equal(f.notes.get(2).length, 2);
});

test('a claim names the agent account and the GitHub account, and another handle cannot use it', async () => {
  const f = fixture();
  await claim(f.event, f.gh);
  assert.equal(f.notes.get(42)[1].body.split('\n')[1], 'claude1-writer claimed it');
  const other = { ...f.request, handle: 'claude2' };
  await assert.rejects(verifyWriter(other, writer, f.gh));
  await assert.rejects(claim({ ...f.event, client_payload: other }, f.gh));
  assert.equal(f.writes.length, 5);
  for (const handle of [undefined, '', 'name@example.com', 'claude-1', 'Claude1', 'a'.repeat(21), 'claude1\n', ['claude1']]) {
    const g = fixture();
    await assert.rejects(claim({ ...g.event, client_payload: { ...g.request, handle } }, g.gh), /Invalid claim request/);
    assert.deepEqual(g.writes, []);
  }
  const g = fixture();
  await claim({ ...g.event, client_payload: { ...g.request, handle: 'a'.repeat(20) } }, g.gh);
});

test('recover each committed write exactly once, including an ambiguous board post', async () => {
  for (let failAfter = 1; failAfter <= 5; failAfter++) {
    const f = fixture();
    f.state.failAfter = failAfter;
    await assert.rejects(claim(f.event, f.gh), /Lost response/);
    assert.equal((await next(f.gh)).action, 'reconcile');
    if (failAfter < 5) await assert.rejects(verifyWriter(f.request, writer, f.gh));
    await claim(f.event, f.gh);
    await claim(f.event, f.gh);
    assert.equal(f.writes.length, 5);
    assert.equal(f.notes.get(42).length, 2);
    assert.match(f.notes.get(2)[1].body, /^\*\*TAKING\*\* #42/);
    assert.equal(await verifyWriter(f.request, writer, f.gh), 'id-00042-work');
  }
});

test('preflight rejects stale inputs, collisions, incomplete records and foreign events before writing', async () => {
  for (const change of [
    f => { f.event.repository = { ...repo, id: 0 }; },
    f => { f.event.action = 'other'; },
    f => { f.state.permission = 'read'; },
    f => { f.request.issue = 2; },
    f => { f.state.main = 'c'.repeat(40); },
    f => { f.request.request = 'untrusted shell text'; },
    f => { f.work.assignees = [writer]; },
    f => { f.work.labels.at(-1).name = 'status:blocked'; },
    f => { f.notes.get(42)[0].user = writer; },
    f => { f.notes.get(42).push({ user: writer, body: 'competing claim' }); },
    f => { f.work.body += 'changed'; },
    f => { f.branches.push({ name: 'id-00042-another' }); },
    f => { f.pulls.push({ head: { ref: 'id-00042-another' }, base: { ref: 'main' } }); },
    f => { f.add(28, 'docs/').assignees = [writer]; },
    f => { f.add(30, 'src', 'P0'); },
  ]) {
    const f = fixture();
    change(f);
    await assert.rejects(claim(f.event, f.gh), Error, String(change));
    assert.deepEqual(f.writes, [], String(change));
  }
});

test('stop at a racing assignment and never clear it', async () => {
  const f = fixture();
  f.state.after = n => { if (n === 2) f.work.assignees.push({ id: 91 }); };
  await assert.rejects(claim(f.event, f.gh));
  assert.equal(f.work.assignees.length, 2);
  assert.equal(f.notes.get(2).length, 1);
});

test('an old ticket cannot silently restart released, changed or reviewed work', async () => {
  for (const change of [
    f => { f.work.assignees = []; },
    f => { f.notes.get(2).push({ id: 900, body: '**HANDOFF** #42 · stop and coordinate' }); },
    f => { f.work.labels.at(-1).name = 'status:in-review'; },
    f => { f.work.body += 'edited'; },
    f => { f.state.main = 'e'.repeat(40); },
    f => { f.notes.get(42).push({ user: writer, body: 'handoff pending' }); },
  ]) {
    const f = fixture();
    await claim(f.event, f.gh);
    change(f);
    await assert.rejects(verifyWriter(f.request, writer, f.gh));
    await assert.rejects(claim(f.event, f.gh));
    assert.equal(f.writes.length, 5);
  }
});

test('dependencies must be completed and paths must be unambiguous', async () => {
  const f = fixture();
  f.add(11, 'docs/', 'P0', '#42');
  f.add(12, '../outside', 'P0');
  assert.equal((await next(f.gh)).issue, 42);
  f.work.state = 'closed';
  f.work.state_reason = 'not_planned';
  assert.equal(await next(f.gh), null);
  f.work.state_reason = 'completed';
  assert.equal((await next(f.gh)).issue, 11);
});

test('a dependency may use every number that fits an issue ID', () => {
  const needs = value => scope(fixture().add(11, 'docs/', 'P0', value)).needs;
  assert.deepEqual(needs('#9999, #10000, #99999'), [9999, 10000, 99999]);
  for (const value of ['#0', '#00042', '#100000', '42']) assert.throws(() => needs(value), /issue dependencies/);
});

test('workflow serializes requests and runs trusted code without scheduling agents', () => {
  const text = readFileSync('.github/workflows/coordination.yml', 'utf8');
  assert.match(text, /group: agent-claim\n\s+cancel-in-progress: false/);
  assert.match(text, /repository_dispatch:/);
  assert.match(text, /workflow_run:/);
  assert.doesNotMatch(text, /schedule:|pull_request_target|contents: write|secrets\.|github\.event\.|uses: (?!actions\/checkout@[a-f0-9]{40})/);
});

test('board copies, a missing main check and stale declarations never start a writer', async () => {
  const f = fixture();
  f.notes.get(2).push({ id: 55, user: writer, body: '**TAKING** #42 · base ' + base });
  await assert.rejects(claim(f.event, f.gh));
  assert.equal(f.writes.length, 0);
  const g = fixture();
  g.state.result = null;
  assert.equal((await next(g.gh)).action, 'hold');
  g.state.result = 'success';
  g.work.body = g.work.body.replace('docs/guide.md', 'unrelated');
  assert.equal(await next(g.gh), null);
});

test('stale paths on another active claim stop selection, writes and pre-edit checks', async () => {
  const f = fixture(), other = f.add(90, 'docs/');
  other.assignees = [{ id: 99 }];
  other.labels.at(-1).name = 'status:in-progress';
  const refresh = () => {
    const { record } = reconcile(other, null, { stage: 'in-progress' });
    f.notes.get(90)[0].body = renderRecord(record);
  };
  refresh();
  other.body = other.body.replace('Paths: docs/', 'Paths: unrelated/');
  assert.equal(await next(f.gh, writer), null);
  await assert.rejects(claim(f.event, f.gh), /issue controls/);
  assert.deepEqual(f.writes, []);
  refresh();
  await claim(f.event, f.gh);
  assert.equal(await verifyWriter(f.request, writer, f.gh), 'id-00042-work');
  other.body = other.body.replace('unrelated/', 'elsewhere/');
  await assert.rejects(verifyWriter(f.request, writer, f.gh), /issue controls/);
  assert.equal(f.writes.length, 5);
});

test('autonomous pickup requires complete cloud references before any write', async () => {
  for (const change of [
    ...['References', 'Baseline', 'Environment', 'Evidence'].flatMap(key => [
      line => line.replace(new RegExp('^' + key + ': .*$', 'm'), ''),
      line => line.replace(new RegExp('^' + key + ': .*$', 'm'), key + ': TODO'),
      line => line.replace(new RegExp('^' + key + ': .*$', 'm'), '$&\n$&'),
    ]),
    line => line.replace('github.com/', 'github.com.invalid/'),
    line => line.replace('/blob/' + base, '/blob/main'),
    line => line.replace('/AGENTS.md', '/../AGENTS.md'),
  ]) {
    const f = fixture();
    f.work.body = change(f.work.body);
    const { record } = reconcile(f.work, null, { stage: 'ready' });
    f.notes.get(42)[0].body = renderRecord(record);
    f.request.content = record.content;
    assert.equal(await next(f.gh), null);
    await assert.rejects(claim(f.event, f.gh));
    assert.deepEqual(f.writes, []);
  }
});
