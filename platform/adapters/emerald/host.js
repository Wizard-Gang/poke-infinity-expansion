// Sync 01, Expansion host interface v1.0. Keep this separate from the patched cartridge.
const romBase = 0x08000000;
const ramBase = 0x02000000;
const ramSize = 0x40000;
const descriptorSize = 72;
const entrySize = 20;
const layout = '5a2c0dd6eecca9399d53543ef315d922fda5db0fbcfd56ec60dbb3ef0c13e8ec';
const pacingBit = 1 << 2;
const commands = 1 << 3;
const battle = 1 << 4;
const menu = 1 << 5;
const exhibition = 1 << 7;
const npcs = 1 << 9; // bit 8 is kept for text entry
const scores = 1 << 10; // LEGAL rates each choice
const show = 1 << 11; // Plaza battles acted out on the court
const cable = 1 << 12; // two games joined by a link cable
const known = 127 | exhibition | npcs | scores | show | cable;

function requireField(value, name) {
  if (!value) throw Error('Invalid Expansion host ' + name);
}

const hex = bytes => Array.from(bytes, n => n.toString(16).padStart(2, '0')).join('');
const digest = async bytes => hex(new Uint8Array(await crypto.subtle.digest('SHA-256', bytes)));
const view = bytes => new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
const u16 = (v, offset) => v.getUint16(offset, true);
const u32 = (v, offset) => v.getUint32(offset, true);

// Fixed ASCII fields are zero-padded, including unused bytes in a table entry.
function matches(v, start, size, text) {
  if (text.length > size) return false;
  for (let i = 0; i < size; i++)
    if (v.getUint8(start + i) !== (text.charCodeAt(i) || 0)) return false;
  return true;
}

// Pin both the source revision and the supported layout. Never trust a digest
// declared by the manifest alone. All ROM offsets are relative to the supplied view.
export async function verifyHost(manifest, rom, expectedRevision) {
  requireField(manifest && typeof manifest === 'object' && !Array.isArray(manifest), 'manifest');
  const { major, minor, endianness, revision, romSha256, descriptorOffset: d, mailboxAddress,
    mailboxSize, capabilities, layoutSha256, regions } = manifest;
  requireField(major === 1 && minor === 0 && endianness === 'little', 'version or endianness');
  requireField(typeof revision === 'string' && /^[a-f0-9]{40}$/.test(revision) && revision === expectedRevision, 'revision');
  requireField(rom instanceof Uint8Array && rom.length <= 0x2000000, 'ROM');
  requireField(Number.isInteger(d) && d >= 0 && d % 4 === 0 && d + descriptorSize <= rom.length, 'descriptor offset');
  requireField(mailboxSize === 768 && Number.isInteger(mailboxAddress) && mailboxAddress % 32 === 0 &&
    mailboxAddress >= ramBase && mailboxAddress + mailboxSize <= ramBase + ramSize, 'mailbox');
  requireField(Number.isInteger(capabilities) && capabilities >= 0 && !(capabilities & ~known), 'capabilities');
  requireField(Array.isArray(regions) && regions.length === 8, 'region count');
  const bytes = view(rom);
  requireField(matches(bytes, d, 16, 'EXPHOSTIF-v1') && u16(bytes, d + 16) === descriptorSize &&
    u16(bytes, d + 18) === major && u16(bytes, d + 20) === minor && u16(bytes, d + 22) === regions.length &&
    u32(bytes, d + 24) === capabilities && u32(bytes, d + 28) === mailboxAddress &&
    u32(bytes, d + 32) === mailboxSize, 'descriptor');
  const table = u32(bytes, d + 36) - romBase;
  const end = table + entrySize * regions.length;
  requireField(table >= 0 && table % 4 === 0 && end <= rom.length &&
    (end <= d || table >= d + descriptorSize), 'region table');
  requireField(layoutSha256 === layout && hex(rom.subarray(d + 40, d + 72)) === layout, 'descriptor layout');
  const fields = Object.create(null);
  let next = 0;
  for (const [i, entry] of regions.entries()) {
    requireField(Array.isArray(entry) && entry.length === 4, 'region ' + i);
    const [name, offset, size, writer] = entry;
    const at = table + entrySize * i;
    requireField(typeof name === 'string' && /^[a-z]{1,12}$/.test(name) && !fields[name] &&
      offset === next && Number.isInteger(size) && size > 0 && size <= mailboxSize - offset &&
      (writer === 'engine' || writer === 'host'), 'region bounds or writer ' + i);
    requireField(matches(bytes, at, 12, name) && u16(bytes, at + 12) === offset &&
      u16(bytes, at + 14) === size && u32(bytes, at + 16) === Number(writer === 'host'), 'region table entry ' + i);
    fields[name] = offset;
    next += size;
  }
  requireField(next === mailboxSize && await digest(new TextEncoder().encode(JSON.stringify(regions))) === layout, 'layout');
  requireField(romSha256 === await digest(rom), 'ROM digest');
  return Object.freeze({
    revision, romSha256, major, minor, layoutSha256, mailboxAddress, mailboxSize, capabilities,
    // Bind once at boot, before creating snapshots. mGBA can keep copies of
    // EWRAM in its heap. Never guess between candidates or retarget on reset.
    // A fresh boot is not enabled yet. Old save states left in the heap hold enabled copies.
    locate(heap, fresh = false) {
      requireField(heap instanceof Uint8Array && heap.byteOffset % 4 === 0, 'emulator heap');
      const words = new Uint32Array(heap.buffer, heap.byteOffset, Math.floor(heap.length / 4));
      const offset = mailboxAddress - ramBase;
      let found;
      for (let i = words.indexOf(0x31485845); i >= 0; i = words.indexOf(0x31485845, i + 1)) {
        const base = i * 4 - offset;
        if (base < 0 || base + ramSize > heap.length) continue;
        const memory = heap.subarray(i * 4, i * 4 + mailboxSize);
        if (!liveHeader(view(memory), capabilities)) continue;
        if (fresh && u32(view(memory), fields.host)) continue;
        requireField(!found, 'ambiguous live mailbox');
        found = bindMailbox(memory, fields, capabilities);
      }
      return found;
    },
    bind(ewram) {
      requireField(ewram instanceof Uint8Array && ewram.byteLength === ramSize && ewram.byteOffset % 4 === 0, 'EWRAM');
      const start = mailboxAddress - ramBase;
      return bindMailbox(ewram.subarray(start, start + mailboxSize), fields, capabilities);
    },
  });
}

