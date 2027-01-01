import { isDeepStrictEqual } from 'node:util';
import { checkSave } from '../web/save-policy.js';

// What the release does to players' saves. A new saveId in the profile is the decision to start
// everyone afresh; the old saves stay on the server, unread. Under the same ID they must still load.
export function releasePlan(live, built) {
  const before = live.saveId || live.id, after = built.saveId || built.id;
  if (!before || !after) throw Error('Missing save namespace.');
  if (before !== after) return 'fresh';
  checkSave({ ...built, saveId: after }, live);
  if (live.save && !isDeepStrictEqual(live.save, built.save))
    throw Error('Save blocks changed size: ' + JSON.stringify(live.save) + ' → ' + JSON.stringify(built.save));
  if (live.hash === built.hash && live.code === built.code) return 'current';
  if (!live.save && live.hash !== built.hash) throw Error('Missing live save signature.');
  return 'compatible';
}
export const cartridges = build => [build, ...(build.others ?? [])];
// The same for every cartridge of the build, by its ID. Taking one off the site would strand its saves.
export function releasePlans(live, built) {
  const known = new Map(cartridges(live).map(c => [c.id, { ...c, code: live.code }]));
  const plans = cartridges(built).map(c => {
    const before = known.get(c.id);
    known.delete(c.id);
    return [c, before ? releasePlan(before, { ...c, code: built.code }) : 'new'];
  });
  if (known.size) throw Error('The live site also has ' + [...known.keys()].join(', ') + '.');
  return plans;
}
