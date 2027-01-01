// Going back to an earlier version, against a fake provider that can only look and activate.
import assert from 'node:assert/strict';
import { mkdtempSync, rmSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import test from 'node:test';
import { sha256 } from '../tools/release/publish-package.mjs';
import { openState } from '../tools/release/publish-state.mjs';
import { approveRollback, publish, reconcile, rollback } from '../tools/release/publish.mjs';

const issue = 900, consequences = ['firered: saves stay stored, but nobody can load them'];
function setup(t) {
  const dir = mkdtempSync(join(tmpdir(), 'rollback-'));
  t.after(() => rmSync(dir, { recursive: true, force: true }));
  const p = { host: { env: { ALLOW_PROD: '1' }, platform: 'darwin', config: { enabled: true }, container: false }, issue, active: 'v-2', players: 0, writes: [], clock: 1e12, records: [], consequences, problems: [], open: true,
    verify: async ({ version, subject }) => ({ outcome: version === 'v-1' && subject.digest === 'a'.repeat(64) ? 'verified' : 'other' }) };
  p.now = () => p.clock;
  p.state = openState(join(dir, 'state'), p.now);
  p.request = async number => p.open ? { number, state: 'open', type: 'RELEASE' } : null;
  // The shape that planRollback returns. Its digest covers the whole plan.
  p.plan = async () => {
    if (p.problems.length) return { ready: false, problems: p.problems, plan: null };
    const plan = { kind: 'rollback', address: 'https://example.test', from: { version: p.active, digest: 'b'.repeat(64) },
      to: { version: 'v-1', digest: 'a'.repeat(64), commit: 'c'.repeat(40) }, upload: [], consequences: p.consequences, ...p.change };
    return { ready: true, problems: [], plan: { ...plan, sha256: sha256(JSON.stringify(plan)) } };
  };
  const never = name => async () => assert.fail('A rollback called ' + name);
  p.provider = { look: async () => ({ active: p.seen ?? p.active, players: p.players }), open: never('open'), upload: never('upload'), addVersion: never('addVersion'),
    activate: async version => {
      p.writes.push(version);
      if (p.lost !== 'request') p.active = version;
      if (p.lost) throw Error('No answer');
    } };
  const note = step => async attempt => { p.records.push([step, attempt]); };
  p.record = { history: async () => ({}), start: note('start'), finish: note('finish'), unclear: note('unclear') };
  p.approve = async typed => approveRollback({ ...p, ask: async text => {
    p.shown = text;
    return typed ?? 'roll back ' + (await p.plan()).plan.sha256.slice(0, 12);
  } });
  p.run = () => rollback(p);
  p.refused = async message => {
    await assert.rejects(p.run(), message);
    assert.deepEqual(p.writes, []);
  };
  return p;
}

test('an approved rollback activates the earlier version with no upload and is verified', async t => {
  const p = setup(t);
  await p.approve();
  assert.match(p.shown, /nobody can load them/);
  assert.deepEqual(await p.run(), { outcome: 'live' });
  assert.deepEqual([p.writes, p.active, p.state.attempt()], [['v-1'], 'v-1', null]);
  assert.deepEqual(p.records.map(([step, { kind, outcome, planned }]) => [step, kind, outcome, planned]),
    [['start', 'rollback', null, { files: 0, bytes: 0 }], ['finish', 'rollback', 'live', { files: 0, bytes: 0 }]]);
  assert.doesNotMatch(JSON.stringify(p.records), /v-1|v-2|example\.test/);
});

test('a rollback needs its own current approval of exactly this plan', async t => {
  const p = setup(t);
  await p.refused(/not approved/);
  await assert.rejects(p.approve('publish aaaaaaaaaaaa'), /Not approved/);
  await p.refused(/not approved/);
  const { plan } = await p.plan();
  p.state.approve({ kind: 'release', issue, address: plan.address, priorVersion: 'v-2', commit: plan.to.commit, digest: plan.to.digest, plan: plan.sha256 });
  await p.refused(/for another kind/);
  await p.approve();
  p.consequences = [...consequences, 'emerald: the same'];
  await p.refused(/for another plan/);
  p.consequences = consequences;
  p.clock += 30 * 60000;
  await p.refused(/expired/);
  await p.approve();
  p.open = false;
  await p.refused(/no open release request/);
  p.open = true;
  await p.run();
  await assert.rejects(p.run(), /no usable plan|not approved/);
  assert.equal(p.writes.length, 1);
});

test('the approval of a rollback cannot publish a package', async t => {
  const p = setup(t);
  await p.approve();
  const candidate = { commit: 'c'.repeat(40), digest: 'a'.repeat(64), destination: { address: 'https://example.test', version: 'v-2' },
    plan: { upload: ['x'], remove: [], service: 'upload', bytes: 1, sha256: (await p.plan()).plan.sha256 } };
  await assert.rejects(publish({ ...p, candidate }), /for another kind/);
  assert.deepEqual(p.writes, []);
});

test('players, an unknown count, a changed live version or another publisher stop a rollback', async t => {
  const p = setup(t);
  await p.approve();
  for (const [players, message] of [[1, /Players are online/], [null, /unknown/]]) {
    p.players = players;
    await p.refused(message);
  }
  p.players = 0;
  p.seen = 'v-3';
  await p.refused(/live version changed/);
  delete p.seen;
  const free = p.state.lock();
  await p.refused(/Another publisher/);
  free();
  // Someone joins between the first check and the activation.
  const { start } = p.record;
  p.record.start = async attempt => { await start(attempt); p.players = 1; };
  await p.refused(/Players are online/);
  assert.equal(p.records.at(-1)[1].outcome, 'stopped');
});

test('only the enabled Mac host may approve or carry out a rollback', async t => {
  const p = setup(t);
  await p.approve();
  p.host = { ...p.host, env: { ALLOW_PROD: '1', CI: 'true' } };
  await p.refused(/CI may not/);
  await assert.rejects(p.approve(), /CI may not/);
  delete p.host;
  await p.refused(/disabled/);
});

test('a plan that is refused or would send files is never approved or carried out', async t => {
  const p = setup(t);
  p.problems = ['The bindings of the service differ'];
  await assert.rejects(p.approve('x'), /refused: The bindings/);
  p.problems = [];
  await p.approve();
  p.problems = ['The provider no longer has that version'];
  await p.refused(/refused: The provider no longer/);
  p.problems = [];
  for (const change of [{ upload: ['emerald.gz'] }, { kind: 'release' }, { to: { version: 'v-2', digest: 'a'.repeat(64) } }]) {
    p.change = change;
    await p.refused(/no usable plan/);
  }
});

test('an unclear rollback blocks every later attempt until it is reconciled by reading', async t => {
  for (const [lost, outcome] of [['answer', 'live'], ['request', 'stopped']]) {
    const p = setup(t);
    await p.approve();
    p.lost = lost;
    await assert.rejects(p.run(), /unknown whether/);
    assert.equal(p.records.at(-1)[0], 'unclear');
    await assert.rejects(p.approve('x'), /Reconcile it first/);
    await assert.rejects(p.run(), /Reconcile it first/);
    await assert.rejects(publish({ ...p, candidate: {} }), /Reconcile it first/);
    p.clock += 61 * 60000;
    assert.deepEqual(await reconcile(p), { outcome });
    assert.deepEqual([p.writes.length, p.state.attempt()], [1, null]);
  }
  const wrong = setup(t);
  await wrong.approve();
  wrong.verify = async () => ({ outcome: 'stale', problems: ['Earlier files: index.html'] });
  await assert.rejects(wrong.run(), /not verified/);
  await assert.rejects(wrong.run(), /Reconcile it first/);
});
