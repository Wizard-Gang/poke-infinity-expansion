// Publishes one approved package from the one trusted Mac. It is off until the owner turns it on there (docs/publishing.md).
//   approve    shows the report and records the owner's approval of exactly this package, plan and destination
//   publish    sends it once, after checking everything again
//   rollback   goes back to an earlier version that the provider still has, after an approval of its own
//   reconcile-agent  verifies one active release under an owner-issued grant with publishing disabled
//   reconcile  closes an attempt whose result was unclear, from what the provider serves now
import { setTimeout as sleep } from 'node:timers/promises';
import { randomUUID } from 'node:crypto';
import { existsSync, readFileSync } from 'node:fs';
import { join } from 'node:path';
import { pathToFileURL } from 'node:url';
import { isDigest, need, Refusal, sha256, subjectOf, unchanged } from './publish-package.mjs';
import { approvalMinutes, stateFolder } from './publish-state.mjs';

// Why this process may not publish. None of these can be switched off with an option.
export function hostProblems({ env, platform, config, container = existsSync('/.dockerenv') }, step, now = Date.now()) {
  const recovery = step === 'reconcile-agent';
  const problems = [];
  if (recovery) {
    const pin = config?.agentReconcile;
    if (config?.enabled !== false || typeof pin?.attempt !== 'string' || !/^[a-f0-9]{8}-(?:[a-f0-9]{4}-){3}[a-f0-9]{12}$/.test(pin.attempt) ||
        typeof pin.digest !== 'string' || !isDigest(pin.digest) || !Number.isSafeInteger(pin.expiresAt) ||
        !Number.isSafeInteger(pin.issuedAt) || pin.issuedAt > now || pin.expiresAt <= now ||
        pin.expiresAt - pin.issuedAt > approvalMinutes * 60000)
      problems.push('A current private reconciliation grant and disabled publisher are required');
  } else if (config?.enabled !== true) problems.push('The publisher is disabled on this machine');
  if (platform !== 'darwin' || container) problems.push('Only the Mac host may publish');
  if (env.CI || env.GITHUB_ACTIONS) problems.push('CI may not publish');
  if (!recovery && (env.CLAUDECODE || env.CLAUDE_CODE_REMOTE || env.CODEX_SANDBOX || env.CODEX_THREAD_ID)) problems.push('An agent session may not publish. The owner runs this command');
  if (env.ALLOW_PROD !== '1') problems.push('Publishing needs ALLOW_PROD=1');
  return problems;
}

// The facts about this process and the Mac's private settings.
function thisHost() {
  const file = join(stateFolder(), 'config.json');
  let config = null;
  // The error itself would show a part of the file, or its folder.
  try { if (existsSync(file)) config = JSON.parse(readFileSync(file, 'utf8')); } catch { throw new Refusal('The private settings are not readable'); }
  return { env: process.env, platform: process.platform, config };
}
function allowed(host) {
  const problems = hostProblems(host);
  need(!problems.length, problems.join('. '));
}

async function currentRequest(request, issue) {
  const found = await request(issue);
  need(found?.state === 'open' && found.type === 'RELEASE' && found.number === issue, 'There is no open release request for this publish');
}
async function unmoved(provider, priorVersion) {
  const { active, players } = await provider.look();
  need(active === priorVersion, 'The live version changed since the report');
  need(players !== null, 'The number of players is unknown');
  need(players === 0, 'Players are online');
}

// `ask` shows a text to the owner and returns what they typed.
async function confirm({ shown, verb, digest, subject, state, ask }) {
  const phrase = verb + ' ' + digest.slice(0, 12);
  const typed = await ask([typeof shown === 'string' ? shown : JSON.stringify(shown, null, 2), 'To approve this once, for ' + approvalMinutes + ' minutes, type: ' + phrase, ''].join('\n'));
  need(typed.trim() === phrase, 'Not approved');
  state.approve(subject);
}
export async function approve({ candidate, report, issue, state, request, ask, host = thisHost() }) {
  allowed(host);
  await ready({ state, request, issue });
  need(!unchanged(candidate), 'This package is already live');
  await confirm({ shown: report, verb: 'publish', digest: candidate.digest, subject: subjectOf(candidate, issue), state, ask });
}
async function ready({ state, request, issue }) {
  await currentRequest(request, issue);
  need(!state.attempt(), 'An earlier attempt is still open. Reconcile it first');
}

