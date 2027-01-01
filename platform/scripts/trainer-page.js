// The page half of trainers.js: one game, driven by its buttons and by scripts in the game's own memory.
import { boot } from './bridge.js';

const delay = ms => new Promise(resolve => setTimeout(resolve, ms));
const base64 = bytes => { let s = ''; for (const b of bytes) s += String.fromCharCode(b); return btoa(s); };
const RUNNING = 0, SHUTDOWN = 2; // sGlobalScriptContextStatus

// `at` has the address of each symbol, `scripts` the assembled trainer-script.s. `save` is a flash to start from.
export async function open({ build, at, scripts, save }) {
  const core = await boot(document.querySelector('canvas'), build, async core => {
    if (save) core.FS.writeFile('/trainer.sav', Uint8Array.from(atob(save), c => c.charCodeAt(0)));
    return '/trainer.sav';
  });
  const { mailboxAddress, capabilities } = build.hostProbe;
  let base;
  const heap = () => core.worldMemory();
  function locate() {
    const words = new Uint32Array(heap().buffer), found = [];
    for (let i = words.indexOf(0x31485845); i >= 0; i = words.indexOf(0x31485845, i + 1))
      if (words[i + 1] === 1 && words[i + 3] === capabilities && words[i + 4] === 1) found.push(i * 4 - (mailboxAddress - 0x02000000));
    if (found.length > 1) throw Error('More than one game in memory');
    return found[0];
  }
  for (const end = Date.now() + 20000; (base = locate()) === undefined; await delay(50)) if (Date.now() > end) throw Error('The game did not start');
  // mGBA keeps IWRAM right behind EWRAM.
  const place = address => base + (address >> 24 === 3 ? 0x40000 + address - 0x03000000 : address - 0x02000000);
  const view = () => new DataView(heap().buffer);
  const u8 = address => view().getUint8(place(address)), u32 = address => view().getUint32(place(address), true);
  const press = async (key, wait = 40) => { core.buttonPress(key); await delay(30); core.buttonUnpress(key); await delay(wait); };
  const read = () => {
    const block = u32(at.gSaveBlock1Ptr);
    return { field: u32(at.gMain + 4) === (at.CB2_Overworld | 1), free: u8(at.sGlobalScriptContextStatus) === SHUTDOWN && !u8(at.sLockFieldControls),
      x: block && view().getInt16(place(block), true), y: block && view().getInt16(place(block + 2), true),
      map: block && u8(block + 4) * 256 + u8(block + 5), party: u8(at.gPartiesCount) };
  };
  async function until(test, label, act = () => delay(30), ms = 90000) {
    for (const end = Date.now() + ms; !test(read()); await act()) if (Date.now() > end) throw Error('Timed out: ' + label + ' ' + JSON.stringify(read()));
  }
  // Ready for the player: the field is on, no script runs, and it stays so for a moment.
  const ready = async (label, act, ms) => {
    const idle = s => s.field && s.free;
    do { await until(idle, label, act, ms); await delay(300); } while (!idle(read()));
  };
  core.setFastForwardMultiplier(8);
  window.trainer = {
    read, press, saved: () => base64(core.getSave().slice(0, 0x20000)),
    shot: () => document.querySelector('canvas').toDataURL('image/png').split(',')[1],
    // Start opens the menu, and ends a naming screen where A alone would type on.
    async play(ms) { let i = 0; await ready('the field', () => press(i++ % 10 ? 'a' : 'start'), ms); return read(); },
    name(text) {
      const letter = c => c <= 'Z' ? c.charCodeAt(0) - 65 + 0xbb : c.charCodeAt(0) - 97 + 0xd5;
      heap().set([...text].map(letter).concat(Array(8 - text.length).fill(0xff)), place(u32(at.gSaveBlock2Ptr)));
    },
    async run(entry) {
      heap().set(Uint8Array.from(atob(scripts), c => c.charCodeAt(0)), place(at.gBlockRecvBuffer)); // only a link cable uses this
      const context = at.sGlobalScriptContext;
      view().setUint8(place(context), 0); // no return address
      view().setUint8(place(context + 1), 1); // SCRIPT_MODE_BYTECODE
      view().setUint32(place(context + 8), entry, true);
      view().setUint8(place(at.sGlobalScriptContextStatus), RUNNING);
      await delay(100);
      await ready('the script');
      return read();
    },
    // North through the gate, with the first team that it offers.
    async checkIn(lobby) { let i = 0; await until(s => s.y < lobby && s.party === 6, 'the gate', () => press(i++ % 6 ? 'a' : 'up', 80)); await ready('the court', () => press('b')); return read(); },
  };
}
