import { test } from 'node:test';
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { readFileSync } from 'node:fs';
import { posix } from 'node:path';
import { base, freeze, repository, reviewers } from '../tools/governance/freeze.mjs';

import { readContract, runTests } from '../tools/checks/games.mjs';
import { releaseProfiles } from '../platform/scripts/candidate.js';
import { groups } from '../tools/checks/services.mjs';

const [reviewer, writer] = reviewers;

function issue(number, type, summary) {
  return { number, title: '[ID-' + String(number).padStart(5, '0') + '] [' + type + '] ' + summary,
    body: '### Type\n' + type + '\n### Priority\nP1\n### Risk\nHigh\n' +
      ['Impact','Risk rationale','Scope','Acceptance','Controls','Recovery']
        .map(name => '### ' + name + '\nRestore the last verified package.').join('\n'),
    assignees: [{ id: 1 }], labels: [], state: 'closed', state_reason: 'completed' };
}

function fixture() {
  const tip = 'c'.repeat(40), next = 'b'.repeat(40), old = 'a'.repeat(40);
  const actor = { id: 1 }, repo = { full_name: repository, id: 1520818646 };
  const run = { event: 'workflow_dispatch', workflow_id: 477048408, head_branch: 'main', path: '.github/workflows/release.yml',
    run_attempt: 1, actor, triggering_actor: actor, repository: repo, head_repository: repo,
    head_sha: tip, created_at: '2026-01-02T00:00:00Z', id: 88 };
  const changes = [old, next].map((_, i) => issue(i + 1, 'FIX', 'Restore save slot ' + i));
  const before = '2026-01-01T00:00:00Z';
  const input = { actor: 1, run, history: [tip, next, old, base], tags: [], attempts: [], live: 'live-' + '0'.repeat(16),
    issue: { ...issue(3, 'RELEASE', 'v2.0.0'), state: 'open' },
    message: hash => changes[hash === old ? 0 : 1].title,
    get(path) {
      if (path.startsWith('/actions/')) {
        const sha = path.split('=').at(-1);
        return { workflow_runs: [{ id: 4, head_sha: sha, event: 'push', head_branch: 'main',
          workflow_id: path.includes('games.yml') ? 476977035 : 476977037, status: 'completed', conclusion: 'success',
          updated_at: sha === tip ? '2026-01-03T00:00:00Z' : before }] };
      }
      if (path.startsWith('/issues/')) return changes[Number(path.at(-1)) - 1];
      const hash = path.split('/')[2], n = hash === old ? 1 : 2;
      return [{ number: n + 10, merged_at: before, merge_commit_sha: hash, base: { ref: 'main' },
        title: input.message(hash), user: actor, head: { sha: tip },
        body: '### Issue\nCloses #' + n + '\n### Risk\nHigh\n### Recovery\nRestore the prior package.' }];
    },
    list: () => [{ user: { id: reviewer }, commit_id: tip, author_association: 'CONTRIBUTOR', state: 'APPROVED', submitted_at: before }],
  };
  return { input, old, next, tip, changes };
}

test('first release includes the entire verified prefix and excludes a late success', async () => {
  const { input, next, tip } = fixture();
  const result = await freeze(input);
  assert.deepEqual(result.excluded, [tip]);
  assert.equal(result.sha, next);
  assert.deepEqual(result.changes.map(c => [c.issue, c.pull]), [[1, 11], [2, 12]]);
  assert.match(result.notes, /\[ID-00001\] \[FIX\] Restore save slot 0/);
  assert.equal(result.published, false);
});

test('previous tag bounds the range and the live version is a no-op', async () => {
  const { input, old } = fixture();
  input.tags = [{ sha: old, version: 'v1.0.0' }];
  input.live = 'v1.0.0';
  assert.deepEqual((await freeze(input)).changes.map(c => c.issue), [2]);
  input.tags[0].version = input.live = 'v2.0.0';
  assert.equal((await freeze(input)).action, 'noop');
});