function liveHeader(v, caps) {
  return matches(v, 0, 4, 'EXH1') && u16(v, 4) === 1 && u16(v, 6) === 0 &&
    u32(v, 8) === v.byteLength && u32(v, 12) === caps && u32(v, 16) === 1 && u32(v, 20) === 0;
}

function sessionState(v, caps) {
  const state = {
    seq: u32(v, 0), mapGroup: v.getUint8(4), mapNum: v.getUint8(5),
    x: v.getInt16(6, true), y: v.getInt16(8, true),
    plazaActive: v.getUint8(10), plazaDirty: v.getUint8(11),
    checkInCount: v.getUint8(12), partyCount: v.getUint8(13),
    inBattle: v.getUint8(14), staged: v.getUint8(15),
  };
  // E04 uses previously reserved bytes only when bit 7 is negotiated.
  if (caps & exhibition) Object.assign(state, {
    exhibition: v.getUint8(16), mode: v.getUint8(17), localSide: v.getUint8(18),
    stagedMask: v.getUint8(19), matchId: u32(v, 20), opponentCount: v.getUint8(24),
  });
  // Round 05 (bit 4): prompts, lastAccepted and the outcome, every one by absolute seat.
  if (caps & battle && caps & exhibition) {
    Object.assign(state, battleSession(v));
    state.field = v.getUint8(64);
    state.seatsAlive = v.getUint8(65);
    requireField(state.field <= 1 && state.seatsAlive <= (state.field ? 3 : 0), 'field session');
  }
  if (v.byteLength >= 80) state.exchange = menuExchange(v, caps);
  // Where map tile (0, 0) is on the screen in this very frame, and the NPC last addressed with A.
  if (caps & npcs) {
    requireField(v.getUint8(84) <= 1, 'screen origin');
    state.origin = v.getUint8(84) ? { x: v.getInt16(80, true), y: v.getInt16(82, true) } : null;
    state.npcTalk = v.getUint8(85);
  }
  // The record of this game's own Plaza battle, passed on as it is to the games that watch it.
  if (caps & show) state.show = Array.from(new Uint8Array(v.buffer, v.byteOffset + 88, showBytes));
  return state;
}

// Session bytes 28-63 with HOST_CAP_BATTLE. A prompt row is zero when no request is open;
// requestId 0 never names a request. The outcome stays zero until the battle ends.
export function battleSession(bytes) {
  const v = bytes instanceof DataView ? bytes : view(bytes);
  requireField(v.byteLength >= 64, 'battle session');
  const prompts = [0, 1].map(seat => {
    const at = 28 + 8 * seat, requestId = u32(v, at);
    if (!requestId) return null;
    return { requestId, kind: v.getUint8(at + 4), count: v.getUint8(at + 5), flags: v.getUint8(at + 6), active: v.getUint8(at + 7) };
  });
  const lastAccepted = [u32(v, 44), u32(v, 48)];
  const result = v.getUint8(52);
  const outcome = result ? {
    outcome: result, remaining: [v.getUint8(53), v.getUint8(54)], endReason: v.getUint8(55),
    turns: u16(v, 56), lastRequestId: u32(v, 60),
  } : null;
  return { prompts, lastAccepted, outcome };
}

// Match commands (caps bit 7). MATCH carries the rival's checked-in team. The game runs the
// team preview and the battle itself, then waits for FINISH.
export const exhibitionCommands = Object.freeze({ match: 0x29, finish: 0x22, abort: 0x23 });
// Round 05 battle commands (caps bit 4, with bit 7). LEGAL is read-only and repeatable; the
// first valid ACTION for a (match, seat, request) is the only one the ROM accepts.
export const battleCommands = Object.freeze({ fieldView: 0x26, rentals: 0x11, fieldLead: 0x24, fieldStart: 0x25, fieldNpcs: 0x27, fieldTeleport: 0x28, fieldCall: 0x2a, fieldSave: 0x2b, fieldBattles: 0x2c, cable: 0x2d, fieldRecords: 0x2e, gone: 0x2f, legal: 0x30, action: 0x31 });
export const menuCommands = Object.freeze({ offer: 0x40, platformReply: 0x41, trainerId: 0x42, identity: 0x43 });
export const dialog = Object.freeze({ message: 1, confirm: 2, input: 3, wait: 4, done: 5 });
export const actionTypes = Object.freeze({ move: 1, mega: 2, z: 3, switch: 4, struggle: 5, forfeit: 6 });
export const battleSlots = 4, showBytes = 40;
const payloadSize = { 0x26: 0, 0x27: 68, 0x28: 8, 0x2a: 4, 0x2b: 0, 0x2c: 4 + battleSlots * (2 + showBytes), 0x2d: 0, 0x2e: 36, 0x2f: 4, 0x11: 4, 0x29: 188, 0x22: 8, 0x23: 8, 0x24: 0, 0x25: 44, 0x30: 12, 0x31: 16 };
const replySize = { 0x26: 48, 0x27: 68, 0x28: 8, 0x2a: 0, 0x2b: 144, 0x2c: battleSlots, 0x2d: 12, 0x2e: 0, 0x2f: 4, 0x11: 92, 0x29: 8, 0x22: 8, 0x23: 8, 0x24: 32, 0x25: 16, 0x30: 16, 0x31: 12 };
const needs = { 0x26: 1, 0x27: npcs, 0x28: npcs, 0x2a: npcs, 0x2b: npcs, 0x2c: npcs | show, 0x2d: cable, 0x2e: npcs, 0x2f: cable, 0x11: 64, 0x29: exhibition, 0x22: exhibition, 0x23: exhibition,
  0x40: menu | 1, 0x41: menu | 1, 0x42: menu | 1, 0x43: menu | 1,
  0x24: exhibition | battle, 0x25: exhibition | battle, 0x30: exhibition | battle, 0x31: exhibition | battle };
