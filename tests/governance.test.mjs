import { test } from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { checkPusher, mergedTitle, canonicalTitle, numberedTitle, idFor, validateIssue, checkProse, validatePull, validatePath, subject, releaseNotes, inspectIssue } from '../tools/governance/policy.mjs';
import { intake, run } from '../tools/governance/ledger.mjs';
import { verify, verifyEvent } from '../tools/governance/pull.mjs';
import { findRecord } from '../tools/governance/record.mjs';
import { checkEvidence } from '../tools/governance/acceptance.mjs';

function fixture() {
  const issue = {
    number: 42, title: '[ID-00042] [FIX] Isolate save slots by cartridge', state: 'open',
    labels: [{ name: 'status:in-review' }], assignees: [{ login: 'agent-a' }],
    body: `### Type
FIX
### Priority
P1
### Impact
Switching cartridges can load an incompatible slot.
### Risk
High
### Risk rationale
Slot changes may reject valid saves.
### Scope
Validate cartridge identity on save and resume.
### Acceptance
- AC1 | Two disposable cartridges | reload own save | each reloads its slot | \`node --test tests/contracts.test.mjs\`
- AC2 | Two disposable cartridges | swap saves | each rejects the other | \`node --test tests/contracts.test.mjs\`
### Controls
Use two disposable accounts for isolation checks.
### Recovery
Restore the compatible selection logic before enabling the new path.`,
  };
  const pr = {
    title: issue.title, head: { sha: 'abc', ref: 'id-00042-slot-isolation' },
    base: { ref: 'main' }, user: { login: 'Agent-A' }, commits: 1, changed_files: 1,
    body: `### Issue
Closes #42
### Change
Validate slot selection.
### Validation
Test each game in isolation.
### Evidence
- AC1 | Two of two reload tests passed.
- AC2 | Both cross-cartridge writes failed.
### Risk
High
### Recovery
Restore the previous selector.
### Release note
Games now resume the correct slot.`,
  };
  const commits = [{ sha: 'abc', parents: [{}], commit: { message: '[ID-00042] [FIX] Validate the target slot' } }];
  return { pr, issue, commits, paths: ['platform/slots.js'] };
}

