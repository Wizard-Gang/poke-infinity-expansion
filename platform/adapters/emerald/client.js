// The host-enabled ROM has a distinct discovery and verification path.
// The patched cartridge never opts into native match commands.
export async function verifyHost(manifest, rom, expectedRevision) {
  const host = await import('./host.js');
  return host.verifyHost(manifest, rom, expectedRevision);
}

export function decode(bytes) {
  let text = '';
  for (const c of bytes) {
    if (c === 255) break;
    if (c >= 187 && c <= 212) text += String.fromCharCode(c - 122);
    else if (c >= 213 && c <= 238) text += String.fromCharCode(c - 116);
    else if (c >= 161 && c <= 170) text += c - 161;
    else if (c === 174) text += '-';
    else if (!c) text += ' ';
  }
  return text.trim();
}

const SYMBOLS = { ' ': 0, '!': 0xab, '?': 0xac, '.': 0xad, '-': 0xae, '…': 0xb0, "'": 0xb4, '’': 0xb4, ',': 0xb8, '/': 0xba, '▶': 0xef, ':': 0xf0, '\n': 0xfe };

// Game text for a main-menu dialog: newline FE, ending FF. Unknown characters become '?'.
function encodeGameText(text, native) {
  const bytes = [];
  for (const c of String(text)) {
    if (c >= 'A' && c <= 'Z') bytes.push(c.charCodeAt(0) + 122);
    else if (c >= 'a' && c <= 'z') bytes.push(c.charCodeAt(0) + 116);
    else if (c >= '0' && c <= '9') bytes.push(c.charCodeAt(0) + 113);
    else if (native && c === '\f') bytes.push(0xfb);
    else if (native && c === '·') bytes.push(0xaf);
    else bytes.push(SYMBOLS[c] ?? 0xac);
  }
  bytes.push(0xff);
  return bytes;
}

export function encode(text) {
  return encodeGameText(text, false);
}

// The native dialog uses FB between paragraphs and AF for masked code positions.
// Keep these controls out of the patched cartridge's text encoder.
export function menuText(text) {
  if (typeof text !== 'string' || text.length > 199) return;
  return Uint8Array.from(encodeGameText(text, true));
}

// Main-menu dialog kinds the browser can show.
export const dialogKind = { busy: 1, message: 2, yesNo: 3, text: 4, close: 5 };

// One read-only telemetry section and a fixed-size command mailbox in EWRAM.
// Never use offsets or addresses supplied by another player.
const mailboxSize = 852;

// Supplied only on a verified host build with native battle support. The
// recorded-prompt tests use the same bound mailbox as the emulator.
export function hostLink(box) {
  if (!box.supportsBattle) return;
  return { send: box.send, take: box.take, session: () => box.read()?.session };
}

