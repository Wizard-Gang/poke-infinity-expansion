// What to do after an attempt. It only decides: a retry or a rollback is a new attempt with its own approval,
// and the publisher checks that approval. Nothing here writes to the provider or to GitHub.
import { createHash } from 'node:crypto';
import { isDeepStrictEqual } from 'node:util';
import { servedFiles } from './live.mjs';

const sha256 = value => createHash('sha256').update(JSON.stringify(value)).digest('hex');
const by = files => new Map(Object.entries(servedFiles(files)).map(([name, file]) => [name, file.sha256]));

// Which files a new attempt sends. `held` has the digests that the provider confirmed after the interruption.
export function transfer(pkg, held) {
  const confirmed = new Set(held), reuse = [], upload = [];
  for (const [name, digest] of by(pkg.site.files)) (confirmed.has(digest) ? reuse : upload).push(name);
  return { reuse, upload, bytes: upload.reduce((sum, name) => sum + pkg.site.files[name].bytes, 0) };
}

// `recorded` is true once the outcome of the attempt is on GitHub without gaps.
// Everything except a recorded result keeps the next attempt blocked.
export function nextStep({ result, pkg, held = null, recorded = false, checks = 1, patience = 5 }) {
  if (result.digest !== pkg.digest) throw Error('The result is for another package');
  const step = (action, reason, more = {}) => ({ action, reason, blocked: true, ...more });
  const incident = reason => step('incident', reason, { choices: ['rollback', 'forward fix'] });
  switch (result.outcome) {
    case 'verified':
      return recorded ? { action: 'none', reason: 'Live and recorded', blocked: false }
        : step('repair record', 'The package is live. Complete its record, and do not publish again.');
    case 'unchanged':
      if (!recorded) return step('repair record', 'Nothing went live. Record the attempt as failed first.');
      if (!held) return step('check again', 'Ask the provider which files it holds before a new attempt.');
      return { action: 'new attempt', reason: 'Nothing went live. Every new attempt needs a new approval.', blocked: false,
        approval: 'new', transfer: transfer(pkg, held) };
    case 'stale':
    case 'unknown':
      return checks < patience ? step('check again', result.outcome === 'stale' ? 'Earlier answers are still served.' : 'The live state is not known.')
        : incident('Still ' + result.outcome + ' after ' + checks + ' checks.');
    case 'partial':
    case 'other':
      return incident(result.outcome === 'partial' ? 'Only part of the package is live.' : 'Someone else published.');
    default:
      throw Error('Unknown outcome ' + result.outcome);
  }
}

// Can the service go back to an earlier package without a build or an upload?
// `live` is the package that wrote the newest data. `versions` and `held` are what the provider still has.
// Going back never restores data: accounts and saves stay as the live version left them.
export function planRollback({ live, target, destination, versions, held }) {
  const problems = [], consequences = [];
  const problem = text => problems.push(text);
  for (const [name, pkg] of [['live', live], ['earlier', target?.package]])
    if (!/^[a-f0-9]{64}$/.test(pkg?.digest ?? '')) problem('The ' + name + ' version has no sealed package, so its contents are unknown');
  if (problems.length) return { ready: false, problems, consequences, plan: null };
  const goal = target.package;

  if (destination.digest !== live.digest) problem('The live site is not the package to go back from');
  if (goal.digest === live.digest) problem('That package is already live');
  if (!versions.includes(target.version)) problem('The provider no longer has that version');
  const { upload } = transfer(goal, held);
  if (upload.length) problem('The provider no longer has: ' + upload.join(', '));

  // Everything in the settings except how code runs and files are served can decide which stored data the service reaches.
  const storage = ({ compatibility_date, compatibility_flags, assets, ...others } = {}) => others;
  const now = storage(live.service.settings), then = storage(goal.service.settings);
  for (const key of new Set(['migrations', 'durable_objects', ...Object.keys(now), ...Object.keys(then)])) {
    if (!now[key]) problem('The live setting ' + key + ' is unknown');
    else if (!isDeepStrictEqual(now[key], then[key])) problem('The setting ' + key + ' of the service differs, so its storage may not fit');
  }

  for (const game of live.games) {
    const same = goal.games.find(({ saveId }) => saveId === game.saveId);
    if (!same) {
      consequences.push(game.id + ': saves in ' + game.saveId + ' stay stored, but nobody can load them until a later release offers that slot again');
      continue;
    }
    if (same.id !== game.id) problem('Slot ' + game.saveId + ' belongs to another game there');
    for (const key of ['saveSchema', 'saveLayoutSha256'])
      if (game[key] == null || same[key] !== game[key]) problem(game.id + ' cannot load the saves in ' + game.saveId + ': another ' + key);
  }
  if (problems.length) return { ready: false, problems, consequences, plan: null };
  const plan = { kind: 'rollback', address: destination.address, from: { version: destination.version, commit: live.commit, digest: live.digest },
    to: { version: target.version, digest: goal.digest, commit: goal.commit }, upload: [], consequences };
  // An approval names this digest. It covers the consequences, and no approval of a release can match it.
  return { ready: true, problems, consequences, plan: { ...plan, sha256: sha256(plan) } };
}
