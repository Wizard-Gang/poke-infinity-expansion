let paused = () => false;
export const pauseQueries = (when) => { paused = when; };
export async function query(box, kind, fields) {
  const seq = box.send(kind, fields);
  if (!seq) throw Error('Invalid command ' + kind);
  // A native save writes flash inside one frame, for several seconds on a busy computer.
  // Time only counts while the game runs: a paused one still owes its reply when it carries on.
  let left = 15000, at = performance.now();
  while (box.live() && !box.resetReady() && left > 0) {
    const reply = box.take(seq);
    if (reply) return reply;
    await new Promise(resolve => setTimeout(resolve, 10));
    const now = performance.now();
    if (!paused()) left -= now - at;
    at = now;
  }
  if (box.live() && !box.resetReady()) throw Error('No reply to ' + kind);
}

// The byte by which the game knows a trainer. One who left gives theirs back, and it comes round again
// only after the others.
export function numbers() {
  const given = new Map();
  let last = 0;
  return {
    of: id => given.get(id),
    keep(known) { for (const id of given.keys()) if (!known.has(id)) given.delete(id); },
    give(id) {
      if (given.has(id)) return;
      const taken = new Set(given.values());
      do last = last % 255 + 1; while (taken.has(last));
      given.set(id, last);
    },
  };
}