const check = ({ pr, issue, commits, paths }) => validatePull(pr, issue, commits, paths);
test('number allocation is stable and bounded', () => {
  assert.equal(idFor(1), 'ID-00001');
  assert.equal(idFor(99999), 'ID-99999');
  for (const n of [0, 1.5, -1, 100000, '1']) assert.throws(() => idFor(n));
});
test('intake assigns an ID even when classification is incomplete', () => {
  const { issue } = fixture();
  assert.equal(numberedTitle({ ...issue, title: 'Broken slot' }), '[ID-00042] Broken slot');
  assert.equal(canonicalTitle({ ...issue, title: 'Isolate save slots by cartridge' }), issue.title);
  assert.equal(canonicalTitle(issue), issue.title);
  assert.equal(canonicalTitle({ ...issue, number: 43 }), issue.title.replace('00042', '00043'));
});
test('a complete issue validates including CRLF forms', () => {
  const { issue } = fixture();
  assert.equal(validateIssue({ ...issue, body: issue.body.replaceAll('\n', '\r\n') }).priority, 'P1');
});
test('an owned change passes validation', () => assert.equal(check(fixture()).id, 'ID-00042'));
test('a branch may merge main instead of being replaced', () => {
  const f = fixture();
  f.commits[0].parents.push({});
  assert.equal(check(f).id, 'ID-00042');
  f.commits[0].commit.message = "Merge branch 'main' into " + f.pr.head.ref;
  assert.equal(check(f).id, 'ID-00042');
});
for (const field of ['Type', 'Priority', 'Impact', 'Risk', 'Risk rationale', 'Acceptance', 'Controls', 'Scope', 'Recovery']) {
  test('reject missing ' + field, () => {
    const f = fixture();
    f.issue.body = f.issue.body.replace('### ' + field + '\n', '### Other\n');
    assert.throws(() => check(f));
  });
}
for (const [description, mutate] of Object.entries({
  'reused ID': f => { f.issue.number = 43; },
  'wrong title type': f => { f.issue.title = f.issue.title.replace('FIX', 'DOCS'); },
  'invalid priority': f => { f.issue.body = f.issue.body.replace('P1', 'P8'); },
  'invalid risk': f => { f.issue.body = f.issue.body.replace('High', 'Critical'); },
  'duplicate risk': f => { f.issue.body += '\n### Risk\nLow'; },
  'missing author assignment': f => { f.issue.assignees = []; },
  'two owners': f => { f.issue.assignees.push({ login: 'agent-b' }); },
  'wrong author': f => { f.pr.user.login = 'agent-b'; },
  'blocked issue': f => { f.issue.labels[0].name = 'status:blocked'; },
  'ambiguous state': f => { f.issue.labels.push({ name: 'status:ready' }); },
  'closed issue': f => { f.issue.state = 'closed'; },
  'pull request as issue': f => { f.issue.pull_request = {}; },
  'wrong link': f => { f.pr.body = f.pr.body.replace('#42', '#43'); },
  'two closing links': f => { f.pr.body += '\nFixes #77'; },
  'different title': f => { f.pr.title += ' now'; },
  'wrong branch': f => { f.pr.head.ref = 'id-00041-slot'; },
  'changed risk after review': f => { f.issue.body = f.issue.body.replace('High', 'Low'); },
  'missing recovery evidence': f => { f.pr.body = f.pr.body.replace('Restore the previous selector.', '<!-- template -->'); },
  'empty PR template': f => { f.pr.body = readFileSync('.github/pull_request_template.md', 'utf8'); },
  'empty test filter': f => { f.pr.body += '\n### Other\n'; f.pr.body = f.pr.body.replace('Two of two', '0 of 0'); },
  'unclassified commit': f => { f.commits[0].commit.message = 'Update'; },
  'commit for a different issue': f => { f.commits[0].commit.message = '[ID-00043] [FIX] Another issue'; },
  'commit with different type': f => { f.commits[0].commit.message = '[ID-00042] [FEAT] Another type'; },
  'extra commit body': f => { f.commits[0].commit.message += '\n\nAdditional attribution'; },
  'truncated API response': f => { f.pr.commits = 2; },
  'stale head': f => { f.pr.head.sha = 'moved'; },
  'update message on an ordinary commit': f => { f.commits[0].commit.message = "Merge branch 'main' into " + f.pr.head.ref; },
  'update message for another branch': f => {
    f.commits[0].parents.push({});
    f.commits[0].commit.message = "Merge branch 'main' into id-00043-other";
  },
  'merge of several branches': f => { f.commits[0].parents.push({}, {}); },
  'merge of an unrelated branch': f => {
    f.commits.unshift({ sha: 'other', parents: [{}], commit: { message: '[ID-00043] [FIX] Another change' } });
    f.commits.at(-1).parents.push({});
    f.pr.commits = 2;
  },
  'unreviewed file list': f => { f.pr.changed_files = 2; },
  'restricted input': f => { f.paths = ['game/data/game.gba']; },
  'low risk workflow change': f => {
    f.paths = ['.github/workflows/verify.yml'];
    f.issue.body = f.issue.body.replace('High', 'Low');
    f.pr.body = f.pr.body.replace('High', 'Low');
  },
})) test('reject ' + description, () => {
  const f = fixture();
  mutate(f);
  assert.throws(() => check(f));
});

test('reject personal references and private locations', () => {
  for (const s of ['Example’s decision', 'Requested by someone', 'Co-authored-by: contributor',
    'See /home/example/workspace', 'name@example.invalid', '@example', 'https://chatgpt.com/c/example'])
    assert.throws(() => checkProse(s));
  assert.doesNotThrow(() => checkProse('Restore compatible slot selection'));
});
test('reject restricted file types and private folders', () => {
  for (const file of ['game.gba', 'data/game.NDS', 'files/save.sav', 'service/.env.local', 'key.pem', '.runs/file', 'private.zip'])
    assert.throws(() => validatePath(file));
});
test('low risk may omit recovery', () => {
  const f = fixture();
  for (const record of [f.issue, f.pr]) record.body = record.body.replace('High', 'Low').split('### Recovery')[0] +
    '\n### Release note\nRepairing a label display.';
  assert.equal(check(f).risk, 'Low');
});