const buildBytes = 168, nameBytes = 10;
const isU8 = n => Number.isInteger(n) && n >= 0 && n <= 255;
const isU32 = n => Number.isInteger(n) && n >= 0 && n <= 0xffffffff;

// The field format carries one adventure lead, not a Plaza rental. The engine
// checks species, forms and move IDs against the cartridge's own tables.
function validLead(bytes) {
  const v = view(bytes);
  if (bytes.length !== 28 || u32(v, 4) >>> 30 || !u16(v, 8) || !u16(v, 10) ||
      !bytes[18] || bytes[18] > 100 || bytes[19] >= 3 || bytes[27] >= 25) return false;
  const evs = bytes.subarray(21, 27);
  if (evs.some(e => e > 252) || evs.reduce((a, b) => a + b) > 510) return false;
  const moves = new Set();
  for (let i = 10; i < 18; i += 2) {
    const move = u16(v, i);
    if (move && (moves.has(0) || moves.has(move))) return false;
    moves.add(move);
  }
  return true;
}

export function fieldStartPayload({ matchId, mode, localSide, look, lead, name } = {}) {
  const bytes = (value, length) => (Array.isArray(value) || value instanceof Uint8Array) &&
    value.length <= length && Array.from(value).every(isU8);
  if (!isU32(matchId) || !matchId || ![1, 2].includes(mode) || !isSeat(localSide) || !isU8(look) ||
      !bytes(lead, 28) || !validLead(Uint8Array.from(lead)) || !bytes(name, 8)) return;
  const end = name.indexOf(0xff);
  if (end < 1 || name.slice(end).some(c => c !== 0xff) ||
      name.slice(0, end).some(c => c && (c < 0xa1 || c === 0xef || c > 0xf6))) return;
  const payload = new Uint8Array(44);
  payload.set(payload8(matchId, mode, localSide, look));
  payload.set(lead, 8);
  payload.fill(0xff, 36);
  payload.set(name, 36);
  return payload;
}

function payload8(...values) {
  const bytes = new Uint8Array(8);
  const v = view(bytes);
  v.setUint32(0, values[0], true);
  values.slice(1).forEach((n, i) => v.setUint8(4 + i, n));
  return bytes;
}

// The rival's record is six builds, an ended game-charset name of at most ten bytes and two
// zeros. The ROM checks the builds themselves. The spot is where on the court the others see it.
export function matchPayload({ matchId, mode, localSide, look = 0, spot, rival } = {}) {
  if (!isU32(matchId) || !matchId || ![1, 3, 4].includes(mode) || !isSeat(localSide) || !isU8(look) || look >= 8 ||
      (spot !== undefined && !(isU8(spot) && spot < battleSlots)) ||
      !(Array.isArray(rival) || rival instanceof Uint8Array) || rival.length !== buildBytes + nameBytes + 2 ||
      !Array.from(rival).every(isU8)) return;
  const tail = Array.from(rival.slice(buildBytes)), end = tail.indexOf(0xff);
  if (end < 1 || end >= nameBytes || tail[nameBytes] || tail[nameBytes + 1]) return;
  const payload = new Uint8Array(payloadSize[exhibitionCommands.match]);
  payload.set(payload8(matchId, mode, localSide, look, spot === undefined ? 0 : spot + 1));
  payload.set(rival, 8);
  return payload;
}

export function finishPayload({ matchId, outcome } = {}) {
  if (isU32(matchId) && matchId && [1, 2, 3].includes(outcome)) return payload8(matchId, outcome);
}

// matchId 0 aborts whichever match is active. Repeating it is safe.
export function abortPayload({ matchId = 0, reason } = {}) {
  if (isU32(matchId) && [1, 2, 3].includes(reason)) return payload8(matchId, reason);
}

// Deploy refuses every payload error (status 4) before sending; state, stale and legality
// checks stay with the ROM. Seats are absolute.
const isSeat = n => n === 0 || n === 1;
export function legalPayload({ matchId, requestId, seat } = {}) {
  if (!isU32(matchId) || !matchId || !isU32(requestId) || !requestId || !isSeat(seat)) return;
  const bytes = new Uint8Array(12), v = view(bytes);
  v.setUint32(0, matchId, true);
  v.setUint32(4, requestId, true);
  bytes[8] = seat;
  return bytes;
}

