// Judges a save whole, for the page and the Worker alike. A save profile (profiles/saves/<saveId>.json)
// says how a cartridge lays out its flash, so another cartridge needs a profile and no code.
import { checkSave, nativeSchema } from './save-policy.js';

export const saveProfile = (build) => {
  if (!Object.hasOwn(build.saveProfiles ?? {}, build.saveId)) throw Error('This build has no save profile.');
  return build.saveProfiles[build.saveId];
};

// Every sector ends with a slice of SaveBlock3 and a footer of id, checksum, signature and counter.
// The checksum covers the first `checksumSize` bytes, the slice included.
export const block3Chunk = 116;
const footer = 12;
export const sectorData = ({ sectorSize }) => sectorSize - footer - block3Chunk;
const fields = (view, at, { sectorSize }) => {
  const end = at + sectorSize;
  return { id: view.getUint16(end - 12, true), sum: view.getUint16(end - 10, true),
    signature: view.getUint32(end - 8, true), counter: view.getUint32(end - 4, true) };
};
function checksum(view, at, profile) {
  let sum = 0;
  for (let i = 0, size = profile.checksumSize; i < size; i += 4) sum = (sum + view.getUint32(at + i, true)) >>> 0;
  return ((sum >>> 16) + sum) & 0xffff;
}
export const isSector = (view, at, profile) => fields(view, at, profile).signature === Number(profile.signature);
export const sectorId = (view, at, profile) => fields(view, at, profile).id;
export const sectorCounter = (view, at, profile) => fields(view, at, profile).counter;
export function sealSector(view, at, profile) {
  view.setUint16(at + profile.sectorSize - 10, checksum(view, at, profile), true);
}
export function writeFooter(view, at, profile, id, counter) {
  const end = at + profile.sectorSize;
  view.setUint16(end - 12, id, true);
  view.setUint32(end - 8, Number(profile.signature), true);
  view.setUint32(end - 4, counter, true);
  sealSector(view, at, profile);
}

// mGBA appends its clock even when the game has never saved to flash.
export function hasNativeSave(bytes, { flashSize }) {
  return !!bytes?.subarray(0, flashSize).some((value) => value !== 0 && value !== 255);
}
// Why this flash is not one finished save, or null when it is. A flash the game never saved to passes:
// a new trainer has none yet. While SAVE rewrites flash, which holds the only copy, a sector is missing
// or broken, or still belongs to the save before.
export function flashProblem(bytes, profile) {
  if (!bytes?.length) return null;
  if (bytes.length !== profile.flashSize && bytes.length !== profile.flashSize + profile.clockSize)
    return 'The save has the wrong size.';
  if (!hasNativeSave(bytes, profile)) return null;
  const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  const found = new Map();
  let counter;
  for (let i = 0; i < profile.sectors; i++) {
    const at = i * profile.sectorSize, sector = fields(view, at, profile);
    if (sector.signature !== Number(profile.signature) || sector.id >= profile.sectors || found.has(sector.id))
      return 'The save is missing a sector.';
    if (sector.sum !== checksum(view, at, profile)) return 'The save has a broken sector.';
    if (sector.counter !== (counter ??= sector.counter)) return 'The save mixes two saves.';
    found.set(sector.id, at);
  }
  const header = ({ sector, offset }) => view.getUint16(found.get(sector) + offset, true);
  if (header(profile.schema) !== profile.schema.value) return 'The save has another schema.';
  if (header(profile.cartridge) !== profile.cartridge.value) return 'The save belongs to another cartridge.';
  return null;
}

// A checkpoint is an opaque mGBA state plus a native cartridge save for upgrades.
// Prefix metadata is length-delimited so neither file needs base64 expansion.
export function pack(build, place, sav, state) {
  const header = new TextEncoder().encode(
    JSON.stringify({ format: 1, rom: build.hash, saveId: build.saveId, saveSchema: nativeSchema(build),
      saveLayoutSha256: build.saveLayoutSha256, place, size: sav.length }),
  );
  const length = new Uint8Array(4);
  new DataView(length.buffer).setUint32(0, header.length);
  return new Blob([length, header, sav, state], { type: 'application/octet-stream' });
}
// The largest flash a GBA cartridge has, plus the 16-byte clock mGBA appends.
const maxFlash = 128 * 1024 + 16;
export async function unpack(body, build) {
  const data = await body.arrayBuffer();
  const start = 4 + new DataView(data).getUint32(0);
  if (start > 1024 || start > data.byteLength) throw Error('Invalid checkpoint.');
  const meta = JSON.parse(new TextDecoder().decode(data.slice(4, start)));
  if (
    meta.format !== 1 ||
    typeof meta.rom !== 'string' || !meta.rom ||
    !Number.isInteger(meta.size) ||
    meta.size < 0 ||
    meta.size > maxFlash ||
    start + meta.size > data.byteLength ||
    (start + meta.size === data.byteLength && !meta.size) ||
    typeof meta.place !== 'string'
  )
    throw Error('Invalid checkpoint.');
  if (build) checkSave(build, meta);
  return {
    ...meta, saveSchema: nativeSchema(meta),
    sav: new Uint8Array(data.slice(start, start + meta.size)),
    state: new Uint8Array(data.slice(start + meta.size)),
  };
}

const through = (blob, stream) => new Response(blob.stream().pipeThrough(stream));
export const gzip = (blob) => through(blob, new CompressionStream('gzip')).blob();
export const gunzip = (blob) => through(blob, new DecompressionStream('gzip')).blob();

const sha256 = async (bytes) =>
  Array.from(new Uint8Array(await crypto.subtle.digest('SHA-256', bytes)), (b) => b.toString(16).padStart(2, '0')).join('');
// Reads a checkpoint for the vault. Returns { problem } when the slot must not take it, and otherwise
// what the slot records. `flash` is the save's hash without mGBA's clock, or null with no save yet.
export async function inspect(bytes, saveId, profile) {
  let saved;
  try {
    saved = await unpack(new Blob([bytes]));
  } catch {
    return { problem: 'The save could not be read.' };
  }
  if (saved.saveId !== saveId) return { problem: 'The save belongs to another cartridge.' };
  if (saved.saveSchema !== profile.schema.value) return { problem: 'The save has another schema.' };
  if (!profile.layouts.includes(saved.saveLayoutSha256)) return { problem: 'The save has an unknown layout.' };
  const problem = flashProblem(saved.sav, profile);
  if (problem) return { problem };
  return {
    layout: saved.saveLayoutSha256, schema: saved.saveSchema, rom: saved.rom, place: saved.place,
    digest: await sha256(bytes),
    flash: hasNativeSave(saved.sav, profile) ? await sha256(saved.sav.subarray(0, profile.flashSize)) : null,
  };
}
// The same checkpoint without its mGBA state: what the vault keeps of the save before.
export async function flashOnly(checkpoint) {
  const { rom, saveId, saveSchema, saveLayoutSha256, place, sav } = await unpack(checkpoint);
  return pack({ hash: rom, saveId, saveSchema, saveLayoutSha256 }, place, sav, new Uint8Array());
}