function releaseCase() {
  const { issue } = fixture();
  const release = { ...issue, title: '[ID-00043] [RELEASE] v1.0.0', number: 43, body: issue.body.replace('FIX','RELEASE') };
  const change = { issue: { ...issue, state: 'closed', state_reason: 'completed' }, message: issue.title };
  return { release, change };
}
test('release preserves its own identity and each merged change', () => {
  const { release, change } = releaseCase();
  assert.equal(releaseNotes(release, [change]), release.title + '\n\n- ' + change.issue.title);
});
test('reject invalid release versions, omitted, unfinished and repeated changes', () => {
  const { release, change } = releaseCase();
  assert.throws(() => subject('[ID-00001] [RELEASE] latest'));
  for (const id of ['ID-0042', 'ID-000042', 'ID-00000']) assert.throws(() => subject('[' + id + '] [FIX] Isolate save slots'));
  assert.throws(() => releaseNotes(release, []));
  assert.throws(() => releaseNotes(release, [change, change]));
  assert.throws(() => releaseNotes(release, [{ ...change, message: change.message + ' edited' }]));
  change.issue.state_reason = 'not_planned';
  assert.throws(() => releaseNotes(release, [change]));
});

test('release accepts only a verified squash title and matching optional PR suffix', () => {
  const { pr } = fixture();
  const pulls = [{ ...pr, number: 43, merge_commit_sha: 'merged', merged_at: '2026-01-01' }];
  assert.equal(mergedTitle(pr.title, 'merged', pulls), pr.title);
  assert.equal(mergedTitle(pr.title + ' (#43)', 'merged', pulls), pr.title);
  assert.throws(() => mergedTitle(pr.title + ' (#44)', 'merged', pulls));
  const trailer = name => '\nCo-authored-by: ' + name + ' <' + name + String.fromCharCode(64) + 'example.invalid>';
  assert.equal(mergedTitle(pr.title + ' (#43)\n' + trailer('one') + trailer('two'), 'merged', pulls), pr.title);
  for (const extra of ['\n\nMore text', '\n\nMore text\n' + trailer('one'), '\n' + trailer('one') + '\nMore text', trailer('one'), '\n\nCo-authored-by: one'])
    assert.throws(() => mergedTitle(pr.title + ' (#43)' + extra, 'merged', pulls), Error, extra);
  assert.throws(() => mergedTitle(pr.title, 'different', pulls));
  assert.throws(() => mergedTitle(pr.title, 'merged', []));
});

test('GitHub rule sets pin independent controls without duplicate rule types', () => {
  const rules = ['main', 'commit', 'privacy', 'tags'].map(name =>
    JSON.parse(readFileSync('.github/' + name + '.ruleset.json', 'utf8')));
  for (const rule of rules) {
    assert.equal(rule.enforcement, 'active');
    assert.deepEqual(rule.bypass_actors, []);
    assert.equal(new Set(rule.rules.map(r => r.type)).size, rule.rules.length);
  }
  const [main, commit, privacy, tags] = rules;
  assert.equal(main.rules.find(r => r.type === 'pull_request').parameters.required_approving_review_count, 1);
  assert.deepEqual(main.rules.find(r => r.type === 'required_status_checks').parameters.required_status_checks.map(r => r.context),
    ['issue-policy', 'verification', 'games']);
  assert.equal(main.rules.find(r => r.type === 'required_status_checks').parameters.strict_required_status_checks_policy, false);
  assert.equal(privacy.rules[0].parameters.negate, true);
  const [message, branch] = commit.rules.map(r => new RegExp(r.parameters.pattern));
  assert.ok(message.test(fixture().pr.title));
  assert.ok(!message.test('untracked change'));
  assert.ok(branch.test('id-00042-slot-isolation'));
  assert.ok(!branch.test('unassigned-branch'));
  for (const digits of ['0042', '000042']) {
    assert.ok(!message.test('[ID-' + digits + '] [FIX] Isolate save slots'));
    assert.ok(!branch.test('id-' + digits + '-slot-isolation'));
  }
  assert.deepEqual(tags.rules.map(r => r.type), ['creation', 'update', 'deletion']);
});

function checkActor(id, config = '200,300', extra = {}) {
  const { pr } = fixture();
  pr.user.id = 100;
  checkPusher(pr, [{ activity_type: 'push', ref: 'refs/heads/' + pr.head.ref,
    actor: { id }, after: pr.head.sha, ...extra }], config);
}

