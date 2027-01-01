import { test } from 'node:test';
import assert from 'node:assert/strict';
import { mkdtempSync, readdirSync, readFileSync, rmSync, statSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { completeRelease, liveAttempt, noteAttempt, openAttempt, readAttempts, recordGaps, repairAttempt } from '../tools/release/record.mjs';

const hex = (digit, length = 64) => digit.repeat(length);
const legacy = { version: null, commit: hex('9', 40), digest: null };
const releaseIssue = (number, version) => ({ number, state: 'open', title: '[ID-' + String(number).padStart(5, '0') + '] [RELEASE] ' + version,
  body: ['Type', 'RELEASE', 'Priority', 'P1', 'Impact', 'Players get the new version.', 'Risk', 'High', 'Risk rationale', 'It changes the live site.',
    'Scope', 'One frozen package.', 'Acceptance', 'The live site matches.', 'Controls', 'One approval for each attempt.', 'Recovery', 'Restore the previous version.']
    .map((text, i) => i % 2 ? text + '\n' : '### ' + text + '\n').join('\n') });

// In-memory GitHub. `breaks(path, method)` returns 'before' or 'after' to lose a request or only its answer.
function fakeGitHub() {
  const store = { deployments: [], statuses: new Map(), comments: [], tags: [], releases: [], writes: [] };
  const issues = { 100: releaseIssue(100, 'v1.0.0'), 101: releaseIssue(101, 'v1.1.0'), 102: releaseIssue(102, 'v1.2.0') };
  let id = 0;
  const hub = { store, breaks: () => null };
  hub.api = async (path, method = 'GET', body) => {
    const failure = method === 'GET' ? null : hub.breaks(path, method, body);
    if (failure === 'before') throw Error('GitHub request failed (503)');
    if (method !== 'GET') store.writes.push(method + ' ' + path);
    const answer = write(path, method, structuredClone(body));
    if (failure === 'after') throw Error('The operation was aborted due to timeout');
    return structuredClone(answer);
  };
  const write = (path, method, body) => {
    if (method === 'GET') return issues[path.split('/')[2]];
    const status = /^\/deployments\/(\d+)\/statuses$/.exec(path);
    if (path === '/deployments') {
      assert.equal(body.auto_merge, false);
      store.deployments.unshift({ id: ++id, creator: { id: 7 }, sha: body.ref, task: body.task, environment: body.environment, payload: body.payload });
      return store.deployments[0];
    }
    if (status) {
      assert.equal(body.auto_inactive, false);
      assert.ok(body.description.length <= 140, 'GitHub allows 140 characters');
      const rows = store.statuses.get(Number(status[1])) ?? [];
      store.statuses.set(Number(status[1]), [{ id: ++id, state: body.state, description: body.description }, ...rows]);
      return {};
    }
    if (method === 'PATCH') return Object.assign(store.comments.find(row => row.id === Number(path.split('/').at(-1))), body);
    if (path.endsWith('/comments')) return store.comments.push({ id: ++id, issue: path, user: { id: 7 }, author_association: 'CONTRIBUTOR', ...body });
    if (path === '/git/refs') return store.tags.push({ ref: body.ref, object: { type: 'commit', sha: body.sha } });
    if (path === '/releases') return store.releases.push(body);
    throw Error('Unexpected write ' + path);
  };
  hub.list = async path => structuredClone(path.startsWith('/deployments?environment=production') ? store.deployments
    : path.startsWith('/deployments/') ? store.statuses.get(Number(path.split('/')[2])) ?? []
      : path.startsWith('/git/matching-refs/tags/') ? store.tags.filter(({ ref }) => ref.startsWith('refs/tags/' + path.split('/').at(-1)))
        : path === '/releases' ? store.releases : store.comments.filter(({ issue }) => issue === path));
  return hub;
}

function setup(t) {
  const dir = mkdtempSync(join(tmpdir(), 'release-record-'));
  t.after(() => rmSync(dir, { recursive: true }));
  let time = Date.UTC(2026, 0, 1);
  const gh = fakeGitHub();
  return { gh, store: gh.store, deps: { gh, dir, now: () => new Date(time += 1000) } };
}
const first = { kind: 'release', issue: 100, version: 'v1.0.0', commit: hex('a', 40), digest: hex('b'), preparation: 555,
  approval: 'approval-1', previous: legacy, planned: { files: 3, bytes: 900, sha256: hex('c') }, changes: [7, 14] };
const second = { ...first, issue: 101, version: 'v1.1.0', commit: hex('d', 40), digest: hex('e'), approval: 'approval-2',
  previous: { version: 'v1.0.0', commit: first.commit, digest: first.digest }, changes: [20] };
const live = ({ commit, digest }) => ({ observed: { commit, digest }, evidence: { checked: 'site' } });
async function succeed(input, deps) {
  const { id } = await openAttempt(input, deps);
  await noteAttempt(id, { name: 'started' }, deps);
  await noteAttempt(id, { name: 'verified', files: 3, bytes: 900, ...live(input) }, deps);
  return id;
}
const states = async gh => (await readAttempts(gh)).map(({ id, state }) => id + ' ' + state);

test('a verified attempt keeps its candidate, prior version, totals and evidence, and leaves the tag pending', async t => {
  const { gh, store, deps } = setup(t);
  assert.equal(await succeed(first, deps), 'v1.0.0-1');
  const [attempt] = await readAttempts(gh);
  assert.deepEqual(attempt.events.map(({ name }) => name), ['authorized', 'started', 'verified']);
  assert.deepEqual([attempt.commit, attempt.digest, attempt.preparation, attempt.previous], [first.commit, first.digest, 555, legacy]);
  assert.deepEqual([attempt.events[2].files, attempt.events[2].bytes], [3, 900]);
  assert.match(attempt.events[2].evidence, /^[a-f0-9]{32}$/);
  assert.equal(liveAttempt(await readAttempts(gh)).id, 'v1.0.0-1');
  assert.equal(store.comments.length, 1);
  assert.match(store.comments[0].body, /#7, #14[\s\S]*Tag: pending/);
  assert.equal(await completeRelease('v1.0.0', '', deps), 'pending');
  assert.equal(store.tags.length + store.releases.length, 0);
});

test('a failed attempt is retried as a new attempt with the same package and its own approval', async t => {
  const { gh, deps } = setup(t);
  const { id } = await openAttempt(first, deps);
  await noteAttempt(id, { name: 'started' }, deps);
  await noteAttempt(id, { name: 'failed', files: 1, bytes: 300, reason: 'upload-failed', ...live(legacy) }, deps);
  assert.equal(liveAttempt(await readAttempts(gh)), null);
  await assert.rejects(openAttempt(first, deps), /own approval/);
  await assert.rejects(openAttempt({ ...first, approval: 'x', digest: hex('f') }, deps), /changed candidate/);
  await succeed({ ...first, approval: 'approval-retry' }, deps);
  assert.deepEqual(await states(gh), ['v1.0.0-1 failed', 'v1.0.0-2 verified']);
  const [a, b] = await readAttempts(gh);
  assert.equal(a.digest, b.digest);
  assert.notEqual(a.deployment, b.deployment);
});

test('an unknown result blocks every new attempt until an observation settles it', async t => {
  const { gh, deps } = setup(t);
  const { id } = await openAttempt(first, deps);
  await noteAttempt(id, { name: 'started' }, deps);
  await noteAttempt(id, { name: 'unknown', files: 3, bytes: 900, reason: 'activation-timeout', providerVersion: 'provider-1' }, deps);
  for (const input of [{ ...first, approval: 'again' }, second]) await assert.rejects(openAttempt(input, deps), /no final result/);
  await noteAttempt(id, { name: 'verified', ...live(first) }, deps);
  assert.deepEqual(await states(gh), ['v1.0.0-1 verified']);
  await assert.rejects(noteAttempt(id, { name: 'failed', reason: 'late', ...live(legacy) }, deps), /cannot go from/);
});

test('only an observation of the exact package is a success, and only the previous version is a failure', async t => {
  const { store, deps } = setup(t);
  const { id } = await openAttempt(first, deps);
  await assert.rejects(noteAttempt(id, { name: 'verified', ...live(first) }, deps), /cannot go from/);
  await assert.rejects(noteAttempt(id, { name: 'failed', files: 1, bytes: 1, reason: 'upload-failed' }, deps), /before the first write/);
  await noteAttempt(id, { name: 'started' }, deps);
  const writes = store.writes.length;
  // The tag is already there, and it still proves nothing.
  store.tags.push({ ref: 'refs/tags/v1.0.0', object: { type: 'commit', sha: first.commit } });
  for (const event of [{}, live({ ...first, digest: hex('f') }), live(legacy), { observed: live(first).observed }])
    await assert.rejects(noteAttempt(id, { name: 'verified', ...event }, deps), /Only a live site/);
  for (const event of [{}, live(first), live({ ...legacy, digest: hex('f') })])
    await assert.rejects(noteAttempt(id, { name: 'failed', reason: 'upload-failed', ...event }, deps), /still live/);
  assert.equal(store.writes.length, writes);
});

// Every write of a whole attempt is lost once, first the request and then only the answer.
for (const failure of ['before', 'after']) test('a write lost ' + failure + ' it reached GitHub is repaired without another attempt', async t => {
  const total = 7; // One Deployment, three statuses, one comment and two updates of it.
  for (let at = 0; at < total; at++) {
    const { gh, store, deps } = setup(t);
    let seen = 0, broken = 0;
    gh.breaks = () => seen++ === at ? (broken++, failure) : null;
    const steps = [() => openAttempt(first, deps), () => noteAttempt('v1.0.0-1', { name: 'started' }, deps),
      () => noteAttempt('v1.0.0-1', { name: 'verified', files: 3, bytes: 900, ...live(first) }, deps)];
    for (const step of steps) try { await step(); } catch (error) {
      assert.match(error.message, /saved on this machine[\s\S]*(Send nothing|Do not deploy again)[\s\S]*repair v1\.0\.0-1/);
      await repairAttempt('v1.0.0-1', deps);
    }
    assert.equal(broken, 1);
    assert.deepEqual(await recordGaps('v1.0.0-1', deps), []);
    assert.equal(store.deployments.length, 1);
    assert.deepEqual((await readAttempts(gh))[0].events.map(({ name }) => name), ['authorized', 'started', 'verified']);
    assert.equal(store.comments.length, 1);
    assert.match(store.comments[0].body, /Verified live/);
    const writes = store.writes.length;
    await repairAttempt('v1.0.0-1', deps);
    assert.equal(store.writes.length, writes, 'A complete record needs no write');
  }
});

test('a live site with a missing record is visible, and blocks the next attempt until it is repaired', async t => {
  const { gh, deps } = setup(t);
  const { id } = await openAttempt(first, deps);
  await noteAttempt(id, { name: 'started' }, deps);
  gh.breaks = () => 'before';
  await assert.rejects(noteAttempt(id, { name: 'verified', files: 3, bytes: 900, ...live(first) }, deps), /Do not deploy again/);
  gh.breaks = () => null;
  const gaps = await recordGaps(id, deps);
  assert.equal(gaps.length, 1);
  assert.match(gaps[0], /^verified /);
  assert.deepEqual(await states(gh), ['v1.0.0-1 started']);
  await assert.rejects(openAttempt(second, deps), /Repair the record of v1\.0\.0-1/);
  await repairAttempt(id, deps);
  await openAttempt(second, deps);
});

test('a disagreement stops every write', async t => {
  const { gh, store, deps } = setup(t);
  const id = await succeed(first, deps), [row] = store.deployments;
  const check = async pattern => {
    const writes = store.writes.length;
    await assert.rejects(repairAttempt(id, deps), pattern);
    await assert.rejects(openAttempt(second, deps));
    assert.equal(store.writes.length, writes);
  };
  row.payload.digest = hex('f');
  await check(/disagree/);
  row.payload.digest = first.digest;
  row.sha = hex('f', 40);
  await check(/another commit/);
  row.sha = first.commit;
  const statuses = store.statuses.get(row.id);
  store.statuses.set(row.id, [{ id: 999, state: 'inactive', description: '' }, ...statuses]);
  await check(/Unexpected status/);
  store.statuses.set(row.id, statuses.filter(({ state }) => state !== 'in_progress'));
  await check(/out of order/);
  store.statuses.set(row.id, statuses);
  store.deployments.push({ ...row, id: 998 });
  await check(/same attempt ID/);
  store.deployments[1] = { id: 998, sha: first.commit, payload: '' };
  await check(/Unknown entry/);
  store.deployments.pop();
  await repairAttempt(id, deps);
  assert.equal((await readAttempts(gh)).length, 1);
});

test('versions, issues and the live version must follow the records', async t => {
  const { gh, store, deps } = setup(t);
  await assert.rejects(openAttempt({ ...first, version: 'v1.1.0' }, deps), /names another version/);
  await assert.rejects(openAttempt({ ...first, kind: 'rollback' }, deps), /verified before/);
  await assert.rejects(openAttempt({ ...first, approval: '' }, deps), /approval/);
  assert.equal(store.writes.length, 0);
  await succeed(first, deps);
  await assert.rejects(openAttempt({ ...first, approval: 'again' }, deps), /already live/);
  await assert.rejects(openAttempt({ ...second, previous: legacy }, deps), /differs from the last verified/);
  for (const [change, message] of [[{ previous: { ...legacy, commit: 'e'.repeat(40) } }, /differs from the last verified/], [{ kind: 'rollback' }, /verified before/]])
    await assert.rejects(openAttempt({ ...second, previous: legacy, returned: true, ...change }, deps), message);
  await succeed(second, deps);
  await assert.rejects(openAttempt({ ...first, previous: legacy, returned: true, approval: 'approval-later' }, deps), /as a rollback/);
  const back = { ...first, previous: { version: 'v1.1.0', commit: second.commit, digest: second.digest }, approval: 'approval-back' };
  await assert.rejects(openAttempt(back, deps), /as a rollback/);
  assert.equal(await succeed({ ...back, kind: 'rollback' }, deps), 'v1.0.0-2');
  assert.equal(liveAttempt(await readAttempts(gh)).id, 'v1.0.0-2');
  assert.deepEqual(await states(gh), ['v1.0.0-1 verified', 'v1.1.0-1 verified', 'v1.0.0-2 verified']);
});

test('private details stay on this machine', async t => {
  const { store, deps } = setup(t);
  const secret = 'restricted-value';
  const { id } = await openAttempt({ ...first, approval: secret, address: secret, planned: { ...first.planned, upload: [secret] },
    previous: { ...legacy, account: secret } }, deps);
  await noteAttempt(id, { name: 'started' }, deps);
  await assert.rejects(noteAttempt(id, { name: 'unknown', reason: 'Failed for ' + secret }, deps), /reason code/);
  await noteAttempt(id, { name: 'verified', ...live(first), providerVersion: secret, evidence: { secret } }, deps);
  assert.ok(!JSON.stringify([store, [...store.statuses.values()]]).includes(secret));
  assert.deepEqual(readdirSync(deps.dir), ['v1.0.0-1.json']);
  const file = join(deps.dir, 'v1.0.0-1.json');
  assert.ok(readFileSync(file, 'utf8').includes(secret));
  if (process.platform !== 'win32') assert.equal(statSync(file).mode & 0o777, 0o600);
});

test('a copied comment from another account is never updated, whatever GitHub calls that account', async t => {
  const { store, deps } = setup(t), copied = { issue: '/issues/100/comments', body: '<!-- release-attempts:v1 -->\nVerified live.' };
  // The last one has no author, as after the deletion of its account.
  store.comments.push({ ...copied, id: 900, user: { id: 8 }, author_association: 'MEMBER' }, { ...copied, id: 901, user: { id: 9 }, author_association: 'NONE' }, { ...copied, id: 902, user: null });
  const { id } = await openAttempt(first, deps);
  await noteAttempt(id, { name: 'started' }, deps);
  assert.equal(store.comments.length, 4);
  for (const { body } of store.comments.slice(0, 3)) assert.equal(body, copied.body);
});

function testAuthority(gh, reservations) {
  const pins = { ...first, creator: 7, appId: 23 };
  const admin = {
    rules: [JSON.parse(readFileSync('.github/tags.ruleset.json'))],
    list: async () => admin.rules.map(({ target }, i) => ({ target, id: i + 1 })),
    api: async path => structuredClone(admin.rules[Number(path.split('/').at(-1)) - 1]),
    stage: async rules => { admin.rules = rules; },
    open: async rules => { admin.rules = rules; },
    restore: async rules => { admin.rules = rules; }
  };
  return { pins, admin, reservations, app: { id: 23, api: gh.api } };
}

test('an unlocked tag and release are created once, only for a verified version', async t => {
  const { gh, store, deps } = setup(t), notes = '[ID-00100] [RELEASE] v1.0.0\n\n- [ID-00007] [FEAT] Add both games';
  const unlocked = { gh, authority: testAuthority(gh, deps.dir) };
  const { id } = await openAttempt(first, deps);
  await assert.rejects(completeRelease('v1.0.0', notes, unlocked), /Only a verified version/);
  await noteAttempt(id, { name: 'started' }, deps);
  await noteAttempt(id, { name: 'verified', ...live(first) }, deps);
  gh.breaks = path => path === '/releases' ? 'before' : null;
  await assert.rejects(completeRelease('v1.0.0', notes, unlocked));
  gh.breaks = () => null;
  for (let i = 0; i < 2; i++) assert.equal(await completeRelease('v1.0.0', notes, unlocked), 'created');
  assert.deepEqual([store.tags.length, store.releases.length], [1, 1]);
  assert.equal(store.tags[0].object.sha, first.commit);
  assert.match(store.comments[0].body, /Tag: at this commit/);
  store.tags[0].object.sha = hex('f', 40);
  await assert.rejects(completeRelease('v1.0.0', notes, unlocked), /another commit/);
  assert.deepEqual(await states(gh), ['v1.0.0-1 verified']);
});

test('only while the first release is the only verified one may another start from before it', async t => {
  const { gh, deps } = setup(t), fix = { ...second, previous: legacy, returned: true, approval: 'approval-fix' };
  await succeed(first, deps);
  // A failed try proves nothing new, so the next one may still start there.
  const { id } = await openAttempt({ ...fix, approval: 'approval-failed' }, deps);
  await noteAttempt(id, { name: 'failed', reason: 'stopped' }, deps);
  await assert.rejects(openAttempt({ ...fix, returned: false }, deps), /differs from the last verified/);
  await succeed(fix, deps);
  assert.equal(liveAttempt(await readAttempts(gh)).previous.version, null);
  await assert.rejects(openAttempt({ ...fix, issue: 102, version: 'v1.2.0', commit: hex('7', 40), digest: hex('8'), approval: 'approval-third' }, deps), /differs from the last verified/);
});

test('staged tag policy checks the actual release request against fresh records', async t => {
  const { tagPlan, checkTagRequest } = await import('../tools/governance/tag-plan.mjs');
  const { gh, store, deps } = setup(t);
  const pins = { ...first, creator: 7, appId: 23 };
  await succeed(first, deps);
  const attempts = await readAttempts(gh);
  const { window, target } = tagPlan(pins, attempts, []);
  const check = request => checkTagRequest(pins, attempts, store.tags.map(tag => tag.ref), window, request);
  const expected = { method: 'POST', path: '/git/refs', body: target };
  for (const change of [{ method: 'PATCH' }, { method: 'DELETE' }, { body: { ...target, sha: hex('c', 40) } },
    { body: { ...target, force: true } }, { body: { ...target, ref: 'refs/tags/v2.0.0' } }])
    assert.throws(() => check({ ...expected, ...change }), /Only creation/);
  assert.throws(() => checkTagRequest(pins, attempts, [], [], expected), /ruleset count/);
  const api = gh.api;
  let checked = 0;
  gh.api = async (path, method, body) => {
    if (path === '/git/refs') {
      checkTagRequest(pins, await readAttempts(gh), store.tags.map(tag => tag.ref), window, { method, path, body });
      checked++;
    }
    return api(path, method, body);
  };
  await completeRelease(first.version, '[ID-00100] [RELEASE] v1.0.0', { gh, authority: testAuthority(gh, deps.dir) });
  assert.equal(checked, 1);
  assert.equal(store.tags.length, 1);
  assert.throws(() => check(expected), /already tagged/);
});

for (const fault of ['before', 'after', 'wrong SHA', 'wrong App', 'hidden actors', 'open failure', 'failed restore', 'new attempt']) {
  test('protected release tag handles ' + fault, async t => {
    const { gh, store, deps } = setup(t);
    await succeed(first, deps);
    const authority = testAuthority(gh, deps.dir), { admin } = authority;
    const locked = structuredClone(admin.rules);
    const notes = '[ID-00100] [RELEASE] v1.0.0';
    const finish = () => completeRelease(first.version, notes, { gh, authority });
    assert.equal(await completeRelease(first.version, notes, { gh, tagsUnlocked: true }), 'pending');
    let calls = 0;
    gh.breaks = path => {
      if (path !== '/git/refs') return null;
      calls++;
      return fault;
    };
    if (fault === 'wrong SHA') authority.pins.commit = hex('c', 40);
    if (fault === 'wrong App') authority.app.id++;
    if (fault === 'failed restore') admin.restore = async () => {};
    admin.open = async rules => {
      admin.rules = rules;
      if (fault === 'hidden actors') delete rules[2].bypass_actors;
      if (fault === 'open failure') throw Error('Lost rules response');
      if (fault === 'new attempt') await openAttempt(second, deps);
    };
    if (fault === 'after') {
      assert.equal(await finish(), 'created');
      assert.equal(store.releases.length, 1);
    } else {
      await assert.rejects(finish());
      if (fault === 'before') {
        const restarted = testAuthority(gh, deps.dir);
        await assert.rejects(completeRelease(first.version, notes, { gh, authority: restarted }), /reserved/);
      }
      assert.equal(store.releases.length, 0);
    }
    assert.equal(calls, ['before', 'after', 'failed restore'].includes(fault) ? 1 : 0);
    if (fault !== 'failed restore') assert.deepEqual(admin.rules, locked);
  });
}

// v1.0.0 went live before this repository existed. Only the publishing machine has its record.
const imported = { attempt: { id: 'v1.0.0-1', version: 'v1.0.0', commit: '062117ba77d2caaf9aaf34056e483acd536c8f88',
  digest: '2b549ae87a7972683f5a30db00cc1379fdc3bc29cfe80595b6642d34ee16ebfb' }, events: [{ name: 'authorized' }, { name: 'verified' }] };
const keep = (dir, copy) => writeFileSync(join(dir, copy.attempt.id + '.json'), JSON.stringify(copy));

test('the release from before this repository needs no GitHub record, and the next one replaces it', async t => {
  const { gh, store, deps } = setup(t), next = { ...second, previous: { version: null, commit: imported.attempt.commit, digest: null } };
  keep(deps.dir, imported);
  await assert.rejects(repairAttempt('v1.0.0-1', deps), /stays on this machine only/);
  await assert.rejects(openAttempt({ ...next, issue: 100, version: 'v1.0.0' }, deps), /Version must advance/);
  for (const previous of [legacy, null]) await assert.rejects(openAttempt({ ...next, previous }, deps), /release before this repository/);
  assert.equal(store.writes.length, 0);
  await succeed(next, deps);
  assert.deepEqual(await states(gh), ['v1.1.0-1 verified']);
  assert.deepEqual(JSON.parse(readFileSync(join(deps.dir, 'v1.0.0-1.json'), 'utf8')), imported);
  await succeed({ ...second, issue: 102, version: 'v1.2.0', commit: hex('f', 40), digest: hex('1'), approval: 'approval-3',
    previous: { version: 'v1.1.0', commit: next.commit, digest: next.digest } }, deps);
});

test('no other local record passes as the release from before this repository', async t => {
  const { attempt, events } = imported;
  for (const copy of [{ attempt: { ...attempt, commit: hex('a', 40) }, events }, { attempt: { ...attempt, digest: hex('b') }, events },
    { attempt: { ...attempt, id: 'v1.0.0-2' }, events }, { attempt, events: events.slice(0, 1) }]) {
    const { store, deps } = setup(t);
    copy.events = copy.events.map(event => ({ at: '2026-01-01T00:00:00Z', files: 0, bytes: 0, evidence: null, reason: null, ...event }));
    keep(deps.dir, copy);
    await assert.rejects(openAttempt({ ...second, previous: legacy }, deps), /Repair the record of v1\.0\.0-\d first/);
    assert.equal(store.writes.length, 0);
  }
});