export function validChoice(type, arg) {
  if ([1, 2, 3].includes(type)) return Number.isInteger(arg) && arg >= 0 && arg < 4;
  if (type === 4) return Number.isInteger(arg) && arg >= 0 && arg < 3;
  return (type === 5 || type === 6) && arg === 0;
}

export function actionPayload({ matchId, requestId, seat, type, arg, target = 0 } = {}) {
  if (!legalPayload({ matchId, requestId, seat }) || !validChoice(type, arg) || target !== 0) return;
  const bytes = new Uint8Array(16), v = view(bytes);
  v.setUint32(0, matchId, true);
  v.setUint32(4, requestId, true);
  bytes.set([seat, type, arg, target], 8);
  return bytes;
}

// Round 07. Only the exchange coordinates and the answer are engine-owned.
function menuExchange(v, caps) {
  const generation = u32(v, 68), exchangeId = u32(v, 72);
  const action = v.getUint8(76), step = v.getUint8(77), state = v.getUint8(78), answer = v.getUint8(79);
  requireField(!u16(v, 66) && state <= 5 && answer <= 3 && (state
    ? generation && exchangeId && action >= 1 && action <= (caps & npcs ? 5 : 4)
    : !exchangeId && !action && !step && !answer), 'menu exchange');
  return { generation, exchangeId, action, step, state, answer };
}

function offerPayload({ generation, actions } = {}, caps) {
  // Web requires TITLE_GATE on every boot. Only a build with NPCs takes their offer (32).
  if (isU32(generation) && generation && isU8(actions) && actions < (caps & npcs ? 64 : 32) && (actions & 1))
    return payload8(generation, actions);
}

// Other trainers as field objects: up to eight rows, by slot. A row says where one wants
// to stand. The engine walks it there and its reply says where it is now.
export const npcSlots = 8;
export function npcsPayload({ mapGroup = 0, mapNum = 0, npcs: rows = [] } = {}) {
  if (!isU8(mapGroup) || !isU8(mapNum) || !Array.isArray(rows) || rows.length > npcSlots) return;
  const bytes = new Uint8Array(4 + 8 * npcSlots), v = view(bytes), ids = new Set();
  bytes.set([mapGroup, mapNum]);
  for (const [i, row] of rows.entries()) {
    if (!row) continue;
    const { id, look, x, y, facing } = row, at = 4 + 8 * i;
    if (!isU8(id) || !id || ids.has(id) || !isU8(look) || ![1, 2, 3, 4].includes(facing) ||
        ![x, y].every(n => Number.isInteger(n) && n >= 0 && n < 32768)) return;
    ids.add(id);
    bytes.set([id, look], at);
    v.setInt16(at + 2, x, true);
    v.setInt16(at + 4, y, true);
    bytes[at + 6] = facing;
  }
  return bytes;
}

// The Plaza battles to act out, by slot: a number for the battle, its spot and its show.
export function battlesPayload({ mapGroup = 0, mapNum = 0, battles: rows = [] } = {}) {
  if (!isU8(mapGroup) || !isU8(mapNum) || !Array.isArray(rows) || rows.length > battleSlots) return;
  const bytes = new Uint8Array(payloadSize[battleCommands.fieldBattles]), ids = new Set(), spots = new Set();
  bytes.set([mapGroup, mapNum]);
  for (const [i, row] of rows.entries()) {
    if (!row) continue;
    const { id, spot, show } = row;
    if (!isU8(id) || !id || ids.has(id) || !isU8(spot) || spot >= battleSlots || spots.has(spot) ||
        !Array.isArray(show) || show.length !== showBytes || !show.every(isU8)) return;
    ids.add(id);
    spots.add(spot);
    bytes.set([id, spot, ...show], 4 + i * (2 + showBytes));
  }
  return bytes;
}

// The other trainers on the Plaza's board, best first: a name in game text and their most wins.
export function recordsPayload({ records = [] } = {}) {
  if (!Array.isArray(records) || records.length > 3) return;
  const bytes = new Uint8Array(payloadSize[battleCommands.fieldRecords]), v = view(bytes);
  let most = 9999;
  for (const [i, { best, name }] of records.entries()) {
    if (!Number.isInteger(best) || best < 1 || best > most || !name?.length || name.length > 8 || name.at(-1) !== 0xff) return;
    v.setUint16(i * 12, most = best, true);
    bytes.fill(0xff, i * 12 + 2, i * 12 + 10);
    bytes.set(name, i * 12 + 2);
  }
  return bytes;
}

export function teleportPayload({ mapGroup, mapNum, x, y } = {}) {
  if (!isU8(mapGroup) || !isU8(mapNum) || ![x, y].every(n => Number.isInteger(n) && n >= 0 && n < 32768)) return;
  const bytes = Uint8Array.of(mapGroup, mapNum, 0, 0, 0, 0, 0, 0), v = view(bytes);
  v.setInt16(4, x, true);
  v.setInt16(6, y, true);
  return bytes;
}

function trainerIdPayload({ otId } = {}) {
  if (isU32(otId)) return payload8(otId, 1);
}

function validText(bytes) {
  if (!(bytes instanceof Uint8Array) || bytes.length > 200 || bytes.at(-1) !== 0xff) return false;
  let secondLine = false;
  for (const c of bytes.subarray(0, -1)) {
    if (c === 0xfb) secondLine = false;
    else if (c === 0xfe && !secondLine) secondLine = true;
    // F7 is CHAR_DYNAMIC, which consumes the following byte.
    else if (c && !(c >= 0xa1 && c <= 0xee) && !(c >= 0xf0 && c <= 0xf6)) return false;
  }
  return true; // The engine also measures pixel width in its own font.
}

