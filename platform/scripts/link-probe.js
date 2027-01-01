// The page half of check-link.js: one trainer's game, its mailbox and its end of the link cable.
import { boot } from './bridge.js';
import { openTrainer } from './match-probe.js';

const delay = ms => new Promise(resolve => setTimeout(resolve, ms));
const base64 = bytes => { let s = ''; for (const b of bytes) s += String.fromCharCode(b); return btoa(s); };

export async function start(build) {
  let box;
  const { core } = await openTrainer(document.querySelector('canvas'), build, boot, (_, b) => { box = b; return {}; });
  const { mailboxAddress, capabilities } = build.hostProbe;
  const heap = () => core.worldMemory();
  // EWRAM: the one mailbox this page has enabled.
  const words = new Uint32Array(heap().buffer), found = [];
  for (let i = words.indexOf(0x31485845); i >= 0; i = words.indexOf(0x31485845, i + 1))
    if (words[i + 3] === capabilities && box.read()?.session.seq !== undefined) found.push(i * 4 - (mailboxAddress - 0x02000000));
  // mGBA keeps IWRAM right behind EWRAM.
  const at = address => found[0] + (address >> 24 === 3 ? 0x40000 + address - 0x03000000 : address - 0x02000000);
  // Check in at the gate, one tile north.
  const tap = async (key, wait, hold = 40) => { core.buttonPress(key); await delay(hold); core.buttonUnpress(key); await delay(wait); };
  core.setFastForwardMultiplier(4);
  for (let i = 0; !(box.read()?.session.checkInCount && box.read().session.y < 17); i++) {
    if (i > 80) throw Error('never checked in ' + JSON.stringify(box.read()?.session));
    await tap(i % 6 ? 'a' : 'up', 200);
  }
  for (let i = 0; i < 4; i++) await tap('b', 200);
  core.setFastForwardMultiplier(1);
  async function command(kind, fields) {
    const seq = box.send(kind, fields);
    if (!seq) throw Error('Invalid ' + kind);
    for (const end = Date.now() + 8000; Date.now() < end; await delay(5)) {
      const reply = box.take(seq);
      if (reply) return reply;
    }
    throw Error('No answer to ' + kind);
  }
  // What this game's screen goes through: each new message, pop-up, form and weather, with a picture
  // a moment later. `at` holds the addresses.
  const seen = [];
  function record({ text, tags, popup, mons, stride, weather }) {
    const canvas = document.querySelector('canvas'), small = document.createElement('canvas');
    small.width = 240; small.height = 160;
    let last = {};
    setInterval(() => {
      const mem = heap(), view = new DataView(mem.buffer, mem.byteOffset);
      const end = mem.indexOf(0xff, at(text)), u16 = address => view.getUint16(at(address), true);
      const now = { text: base64(mem.subarray(at(text), end)), popup: [...Array(16).keys()].some(i => u16(tags + i * 2) === popup),
        species: [u16(mons), u16(mons + stride)].join(), weather: u16(weather) };
      const changed = Object.keys(now).filter(k => now[k] !== last[k]);
      last = now;
      if (!changed.length) return;
      const row = { at: Date.now(), changed, ...now };
      seen.push(row);
      setTimeout(() => {
        small.getContext('2d').drawImage(canvas, 0, 0, 240, 160);
        row.shot = small.toDataURL('image/png').split(',')[1];
      }, changed.includes('popup') ? 120 : 200);
    }, 15);
  }
  let cable, held = new Uint8Array();
  window.game = {
    copies: found.length,
    record, seen: () => seen,
    command,
    session: () => box.read()?.session,
    speed: n => core.setFastForwardMultiplier(n),
    async plug() { const reply = await command('cable'); if (reply.status) throw Error('cable ' + reply.status); cable = box.cable(reply); },
    // Hand over what the other game sent, bring back what this one did.
    relay(text) {
      if (!cable) return '';
      if (text) {
        const more = Uint8Array.from(atob(text), c => c.charCodeAt(0)), all = new Uint8Array(held.length + more.length);
        all.set(held); all.set(more, held.length); held = all;
      }
      if (held.length) held = held.slice(cable.push(held));
      return base64(cable.pull());
    },
    tap,
    read: (address, size) => base64(heap().subarray(at(address), at(address) + size)),
    write(address, bytes) { heap().set(bytes, at(address)); },
    shot: () => document.querySelector('canvas').toDataURL('image/png').split(',')[1],
  };
}
