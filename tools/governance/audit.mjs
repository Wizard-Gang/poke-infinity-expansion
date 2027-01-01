import { readFileSync } from 'node:fs';
import { api } from './api.mjs';
import { requireThat } from './policy.mjs';

const live = await api('/rulesets?includes_parents=true');
for (const name of ['main', 'commit', 'privacy', 'tags']) {
  const wanted = JSON.parse(readFileSync('.github/' + name + '.ruleset.json'));
  const match = live.find(r => r.name === wanted.name && r.enforcement === 'active');
  requireThat(match, 'Missing active ruleset: ' + wanted.name);
  const actual = await api('/rulesets/' + match.id);
  function contains(a, b) {
    if (Array.isArray(b)) return Array.isArray(a) && a.length === b.length && b.every(v => a.some(x => contains(x, v)));
    if (b && typeof b === 'object') return Object.entries(b).every(([k, v]) => contains(a?.[k], v));
    return a === b;
  }
  // GitHub hides bypass actors from tokens without administration read permission.
  if (!Object.hasOwn(actual, 'bypass_actors')) {
    requireThat(!process.env.STRICT_AUDIT, 'Administrative read required to verify bypass list');
    console.log('Bypass list not visible to this read-only token');
    delete wanted.bypass_actors;
  }
  requireThat(contains(actual, wanted), 'Ruleset drift: ' + name);
  console.log('Verified ruleset:', name);
}
const repo = await api('');
requireThat(repo.default_branch === 'main' && repo.visibility === 'private', 'Unexpected repository configuration');
if (process.env.STRICT_AUDIT) {
  requireThat(repo.allow_squash_merge && !repo.allow_merge_commit && !repo.allow_rebase_merge &&
    repo.squash_merge_commit_title === 'PR_TITLE' && repo.squash_merge_commit_message === 'BLANK', 'Unexpected merge options');
  const permissions = await api('/actions/permissions/workflow');
  requireThat(permissions.default_workflow_permissions === 'read' && !permissions.can_approve_pull_request_reviews, 'Unsafe Actions defaults');
}
