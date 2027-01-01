import { test } from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { tagPlan, checkTagRules } from '../tools/governance/tag-plan.mjs';

const pins = { issue: 143, version: 'v1.0.0', commit: 'a'.repeat(40), digest: 'b'.repeat(64), creator: 12, appId: 23 };
const release = { ...pins, kind: 'release', state: 'verified' };
const plan = tagPlan(pins, [release], []);
const { ref } = plan.target;

test('only the pinned verified release gets a creation plan', () => {
  assert.deepEqual(plan.target, { ref: 'refs/tags/v1.0.0', sha: pins.commit });
  for (const change of [{ state: 'unknown' }, { kind: 'rollback' }, { creator: 11 }, { issue: 1 },
    { version: 'v2.0.0' }, { digest: 'c'.repeat(64) }, { commit: 'd'.repeat(40) }])
    assert.throws(() => tagPlan(pins, [{ ...release, ...change }], []), /verified/);
  for (const rows of [[], [release, release], [release, { state: 'started' }]])
    assert.throws(() => tagPlan(pins, rows, []), /verified/);
  assert.throws(() => tagPlan(pins, [release], [ref]), /already tagged/);
  for (const change of [{ appId: 0 }, { version: 'v*' }])
    assert.throws(() => tagPlan({ ...pins, ...change }, [release], []), /pins/);
});

test('model the intersection of the three tag policies', () => {
  function allows(policies, operation, name, app) {
    return policies.every(policy => {
      const { include, exclude } = policy.conditions.ref_name;
      return !(include.includes(name) || include.includes('refs/tags/v*') && name.startsWith('refs/tags/v')) ||
        exclude.includes(name) || !policy.rules.some(rule => rule.type === operation) ||
        policy.bypass_actors.some(actor => actor.actor_type === 'Integration' &&
          actor.actor_id === app && actor.bypass_mode === 'always');
    });
  }
  for (const policies of [plan.locked, plan.staged, plan.window]) {
    assert.equal(allows(policies, 'creation', ref, pins.appId), policies === plan.window);
    assert.equal(allows(policies, 'creation', ref, 99), false);
    for (const operation of ['update', 'deletion', 'creation']) {
      assert.equal(allows(policies, operation, ref + '1', pins.appId), false);
      if (operation !== 'creation') assert.equal(allows(policies, operation, ref, pins.appId), false);
    }
  }
});

test('strict comparison rejects hidden actors, extra access and incomplete protection', () => {
  checkTagRules(plan.locked, [JSON.parse(readFileSync('.github/tags.ruleset.json'))]);
  checkTagRules(plan.window, structuredClone(plan.window).reverse());
  for (const edit of [rules => rules.pop(), rules => delete rules[1].bypass_actors,
    rules => rules[1].rules.pop(), rules => rules[2].bypass_actors[0].actor_id++,
    rules => rules[0].conditions.ref_name.exclude.push('refs/tags/v2.0.0')]) {
    const details = structuredClone(plan.window);
    edit(details);
    assert.throws(() => checkTagRules(plan.window, details), /Unexpected/);
  }
});
