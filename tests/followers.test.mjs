import { test } from 'node:test';
import assert from 'node:assert/strict';
import { existsSync, readFileSync, readdirSync } from 'node:fs';

const maps = new URL('../game/data/maps/', import.meta.url);

// Follows every way through a scene that hides the follower. Returns how many scenes there are and where one leaves
// the follower away: an end, a release or a second start without endfollowerscene before it.
export function scenes(text) {
  const lines = text.split('\n').map(line => line.replace(/@.*/, '').trim());
  const labels = new Map(lines.flatMap((line, at) => /^\w+::?$/.test(line) ? [[line.replace(/:+$/, ''), at]] : []));
  const starts = lines.flatMap((line, at) => line === 'startfollowerscene' ? [at] : []), faults = new Set();
  for (const start of starts) {
    const open = [start + 1], seen = new Set();
    while (open.length) {
      const at = open.pop(), line = lines[at];
      if (seen.has(at)) continue;
      seen.add(at);
      if (line === 'endfollowerscene') continue;
      if (line === undefined || /^(end|release|releaseall|return|startfollowerscene)$/.test(line)) { faults.add((line ?? 'end of file') + ' in line ' + (at + 1)); continue; }
      const [, jump, condition] = /^(goto|case)(_\w+)?\b/.exec(line) ?? [];
      if (jump) {
        const target = labels.get(line.split(/[\s,]+/).at(-1));
        if (target === undefined) { faults.add('unknown label in line ' + (at + 1)); continue; }
        open.push(target);
      }
      if (jump !== 'goto' || condition) open.push(at + 1);
    }
  }
  return { count: starts.length, faults: [...faults] };
}

test('a scene that ends on every way out is accepted, and one forgotten way is named', () => {
  const scene = ends => 'Town_Scene::\n\tlockall\n\tstartfollowerscene\n\tgoto_if_eq VAR_RESULT, NO, Town_No @ Why.\nTown_Again:\n\tmsgbox Town_Text, MSGBOX_YESNO\n'
    + '\tgoto_if_eq VAR_RESULT, NO, Town_Again\n\tendfollowerscene\n\treleaseall\n\tend\n\nTown_No:\n' + ends + '\treleaseall\n\tend\n';
  assert.deepEqual(scenes(scene('\tendfollowerscene\n')), { count: 1, faults: [] });
  assert.deepEqual(scenes(scene('')), { count: 1, faults: ['releaseall in line 13'] });
  assert.deepEqual(scenes('A:\n\tstartfollowerscene\n\tgoto Elsewhere\n').faults, ['unknown label in line 3']);
});

test('every scene on the maps that hides the follower brings it back', () => {
  let count = 0;
  for (const map of readdirSync(maps)) {
    const file = new URL(map + '/scripts.inc', maps);
    if (!existsSync(file)) continue;
    const found = scenes(readFileSync(file, 'utf8'));
    assert.deepEqual(found.faults, [], map);
    count += found.count;
  }
  assert.ok(count > 0, 'no scene was read');
});