test('author pushes still need independent GitHub approval', () => {
  checkActor(100, '');
  const rules = JSON.parse(readFileSync('.github/main.ruleset.json', 'utf8'));
  const pr = rules.rules.find(item => item.type === 'pull_request').parameters;
  assert.equal(pr.require_last_push_approval, false);
  assert.equal(pr.required_approving_review_count, 1);
  assert.equal(pr.dismiss_stale_reviews_on_push, true);
  assert.deepEqual(rules.bypass_actors, []);
});
test('both designated maintainers qualify on another author’s branch', () => {
  checkActor(200);
  checkActor(300, '200,300', { activity_type: 'branch_creation' });
});
test('unrelated writers and stale push records fail closed', () => {
  assert.throws(() => checkActor(400));
  assert.throws(() => checkActor(200, ''));
  assert.throws(() => checkActor(200, '200,300,400'));
  assert.throws(() => checkActor(200, '200,200'));
  assert.throws(() => checkActor(200, '200,300', { ref: 'refs/heads/other' }));
  assert.throws(() => checkActor(200, '200,300', { after: 'stale' }));
  assert.throws(() => checkActor(200, '200,300', { actor: null }));
});

// A synthetic GitHub in memory. No test in this file contacts the public ledger.
function fakeGitHub({ issue, pr, commits, paths } = fixture()) {
  const state = { issues: new Map(), comments: new Map(), pulls: [], reviews: [], statuses: [], writes: [], clock: 0, next: 1 };
  const now = () => new Date(Date.UTC(2030, 0, 1, 0, 0, state.clock++)).toISOString().replace('.000Z', 'Z');
  const add = item => {
    const made = { labels: [], assignees: [], state: 'open', ...item, updated_at: now() };
    state.issues.set(made.number, made);
    state.comments.set(made.number, []);
    return made;
  };
  add(issue);
  Object.assign(pr, { number: 50, state: 'open' });
  Object.assign(pr.user, { id: 100 });
  pr.head.repo = { full_name: 'example/repository' };
  const copy = value => structuredClone(value);
  const gh = {
    async api(path, method = 'GET', body) {
      if (method !== 'GET') state.writes.push(method + ' ' + path);
      let m;
      if ((m = /^\/issues\/(\d+)$/.exec(path))) {
        const item = state.issues.get(Number(m[1]));
        if (method === 'PATCH') {
          if (body.title) item.title = body.title;
          if (body.assignees) item.assignees = body.assignees.map(login => ({ login }));
          if (body.labels) item.labels = body.labels.map(name => ({ name }));
          item.updated_at = now();
        }
        return copy(item);
      }
      if ((m = /^\/issues\/(\d+)\/comments$/.exec(path)) && method === 'POST')
        return state.comments.get(Number(m[1])).push({ id: state.next++, body: body.body, user: { login: 'github-actions[bot]', type: 'Bot' } });
      if ((m = /^\/issues\/comments\/(\d+)$/.exec(path)) && method === 'PATCH') {
        [...state.comments.values()].flat().find(c => c.id === Number(m[1])).body = body.body;
        return {};
      }
      if (path === '/pulls/50') return copy(pr);
      if (path.startsWith('/statuses/')) return state.statuses.push(body.state);
      if (path.startsWith('/activity')) return [{ activity_type: 'push', ref: 'refs/heads/' + pr.head.ref, actor: { id: 100 }, after: pr.head.sha }];
      throw Error('Unexpected request ' + path);
    },
    async list(path) {
      const m = /^\/issues\/(\d+)\/comments$/.exec(path);
      if (m) return copy(state.comments.get(Number(m[1])));
      if (path.startsWith('/pulls?')) return copy(state.pulls);
      if (path === '/pulls/50/commits') return copy(commits);
      if (path === '/pulls/50/files') return paths.map(filename => ({ filename }));
      if (path === '/pulls/50/reviews') return copy(state.reviews);
      throw Error('Unexpected list ' + path);
    },
  };
  const live = state.issues.get(issue.number);
  return {
    gh, state, issue: live, pr, add, now,
    open: () => state.pulls.push(pr),
    comment: (number = 42) => state.comments.get(number).map(c => c.body).join('\n'),
    labels: (number = 42) => state.issues.get(number).labels.map(l => l.name).sort(),
    status: name => { live.labels = [...live.labels.filter(l => !l.name.startsWith('status:')), { name: 'status:' + name }]; live.updated_at = now(); },
    event: (action, extra = {}) => run({ action, issue: { number: 42 }, ...extra }, gh),
    edit(change) {
      const from = live.body;
      live.body = change(from);
      live.updated_at = now();
      return run({ action: 'edited', issue: { number: 42 }, changes: { body: { from } } }, gh);
    },
    approve: (id = 200, review = 'APPROVED') => state.reviews.push({ user: { id }, state: review, submitted_at: now() }),
    gate: () => run({ pull_request: {}, number: 50 }, gh),
  };
}
const quiet = async task => {
  const { error } = console, lines = [];
  console.error = line => lines.push(line);
  try { await task(); } finally { console.error = error; }
  return lines.join('\n');
};
const rejected = task => quiet(() => assert.rejects(task));
const history = (...lines) => body => (body.includes('### Classification history') ? body : body + '\n### Classification history') + '\n' + lines.join('\n');
const blocked = 'status:blocked';

