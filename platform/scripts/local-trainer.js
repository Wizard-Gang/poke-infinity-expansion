// The synthetic trainer a new local login starts as: a test fixture under the player's own name.
import { isSector, sealSector, sectorData, sectorId } from '../web/save-check.js';

const letter = (c) => c <= '9' ? c.charCodeAt(0) - 48 + 0xa1 : c <= 'Z' ? c.charCodeAt(0) - 65 + 0xbb : c.charCodeAt(0) - 97 + 0xd5;

// The fixture must hold its own party: a Check-in Box carries a checksum over these names.
export function trainerFlash(flash, name, profile) {
  const out = flash.slice(), view = new DataView(out.buffer);
  const sectors = [];
  for (let at = 0; at < out.length; at += profile.sectorSize) if (isSector(view, at, profile)) sectors.push(at);
  const first = sectors.find((at) => sectorId(view, at, profile) === 0);
  const old = out.slice(first, first + 7);
  const next = new Uint8Array(7).fill(0xff);
  [...name].forEach((c, i) => (next[i] = letter(c)));
  // Seven letters fill the name, so its end is the byte after them. A fixture with a short name
  // may hold anything there, and the game would read on past it.
  out[first + 7] = 0xff;
  for (const at of sectors) {
    // The same seven bytes name the owner of each of the trainer's Pokémon.
    for (let i = at; i + 7 <= at + sectorData(profile); i++) if (old.every((b, j) => out[i + j] === b)) out.set(next, i);
    sealSector(view, at, profile);
  }
  return out;
}
