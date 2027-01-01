// The cartridge's platform exchange (examples in test/fixtures/host-v1/round06). Since ADR-001 the page owns sign-in,
// so the web offers only TITLE_GATE, plus NPC on a build whose field shows other
// trainers: the game asks about a trainer or an invitation and the page supplies the words. Emerald then draws its native main menu and
// SAVE, with no PASSKEY, LINK CODE or LOG OUT (main_menu.c HostMenu_Setup, start_menu.c), and the
// cartridge never takes part in an account flow. Nothing here writes a running cartridge.
import * as player from './account.js';

export const TITLE_GATE = 1, NPCS = 32;
export const OFFER = TITLE_GATE;
const TITLE = 1, NPC = 5;
const HOST = 1, PLAYER = 2, WAITING = 3, CLOSED = 4;
const MESSAGE = 1, CONFIRM = 2, WAIT = 4, DONE = 5;
const CANCEL = 1, FAIL = 2, DEFAULT_NO = 1;
const delay = ms => new Promise(resolve => setTimeout(resolve, ms));
const canceled = Error('Canceled'), stale = Error('Exchange ended');
let generation = 0;

// Press Start opens TITLE. By then the page has signed in, taken a World place and preloaded this
// trainer's save, so TITLE only rechecks the place and the session, then hands over the trainer
// ID that NEW GAME uses (R2) and lets the cartridge build its menu from the save it booted with.
export function platformMenu({
  box, encode, active, online, admit, release, loaded, stop, npc,
  account = player, now = () => performance.now(), sleep = delay,
}) {
  let busy = false, blocked = false, currentGeneration = 0;

  async function send(kind, fields) {
    const seq = box.send(kind, fields);
    if (!seq) throw stale;
    const end = now() + 3000;
    while (now() < end) {
      const reply = box.take(seq);
      if (reply) {
        if (reply.status) throw stale;
        return reply;
      }
      // A reset wiped the command, so no reply will come.
      if (!box.live() || box.resetReady()) throw stale;
      await sleep(16);
    }
    throw stale;
  }

  async function offer() {
    if (busy || blocked || !active() || !box.supportsMenu) return;
    if (generation === 0xffffffff) throw Error('Reload the game.');
    const next = ++generation;
    const actions = npc && box.supportsNpcs ? OFFER | NPCS : OFFER;
    busy = true;
    try {
      const reply = await send('offer', { generation: next, actions });
      if (reply.generation !== next || reply.actions !== actions) throw stale;
      currentGeneration = next;
      return next;
    } finally {
      busy = false;
    }
  }

  async function run() {
    if (busy || blocked || !active()) return;
    const initial = box.exchange();
    if (!initial || !currentGeneration || initial.generation !== currentGeneration || initial.state !== HOST) return;
    busy = true;
    release();
    let connected = initial.action !== TITLE, latest = initial, finished = false;

    // The same exchange, still open. A reset or a new offer never matches it.
    function snapshot() {
      // Null means the game is writing it right now, which says nothing about whether it goes on.
      const read = box.exchange(), e = read === null ? latest : read;
      if (!e || e.generation !== initial.generation || e.exchangeId !== initial.exchangeId ||
          e.action !== initial.action || ![HOST, PLAYER, WAITING].includes(e.state)) throw stale;
      latest = e;
      return e;
    }
    function check() {
      const e = snapshot();
      if (!active() || (connected && !online()) || (e.state === WAITING && e.answer === 2)) throw canceled;
      return e;
    }
    async function respond(kind, result = 0, text = '', flags = 0) {
      const exchange = result ? snapshot() : check();
      const reply = await send('platformReply', { exchange, kind, result, flags, text: encode(text) });
      if (kind === DONE) {
        if (reply.state !== CLOSED) throw stale;
        finished = true;
      }
      return reply;
    }
    // The engine gives up after 10 s without a reply, so WAIT is refreshed every 3 s.
    async function work(text, operation) {
      await respond(WAIT, 0, text);
      let settled = false, value, failure;
      Promise.resolve().then(operation).then(result => { value = result; settled = true; },
        error => { failure = error; settled = true; });
      let next = now() + 3000;
      while (!settled) {
        await sleep(40);
        check();
        if (now() >= next) {
          await respond(WAIT, 0, text);
          next = now() + 3000;
        }
      }
      check();
      if (failure) throw failure;
      return value;
    }

    // The player answers in the game: true for A or YES, false for B or NO.
    async function ask(kind, text, defaultNo, live = () => true) {
      const reply = await respond(kind, 0, text, defaultNo ? DEFAULT_NO : 0);
      try {
        for (;;) {
          const e = check();
          if (!live()) throw canceled;
          if (e.state === HOST && e.step === ((reply.step + 1) & 255)) {
            if (e.answer !== 1 && e.answer !== 2) throw stale;
            return e.answer === 1;
          }
          await sleep(32);
        }
      } finally {
        release();
      }
    }

    try {
      if (initial.action === NPC && npc) {
        // The answer is only a choice. The caller acts once the game has the field back.
        const { text, act, refuse, live, challenge } = npc();
        const confirm = !!(act || challenge);
        const yes = await ask(confirm ? CONFIRM : MESSAGE, text, confirm && !!refuse, live);
        // They answer here too: nothing to say when the battle is on.
        const answer = yes && challenge && await work('Waiting for an answer...', challenge);
        if (answer) await ask(MESSAGE, answer);
        await respond(DONE);
        return { act: yes ? act : refuse };
      }
      // No other action is offered, so any other exchange is left over from an earlier offer.
      if (initial.action !== TITLE) throw stale;
      await work('Joining the world...', admit);
      connected = true;
      const current = await work('Checking your trainer...', () => account.session());
      if (!current?.account || current.account !== loaded()) {
        blocked = true;
        throw stale;
      }
      const otId = await account.trainerId(current.account);
      check();
      await send('trainerId', { otId });
      await respond(DONE);
      return { account: current.account };
    } catch (error) {
      const cancel = error === canceled;
      if (!finished) {
        try { await respond(DONE, cancel ? CANCEL : FAIL); } catch { /* A reset or timeout already ended it. */ }
      }
      if (blocked) stop();
      return { canceled: cancel, failed: !cancel };
    } finally {
      release();
      busy = false;
    }
  }

  return { offer, run, canUpload: () => !blocked && !busy && active() && online() && !!loaded() };
}