test('issues created at the same time keep distinct and stable IDs', async () => {
  const f = fakeGitHub(), numbers = [60, 61, 62, 63];
  for (const number of numbers) f.add({ number, title: 'Isolate save slots', body: f.issue.body });
  const start = () => Promise.all(numbers.map(number => run({ action: 'opened', issue: { number } }, f.gh)));
  await start();
  const titles = () => numbers.map(number => f.state.issues.get(number).title);
  assert.deepEqual(titles(), numbers.map(number => '[ID-000' + number + '] [FIX] Isolate save slots'));
  const before = titles(), writes = f.state.writes.length;
  await start();
  assert.deepEqual(titles(), before);
  assert.equal(f.state.writes.length, writes, 'a repeated run changes nothing');
  f.state.issues.get(60).title = '[ID-00061] [FIX] Take another ID';
  await intake(60, { action: 'edited' }, f.gh);
  assert.equal(f.state.issues.get(60).title, '[ID-00060] [FIX] Take another ID');
});

test('an incomplete API submission gets an ID, a block and every correction', async () => {
  const f = fakeGitHub();
  f.add({ number: 60, title: 'Broken slot', body: null, labels: [{ name: 'status:in-progress' }, { name: 'risk:Low' }] });
  await rejected(run({ action: 'opened', issue: { number: 60 } }, f.gh));
  assert.equal(f.state.issues.get(60).title, '[ID-00060] Broken slot');
  assert.deepEqual(f.labels(60), [blocked]);
  for (const name of ['Type', 'Priority', 'Impact', 'Risk', 'Risk rationale', 'Scope', 'Acceptance', 'Controls'])
    assert.match(f.comment(60), new RegExp('Complete the ' + name + ' field'));
  f.state.issues.get(60).body = f.issue.body;
  await intake(60, { action: 'edited', changes: { body: { from: null } } }, f.gh);
  assert.match(f.comment(60), /\*\*Valid\.\*\*/);
  assert.equal(f.state.comments.get(60).length, 1, 'guidance updates one comment');
  assert.deepEqual(f.labels(60), ['priority:P1', 'risk:High', blocked, 'type:FIX'].sort());
});

test('duplicate and placeholder fields explain the correction', async () => {
  const f = fakeGitHub();
  await f.event('opened');
  const body = f.issue.body;
  await rejected(f.edit(text => text + '\n### Risk\nLow'));
  assert.match(f.comment(), /Remove the repeated field/);
  await f.edit(() => body);
  for (const value of ['TBD', 'n/a', 'Not applicable.', '- to be decided', '...', '_No response_', '<!-- later -->']) {
    await rejected(f.edit(() => body.replace('Validate cartridge identity on save and resume.', value)));
    assert.match(f.comment(), /Complete the Scope field/, value);
    assert.ok(f.labels().includes(blocked));
  }
});

test('high risk needs recovery steps', async () => {
  const f = fakeGitHub();
  await rejected(f.edit(text => text.split('### Recovery')[0]));
  assert.match(f.comment(), /Complete the Recovery field/);
  assert.deepEqual(inspectIssue({ ...f.issue }).problems, ['Complete the Recovery field. It is missing, too short or still a placeholder']);
});

test('guidance and logs never repeat submitted text', async () => {
  const f = fakeGitHub(), secret = 'zebra-private-value';
  const log = await rejected(f.edit(text => text.replace('P1', secret).replace('High', secret) + '\n### ' + secret + '\n' + secret + '\n### ' + secret));
  assert.ok(log && !log.includes(secret) && !f.comment().includes(secret));
  const g = fakeGitHub();
  await g.event('opened');
  await g.edit(text => history('- Impact: revised. ' + secret + ' affects every save')(text.replace('Switching cartridges', secret)));
  assert.match(g.comment(), /\| Impact \| Text/);
  assert.ok(!g.comment().includes(secret));
});