function platformPayload({ exchange, kind, result = 0, flags = 0, text } = {}, current) {
  if (!current || !exchange || ![1, 2, 3].includes(current.state) ||
      !['generation', 'exchangeId', 'action', 'step'].every(k => current[k] === exchange[k])) return;
  const { generation, exchangeId, action, step, state, answer } = current;
  if (!isU8(kind) || kind < 1 || kind > dialog.done || !validText(text)) return;
  const done = kind === dialog.done;
  if (done && result === 0) {
    if (action === 5 ? flags !== 0 : action === 4 ? flags !== 4 : flags !== 0 && flags !== 2) return;
  } else if ((done ? ![1, 2].includes(result) : result !== 0) ||
      (flags !== 0 && !(kind === dialog.confirm && flags === 1))) return;
  // B during WAIT can only be followed by a refresh or an unsuccessful DONE.
  if (state === 3 && answer === 2 && kind !== dialog.wait && !(done && result)) return;
  if (state === 2 && kind !== dialog.input && !(done && result)) return;
  const bytes = new Uint8Array(12 + text.length), v = view(bytes);
  v.setUint32(0, generation, true);
  v.setUint32(4, exchangeId, true);
  bytes.set([step, kind, result, flags], 8);
  bytes.set(text, 12);
  return bytes;
}

// The whole 256-byte command region, zero past the payload, so a short command
// never leaves bytes from a longer one behind.
export function commandRegion(seq, id, payload) {
  requireField(isU32(seq) && seq && Object.hasOwn(payloadSize, id) && payloadSize[id] === payload?.length, 'exhibition command');
  return frame(seq, id, payload);
}

function frame(seq, id, payload) {
  const bytes = new Uint8Array(256);
  const v = view(bytes);
  v.setUint32(0, seq, true);
  v.setUint16(4, id, true);
  v.setUint16(6, payload.length, true);
  bytes.set(payload, 8);
  return bytes;
}

// Any nonzero status has no payload and changed nothing.
function replyHeader(bytes, sizes) {
  requireField(bytes instanceof Uint8Array && bytes.length >= 12, 'exhibition reply');
  const v = view(bytes);
  const seq = u32(v, 0), id = u16(v, 4), status = u16(v, 6), len = u16(v, 8);
  const body = bytes.subarray(12);
  const size = sizes[id] + (id === battleCommands.legal ? 4 * (body[10] ?? 0) : 0);
  requireField(Object.hasOwn(sizes, id) && seq && status <= 5, 'reply header');
  requireField(u16(v, 10) === 0 && (status ? len === 0 : len === size) &&
    body.length >= len && !body.subarray(len).some(Boolean), 'exhibition reply');
  return { seq, id, status };
}

const menuSizes = { 0x40: 8, 0x41: 12, 0x42: 8, 0x43: 16 };
function menuReply(bytes, sent) {
  const reply = replyHeader(bytes, menuSizes);
  if (reply.status) return reply;
  const b = bytes.subarray(12), p = view(b);
  if (reply.id === menuCommands.identity) {
    const name = b.slice(4, 12), end = name.indexOf(0xff);
    requireField(end >= 0 && name.subarray(end).every(c => c === 0xff) && b[12] <= 1 &&
      [0, 1, 2, 4, 255].includes(b[13]) && b[14] <= 1 && !b[15], 'identity');
    return { ...reply, otId: u32(p, 0), name, gender: b[12], saveStatus: b[13], trainerIdPending: b[14] };
  }
  requireField(b.subarray(0, 8).every((c, i) => c === sent[i]), 'menu echo');
  if (reply.id === menuCommands.offer) return { ...reply, generation: u32(p, 0), actions: u32(p, 4) };
  if (reply.id === menuCommands.trainerId) return { ...reply, otId: u32(p, 0) };
  const kind = sent[9];
  const refresh = kind === dialog.wait || kind === dialog.input;
  const state = kind === dialog.done ? (sent[11] === 2 ? 5 : 4) : kind === dialog.wait ? 3 : 2;
  requireField(!u16(p, 10) && b[9] === state &&
    ((refresh && b[8] === sent[8]) || b[8] === ((sent[8] + 1) & 255)), 'menu reply');
  return { ...reply, generation: u32(p, 0), exchangeId: u32(p, 4), step: b[8], state: b[9] };
}

