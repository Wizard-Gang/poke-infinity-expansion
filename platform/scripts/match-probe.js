// Local browser entry only. Playwright serves a newly generated trainer save
// to each disposable profile. No production accounts or persistent sessions.
import { verifyHost } from './host.js';

const delay = ms => new Promise(resolve => setTimeout(resolve, ms));
async function until(read, label, timeout = 20000) {
  const end = performance.now() + timeout;
  do {
    const result = read();
    if (result) return result;
    await delay(25);
  } while (performance.now() < end);
  throw Error('Timed out waiting for ' + label);
}

export async function openTrainer(canvas, build, boot, adapter, actions = 1) {
  window.setupStage = 'boot';
  const { trainer, rentals, fault } = await (await fetch('/trainer.json')).json();
  const core = await boot(canvas, build, async core => {
    const bytes = new Uint8Array(await (await fetch('/trainer.sav')).arrayBuffer());
    core.FS.writeFile('/trainer.sav', bytes);
    return '/trainer.sav';
  });
  const host = await verifyHost(build.hostProbe, core.FS.readFile(core.gameName), build.revision);
  const box = await until(() => host.locate(core.worldMemory()), 'live host mailbox');
  box.enable();
  async function command(kind, fields) {
    const seq = box.send(kind, fields);
    if (!seq) throw Error('Invalid ' + kind);
    const reply = await until(() => box.take(seq), kind);
    if (reply.status) throw Error(kind + ' refused ' + reply.status);
    return reply;
  }
  // The localhost bootstrap joined World before loading this synthetic save.
  if (box.supportsMenu) await command('offer', { generation: 1, actions });
  // Accelerate only the synthetic trainer setup. E07 publishes the saved
  // map before TITLE, so mapGroup alone cannot establish menu readiness.
  core.setFastForwardMultiplier(4);
  window.setupStage = 'title';
  let admitted = false;
  for (let i = 0; i < 120; i++) {
    const key = i % 12 ? 'a' : 'start';
    core.buttonPress(key);
    await delay(75);
    core.buttonUnpress(key);
    await delay(85);
    const exchange = box.exchange();
    if (exchange?.state === 1 && exchange.action === 1) {
      const identity = await command('identity');
      if (identity.saveStatus !== 1) throw Error('Synthetic trainer missing at TITLE');
      await command('trainerId', { otId: identity.otId });
      await command('platformReply', { exchange, kind: 5, text: Uint8Array.of(255) });
      admitted = true;
      break;
    }
    if (!box.supportsMenu && box.read()?.session.mapGroup === 1) break;
  }
  if (box.supportsMenu && !admitted) throw Error('Missing native title exchange');
  window.setupStage = 'continue';
  // Stop confirming before A reaches the south-facing checkout gate.
  const presses = admitted ? 5 : 10;
  for (let i = 0; i < presses + 8; i++) {
    const key = i < presses ? 'a' : 'b';
    core.buttonPress(key);
    await delay(80);
    core.buttonUnpress(key);
    await delay(110);
  }
  core.setFastForwardMultiplier(1);
  async function lead() {
    const seq = box.send('fieldLead');
    const reply = await until(() => box.take(seq), 'FIELD_LEAD');
    if (reply.status) throw Error('FIELD_LEAD refused ' + reply.status);
    return reply.lead;
  }
  window.setupStage = 'field';
  const first = rentals ? undefined : await lead();
  const replies = [], transitions = [];
  let last;
  const cartridge = adapter(core, { ...box, send(kind, fields) {
    // Exercise recovery with a real temporary party and an unavailable mailbox.
    if (fault && kind === 'legal') return;
    return box.send(kind, fields);
  }, read() {
    const view = box.read();
    const s = view?.session;
    if (s) {
      const row = [s.partyCount, s.exhibition, s.inBattle, s.outcome?.outcome, s.outcome?.remaining, s.plazaActive, s.checkInCount, s.x, s.y];
      if (last !== JSON.stringify(row)) transitions.push(row);
      last = JSON.stringify(row);
    }
    return view;
  }, take(seq) {
    const reply = box.take(seq);
    if (reply) replies.push([reply.id, reply.status, reply.outcome ?? null]);
    return reply;
  } });
  const read = () => {
    const view = box.read();
    if (!view) return;
    const { session: s, appearance: a } = view;
    const free = !s.exhibition && !s.inBattle && !s.staged;
    const arena = !!(s.plazaActive && s.checkInCount);
    return { mode: s.inBattle ? 2 : 1, free, ready: free && arena === !!rentals && s.partyCount === (arena ? 6 : 1),
      trainer, arena, rentals: arena ? rentals : undefined, lead: first, look: a.lookIndex, gender: a.appearanceGender,
      map: s.mapGroup * 256 + s.mapNum, x: s.x, y: s.y, facing: 1,
      place: arena ? 'Battle Plaza' : 'Lobby' };
  };
  await until(() => read()?.ready, 'trainer readiness').catch(error => { throw Error(error.message + ' ' + JSON.stringify(box.read()?.session)); });
  const input = [];
  for (const method of ['buttonPress', 'buttonUnpress']) {
    const button = core[method].bind(core);
    core[method] = key => {
      if (key === 'l') input.push(method);
      return button(key);
    };
  }
  const before = core.getSave().slice(0, 0x20000);
  let restores = 0;
  const restore = core.loadState.bind(core);
  core.loadState = slot => {
    if (slot === 8) {
      restores++;
      if (fault === 'pause') return false;
    }
    return restore(slot);
  };
  window.observe = () => ({ pace: box.pace(), session: box.read()?.session, input });
  window.probe = async (verify = false) => {
    const { session } = await until(() => box.read(), 'session');
    const flash = verify && core.getSave();
    const unchanged = verify && before.every((b, i) => b === flash[i]);
    return { session, input, pace: box.pace(), restores, replies, transitions, unchanged, leadMatches: verify && !rentals
      ? JSON.stringify(first) === JSON.stringify(await lead()) : undefined };
  };
  return { core, cartridge, read };
}