test('an invalid claim is refused with the reason', async () => {
  const f = fakeGitHub();
  for (const assignees of [[], [{ login: 'agent-a' }, { login: 'agent-b' }]]) {
    f.issue.assignees = assignees;
    f.status('in-progress');
    await f.event('labeled');
    assert.ok(f.labels().includes('status:ready'));
    assert.match(f.comment(), /Claim not accepted/);
  }
  f.issue.assignees = [{ login: 'agent-a' }];
  f.status('in-progress');
  await f.event('labeled');
  assert.ok(f.labels().includes('status:in-progress'));
  assert.doesNotMatch(f.comment(), /Claim not accepted/);
  await rejected(f.edit(text => text.replace('P1', 'P8')));
  f.status('in-progress');
  await rejected(f.event('labeled'));
  assert.ok(f.labels().includes(blocked), 'an invalid issue cannot be claimed');
});

test('a reopened issue keeps its ID and needs a new claim', async () => {
  const f = fakeGitHub();
  await f.event('opened');
  f.issue.state = 'closed';
  await f.event('closed');
  assert.ok(!f.labels().some(l => l.startsWith('status:')));
  const { title } = f.issue;
  await rejected(f.edit(text => text.replace('High', 'Medium')));
  assert.ok(!f.labels().includes(blocked), 'status labels belong to open issues');
  f.issue.state = 'open';
  await rejected(f.event('reopened'));
  assert.ok(f.labels().includes(blocked));
  await f.edit(history('- Risk: High to Medium. The slot format no longer changes.', '', '---', 'Footer'));
  f.status('ready');
  await f.event('labeled');
  assert.deepEqual([f.issue.title, f.labels().includes('status:ready')], [title, true]);
});

for (const [name, from, to] of [['Priority', 'P1', 'P0'], ['Risk', 'High', 'Medium'], ['Type', 'FIX', 'SEC']]) {
  test(name + ' changes need a reason and keep both values', async () => {
    const f = fakeGitHub();
    await f.event('opened');
    f.open();
    await rejected(f.edit(text => text.replace('\n' + from + '\n', '\n' + to + '\n')));
    assert.match(f.comment(), new RegExp('"- ' + name + ': ' + from + ' to ' + to));
    assert.ok(f.labels().includes(blocked));
    assert.equal(f.state.statuses.at(-1), 'failure');
    // Setting the label back by hand does not accept the change.
    f.status('in-review');
    await rejected(f.event('labeled'));
    await rejected(f.edit(history('- ' + name + ': ' + from + ' to ' + to + '. TBD')));
    // A new type or risk still fails the open PR until its own title and fields follow.
    await quiet(() => f.edit(text => text.replace('. TBD', '. New evidence changed the assessment.')).catch(() => {}));
    assert.match(f.comment(), new RegExp('\\| 2030-01-01T[\\d:]+Z \\| ' + name + ' \\| ' + from + ' \\| ' + to + ' \\| Classification history, line 1 \\|'));
    assert.ok(f.labels().includes(name.toLowerCase() + ':' + to));
  });
}

test('history lines are append-only and must match the fields', async () => {
  const f = fakeGitHub();
  await f.event('opened');
  await f.edit(text => history('- Risk: High to Medium. The slot format no longer changes.')(text.replace('High', 'Medium')));
  const { body } = f.issue;
  await rejected(f.edit(text => text.replace('no longer changes', 'was never affected')));
  assert.match(f.comment(), /Restore the earlier Classification history lines/);
  await f.edit(() => body);
  await rejected(f.edit(history('- Risk: Medium to Low. Only a label changes now.')));
  assert.match(f.comment(), /do not match the field/);
  await rejected(f.edit(() => history('- Risk is lower now')(body)));
  assert.match(f.comment(), /Write each Classification history line/);
  await f.edit(() => history('- Risk: Medium to Low. Only a label changes now.', '- Risk: Low to High. The format changes again.')(body.replace('\nMedium\n', '\nHigh\n')));
  assert.equal(f.comment().match(/\| Risk \|/g).length, 3);
});

