// Shared native assertions at the reviewed product baseline. See docs/contracts/behavior.md.
const baseline = 'b7dbe48b69520f1e6b6a67aebbef8efeadcb001b';
const profiles = new Map([['emerald', 'emerald'], ['firered', 'gen1-frlg'], ['heartgold', 'gen2-hgss']]);
// The native runner selects by title prefix. This case is identical in the pinned expansion.
export const battleCase = 'Sonic Boom deals fixed damage';
const scenarios = [
  [battleCase, battleCase],
  ['Avatar', 'Avatar keeps every stylist choice through movement, battle and reload'],
  ['Host', "Host field view gives the avatar's drawn position, facing, frame and flip"],
  ['Host', 'Host field view is empty outside the field and in battle'],
  ['Host', 'Host teleport lands beside a tile the player could walk to, and nowhere else'],
  ['Host', 'Host battles act out each event between the trainers and clear the court at the end'],
  ['Clock', 'Clock profiles change at the exact minute and preserve night across midnight'],
  ['Clock', 'Clock schedules coalesce missed days and Sundays without replay across slots'],
  ['Save', 'Save of another cartridge or schema is refused'],
  ['Save', 'Save keeps the fields at the ends of its blocks over two reloads'],
  ['Follower', 'Follower warp and reload remove duplicate objects and leave no stale sprite'],
  ['Follower', 'Follower uses the active profile reaction and clears sprites on disable'],
];

// First 12 bytes of FIELD_VIEW. Exclude names, map text and streaks.
const views = {
  outside: ['000000000000000000000000'],
  avatar: [
    '170100007000400010200000', '170201005300430010200000',
    '170302003600460010200000', '170402011900490010200000',
    '17010300fcff4c0010200000', '17040701dfff4f0010200000',
  ],
};

export function compareBehavior(target, game, revision, logs) {
  if (!profiles.has(target) || profiles.get(target) !== game)
    throw Error('Missing behavior baseline for ' + target + '/' + game);
  if (!/^[0-9a-f]{40}$/.test(revision)) throw Error('Missing behavior revision');
  const lines = new Map();
  for (const [filter] of scenarios) {
    if (lines.has(filter)) continue;
    const log = logs.get(filter);
    if (!log) throw Error('Missing behavior log for ' + filter);
    lines.set(filter, log.replace(/\x1b\[[0-9;]*m/g, '').split(/\r?\n/));
  }

  const results = [];
  for (const [filter, title] of scenarios) {
    // Parallel workers change the numeric prefix and the order of completed cases.
    const prefix = title + ': ';
    const matches = lines.get(filter).filter(line => /^\[\d+\] /.test(line))
      .map(line => line.replace(/^\[\d+\] /, '')).filter(line => line.startsWith(prefix));
    if (matches.length !== 1) throw Error(title + ' expected one result, found ' + matches.length);
    const observed = matches[0].slice(prefix.length);
    if (observed !== 'PASS') throw Error(title + ' did not pass');
    results.push(title + ' — expected PASS, observed ' + observed);
  }

  for (const [tag, expected] of Object.entries(views)) {
    const prefix = 'e08 RAW view-' + tag + ' ';
    const samples = lines.get('Host').filter(line => line.startsWith(prefix));
    if (samples.length !== expected.length) throw Error('Wrong sample count for ' + tag);
    samples.forEach((line, i) => {
      const reply = /^id=38 status=0 len=48 reply=([0-9a-f]{96})$/.exec(line.slice(prefix.length));
      const actual = reply?.[1].slice(0, 24);
      if (actual !== expected[i])
        throw Error(tag + ' sample ' + i + ' expected ' + expected[i] + ', observed ' + (actual ?? 'invalid reply'));
    });
    results.push(tag + ' field records — ' + samples.length + '/' + expected.length + ' prefixes matched');
  }
  return [
    'Behavior ' + game + ' (' + target + ') at ' + revision + ' against ' + baseline,
    ...results,
    'Open: separate edition playthroughs, regional warps, browser parity and calls in play.',
  ];
}
