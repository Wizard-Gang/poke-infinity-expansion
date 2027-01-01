// Plays one side of a link battle as a person would: buttons only, by what the game is waiting for.
// `read(name, offset, size)` returns a Buffer of the game's memory and `tap(key, wait)` presses a
// GBA button. `symbols` has every address of a name: the controllers have static functions with the same name.
export function linkPlayer({ read, tap, symbols, seat, random, sleep, change = 0.15 }) {
  let tries = 0;
  const asks = async name => {
    const func = (await read('gBattlerControllerFuncs', 4 * seat, 4)).readUInt32LE() & ~1;
    return symbols.get(name).includes(func);
  };
  // What it did: 'over', 'action', 'move', 'party' or 'text'. `before` runs with the action menu open.
  return async function step(before) {
    if ((await read('gBattleOutcome', 0, 1))[0]) { await tap('b', 150); return 'over'; }
    if (await asks('WaitForMonSelection')) {
      // The active Pokémon is on the left. Two Bs leave whatever the last try opened.
      await sleep(300);
      const keys = [...tries ? ['b', 'b'] : [], 'right', ...tries % 2 ? ['down'] : [], 'a', 'a'];
      for (const key of keys) if (await asks('WaitForMonSelection')) await tap(key, 120);
      tries++;
      return 'party';
    }
    tries = 0;
    if (await asks('HandleInputChooseAction')) {
      if (before) await before();
      const switches = random() < change; // the cursor starts on FIGHT or where it was left
      await tap('up', 30); await tap('left', 30);
      if (switches) await tap('down', 30);
      await tap('a', 60);
      return 'action';
    }
    if (await asks('HandleInputChooseMove')) {
      await tap(['up', 'down', 'left', 'right'][random() * 4 | 0], 30);
      await tap('start', 80); // Mega or a Z-Move, if this move offers one
      await tap('a', 80);
      return 'move';
    }
    await tap('b', 40);
    return 'text';
  };
}

// The same choices for the same seed.
export function seeded(seed) {
  return () => (seed = seed * 16807 % 2147483647) / 2147483647;
}

// HP of the first three on both sides, seat 0's first.
export async function healths(read, seat) {
  const party = side => read('gParties', side * 600, 300).then(b => [0, 1, 2].map(i => b.readUInt16LE(i * 100 + 86)));
  const both = [await party(0), await party(1)];
  return seat ? both.reverse() : both;
}