// `record` writes the attempt to GitHub (#23). `verify` compares what is served with the package (#25) and answers like judge.
// `saved` is what `verify` needs from before the attempt. It stays with the attempt, so reconciling also works after a restart.
export async function publish({ candidate, issue, saved, wait = sleep, state, provider, request, record, verify, now = Date.now, host = thisHost() }) {
  allowed(host);
  const unlock = state.lock();
  try {
    await ready({ state, request, issue });
    const { destination, plan } = candidate;
    if (unchanged(candidate)) {
      need((await provider.look()).active === destination.version, 'The live version changed since the report');
      return { outcome: 'already live' };
    }
    return await attemptOnce({ subject: subjectOf(candidate, issue), saved, prior: { commit: destination.commit ?? null, digest: destination.digest ?? null },
      planned: { files: plan.upload.length, bytes: plan.bytes }, wait, state, provider, request, record, verify, now, check: () => provider.fits(candidate), async prepare(send) {
        const session = await provider.open(candidate);
        const extra = session.missing.filter(name => !plan.upload.includes(name));
        need(!extra.length, 'The provider no longer has ' + extra.length + ' files that the plan reuses');
        const completion = await provider.upload(candidate, session, send), version = await provider.addVersion(candidate, completion);
        send(0, [...candidate.service.values()].reduce((sum, { length }) => sum + length, 0));
        return version;
      } });
  } finally {
    unlock();
  }
}

// `plan` reads the destination again and answers like planRollback (#25). It runs for the approval and again for the
// rollback itself, so an earlier version that no longer fits is refused even after the approval.
async function rollbackSubject(plan, issue) {
  const { ready: fits, problems, plan: found } = await plan();
  need(fits === true && found, 'This rollback is refused: ' + (problems ?? []).join('; '));
  const { kind, address, from, to, upload, sha256: digest } = found;
  need(kind === 'rollback' && upload?.length === 0 && from?.version && to?.version && from.version !== to.version && isDigest(digest) && isDigest(to.digest),
    'The rollback has no usable plan');
  return { found, subject: { kind, issue, address, priorVersion: from.version, commit: to.commit, digest: to.digest, plan: digest } };
}
export async function approveRollback({ plan, issue, state, request, ask, host = thisHost() }) {
  allowed(host);
  await ready({ state, request, issue });
  const { found, subject } = await rollbackSubject(plan, issue);
  // The phrase names the plan, which also covers the saves that players could no longer load.
  await confirm({ shown: found, verb: 'roll back', digest: subject.plan, subject, state, ask });
}
export async function rollback({ plan, issue, saved, state, provider, request, record, verify, now = Date.now, host = thisHost() }) {
  allowed(host);
  const unlock = state.lock();
  try {
    await ready({ state, request, issue });
    const { found: { from, to }, subject } = await rollbackSubject(plan, issue);
    return await attemptOnce({ subject, saved, prior: { commit: from.commit ?? null, digest: from.digest }, planned: { files: 0, bytes: 0 },
      state, provider, request, record, verify, now, prepare: () => to.version });
  } finally {
    unlock();
  }
}

// Is this the unsealed version that a release on this Mac replaced? The owner can go back to it by hand (docs/publishing.md).
// Its name at the provider tells it from any other version that nobody recorded.
const returned = (state, { kind, priorVersion }, { commit, digest }) => kind === 'release' && digest === null && state.closed().some(attempt =>
  attempt.outcome === 'live' && attempt.subject.kind === 'release' && attempt.subject.priorVersion === priorVersion && attempt.prior.commit === commit && attempt.prior.digest === null);

// One approved change of the live version. `check` only reads. `prepare` returns the version to activate, without moving any
// traffic, and tells `send` how many files and bytes it sent.
async function attemptOnce({ subject, saved, wait, prior, planned, check = () => {}, prepare, state, provider, request, record, verify, now }) {
  const approval = state.approval(subject), { issue, commit, priorVersion } = subject;
  await unmoved(provider, priorVersion);
  // Before the approval is spent. addVersion checks it again.
  await check();
  const history = await record.history(subject, prior, returned(state, subject, prior));
  const attempt = { id: randomUUID(), approval: approval.id, subject, phase: 'started', startedAt: now(), version: null, sent: { files: 0, bytes: 0 }, prior, planned, saved };
  const enter = (phase, more) => state.saveAttempt(Object.assign(attempt, { phase }, more));
  state.spend(approval);
  enter('started');
  try {
    await record.start(publicOf(attempt), history);
    enter('uploading');
    const version = await prepare((files, bytes) => enter('uploading', { sent: { files: attempt.sent.files + files, bytes: attempt.sent.bytes + bytes } }));
    need(version && version !== priorVersion, 'The provider named no new version');
    enter('uploaded', { version });
    // Uploading takes a while. Nothing may have changed when players start to get the new version.
    await currentRequest(request, issue);
    need(now() - approval.createdAt < approvalMinutes * 60000, 'The approval expired during the upload');
    await unmoved(provider, priorVersion);
  } catch (error) {
    // No traffic was moved. The attempt still stays open unless the earlier version is seen to be live.
    const seen = await provider.look().catch(() => null);
    if (seen?.active === priorVersion) await close({ attempt, state, record, outcome: 'stopped', seen, now });
    else await unclear(record, attempt);
    throw error;
  }
  enter('activating', { activatedAt: now() });
  try {
    await provider.activate(attempt.version, { commit });
  } catch (error) {
    await unclear(record, attempt);
    throw new Error('It is unknown whether the new version is live. Do not publish again before reconciling. ' + error.message);
  }
  enter('active');
  return settle({ attempt, wait, state, provider, record, verify, now });
}

