export const inside = (area, x, y) => Number.isInteger(x) && Number.isInteger(y) &&
  x >= area.x0 && x <= area.x1 && y >= area.y0 && y <= area.y1;

const byte = n => Number.isInteger(n) && n >= 0 && n <= 255;
const word = (row, i) => row[i] | (row[i + 1] << 8);

// Screen untrusted wire records before a match. The ROM makes the final
// legality decision. A slot is an identity, even for six identical builds.
export function validRoster(team, catalog) {
  const { format, constraints: c, rules, items } = catalog;
  if (!Array.isArray(team) || team.length !== format.rentals) return false;
  for (const row of team) {
    if (!Array.isArray(row) || row.length !== c.wire.rentalBytes || !Array.from(row).every(byte)) return false;
    const rule = rules[row[10]], item = word(row, 0);
    if (!rule || (item ? !items.includes(item) : !c.itemOptional) ||
        row[11] >= c.natureCount || !rule.abilities.includes(row[12])) return false;
    const moves = Array.from({ length: c.movesPerRental }, (_, i) => word(row, 2 + 2 * i));
    if (new Set(moves).size !== moves.length || !moves.every(m => rule.moves.includes(m))) return false;
    const evs = row.slice(13, 19);
    if (evs.some(n => n > c.evPerStat) || evs.reduce((sum, n) => sum + n) > c.evTotal ||
        row.slice(19, 25).some(n => n > c.ivMax) || row.slice(25).some(Boolean)) return false;
  }
  return true;
}

// The record a hosting game writes of its battle (struct HostShow in the engine's
// include/host_battles.h). One bad record would make every other game refuse the whole list.
export function validShow(show) {
  if (!Array.isArray(show) || show.length !== 40 || !show.every(byte) || show[1] || show[2] || show[3]) return false;
  const pokemon = n => (n & 0xc000) === 0x4000 && (n & 0x0fff) > 0;
  if ([4, 6].some(i => word(show, i) && !pokemon(word(show, i)))) return false;
  for (let i = 0; i < 8; i++) {
    const kind = show[24 + i], graphics = word(show, 8 + 2 * i);
    if (kind > 6 || show[32 + i] > 1 || (kind === 1 || kind === 2 ? !pokemon(graphics) : graphics)) return false;
  }
  return true;
}

// The free battle spot nearest to both trainers, or -1. One with a bystander on it is not free.
export function pickSpot(map, trainers, others, taken) {
  let best = -1, least = Infinity;
  for (const [i, [a, b]] of (map.spots ?? []).entries()) {
    if (taken.includes(i) || others.some(({ location: p }) =>
      p.map === map.value && p.y === a.y && p.x >= a.x && p.x <= b.x)) continue;
    const away = trainers.reduce((sum, { location: p }) =>
      sum + Math.abs(p.x - (a.x + b.x) / 2) + Math.abs(p.y - a.y), 0);
    if (away < least) [best, least] = [i, away];
  }
  return best;
}

export function rollRental(player, players, catalog, random = Math.random) {
  const taken = new Set([...players].filter(p => p.npc && p !== player && !p.match).map(p => p.preset));
  const active = catalog.teams.flatMap((team, i) => team ? [i] : []);
  const available = active.filter(i => !taken.has(i));
  const fresh = available.filter(i => i !== player.preset);
  const open = fresh.length ? fresh : available.length ? available : active;
  if (!open.length) throw Error('No enabled rental presets');
  player.preset = open[Math.floor(random() * open.length)];
  player.rentals = catalog.teams[player.preset].map(i => catalog.sets[i].slice());
}