test('issues from before the controls comment are compared with their labels or earlier text', async () => {
  const labels = ['priority:P1', 'risk:High', 'type:FIX', 'status:ready'].map(name => ({ name }));
  const f = fakeGitHub();
  f.issue.labels = structuredClone(labels);
  f.issue.body = f.issue.body.replace('High', 'Medium');
  await rejected(f.event('labeled'));
  assert.match(f.comment(), /"- Risk: High to Medium/);
  await rejected(f.event('labeled'));
  assert.ok(f.labels().includes(blocked), 'the starting point survives a second run');
  await f.edit(history('- Risk: High to Medium. The slot format no longer changes.'));
  assert.match(f.comment(), /\| Risk \| High \| Medium \|/);
  // A deleted comment is rebuilt without rejecting lines that were accepted before.
  f.state.comments.set(42, []);
  await f.event('labeled');
  assert.match(f.comment(), /\*\*Valid\.\*\*/);
  const g = fakeGitHub();
  await rejected(g.edit(text => text.replace('Switching cartridges', 'Loading a save')));
  assert.match(g.comment(), /Impact changed/);
});

test('scope changes after a claim need the controls reassessed', async () => {
  const f = fakeGitHub();
  await f.event('opened');
  await rejected(f.edit(text => text.replace('save and resume', 'save, resume and export')));
  assert.match(f.comment(), /Scope changed after the claim/);
  f.status('ready');
  await rejected(f.event('labeled'));
  await f.edit(history('- Controls: reassessed. Export uses the same isolated accounts.'));
  assert.match(f.comment(), /\| Controls \| Before the scope change \| Reassessed \|/);
  const g = fakeGitHub();
  g.status('ready');
  await g.event('opened');
  await g.edit(text => text.replace('save and resume', 'save, resume and export'));
  assert.match(g.comment(), /\*\*Valid\.\*\*/, 'an unclaimed scope stays easy to refine');
});

test('an edit after approval blocks the merge until a new review', async () => {
  const f = fakeGitHub();
  await f.event('opened');
  f.open();
  f.approve();
  await f.gate();
  assert.equal(f.state.statuses.at(-1), 'success');
  await rejected(f.edit(text => text.replace('rejects the other', 'may accept the other')));
  assert.equal(f.state.statuses.at(-1), 'failure');
  await rejected(verify(f.pr, { gh: f.gh }));
  f.approve(300);
  await rejected(f.gate());
  f.approve(200);
  await f.gate();
  assert.equal(f.state.statuses.at(-1), 'success');
  await rejected(f.edit(text => text.replace('may accept the other', 'rejects both')));
  f.approve(200, 'DISMISSED');
  f.approve(300, 'CHANGES_REQUESTED');
  await f.gate();
  assert.equal(f.state.statuses.at(-1), 'success', 'GitHub itself then requires a new approval');
});

test('runs for two events of one commit give the same answer, and none of them is cancelled', async () => {
  const workflow = readFileSync('.github/workflows/verify.yml', 'utf8');
  assert.doesNotMatch(workflow, /^\s*(concurrency|cancel-in-progress|group):/m);
  assert.match(workflow, /types: \[.*synchronize, edited.*\]/);
  const f = fakeGitHub(), { title, number } = f.pr;
  await f.event('opened');
  f.open();
  const event = text => ({ number, pull_request: { ...structuredClone(f.pr), title: text } }), both = [event(title), event('Update')];
  for (const payload of both) await quiet(() => verifyEvent(payload, f.gh));
  f.pr.title = 'Update';
  for (const payload of both) await assert.rejects(verifyEvent(payload, f.gh));
  f.pr.title = title;
  await assert.rejects(verifyEvent({ number, pull_request: { head: { sha: 'before the push' } } }, f.gh), /PR changed during validation/);
});

test('the gate creates a missing record and trusts only the workflow account', async () => {
  const f = fakeGitHub();
  await verify(f.pr, { gh: f.gh });
  await assert.rejects(verify(f.pr, { gh: f.gh, strict: true }), /Missing issue controls record/);
  await f.gate();
  assert.equal(f.state.statuses.at(-1), 'success');
  const [comment] = f.state.comments.get(42);
  assert.ok(findRecord([comment]).record);
  assert.deepEqual(findRecord([{ ...comment, user: { login: 'agent-a', type: 'User' } }]), {});
  assert.equal(findRecord([{ ...comment, body: comment.body.replace('"High"', '"Severe"') }]).record, undefined);
});

test('recovery revalidates an issue that was edited while the workflow was down', async () => {
  const f = fakeGitHub();
  await f.event('opened');
  f.open();
  f.issue.body = f.issue.body.replace('P1', 'P0');
  f.issue.updated_at = f.now();
  await rejected(f.gate());
  assert.equal(f.state.statuses.at(-1), 'failure');
  await rejected(f.event('labeled'));
  assert.ok(f.labels().includes(blocked));
});

test('an edit during intake is retried instead of overwritten', async () => {
  const f = fakeGitHub(), { api } = f.gh;
  let reads = 0;
  f.gh.api = async (path, ...rest) => {
    if (path === '/issues/42' && !rest.length && ++reads === 2) f.issue.updated_at = f.now();
    return api(path, ...rest);
  };
  await assert.rejects(intake(42, { action: 'opened' }, f.gh), /Retry/);
  assert.deepEqual(f.state.writes, []);
});

test('standing and archived references cannot be claimed or close through a PR', async () => {
  for (const number of [2, 3, 4, 5, 6, 7, 8, 9, 10]) {
    const f = fixture();
    const digits = String(number).padStart(5, '0');
    f.issue.number = number;
    f.issue.title = f.pr.title = f.issue.title.replace('00042', digits);
    f.pr.head.ref = 'id-' + digits + '-work';
    f.pr.body = f.pr.body.replace('#42', '#' + number);
    f.commits[0].commit.message = f.pr.title;
    assert.throws(() => checkEvidence(f.issue, f.pr), /reference/);
    const g = fakeGitHub(f);
    await intake(number, {}, g.gh);
    assert.equal(g.state.issues.get(number).assignees.length, 0);
    assert.deepEqual(g.labels(number).filter(name => name.startsWith('status:')), [blocked]);
    assert.match(g.comment(number), /reference/);
    const count = g.state.writes.length;
    await intake(number, {}, g.gh);
    assert.equal(count, g.state.writes.length);
    g.state.issues.get(number).state = 'closed';
    await intake(number, {}, g.gh);
    assert.ok(!g.labels(number).includes(blocked));
  }
});

test('a copied marker cannot turn an ordinary issue into a protected reference', async () => {
  for (const name of ['agent-board', 'goal-board']) {
    const g = fakeGitHub();
    g.issue.body = '<!-- pokeinfinity:' + name + ':v1 -->\n' + g.issue.body;
    await g.event('opened');
    assert.deepEqual(g.issue.assignees, [{ login: 'agent-a' }]);
    assert.ok(g.labels().includes('status:in-review'));
  }
});

test('implementation requires one reproducible check and one result per acceptance ID', () => {
  for (const [target, change] of [
    ['issue', body => body.replace('- AC1', '- AC2')],
    ['issue', body => body.replace('Two disposable cartridges', 'TBD')],
    ['issue', body => body.replace('`node --test tests/contracts.test.mjs`', '')],
    ['issue', body => body.replace('- AC2', 'also test this\n- AC2')],
    ['pr', body => body.replace(/- AC2 .*/, '')],
    ['pr', body => body.replace('AC2', 'AC3')],
    ['pr', body => body.replace('AC2', 'AC1')],
    ['pr', body => body.replace('AC2', 'AC0')],
    ['pr', body => body.replace('Both cross-cartridge writes failed.', 'TBD')],
  ]) {
    const f = fixture();
    f[target].body = change(f[target].body);
    assert.throws(() => checkEvidence(f.issue, f.pr), /acceptance|evidence/i);
  }
  const valid = fixture();
  valid.pr.body = valid.pr.body.replace('### Risk', '\nHead and check counts follow.\n### Risk');
  assert.doesNotThrow(() => checkEvidence(valid.issue, valid.pr));
});

test('legacy decisions and release records still support prose acceptance', () => {
  const { change, release } = releaseCase();
  for (const item of [change.issue, release])
    item.body = item.body.replace(/- AC1[\s\S]*?### Controls/, 'Reproduce the previous decision.\n### Controls');
  assert.doesNotThrow(() => releaseNotes(release, [change]));
});

test('the live status and the read-only validator both reject an unmapped PR', async () => {
  const g = fakeGitHub();
  await g.event('opened');
  g.pr.body = g.pr.body.replace('AC2', 'AC3');
  await assert.rejects(verify(g.pr, { gh: g.gh }), /evidence/);
  await rejected(g.gate());
  assert.equal(g.state.statuses.at(-1), 'failure');
});