export function adapter(core, battleMailbox) {
  let offset = -1,
    nextSearch = 0;
  function locate() {
    const heap = core.worldMemory();
    const words = new Uint32Array(heap.buffer);
    const valid = (i) =>
      i >= 0 && i * 4 + mailboxSize <= heap.byteLength &&
      words[i] === 0x57474d50 &&
      words[i + 1] > 0 &&
      words[i + 1] < 0x80000000 &&
      (words[i + 1] ^ words[i + 21]) === -1;
    // Once bound, keep the EWRAM address. During an update sequence is zero.
    // Rescanning then could bind to an mGBA snapshot instead of live RAM.
    if (offset >= 0 && words[offset] === 0x57474d50 && !valid(offset)) return;
    if (!valid(offset)) {
      if (performance.now() < nextSearch) return;
      nextSearch = performance.now() + 500;
      offset = words.indexOf(0x57474d50);
      while (offset !== -1 && !valid(offset)) offset = words.indexOf(0x57474d50, offset + 1);
      if (offset < 0) return;
    }
    return heap.subarray(offset * 4, offset * 4 + mailboxSize);
  }
  function read() {
    const b = locate()?.slice();
    if (!b) return;
    const view = new DataView(b.buffer);
    const int = (i) => view.getInt16(i, true);
    if ((view.getUint32(4, true) ^ view.getUint32(84, true)) !== -1) return;
    const mode = b[8];
    if (b[88] || b[89]) {
      // chosen: the prompt's mailbox already holds a move the game has not taken yet.
      const prompts = [92, 164].map((base, seat) => {
        if (!b[base + 2]) return null;
        const options = [];
        for (let i = 0; i < 4; i++)
          if (b[base + 3] & (1 << i)) {
            const begin = base + 4 + i * 16;
            options.push({
              slot: i,
              label: decode(b.subarray(begin, begin + 16)) + ' · ' + b[base + 68 + i] + ' PP',
            });
          }
        if (b[88] === 3) {
          const pos = 720 + seat * 60;
          for (const o of options) o.score = b[pos + 55 + o.slot];
          if (!options.length && b[pos + 3] === 0) options.push({ slot: 11, label: 'Struggle', score: 30 });
          for (const o of options.slice()) {
            if ((b[pos + 1] | b[pos + 2]) & (1 << o.slot))
              options.push({ slot: 7 + o.slot, label: (b[pos + 1] ? 'Mega · ' : 'Z · ') + o.label, score: o.score * 1.5 + 10 });
          }
          for (let i = 0; i < 3; i++) {
            if (!(b[pos] & (1 << i))) continue;
            const at = pos + 4 + i * 16;
            const hp = b[pos + 52 + i];
            options.push({ slot: 4 + i, label: 'Switch · ' + decode(b.subarray(at,at+16)) + ' · ' + hp + '%', score: hp / 3 });
          }
        }
        return { request: view.getUint16(base, true), options, chosen: b[265 + seat] !== 0 };
      });
      return { mode, battle: b[88], outcome: b[89], prompts };
    }
    if (mode !== 1) return { mode };
    return {
      mode,
      map: b[9] * 256 + b[10],
      gender: b[11],
      look: b[381],
      arena: !!b[382],
      rentals: b[382] ? Array.from({ length: 6 }, (_, i) => [...b.subarray(384 + i * 28, 410 + i * 28), 0, 0]) : undefined,
      x: int(12),
      y: int(14),
      sx: int(16),
      sy: int(18),
      facing: b[20],
      frame: b[22],
      flip: !!b[23],
      place: b[382] ? 'Battle Plaza' : decode(b.subarray(24, 56)),
      trainer: decode(b.subarray(267, 275)),
      ready: !!b[21],
      free: !!b[279],
      lead: Array.from(b.subarray(56, 84)),
    };
  }
  function startArena({ lineup, look, opponent }) {
    const mem = locate();
    if (!mem?.[21] || mem[88] || mem[264] || !mem[382] || !Array.isArray(lineup) ||
        lineup.length !== 2 || !lineup.every(team => Array.isArray(team) && team.length === 3 &&
        team.every(r => Array.isArray(r) && r.length === 28 && r.every(n => Number.isInteger(n) && n >= 0 && n <= 255)))) return false;
    mem.set(lineup.flat(2), 552);
    mem[383] = look ?? 0;
    mem.set(encode((opponent || 'Trainer').slice(0, 7)), 840);
    Atomics.store(mem, 264, 3);
    return true;
  }
  function start(mode, lead) {
    const mem = locate();
    if (
      !mem?.[21] ||
      mem[88] ||
      !Array.isArray(lead) ||
      lead.length !== 28 ||
      !lead.every((n) => Number.isInteger(n) && n >= 0 && n <= 255)
    )
      return false;
    mem.set(lead, 236);
    Atomics.store(mem, 264, mode === 'duel' ? 1 : 2);
    return true;
  }
  function choose(seat, request, slot) {
    const prompt = read()?.prompts?.[seat];
    if (!prompt || prompt.request !== request || !prompt.options.some((o) => o.slot === slot))
      return false;
    const mem = locate();
    return !!mem && Atomics.compareExchange(mem, 265 + seat, 0, slot + 1) === 0;
  }
  function result(outcome, { mode, host }) {
    if (outcome === 255) return 'Could not start here.';
    if (outcome === 3) return 'Draw.';
    if (outcome !== 1 && outcome !== 2) return 'The battle ended.';
    if (mode === 'coop') return outcome === 1 ? 'Your team won!' : 'Your team lost.';
    return (outcome === 1) === host ? 'You won the duel!' : 'You lost the duel.';
  }
  return {
    read, start, startArena, choose, result,
    supportsPacing: !battleMailbox || battleMailbox.supportsPacing,
    battleLink: battleMailbox && hostLink(battleMailbox),
    setSpeed(speed) {
      if (speed !== 1 && speed !== 2 && speed !== 4 && speed !== 8) return false;
      if (battleMailbox) return Boolean(battleMailbox.requestSpeed(speed));
      const mem = locate();
      if (!mem) return false;
      Atomics.store(mem, 380, speed);
      return true;
    },
    // Native counters wrap at 32 bits. The patched cartridge uses one byte each:
    // main-loop passes, the VBlank count after the last
    // pass, and game updates completed. Between two readings, vblanks minus passes is the frames
    // the game lost, and steps over vblanks its actual speed.
    pace() {
      if (battleMailbox) return battleMailbox.pace();
      const mem = locate();
      if (!mem) return;
      return {
        speed: Atomics.load(mem, 380),
        passes: Atomics.load(mem, 848),
        vblanks: Atomics.load(mem, 849),
        steps: Atomics.load(mem, 850),
      };
    },
    titleRequest() {
      const mem = locate();
      return mem && Atomics.load(mem, 90);
    },
    replyToTitle(reply) {
      if (!Number.isInteger(reply) || reply < 1 || reply > 3) return false;
      const mem = locate();
      return !!mem && Atomics.compareExchange(mem, 91, 0, reply) === 0;
    },
    // Shows a dialog once the game has drawn the previous one. Serial goes last.
    dialog(kind, text = '') {
      const bytes = encode(text);
      if (!Object.values(dialogKind).includes(kind) || bytes.length > 96) return false;
      const mem = locate();
      if (!mem) return false;
      const serial = Atomics.load(mem, 277);
      if (Atomics.load(mem, 278) !== serial) return false;
      mem[275] = kind;
      mem.set(bytes, 284);
      Atomics.store(mem, 277, (serial + 1) & 255);
      return true;
    },
    // 1 for A or YES, 2 for B or NO, 0 while the dialog on screen is unanswered.
    dialogAnswer() {
      const mem = locate();
      if (!mem || Atomics.load(mem, 278) !== Atomics.load(mem, 277)) return 0;
      return Atomics.load(mem, 276);
    },
    // The Trainer ID a new game takes, from the account hash. Zero keeps Emerald's random one.
    setTrainerId(id) {
      if (!Number.isInteger(id) || id < 0 || id > 0xffffffff) return false;
      const mem = locate();
      if (!mem) return false;
      new DataView(mem.buffer, mem.byteOffset + 280, 4).setUint32(0, id, true);
      return true;
    },
  };
}
export { battleSlots, npcSlots, showBytes } from './host.js';