test('a verified release needs its tag before the next one is prepared', async () => {
  const { input, old, next } = fixture();
  const attempt = { id: 'v1.0.0-1', version: 'v1.0.0', commit: old, state: 'verified' };
  // An attempt that went nowhere leaves the first release the first one.
  input.attempts = [{ ...attempt, state: 'failed' }];
  assert.deepEqual((await freeze(input)).changes.map(c => c.issue), [1, 2]);

  input.attempts.push({ ...attempt, id: 'v1.0.0-2' });
  await assert.rejects(freeze(input), /tag of the verified release v1\.0\.0 is pending/);
  input.live = 'v1.0.0';
  await assert.rejects(freeze(input), /v1\.0\.0 is pending/);
  input.tags = [{ version: 'v1.0.0', sha: next }];
  await assert.rejects(freeze(input), /v1\.0\.0 names another commit/);
  input.tags = [{ version: 'v1.0.0', sha: old }];
  assert.deepEqual((await freeze(input)).changes.map(c => c.issue), [2]);

  // A later release without its tag is found next to an earlier one that has it.
  input.attempts.push({ id: 'v1.1.0-1', version: 'v1.1.0', commit: next, state: 'verified' });
  await assert.rejects(freeze(input), /v1\.1\.0 is pending/);
});

test('after a rollback the next release counts from the version that is live again', async () => {
  const { input, old, next } = fixture();
  input.tags = [{ version: 'v1.1.0', sha: next }, { version: 'v1.0.0', sha: old }];
  input.attempts = [['v1.0.0-1', old], ['v1.1.0-1', next], ['v1.0.0-2', old]].map(([id, commit]) => ({ id, version: id.slice(0, -2), commit, state: 'verified' }));
  input.live = 'v1.0.0';
  const report = await freeze(input);
  assert.deepEqual([report.previous, report.sha, report.changes.map(c => c.issue)], ['v1.0.0', next, [2]]);
  for (const live of ['v1.1.0', 'v0.9.0', 'live-' + '0'.repeat(16)]) await assert.rejects(freeze({ ...input, live }), /does not match the live version/);
  // Neither the version that was rolled back nor one below it can be used again.
  for (const version of ['v1.1.0', 'v1.0.1']) await assert.rejects(freeze({ ...input, issue: { ...issue(3, 'RELEASE', version), state: 'open' } }), /must advance/);
  // A failed way back changes nothing.
  input.attempts[2].state = 'failed';
  await assert.rejects(freeze(input), /does not match the live version/);
});

test('an attempt without a final result stops preparation', async () => {
  for (const state of [null, 'authorized', 'started', 'unknown']) {
    const { input, old } = fixture();
    input.attempts = [{ id: 'v1.0.0-1', version: 'v1.0.0', commit: old, state }];
    await assert.rejects(freeze(input), /v1\.0\.0-1 has no final result/);
  }
});

// A file that the job loads but does not check out would only fail in a real run.
test('the preparation job checks out every file that it loads', () => {
  const read = file => readFileSync(file, 'utf8'), workflow = read('.github/workflows/release.yml');
  const files = new Set(['tools/governance/audit.mjs', 'tools/governance/release.mjs']);
  for (const file of files)
    for (const [, path] of read(file).matchAll(/from '(\.[^']+)'/g)) files.add(posix.join(posix.dirname(file), path));
  assert(files.has('tools/release/record.mjs'));
  for (const file of files) assert(workflow.includes('\n            ' + posix.dirname(file) + '\n'), file + ' is not checked out');
  assert.match(workflow, /\n  deployments: read\n/);
});

// Changes the one approval of the fixture.
function review(f, change) {
  const [approval] = f.input.list();
  f.input.list = () => [{ ...approval, ...change }];
}

test('an approval counts by account ID, however GitHub labels the reviewer', async () => {
  for (const id of reviewers)
    for (const author_association of ['MEMBER', 'CONTRIBUTOR', 'NONE', undefined]) {
      const f = fixture();
      review(f, { user: { id }, author_association });
      assert.equal((await freeze(f.input)).changes.length, 2);
    }
});

test('the approvals that count are those of the two accounts that are asked for reviews', async () => {
  // Written out here, so a change of the list also needs a change of this test. Each addition needs the product owner's word.
  assert.deepEqual([...reviewers].sort((x, y) => x - y), [133987671, 268703024]);
  for (const id of [1, 268703025, '268703024']) {
    const f = fixture();
    review(f, { user: { id }, author_association: 'MEMBER' });
    await assert.rejects(freeze(f.input), /independent review/);
  }
});

test('a reviewer never approves their own change', async () => {
  const f = fixture(), { get } = f.input;
  f.input.get = path => {
    const result = get(path);
    return Array.isArray(result) ? result.map(pull => ({ ...pull, user: { id: writer } })) : result;
  };
  assert.equal((await freeze(f.input)).changes.length, 2);
  review(f, { user: { id: writer } });
  await assert.rejects(freeze(f.input), /independent review/);
});

