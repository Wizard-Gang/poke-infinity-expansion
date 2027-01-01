// Offline review only. No GitHub client, credentials or write path.
import { isDeepStrictEqual } from 'node:util';
import { requireThat, versionPattern } from './policy.mjs';

function rule(name, include, types, bypass = [], exclude = []) {
  return { name, target: 'tag', enforcement: 'active', bypass_actors: bypass,
    conditions: { ref_name: { include: [include], exclude } }, rules: types.map(type => ({ type })) };
}

// Inputs are separately reviewed pins, readAttempts() output and a complete tag inventory.
export function verifiedTarget({ issue, version, commit, digest, appId, creator }, attempts) {
  requireThat([issue, appId, creator].every(n => Number.isSafeInteger(n) && n > 0) &&
    typeof version === 'string' && versionPattern.test(version) &&
    typeof commit === 'string' && /^[a-f0-9]{40}$/.test(commit) &&
    typeof digest === 'string' && /^[a-f0-9]{64}$/.test(digest), 'Invalid release pins');
  const verified = attempts.filter(row => row.state === 'verified');
  const last = verified.at(-1);
  requireThat(attempts.every(row => ['verified', 'failed'].includes(row.state)) &&
    last?.kind === 'release' && last.creator === creator && last.issue === issue &&
    last.version === version && last.commit === commit && last.digest === digest &&
    verified.filter(row => row.version === version).length === 1, 'Expected one verified live release');
  return { ref: 'refs/tags/' + version, sha: last.commit };
}

export function tagPlan(pins, attempts, tags) {
  const target = verifiedTarget(pins, attempts), { ref } = target, { appId } = pins;
  requireThat(Array.isArray(tags) && tags.every(tag => typeof tag === 'string' &&
    tag.startsWith('refs/tags/') && tag !== ref), 'Missing inventory or version already tagged');
  const lock = exclude => rule('Keep release tags immutable', 'refs/tags/v*',
    ['creation', 'update', 'deletion'], [], exclude);
  const guards = [
    rule('Prevent release tag changes', ref, ['update', 'deletion']),
    rule('Restrict release tag creation', ref, ['creation'],
      [{ actor_type: 'Integration', actor_id: appId, bypass_mode: 'always' }])
  ];
  return { target, locked: [lock([])],
    staged: [lock([]), ...guards], window: [lock([ref]), ...guards] };
}

// Compare all tag ruleset details, ignoring GitHub's top-level response metadata.
export function checkTagRules(expected, details) {
  requireThat(details.length === expected.length, 'Unexpected tag ruleset count');
  for (const policy of expected) {
    const actual = details.find(row => row.name === policy.name);
    requireThat(actual && Object.entries(policy).every(([key, value]) =>
      isDeepStrictEqual(actual[key], value)), 'Unexpected tag policy for ' + policy.name);
  }
}

// Validate the final request against fresh evidence, never a cached plan.
export function checkTagRequest(pins, attempts, tags, details, request) {
  const plan = tagPlan(pins, attempts, tags);
  checkTagRules(plan.window, details);
  requireThat(isDeepStrictEqual(request, { method: 'POST', path: '/git/refs', body: plan.target }),
    'Only creation of the verified tag at its recorded commit is allowed');
}

// Read every tag policy, including inherited policies. A summary alone hides exceptions.
export async function auditTagPhase(admin, expected) {
  const rows = await admin.list('/rulesets?includes_parents=true');
  const details = [];
  for (const row of rows.filter(rule => rule.target === 'tag')) {
    requireThat(Number.isSafeInteger(row.id) && row.id > 0, 'Invalid tag ruleset ID');
    details.push(await admin.api('/rulesets/' + row.id));
  }
  checkTagRules(expected, details);
  return details;
}
