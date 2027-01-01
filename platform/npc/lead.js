// A World NPC's battle lead: the same 28-byte lead a guest's ROM returns
// from FIELD_LEAD. The host's ROM checks it at FIELD_START and builds the Pokémon
// with engine functions, so the battle itself stays ROM logic.

const constant = (ids, prefix, name, what) => {
  if (Number.isInteger(name)) return name;
  // "Torchic", "TORCHIC" and "SPECIES_TORCHIC" name the same constant.
  const key = String(name).toUpperCase().replace(/[ -]/g, '_');
  const n = ids[key.startsWith(prefix) ? key : prefix + key];
  if (!Number.isInteger(n)) throw Error('Unknown ' + what + ' ' + name);
  return n;
};

// mon: { species, level, moves[1..4], ivs?[6], evs?[6], nature?, ability?, friendship?, personality? }
// ids: constant keys mapped to numbers by the host catalog.
export function encodeLead(mon, ids) {
  const species = constant(ids, 'SPECIES_', mon.species, 'species');
  const moves = (mon.moves ?? []).map((m) => constant(ids, 'MOVE_', m, 'move'));
  if (!species) throw Error('A lead needs a species');
  if (!Number.isInteger(mon.level) || mon.level < 1 || mon.level > 100) throw Error('level is 1 to 100');
  if (moves.length < 1 || moves.length > 4 || !moves[0]) throw Error('A lead needs 1 to 4 moves');
  const ivs = mon.ivs ?? [15, 15, 15, 15, 15, 15];
  const evs = mon.evs ?? [0, 0, 0, 0, 0, 0];
  if (ivs.length !== 6 || !ivs.every((n) => Number.isInteger(n) && n >= 0 && n <= 31)) throw Error('ivs are six numbers 0 to 31');
  if (evs.length !== 6 || !evs.every((n) => Number.isInteger(n) && n >= 0 && n <= 255) || evs.reduce((a, b) => a + b) > 510)
    throw Error('evs are six numbers 0 to 255, 510 in all');
  const nature = mon.nature === undefined ? 0 : constant(ids, 'NATURE_', mon.nature, 'nature');
  const ability = mon.ability ?? 0;
  const friendship = mon.friendship ?? 70;
  const personality = mon.personality ?? 0;
  if (nature < 0 || nature > 24) throw Error('nature is 0 to 24');
  if (![0, 1, 2].includes(ability)) throw Error('ability is slot 0, 1 or 2');
  if (!Number.isInteger(friendship) || friendship < 0 || friendship > 255) throw Error('friendship is 0 to 255');
  if (!Number.isInteger(personality) || personality < 0 || personality > 0xffffffff) throw Error('personality is a u32');

  // struct HostLead { u32 personality, ivs; u16 species, moves[4]; u8 level, ability, friendship, evs[6], nature; }
  const b = new Uint8Array(28);
  const view = new DataView(b.buffer);
  view.setUint32(0, personality, true);
  view.setUint32(4, ivs.reduce((packed, iv, i) => packed | (iv << (5 * i)), 0) >>> 0, true);
  view.setUint16(8, species, true);
  for (let i = 0; i < 4; i++) view.setUint16(10 + 2 * i, moves[i] ?? 0, true);
  b[18] = mon.level;
  b[19] = ability;
  b[20] = friendship;
  b.set(evs, 21);
  b[27] = nature;
  return Array.from(b);
}
