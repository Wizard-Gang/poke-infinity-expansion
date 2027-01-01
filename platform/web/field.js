import { decode } from './adapter.js';
import { query } from './query.js';

// Each command owns the single reply slot until it completes. Never combine
// halves of different rosters if the player edits a rental between reads.
export function rentalRows(a, b) {
  if (a?.first !== 0 || b?.first !== 3 || a.check !== b.check) return;
  const rows = [...a.rows, ...b.rows];
  let hash = 2166136261;
  for (const row of rows) for (const byte of row) hash = Math.imul(hash ^ byte, 16777619);
  if ((hash >>> 0) === a.check) return rows;
}

export async function fieldState(box) {
  const view = await query(box, 'fieldView');
  const snapshot = box.read();
  if (!snapshot || !view) return;
  const { appearance: a, session: s } = snapshot;
  if (s.inBattle) return { mode: 2 };
  if (view.status || !view.field || !view.avatar) return { mode: 0 };
  const arena = !!(s.plazaActive && s.checkInCount);
  const free = view.free && !s.staged && !s.exhibition;
  let lead, rentals;
  if (free && arena && view.court) {
    const first = await query(box, 'rentals', { first: 0 });
    if (first?.status === 0) rentals = rentalRows(first, await query(box, 'rentals', { first: 3 }));
  } else if (free && !arena && view.duel) {
    lead = (await query(box, 'fieldLead'))?.lead;
  }
  return { mode: 1, arena, free, ready: !!(lead || rentals), lead, rentals,
    trainer: decode(view.name), place: arena ? 'Battle Plaza' : decode(view.label),
    gender: a.appearanceGender, graphicsId: a.graphicsId, map: s.mapGroup * 256 + s.mapNum, x: s.x, y: s.y, facing: view.facing,
    streak: view.streak, best: view.best };
}