export function exhibitionReply(bytes) {
  const reply = replyHeader(bytes, replySize);
  const { id, status } = reply;
  if (status) return reply;
  const b = bytes.subarray(12), p = view(b);
  if (id === battleCommands.fieldView) {
    const flags = b[0], avatar = !!(flags & 16);
    requireField(!(flags & ~31) && !(b[3] & ~1) && u16(p, 44) <= u16(p, 46) &&
      (!avatar || (b[1] >= 1 && b[1] <= 4 && b[8] && b[9])), 'field view');
    return { ...reply, field: !!(flags & 1), free: !!(flags & 2), duel: !!(flags & 4), court: !!(flags & 8),
      avatar, facing: b[1], frame: b[2], flip: !!b[3], sx: p.getInt16(4, true), sy: p.getInt16(6, true),
      width: b[8], height: b[9], graphicsId: u16(p, 10), name: b.slice(12, 20), label: b.slice(20, 44),
      streak: u16(p, 44), best: u16(p, 46) };
  }
  if (id === battleCommands.fieldNpcs) {
    const rows = [];
    for (let at = 4; at < 4 + 8 * npcSlots; at += 8) {
      requireField(b[at + 7] <= 1 && (b[at] ? b[at + 6] >= 1 && b[at + 6] <= 4 : !b.subarray(at, at + 8).some(Boolean)), 'NPC row');
      rows.push(b[at] ? { id: b[at], look: b[at + 1], x: p.getInt16(at + 2, true), y: p.getInt16(at + 4, true),
        facing: b[at + 6], shown: !!b[at + 7] } : null);
    }
    return { ...reply, mapGroup: b[0], mapNum: b[1], npcs: rows };
  }
  if (id === battleCommands.fieldBattles) {
    requireField(b.subarray(0, battleSlots).every(n => n <= 3), 'battle row');
    return { ...reply, drawn: Array.from(b.subarray(0, battleSlots)) };
  }
  if (id === battleCommands.fieldTeleport)
    return { ...reply, mapGroup: b[0], mapNum: b[1], x: p.getInt16(4, true), y: p.getInt16(6, true) };
  if (id === battleCommands.rentals) {
    requireField([0, 3].includes(b[0]) && b[1] === 3 && b[2] <= 1 && !b[3], 'rental chunk');
    return { ...reply, first: b[0], dirty: !!b[2], check: u32(p, 4),
      rows: [8, 36, 64].map(i => Array.from(b.subarray(i, i + 28))) };
  }
  if (id === battleCommands.fieldLead) {
    const lead = b.subarray(0, 28);
    requireField(validLead(lead) && b[28] < b[29] && b[29] <= 6 && !b[30] && !b[31], 'field lead');
    return { ...reply, lead: [...lead], slot: b[28], partyCount: b[29] };
  }
  if (id === battleCommands.fieldStart) {
    const species = [u16(p, 8), u16(p, 10)], cpu = [u16(p, 12), u16(p, 14)];
    requireField(u32(p, 0) && isSeat(b[5]) && b[6] < 6 && species.every(Boolean) &&
      (b[4] === 1 ? !b[7] && !cpu.some(Boolean) : b[4] === 2 && cpu.every(Boolean)), 'field start');
    return { ...reply, matchId: u32(p, 0), mode: b[4], localSide: b[5], slot: b[6], pair: b[7], species, cpu };
  }
  if (id === battleCommands.legal) {
    const n = b[10];
    requireField(n > 0 && n <= 16 && isSeat(b[8]) && [1, 2].includes(b[9]) && b[14] < 3 &&
      !(b[11] & ~7) && !b[15], 'legal reply');
    const entries = [];
    for (let i = 0, at = 16; i < n; i++, at += 4) {
      requireField(validChoice(b[at], b[at + 1]) && b[at] !== actionTypes.forfeit && !b[at + 2], 'legal entry');
      const type = b[at], arg = b[at + 1];
      requireField((b[9] !== 2 || type === actionTypes.switch) &&
        (type !== actionTypes.switch || (!(b[11] & 4) && arg !== b[14])) &&
        (!i || (type * 256 + arg > entries[i - 1].type * 256 + entries[i - 1].arg)), 'legal order or switch');
      // How good the choice looks to its own seat, 1 to 255. Absent on a build without scores.
      entries.push({ type, arg, ...(b[at + 3] && { score: b[at + 3] }) });
    }
    return { ...reply, matchId: u32(p, 0), requestId: u32(p, 4), seat: b[8], kind: b[9], flags: b[11],
      turn: u16(p, 12), active: b[14], entries };
  }
  if (id === battleCommands.action)
    return { ...reply, matchId: u32(p, 0), requestId: u32(p, 4), seat: b[8], type: b[9], arg: b[10], target: b[11] };
  if (id === battleCommands.fieldSave)
    return { ...reply, parts: Array.from({ length: 18 }, (_, i) => ({ offset: p.getInt32(8 * i, true), size: u32(p, 8 * i + 4) })) };
  if (id === battleCommands.cable)
    return { ...reply, out: p.getInt32(0, true), in: p.getInt32(4, true), count: u16(p, 8), size: u16(p, 10) };
  if (id === battleCommands.gone) return { ...reply, matchId: u32(p, 0) };
  if (id === exhibitionCommands.match) {
    requireField(!b[6] && !b[7], 'match reply');
    return { ...reply, matchId: u32(p, 0), mode: b[4], localSide: b[5] };
  }
  if (id === exhibitionCommands.finish) {
    requireField(!b[7], 'exhibition reply');
    return { ...reply, matchId: u32(p, 0), outcome: b[4], partyCount: b[5], checkInCount: b[6] };
  }
  return { ...reply, matchId: u32(p, 0), restored: b[4], partyCount: b[5], checkInCount: b[6], reason: b[7] };
}

function appearanceState(v) {
  return {
    seq: u32(v, 0), trainerLook: u16(v, 4), graphicsId: u16(v, 6), lookIndex: u16(v, 8),
    frontPic: u16(v, 10), appearanceGender: v.getUint8(12), storyGender: v.getUint8(13),
  };
}