for (const [name, change] of Object.entries({
  'missing issue': f => { f.changes[0].state = 'open'; },
  'personal attribution': f => { f.changes[1].title += ' requested by someone'; },
  'missing independent review': f => { f.input.list = () => []; },
  'an approval from an outside account': f => review(f, { user: { id: 2 } }),
  'an outside account that GitHub calls a member': f => review(f, { user: { id: 2 }, author_association: 'MEMBER' }),
  'an outside account under the name of a reviewer': f => review(f, { user: { id: 2, login: 'SouthernGentlemen' } }),
  'an account ID as text': f => review(f, { user: { id: String(reviewer) } }),
  'an approval from a deleted account': f => review(f, { user: null }),
  'an approval of earlier changes': f => review(f, { commit_id: f.old }),
  'an approval after the merge': f => review(f, { submitted_at: '2026-01-04T00:00:00Z' }),
  'a comment instead of an approval': f => review(f, { state: 'COMMENTED' }),
  'missing recovery': f => { f.changes[0].body = f.changes[0].body.split('### Recovery')[0]; },
  'no verified revision': f => { f.input.run.created_at = '2025-01-01'; },
  'wrong requester': f => { f.input.actor = 7; },
  'rerun': f => { f.input.run.run_attempt = 2; },
  'push': f => { f.input.run.event = 'push'; },
  'wrong live record': f => { f.input.live = 'v1.0.0'; },
})) test('freeze refuses ' + name, async () => {
  const f = fixture();
  change(f);
  await assert.rejects(freeze(f.input));
});

test('Mac queue and Docker handoff fixtures', () => {
  execFileSync('python3', ['-I', '-B', 'tests/watch_test.py'], { stdio: 'inherit' });
});

// Offline evidence only. The workflow and queue guards are tested separately.
function evidence(sha) {
  const reports = [];
  for (const [target, profile] of Object.entries(readContract().targets)) {
    const counts = runTests(profile.tests, () => '- Tests TOTAL: 2\n- Tests PASSED: 2');
    for (const { filter, total, passed } of counts)
      reports.push({ sha, name: target + '/' + filter, status: 'success', total, passed });
  }
  for (const [name, total] of Object.entries({ service: 12, slots: releaseProfiles.length, login: 1, matches: 3 }))
    reports.push({ sha, name, status: 'success', total, passed: total });
  return reports;
}

function replay(candidate, reports) {
  assert.equal(candidate.action, 'prepare');
  const expected = new Set(groups);
  for (const [target, profile] of Object.entries(readContract().targets))
    for (const filter of profile.tests) expected.add(target + '/' + filter);
  for (const row of reports) {
    assert(expected.delete(row.name), 'Unexpected or duplicate suite');
    assert.equal(row.sha, candidate.sha, 'Mixed revision');
    assert.equal(row.status, 'success', 'Unsuccessful suite');
    assert(Number.isSafeInteger(row.total) && row.total > 0 && row.passed === row.total, 'Incomplete counts');
  }
  assert.equal(expected.size, 0, 'Missing suite');
  return candidate.sha;
}

test('only complete frozen evidence can replace the previous candidate in rehearsal', async () => {
  const { input, old, next, tip } = fixture();
  input.tags = [{ sha: old, version: 'v1.0.0' }];
  input.live = 'v1.0.0';
  const candidate = await freeze(input);
  assert.equal(candidate.sha, next);
  assert.notEqual(candidate.sha, tip);
  const reports = evidence(next);
  assert.equal(reports.length, Object.values(readContract().targets).reduce((sum, { tests }) => sum + tests.length, groups.length));
  assert.deepEqual(Object.keys(readContract().targets), ['emerald', 'firered', 'heartgold']);
  let selected = old;
  const select = rows => { selected = replay(candidate, rows); };
  const reject = rows => {
    assert.throws(() => select(rows));
    assert.equal(selected, old);
  };
  reject([]);
  reject([...reports, reports[0]]);
  for (const target of Object.keys(readContract().targets))
    reject(reports.filter(row => !row.name.startsWith(target + '/')));
  for (const report of reports) {
    reject(reports.filter(row => row !== report));
    for (const change of [{ sha: tip }, { total: 0, passed: 0 }, { passed: 0 },
      { status: 'skipped' }, { status: 'cancelled' }, { status: 'failure' }, { status: undefined }])
      reject(reports.map(row => row === report ? { ...row, ...change } : row));
  }
  select(reports);
  assert.equal(selected, next);
  assert.equal(input.live, 'v1.0.0');
  assert.equal(input.tags[0].sha, old);
  assert.equal(candidate.published, false);
});