// What may leave this machine: no version or approval of the provider, no address and nothing of `saved`.
const publicOf = ({ id, approval, subject: { kind, issue, commit, digest, plan }, prior, planned, sent, startedAt, finishedAt = null, outcome = null }) =>
  ({ id, approval: sha256(approval), kind, issue, commit, digest, plan, prior, planned, sent, startedAt, finishedAt, outcome });
// Best effort: the open attempt on this machine is what blocks the next publish.
const unclear = (record, attempt) => record.unclear(publicOf(attempt)).catch(() => {});
// `seen` is the evidence for the outcome.
async function close({ attempt, state, record, outcome, seen = attempt.seen, now }) {
  Object.assign(attempt, { outcome, seen, finishedAt: attempt.finishedAt ?? now() });
  state.saveAttempt(attempt);
  try {
    await record.finish(publicOf(attempt), seen);
  } catch {
    // The attempt stays open until reconcile repairs the record. That needs no other upload.
    return { outcome, record: 'missing' };
  }
  state.closeAttempt(attempt);
  return { outcome };
}
async function settle({ attempt, wait, state, provider, record, verify, now }) {
  // Only a fresh publish supplies a wait function. Neither rollback nor reconciliation retries.
  let result;
  for (let check = 1; ; check++) {
    const { active } = await provider.look().catch(() => ({}));
    result = active === attempt.version ? await verify(attempt).catch(({ message }) => ({ problems: [message] })) : null;
    if (result?.outcome === 'verified') return close({ attempt, state, record, outcome: 'live', seen: { active, ...result }, now });
    if (!wait || result?.outcome !== 'stale' || check >= 5) break;
    await wait(1000 * 2 ** (check - 1));
  }
  await unclear(record, attempt);
  throw new Refusal(['The new version was activated but not verified. Reconcile before anything else', ...result ? [(result.outcome ?? 'unknown') + ': ' + (result.problems ?? []).join('; ')] : []].join('. '));
}

// Never uploads or activates anything.
export async function reconcile({ state, provider, record, verify, now = Date.now, recoveryHost }) {
  const unlock = state.lock();
  try {
    const attempt = state.attempt();
    need(attempt, 'No attempt is open');
    if (recoveryHost) {
      const validate = () => {
        const current = recoveryHost();
        need(!hostProblems(current, 'reconcile-agent', now()).length, 'Invalid reconciliation grant');
        const pin = current.config.agentReconcile;
        need(attempt.id === pin.attempt && attempt.subject.digest === pin.digest &&
          attempt.subject.kind === 'release' && attempt.phase === 'active' && (!attempt.outcome || attempt.outcome === 'live'),
          'The grant does not match an active release');
      };
      validate();
      // Always repeat live verification, including after a failed record write.
      return await settle({ attempt, state, provider, record, now, verify: async current => {
        const result = await verify(current);
        validate();
        return result;
      } });
    }
    if (attempt.outcome) return await close({ attempt, state, record, outcome: attempt.outcome, now });
    const seen = await provider.look(), { active } = seen, sent = !['started', 'uploading', 'uploaded'].includes(attempt.phase);
    if (sent && active === attempt.version) return await settle({ attempt, state, provider, record, verify, now });
    // The answer to the activation was lost. Give it time to arrive before calling it a failure.
    need(active === attempt.subject.priorVersion, 'Another version is live. Compare it by hand and open an incident');
    need(!sent || now() - attempt.activatedAt > 60 * 60000, 'The earlier version is still live. Reconcile again an hour after the activation was sent');
    return await close({ attempt, state, record, outcome: 'stopped', seen, now });
  } finally {
    unlock();
  }
}

// publish-command.mjs has the steps. It is loaded only after this process may publish, and not awaited here, because it
// imports this file.
if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
  const fail = texts => {
    for (const text of texts) console.error('publish: ' + text);
    process.exitCode = 1;
  };
  const start = async () => {
    const host = thisHost(), problems = hostProblems(host, process.argv[2]);
    if (problems.length) return fail(problems);
    const { run } = await import('./publish-command.mjs');
    await run(process.argv.slice(2), { host, dir: stateFolder() });
  };
  start().catch(({ message }) => fail([message]));
}