const speeds = [1, 2, 4, 8];
function pacingState(v) {
  const seq = u32(v, 0), ack = u32(v, 4), requested = v.getUint8(8);
  const applied = v.getUint8(9), reason = v.getUint8(10);
  if (!speeds.includes(applied) || reason > 7 || v.getUint8(11) ||
      new Uint8Array(v.buffer, v.byteOffset + 24, 40).some(Boolean)) return;
  // After capability loss the engine remembers the last sequence but
  // discards its selection. Only a full reset clears both.
  if (reason === 1) {
    if (requested !== 0) return;
  } else if (!ack || (reason === 2 ? speeds.includes(requested) : !speeds.includes(requested))) return;
  if (applied !== (reason ? 1 : requested) || (reason >= 4 && requested === 1)) return;
  return { seq, ack, requested, applied, reason, passes: u32(v, 12), vblanks: u32(v, 16), steps: u32(v, 20) };
}

// Only negotiated capabilities, typed commands and speed requests write here.
// Never expose a general write primitive or a mutable view into engine-owned state.
function bindMailbox(memory, fields, caps) {
  const v = view(memory);
  const words = new Uint32Array(memory.buffer, memory.byteOffset, memory.byteLength / 4);
  const { host, command, reply, session, appearance, control, pacing } = fields;
  const supportsMenu = (caps & (1 | commands | menu)) === (1 | commands | menu);
  const sessionSize = caps & show ? 88 + showBytes : supportsMenu ? caps & npcs ? 86 : 80 : caps & battle && caps & exhibition ? 66 : caps & exhibition ? 25 : 16;
  let published = 0;
  function check() {
    requireField(liveHeader(v, caps), 'live header');
  }
  function enable() {
    check();
    Atomics.store(words, host / 4, caps);
  }
  function snapshot(offset, size, decode, allowWrap = false) {
    const seq = Atomics.load(words, offset / 4);
    if ((!seq && !allowWrap) || (seq & 1)) return;
    const copy = Uint8Array.from(memory.subarray(offset, offset + size));
    if (Atomics.load(words, offset / 4) === seq) return decode(view(copy));
  }
  // The title can ask for admission before a trainer appearance is available. Null means that the
  // game is writing it right now, which says nothing about whether the exchange goes on.
  function exchange() {
    check();
    if (!supportsMenu || Atomics.load(words, host / 4) !== caps) return;
    const seq = Atomics.load(words, session / 4);
    const current = snapshot(session, 80, v => menuExchange(v, caps));
    if (Atomics.load(words, host / 4) !== caps) return;
    return !current && seq ? null : current;
  }
  check();
  return Object.freeze({
    supportsMenu,
    supportsNpcs: supportsMenu && Boolean(caps & npcs),
    supportsShow: supportsMenu && (caps & (npcs | show)) === (npcs | show),
    exchange,
    // A soft reset clears EWRAM, then the header returns before the host
    // re-enables the mailbox. bootId is constant across both boots.
    live: () => liveHeader(v, caps),
    // The same memory after a soft reset or a restored state.
    rebind: () => bindMailbox(memory, fields, caps),
    // Before the emulator frees this memory: the next lookup must not find the old header there.
    retire() {
      if (liveHeader(v, caps)) Atomics.store(words, 0, 0);
    },
    resetReady() {
      return liveHeader(v, caps) && !Atomics.load(words, host / 4) &&
        !Atomics.load(words, command / 4) && !Atomics.load(words, reply / 4) &&
        !Atomics.load(words, (session + 68) / 4);
    },
    supportsCable: Boolean(caps & cable),
    supportsPacing: Boolean(caps & pacingBit),
    supportsBattle: (caps & (1 | commands | battle | exhibition)) === (1 | commands | battle | exhibition),
    enable,
    requestSpeed(speed) {
      check();
      if (!(caps & pacingBit) || !speeds.includes(speed)) return;
      const enabled = Atomics.load(words, host / 4) === caps;
      const current = Atomics.load(words, control / 4);
      // The browser reapplies its selection on every tick. Leave an unchanged
      // request alone, even while the engine temporarily limits it to 1x.
      const ack = Atomics.load(words, (pacing + 4) / 4);
      if (enabled && published && current === published && memory[control + 4] === speed) {
        if (ack !== current || snapshot(pacing, 64, pacingState, true)?.reason !== 1) return current;
      }
      let next = published || current;
      do { next = (next + 1) >>> 0 || 1; } while (next === ack || next === current);
      Atomics.store(words, control / 4, 0);
      memory.fill(0, control + 5, control + 64);
      memory[control + 4] = speed;
      if (!enabled) enable();
      Atomics.store(words, control / 4, next);
      published = next;
      return next;
    },
    pace() {
      check();
      if (!(caps & pacingBit) || Atomics.load(words, host / 4) !== caps) return;
      const state = snapshot(pacing, 64, pacingState, true);
      if (Atomics.load(words, host / 4) === caps) return state;
    },
    read() {
      check();
      if (!(caps & 1) || Atomics.load(words, host / 4) !== caps) return;
      const state = snapshot(session, sessionSize, v => sessionState(v, caps));
      const look = caps & 2 ? snapshot(appearance, 14, appearanceState) : undefined;
      if (!state || ((caps & 2) && !look) || Atomics.load(words, session / 4) !== state.seq ||
          Atomics.load(words, host / 4) !== caps) return;
      return { session: state, appearance: look };
    },
    ping() {
      check();
      requireField(caps & commands, 'command capability');
      const last = Atomics.load(words, command / 4);
      requireField(last === Atomics.load(words, reply / 4), 'pending command');
      const sequence = (last + 1) >>> 0 || 1;
      enable();
      v.setUint16(command + 4, 1, true);
      v.setUint16(command + 6, 0, true);
      Atomics.store(words, command / 4, sequence);
      return sequence;
    },
    // A checkpoint taken while a command was under way comes back with it, for the engine to answer.
    idle: () => Atomics.load(words, command / 4) === Atomics.load(words, reply / 4),
    // Never replace a command while the engine could be reading its body.
    // A retry gets a new sequence only after the previous reply was published.
    send(kind, fields) {
      check();
      const id = exhibitionCommands[kind] ?? battleCommands[kind] ?? menuCommands[kind];
      requireField(caps & commands && needs[id] && (caps & needs[id]) === needs[id], 'command capability');
      const payload = { match: matchPayload, finish: finishPayload, abort: abortPayload,
            fieldView: () => new Uint8Array(),
            rentals: f => [0, 3].includes(f?.first) && Uint8Array.of(f.first, 0, 0, 0),
            fieldLead: () => new Uint8Array(), fieldStart: fieldStartPayload,
            fieldNpcs: npcsPayload, fieldBattles: battlesPayload, fieldRecords: recordsPayload, fieldTeleport: teleportPayload, fieldCall: f => isU8(f?.npc) && Uint8Array.of(f.npc, 0, 0, 0), fieldSave: () => new Uint8Array(), cable: () => new Uint8Array(),
            gone: f => isU32(f?.matchId) && new Uint8Array(Uint32Array.of(f.matchId).buffer),
            legal: legalPayload, action: actionPayload, offer: f => offerPayload(f, caps), trainerId: trainerIdPayload,
            identity: () => new Uint8Array(), platformReply: f => { const now = exchange(); return platformPayload(f, now === null ? f?.exchange : now); } }[kind](fields);
      if (!payload) return;
      const last = Atomics.load(words, command / 4);
      requireField(last === Atomics.load(words, reply / 4), 'pending command');
      const sequence = (last + 1) >>> 0 || 1;
      const region = Object.hasOwn(menuSizes, id) ? frame(sequence, id, payload) : commandRegion(sequence, id, payload);
      enable();
      memory.set(region.subarray(4), command + 4);
      Atomics.store(words, command / 4, sequence);
      return sequence;
    },
    take(sequence) {
      if (!liveHeader(v, caps)) return;
      if (!sequence || Atomics.load(words, host / 4) !== caps ||
          Atomics.load(words, command / 4) !== sequence || Atomics.load(words, reply / 4) !== sequence) return;
      // Snapshot the echo before rechecking both sequences. LOG OUT can
      // clear the command in the very next frame after publishing its reply.
      const id = u16(v, command + 4);
      const sent = supportsMenu && Object.hasOwn(menuSizes, id)
        ? Uint8Array.from(memory.subarray(command + 8, command + 20)) : null;
      const copy = Uint8Array.from(memory.subarray(reply, reply + 160));
      if (Atomics.load(words, reply / 4) !== sequence || Atomics.load(words, command / 4) !== sequence ||
          Atomics.load(words, host / 4) !== caps || !liveHeader(v, caps)) return;
      const decoded = sent ? menuReply(copy, sent) : exhibitionReply(copy);
      requireField(decoded.id === id, 'reply command');
      return decoded;
    },
    // The save blocks a fieldSave reply points at: SaveBlock3, then each sector's data.
    saveParts({ parts }) {
      return parts.map(({ offset, size }, i) => {
        const at = memory.byteOffset + offset;
        requireField(size <= (i ? 3968 : 1972) && at >= 0 && at + size <= memory.buffer.byteLength, 'save part');
        return new Uint8Array(memory.buffer, at, size).slice();
      });
    },
    // The game's end of the link cable a cable reply points at (include/host_cable.h): two rings of
    // `count` commands behind two counters, how many were written and how many the game took of the
    // other ring. `pull` empties the outgoing ring. `push` takes what fits and returns how many bytes.
    cable({ out, in: into, count, size }) {
      const at = [out, into].map(offset => memory.byteOffset + offset);
      requireField(count === 64 && size === 16 && at.every(n => n >= 0 && !(n % 4) && n + 8 + count * size <= memory.buffer.byteLength), 'cable');
      const [sent, received] = at.map(n => ({ counts: new Uint32Array(memory.buffer, n, 2), ring: new Uint8Array(memory.buffer, n + 8, count * size) }));
      return {
        size,
        pull() {
          const written = Atomics.load(sent.counts, 0), from = Atomics.load(received.counts, 1);
          const bytes = new Uint8Array((written - from) * size);
          for (let i = 0; i < written - from; i++)
            bytes.set(sent.ring.subarray((from + i) % count * size, ((from + i) % count + 1) * size), i * size);
          Atomics.store(received.counts, 1, written);
          return bytes;
        },
        push(bytes) {
          const written = Atomics.load(received.counts, 0), room = count - (written - Atomics.load(sent.counts, 1));
          const n = Math.min(room, Math.floor(bytes.length / size));
          for (let i = 0; i < n; i++) received.ring.set(bytes.subarray(i * size, (i + 1) * size), (written + i) % count * size);
          Atomics.store(received.counts, 0, written + n);
          return n * size;
        },
      };
    },
    pingReply(sequence) {
      check();
      if (!sequence || Atomics.load(words, host / 4) !== caps ||
          Atomics.load(words, command / 4) !== sequence || Atomics.load(words, reply / 4) !== sequence) return false;
      requireField(u16(v, reply + 4) === 1 && u16(v, reply + 6) === 0 &&
        u16(v, reply + 8) === 4 && u16(v, reply + 10) === 0 &&
        u16(v, reply + 12) === 1 && u16(v, reply + 14) === 0, 'ping reply');
      return Atomics.load(words, reply / 4) === sequence;
    },
  });
}
