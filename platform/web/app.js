import { drawFace, loadTrainers } from './scene.js';
import { boot } from './bridge.js';

import { api } from './account.js';
import { cartridgeSave, openProgress } from './progress.js';
import { saveProfile } from './save-check.js';
import { adapter, menuText, encode, npcSlots as slotCount, battleSlots as battleCount, showBytes, verifyHost } from './adapter.js';
import { platformMenu } from './platform.js';
import { signIn, signInScreen, trainerPanel } from './signin.js';
import { cartridgeScreen, chooseCartridge, lastCartridge } from './cartridges.js';
import { fieldState } from './field.js';
import { numbers, pauseQueries, query } from './query.js';
import { WORLD_PROTOCOL } from './protocol.js';
import { CLOSING_LOSES, cableEnd, hostChoices, matchClient, decision } from './battle.js';
let cartridge,
  build,
  capacity = 16,
  account,
  keyed = false,
  titled = false,
  host, box, menu, field, polling = false,
  views = 0, // battles watched: each one pauses this game, so a field query left open gets no reply
  progress,
  menuBusy = false,

  choosing = false,
  stopped = false,
  restoringField = false;
const $ = (id) => document.getElementById(id);
const players = new Map();
const held = new Set();
const game = $('game');
let core,
  read,
  socket,
  me,
  trainer,
  locationState,
  lastSent,
  shown, // the last field state the others were sent
  match,
  watching,
  sharing = false;
let retry = 1000,
  lastFrame,
  invitation, // the one the player has yet to answer
  starting = 0, // hold still until then: an accepted invitation is about to start
  opening, // a match waiting for this game to stand free in the field

  syncBusy = false,
  joined = null,
  inWorld = false,
  offline = false;
const keys = {
  ArrowUp: 'up',
  ArrowDown: 'down',
  ArrowLeft: 'left',
  ArrowRight: 'right',
  KeyZ: 'a',
  KeyX: 'b',
  Enter: 'start',
  ShiftRight: 'select',
  ShiftLeft: 'select',
  KeyA: 'l',
  KeyS: 'r',
};
let toastTimer;
// A notice to keep returns after each passing one, until the page reloads.
let kept = '';
function message(text, keep = false) {
  const toast = $('toast');
  clearTimeout(toastTimer);
  if (keep) kept = text;
  text ||= kept;
  toast.textContent = text;
  toast.hidden = !text;
  if (text !== kept) toastTimer = setTimeout(message, 5000, '');
}
// On the Plaza map the game itself has the challenges, the battles and their results.
let plaza = false;
function setPlaza(on) {
  if (on === plaza) return;
  plaza = on;
  $('stage').classList.toggle('plaza', on);
  roster();
}
const note = (text) => message(plaza ? '' : text);
function showPanel(panel) {
  for (const name of ['world', 'trainer']) {
    const open = panel === name;
    $(name + 'Panel').hidden = !open;
    $(name + 'Button').setAttribute('aria-expanded', String(open));
  }
}
for (const name of ['world', 'trainer']) {
  $(name + 'Button').onclick = () => showPanel($(name + 'Panel').hidden ? name : null);
}
$('trainerPanel').querySelector('.close').onclick = () => {
  showPanel(null);
  $('trainerButton').focus();
};
window.addEventListener('keydown', (event) => {
  if (event.key === 'Escape') {
    showPanel(null);
    if (core) game.focus();
  }
});
// The game keeps the keyboard, except after opening a panel from the keyboard.
$('hud').addEventListener('click', (event) => {
  if (event.target.closest('button') && (event.detail || !event.target.closest('#worldButton, #trainerButton'))) game.focus();
});
// One touch flag: on for a coarse pointer until the Controls button sets it. CSS places the
// controls over the screen in landscape and below it in portrait.
const coarse = matchMedia('(any-pointer: coarse)');
function touchControls(enabled) {
  $('stage').classList.toggle('touch-on', enabled);
  const label = enabled ? 'Hide on-screen controls' : 'Show on-screen controls';
  $('controlsButton').setAttribute('aria-pressed', String(enabled));
  $('controlsButton').setAttribute('aria-label', label);
  $('controlsButton').title = label;
  if (!enabled) release();
}
touchControls(coarse.matches);
coarse.addEventListener('change', () => {
  if (!$('controlsButton').dataset.override) touchControls(coarse.matches);
});
$('controlsButton').onclick = () => {
  $('controlsButton').dataset.override = 'true';
  touchControls(!$('stage').classList.contains('touch-on'));
  game.focus();
};
const send = (data) => {
  if (socket?.readyState !== 1) return false;
  socket.send(JSON.stringify(data));
  return true;
};
// This page's game plays the match: the host's, and in a battle between two players on the court both.
const plays = () => !!(match && (match.host || match.link));
function el(tag, text, cls) {
  const node = document.createElement(tag);
  if (text) node.textContent = text;
  if (cls) node.className = cls;
  return node;
}
function button(text, action) {
  const node = el('button', text);
  node.onclick = () => {
    node.blur();
    action();
  };
  return node;
}
// The game runs a whole Plaza match, from the team preview to the result, and takes every button.
const inPlaza = () => match?.mode === 'arena' && !!match.started && !match.waiting;
function press(key, down) {
  if (watching && key === 'b' && down) return $('stop').click();
  if (
    !core ||
    !$('loading').hidden ||
    (down && (choosing || stopped || opening || starting > Date.now() || (match && !inPlaza() && (!match.host || key !== 'a')) || watching)) ||
    held.has(key) === down
  )
    return;
  // Never let transition input reach the field before a field match has taken control.
  if (down && match && !inPlaza() && cartridge.battleLink &&
      (match.waiting || !match.started || !cartridge.battleLink.session()?.inBattle)) return;
  if (down) {
    held.add(key);
    core.buttonPress(key);
  } else {
    held.delete(key);
    core.buttonUnpress(key);
    progress?.changed();
  }
  document.querySelector('[data-key="' + key + '"]').classList.toggle('pressed', down);
}
function release() {
  for (const key of held) press(key, false);
}
for (const event of ['keydown', 'keyup'])
  window.addEventListener(event, (e) => {
    // A held key always releases, whatever modifier or focus came after it went down.
    if (event === 'keyup' && held.has(keys[e.code])) {
      e.preventDefault();
      return press(keys[e.code], false);
    }
    if (
      !core ||
      choosing ||
      offline ||
      !keys[e.code] ||
      e.metaKey ||
      e.ctrlKey ||
      e.altKey ||
      (e.target.closest('a,button,summary,input') && e.code === 'Enter' && !held.has('start'))
    )
      return;
    e.preventDefault();
    press(keys[e.code], event === 'keydown');
  });
window.addEventListener('blur', release);
for (const node of document.querySelectorAll('[data-key]')) {
  let pressedAt;
  let unpress;
  node.onpointerdown = (event) => {
    event.preventDefault();
    clearTimeout(unpress);
    pressedAt = performance.now();
    node.setPointerCapture(event.pointerId);
    press(node.dataset.key, true);
  };
  node.onlostpointercapture = () => {
    unpress = setTimeout(() => press(node.dataset.key, false), Math.max(0, 50 - (performance.now() - pressedAt)));
  };
  node.oncontextmenu = (e) => e.preventDefault();
}
let soundOn = false;
// An agent console (scripts/mcp.js) opens the page with ?agent=1; agents give way to players.
// With ?agent=auto the game's own trainer AI plays this page's Plaza battles, and no button is pressed.
const agentKind = new URLSearchParams(location.search).get('agent'), agent = ['1', 'auto'].includes(agentKind);
const LOCAL = location.hostname === 'localhost';
const speedControl = $('speed');
const limits = ['', 'Waiting for game', 'Invalid speed', 'Invalid request', 'Shared battle', 'Saving', 'Link active', 'Battle Plaza'];
let previousPace;
function updateSpeed() {
  if (speedControl.disabled) return;
  // Reapply after a reset or checkpoint. A temporary engine limit never
  // replaces the player's selection, and L remains an ordinary game input.
  cartridge.setSpeed(Number(speedControl.value));
  if (!cartridge.battleLink) return;
  const now = performance.now();
  if (previousPace && now - previousPace.time < 500) return;
  const sample = cartridge.pace();
  if (!sample) {
    previousPace = undefined;
    return;
  }
  // The choice waits outside the Plaza, so the button shows what the game does.
  speedControl.textContent = (sample.reason === 7 ? 1 : speedControl.value) + '×';
  const frames = (sample.vblanks - previousPace?.vblanks) >>> 0;
  const steps = (sample.steps - previousPace?.steps) >>> 0;
  const details = [sample.applied + '× applied', limits[sample.reason]];
  if (previousPace && frames && steps <= frames * 8 + 8 && frames < 600)
    details.push((steps / frames).toFixed(2) + '× measured');
  speedControl.title = 'Game speed · ' + details.filter(Boolean).join(' · ');
  previousPace = { ...sample, time: now };
}
speedControl.onclick = () => {
  speedControl.value = speedControl.value === '8' ? '1' : String(speedControl.value * 2);
  speedControl.textContent = speedControl.value + '×';
  previousPace = undefined;
  updateSpeed();
  game.focus();
};
function setIcon(id, label, icon) {
  const node = $(id);
  node.setAttribute('aria-label', label);
  node.title = label;
  node.querySelector('use').setAttribute('href', '#i-' + icon);
}
$('sound').onclick = async () => {
  soundOn = !soundOn;
  if (soundOn) await core.SDL2?.audioContext?.resume();
  core.setVolume(soundOn ? 0.65 : 0);
  setIcon('sound', soundOn ? 'Mute' : 'Unmute', soundOn ? 'volume' : 'muted');
  game.focus();
};
$('full').onclick = async () => {
  try {
    if (document.fullscreenElement) await document.exitFullscreen();
    else await $('stage').requestFullscreen();
  } catch {
    message('Fullscreen unavailable in this browser.');
  }
};
document.addEventListener('fullscreenchange', () => {
  const full = !!document.fullscreenElement;
  setIcon('full', full ? 'Exit fullscreen' : 'Fullscreen', full ? 'shrink' : 'expand');
  game.focus();
});
game.addEventListener('pointerdown', () => {
  if (document.querySelector('.popover:not([hidden])')) showPanel(null);
  // Tapping the title screen presses Start, until the trainer is past the title.
  else if (core && !titled && !choosing && !held.has('start')) {
    press('start', true);
    setTimeout(() => press('start', false), 85);
  }
});
// Background checkpoints stay quiet; a sync the player caused shows its problems.
async function syncSave(force = false, flush = false) {
  if (!menu?.canUpload() || !progress || match || watching || choosing || menuBusy || stopped || (syncBusy && !force)) return false;
  syncBusy = true;
  try {
    await progress.checkpoint(core, read, force, flush);
  } catch (err) {
    if (force || flush) message(err.message);
    if (force) throw err;
  } finally {
    syncBusy = false;
  }
  return true;
}
// The in-game SAVE rewrites flash sectors, each ending in the save counter. Once their sum has
// changed and then held for one look, push the save to the account straight away.
let saveMark, saveSettling = false;
const saveWord = new Uint8Array(4), saveView = new DataView(saveWord.buffer);
function saveCounter() {
  // This runs all the time, so it reads the counters alone. getSave() would copy the whole flash.
  if (!core.FS.analyzePath(core.saveName).exists) return 0;
  const file = core.FS.open(core.saveName, 'r');
  let sum = 0;
  for (let at = 0xffc; core.FS.read(file, saveWord, 0, 4, at) === 4; at += 0x1000) sum = (sum + saveView.getUint32(0, true)) >>> 0;
  core.FS.close(file);
  return sum;
}
function watchSave() {
  if (!progress || stopped || match) return;
  const mark = saveCounter();
  if (mark !== saveMark) {
    saveSettling = saveMark !== undefined;
    saveMark = mark;
  } else if (saveSettling && !syncBusy) {
    void syncSave(false, true).then((ran) => {
      if (ran) saveSettling = false;
    });
  }
}
// Hiding or closing the tab saves at once and uploads with keepalive, so the save outlives the
// page. It runs even while a background checkpoint is busy: the progress queue keeps them in order.
let leaving = null;
function saveOnLeave() {
  release();
  if (!menu?.canUpload() || !progress || choosing || menuBusy || stopped || leaving) return;
  leaving = progress
    .checkpoint(core, read, false, false, true)
    .catch(() => {})
    .finally(() => {
      leaving = null;
    });
}
document.addEventListener('visibilitychange', () => {
  if (document.hidden) saveOnLeave();
});
window.addEventListener('pagehide', saveOnLeave);
window.addEventListener('pagehide', () => { if (CLOSING_LOSES && match?.link) send({ type: 'leave', match: match.id }); });
const canTeleport = (self, p) => !!box?.supportsNpcs && p.mode === 1 && self?.mode === 1 && p.court === self.court && (p.court || p.arena === self.arena);
function iconButton(label, icon, action) {
  const node = button('', action);
  node.className = 'icon';
  node.title = label;
  node.setAttribute('aria-label', label);
  node.innerHTML = '<svg aria-hidden="true"><use href="#i-' + icon + '" /></svg>';
  return node;
}
function roster() {
  // World NPCs have their own places; the count shows the 16 player places.
  const count = Array.from(players.values()).filter((p) => !p.npc).length;
  $('count').hidden = !me;
  $('count').textContent = count + '/' + capacity;
  $('worldButton').setAttribute('aria-label', me ? 'Shared world, ' + count + ' of ' + capacity + ' players' : 'Shared world');
  const self = players.get(me);
  $('friends').replaceChildren();
  for (const p of players.values()) {
    if (p.id === me) continue;
    const row = el('div', '', 'trainer');
    const face = el('canvas', '', 'face');
    face.width = face.height = 16;
    drawFace(face.getContext('2d'), p.graphicsId);
    row.append(face, el('strong', p.name));
    if (!match && !watching) {
      // Being mid-step does not matter here: an accepted invitation waits for both to stand still.
      const invite = (label, icon, mode) => row.append(iconButton(label, icon, () => send({ type: 'invite', id: p.id, mode })));
      if (!p.busy && p.mode === 1 && self?.mode === 1) {
        if (!plaza && ![self, p].some((v) => v.court || v.arena)) {
          invite('Duel', 'battle', 'duel');
          invite('Team up', 'players', 'coop');
        }
      }
      if (p.sharing && !sharing && !plaza) row.append(iconButton('Watch battle', 'watch', () => watchBattle(p)));
      if (canTeleport(self, p))
        row.append(iconButton('Teleport', 'teleport', () => {
          teleport = { id: p.id, until: Date.now() + 2000 };
          showPanel(null);
          game.focus();
        }));
    }
    // An NPC is listed only while there is something to do with it.
    if (!p.npc || row.querySelector('button')) $('friends').append(row);
  }
  // Plaza battles are shared by the World itself.
  $('share').hidden = self?.mode !== 2 || !!watching || !!match;
  $('share').textContent = sharing ? 'Stop sharing' : 'Share CPU battle';
}
// Either trainer of a shared match leads to its stream.
function watchBattle(p) {
  if (match || watching || opening || sharing) return;
  release();
  watching = p.id;
  views++;
  showPanel(null);
  note('Watching ' + p.name + '. Press B to stop.');
  core.pauseGame();
  $('stop').hidden = false;
  send({ type: 'watch', id: p.id });
  roster();
}
function stopViewing(reason = '') {
  if (!watching) return;
  watching = null;
  note(reason);
  $('stream').hidden = $('stop').hidden = true;
  $('stream').removeAttribute('src');
  if (lastFrame) URL.revokeObjectURL(lastFrame);
  lastFrame = null;
  core.resumeGame();
  roster();
}
$('stop').onclick = () => {
  send({ type: 'watch' });
  stopViewing();
};
$('share').onclick = () => {
  sharing = !sharing;
  send({ type: 'share', enabled: sharing, match: match?.id });
  roster();
};
// The game asks, as soon as no menu or script holds the player. Until then, and until the World
// ends the invitation, it waits here.
function showInvite(data) {
  if (match || opening || watching || stopped || offline || locationState?.mode === 2 ||
      !box?.supportsNpcs || (!locationState && !restoringField))
    return send({ type: 'decline', id: data.id, busy: true });
  invitation = { ...data, expires: Date.now() + data.ms };
}
// The trainer who asks is seen on the map with a "!", holds the player and walks up. While the
// game cannot take the call, a line on the page says that somebody waits.
async function callPlayer(current, data) {
  const reply = await query(current, 'fieldCall', { npc: npcNumbers.of(data.id) ?? 0 });
  if (reply?.status === 0) data.called = true;
  else if (reply && !data.called && !data.told && invitation === data) {
    data.told = true;
    note(data.name + (data.mode === 'coop' ? ' wants to team up.' : ' wants to battle.'));
  }
}
function invitationDialog(data) {
  const live = () => invitation === data && Date.now() < data.expires;
  const answer = (type) => () => {
    if (live()) send({ type, id: data.id });
    if (invitation === data) invitation = null;
  };
  message('');
  game.dataset.invite = data.id;
  return { text: data.name + (data.mode === 'coop' ? ' wants to team up.\nJoin the battle?' : ' wants to battle!\nAccept the challenge?'),
    act: answer('accept'), refuse: answer('decline'), live };
}
const inviteResults = {
  accepted: () => '',
  declined: name => name + ' declined.',
  refused: name => name + ' said no.\nTry again in a few minutes.',
  busy: name => name + ' is busy right now.',
  gone: name => name + ' left.',
  expired: name => name + ' did not answer.',
  pending: name => name + ' is answering\nanother trainer.',
  wait: () => 'Wait a moment and ask again.',
  place: () => 'You must both be on the court,\nor both without rentals.',
  moved: name => 'The battle with ' + name + ' could not start. Both trainers must stand in the field with a healthy team.',
};
// The World has started a match. Finish the current step before the game is taken over, and
// keep the messages that follow in order.
function openMatch(data) {
  invitation = null;
  starting = 0;
  release();
  opening = { data, field, events: [], timer: setTimeout(() => {
    opening = null;
    send({ type: 'leave', match: data.id });
    message('Return to the field with a healthy lead.');
  }, 4000) };
}
function closeOpening() {
  clearTimeout(opening?.timer);
  opening = null;
  starting = 0;
}
function peer(payload) {
  send({ type: 'peer', match: match.id, payload });
}
function leaveBattle(reason, outcome, recovered = false) {
  if (!match) return;
  const say = outcome ? note : message; // no battle ended without an outcome: that is a problem
  send({ type: 'leave', match: match.id, outcome });
  closeBattle(recovered);
  if (!stopped) say(reason);
}
function closeBattle(recovered = false) {
  if (!match) return;
  release();
  const saved = match.saved;
  battles.delete(match.id);
  restoringField = true;
  sharing = false;
  $('friends').hidden = false;
  clearTimeout(match.timer);
  match = null;
  $('battle').hidden = $('stream').hidden = true;
  $('choices').replaceChildren();
  $('stream').removeAttribute('src');
  if (lastFrame) URL.revokeObjectURL(lastFrame);
  lastFrame = null;
  lastSent = sentNpcs = sentBattles = sentRecords = '';
  locationState = null;
  // The trainer may stand on a battle spot now: the last field state is from before the battle.
  field = undefined;
  if (saved && !recovered && !core.loadState(8)) {
    stopped = true;
    core.pauseGame();
    socket.close();
    message('Could not restore session. Reload your in-game save.');
    return;
  }
  core.resumeGame();
  game.focus();
  roster();
}
function promptMoves(prompt) {
  const choices = $('choices');
  choices.replaceChildren();
  if (!prompt) return;
  if (!Number.isInteger(prompt.request) || !Array.isArray(prompt.options)) return;
  const typed = prompt.seat !== undefined;
  if (typed && (prompt.match !== match.id || prompt.seat !== (match.host ? 0 : 1))) return;
  for (const o of prompt.options.slice(0, 16)) {
    if (!o || typeof o.label !== 'string' || (!typed && !Number.isInteger(o.slot))) continue;
    choices.append(
      button(o.label.slice(0, 36), () => {
        if (!match) return;
        // The host keeps an untaken move and offers the prompt again if it is refused.
        if (typed) {
          const action = decision(prompt, o);
          if (action.match !== match.id || match.waiting) return;
          if (match.host) {
            const error = match.native.choose(0, action);
            if (error) return message(error);
          } else peer({ action });
        } else if (match.host) match.choices.choose(0, prompt.request, o.slot, read());
        else peer({ choice: o.slot, request: prompt.request });
        choices.replaceChildren();
        if ($('stage').classList.contains('touch-on')) showPanel(null);
        message('Action selected.');
      }),
    );
  }
  if (choices.children.length) {
    showPanel('world');
    message(prompt.kind === 'replacement' ? 'Choose a replacement.' : 'Choose an action.');
  }
}
// `state` is the ready field state that tick accepted. A second read could catch the game mid-update.
function beginBattle(data, state) {
  release();
  match = data;
  core.pauseGame();
  $('battle').hidden = false;
  $('battleName').textContent = data.mode === 'arena' ? 'Battle Plaza' : data.mode === 'coop' ? 'Team battle' : 'Duel';
  $('choices').replaceChildren();
  roster();
  match.timer = setTimeout(() => leaveBattle('The battle could not start.'), 30000);
  if (data.mode === 'arena') return beginPlaza();
  showPanel('world');
  message('Connecting both games…');
  if (!match.host) peer({ lead: state.lead });
}
function quitBattle(reason) {
  // The game has no way to drop a Plaza match halfway: go back to just before it.
  if (!match?.native || match.waiting || match.mode === 'arena') return leaveBattle(reason);
  if (match.quitting) return;
  match.quitting = reason;
  clearTimeout(match.timer);
  match.timer = setTimeout(() => leaveBattle(reason), 10000);
  match.native.stop(reason);
}
$('leave').onclick = () => quitBattle('You left the battle.');
function opponentLook(graphicsId) {
  // The native cartridge indexes its own catalog. Unknown guests use Brendan.
  return Math.max(0, build.trainers.findIndex(t => t.graphicsId === graphicsId));
}
// The game gets the rival's team and runs the team preview and the battle on its own.
function beginPlaza() {
  // Two players each have their own game, and the World carries the link cable between them. An agent's end
  // of the cable is inside this game.
  const rival = players.get(match.rival), name = encode(rival?.name?.slice(0, 9) || 'Trainer');
  match.cabled = !rival?.npc;
  if (!plays() || !cartridge.battleLink || (match.cabled && !box?.supportsCable)) return leaveBattle('This cartridge has no Plaza battles.');
  if (!core.saveState(8)) return leaveBattle('Could not protect your current game.');
  match.saved = true;
  showPanel(null);
  message('');
  startNative({ look: opponentLook(rival?.graphicsId), spot: match.spot, ...(match.cabled ? plugCable() : { mode: agentKind === 'auto' ? 4 : 3 }),
    rival: [...match.team, ...name, ...Array(10 - name.length).fill(0xff), 0, 0] });
  game.focus();
}
// The World's carrier of the cable runs beside the frame tick, which is too slow for it.
function plugCable() {
  const current = match, { id } = match;
  const end = current.cable = cableEnd(data => !current.waiting && send({ type: 'cable', match: id, ...data }),
    Date.now, () => cartridge.battleLink.session()?.seq);
  const pump = setInterval(() => match === current ? end.tick() : clearInterval(pump), 5);
  return { mode: 1, localSide: current.host ? 0 : 1, onCable: reply => end.plug(box.cable(reply)) };
}
function startNative(options) {
  const current = match;
  current.native = matchClient({
    ...options, link: cartridge.battleLink, match: current.id,
    matchId: parseInt(current.id.slice(0, 8), 16) || 1,
    // Scores are for World NPCs. A person never gets them.
    onPrompt: (seat, prompt) => !seat ? promptMoves(prompt) : peer({ prompt: prompt && !players.get(current.rival)?.npc
      ? { ...prompt, options: prompt.options.map(({ score, ...option }) => option) } : prompt }),
    onStart() {
      send({ type: 'native', match: current.id });
      battleStarted();
    },
    onEnd({ error, outcome, reason }) {
      if (current !== match) return;
      // Only FINISH or ABORT can establish native cleanup. A stopped client
      // or an unacknowledged reply needs the pre-battle emulator snapshot.
      leaveBattle(error || reason || cartridge.result(outcome, current), outcome ?? undefined, !error);
    },
  });
  core.resumeGame();
}
function onPeer(data) {
  if (!match || data.match !== match.id || !data.payload || typeof data.payload !== 'object')
    return;
  const m = data.payload;
  if (match.host) {
    if (match.native) {
      if (m.action && !match.waiting) match.native.choose(1, m.action);
      return;
    }
    if (!match.saved && match.mode !== 'arena' && m.lead) {
      if (!core.saveState(8)) return leaveBattle('Could not protect your current game.');
      match.saved = true;
      if (cartridge.battleLink) {
        const rival = players.get(match.rival);
        const name = encode(rival?.name?.replace(/[^A-Za-z0-9 -]/g, '?').slice(0, 7) || 'Trainer');
        const look = opponentLook(rival?.graphicsId);
        return startNative({ field: { mode: match.mode === 'coop' ? 2 : 1, lead: m.lead, name, look } });
      }
      if (!cartridge.start(match.mode, m.lead)) return leaveBattle('The guest is unavailable.');
      match.choices = hostChoices(cartridge, (seat, prompt) => (seat ? peer({ prompt }) : promptMoves(prompt)));
      core.resumeGame();
    } else if (match.saved && Number.isInteger(m.choice)) match.choices.choose(1, m.request, m.choice, read());
  } else {
    if (m.started) {
      match.started = true;
      clearTimeout(match.timer);
      message('Watching the host’s game. Your moves will appear here.');
    }
    if ('prompt' in m) promptMoves(m.prompt);
  }
}
function battleStarted() {
  match.started = true;
  clearTimeout(match.timer);
  if (!match.link) peer({ started: true });
  roster();
  message(match.mode === 'arena' ? '' : 'Press A to advance battle text.');
}
// The game keeps a record of what happens in its Plaza battle. The others act it out on the court.
function sendShow() {
  if (match.spot === undefined || !match.started || !match.host) return;
  const show = cartridge.battleLink.session()?.show;
  if (!show || show[0] === (match.shown ?? 0)) return;
  match.shown = show[0];
  send({ type: 'show', match: match.id, show });
}
function battleTick() {
  if (!plays() || !match.saved) return;
  if (match.waiting || offline) return;
  if (match.native) {
    if (match.mode !== 'arena' && held.has('a') && !cartridge.battleLink.session()?.inBattle) release();
    sendShow();
    return match.native.tick();
  }
  const state = read();
  if (state?.outcome) return leaveBattle(cartridge.result(state.outcome, match), state.outcome);
  if (!state?.battle) return;
  if (!match.started) battleStarted();
  match.choices.tick(state);
  for (const seat of [0, 1]) {
    const prompt = state.prompts[seat];
    const key = 'request' + seat;
    if (match[key] === (prompt?.request ?? 0)) continue;
    match[key] = prompt?.request ?? 0;
    if (seat === 0) promptMoves(prompt);
    else peer({ prompt });
  }
}
// The page takes a world place before the cartridge loads: a full world, or no connection, means
// no play. Resolves once the world says hello.
function place() {
  if (me) return Promise.resolve();
  return new Promise((resolve, reject) => {
    joined = { resolve, reject };
    connect();
  });
}
function leaveWorld() {
  inWorld = false;
  joined = null;
  socket?.close();
}
// No offline play: a trainer who loses the world place waits behind this notice, game paused.
function offlineScreen(text, reload) {
  offline = true;
  release();
  core?.pauseGame();
  $('connected').textContent = text;
  const notice = $('loading');
  notice.replaceChildren(document.createTextNode(text), ...(reload ? [button('Reload', () => location.reload())] : []));
  notice.hidden = false;
}
function online() {
  $('connected').textContent = 'Online';
  if (!offline) return;
  offline = false;
  // Before the cartridge boots, start() still owns the loading notice.
  if (!core) return;
  $('loading').hidden = true;
  if (!match) core.resumeGame();
  game.focus();
}
let receiveWorld;
function connect() {
  if (stopped || socket?.readyState < 2) return;
  $('connected').textContent = 'Connecting…';
  const ws = (socket = new WebSocket(
    (location.protocol === 'https:' ? 'wss://' : 'ws://') + location.host + '/world',
  ));
  socket.onopen = () => send({ type: 'join', resume: match?.resume, name: trainer || 'Trainer', hash: build.hash, code: build.code, protocol: WORLD_PROTOCOL, ...(agent && { agent }) });
  socket.onmessage = ({ data }) => {
    if (socket !== ws) return;
    if (data instanceof Blob) {
      if (!watching && (!match || plays())) return;
      if (lastFrame) URL.revokeObjectURL(lastFrame);
      lastFrame = URL.createObjectURL(new Blob([data], { type: 'image/png' }));
      $('stream').src = lastFrame;
      $('stream').hidden = false;
      return;
    }
    receive(JSON.parse(data));
  };
  function receive(event) {
    if (opening && event.match === opening.data.id) return void opening.events.push(event);
    switch (event.type) {
      case 'hello':
        if (event.protocol !== WORLD_PROTOCOL || event.hash !== build.hash ||
            event.code !== build.code || !Number.isInteger(event.limit)) {
          socket.close(4009, 'World update in progress.');
          return;
        }
        if (match && event.resumed !== match.id) {
          closeBattle();
          if (stopped) return;
        }
        retry = 1000;
        capacity = event.limit;
        me = event.id;
        lastSent = '';
        inWorld = true;
        joined?.resolve();
        joined = null;
        online();
        for (const p of event.players) players.set(p.id, p);
        battles.clear();
        for (const b of event.battles ?? []) battles.set(b.id, b);
        if (match) match.shown = undefined;
        roster();
        break;
      case 'player': {
        const p = event.player;
        const old = players.get(p.id);
        p.graphicsId ??= old?.graphicsId; // no look during a CPU battle: keep the face
        players.set(p.id, p);
        if (
          !old ||
          old.name !== p.name || old.mode !== p.mode || old.map !== p.map || old.graphicsId !== p.graphicsId ||
          old.busy !== p.busy ||
          old.ready !== p.ready ||
          old.arena !== p.arena || old.court !== p.court || old.sharing !== p.sharing
        )
          roster();
        break;
      }
      case 'battle':
        if (event.spot === undefined) battles.delete(event.id);
        else battles.set(event.id, event);
        break;
      case 'left':
        players.delete(event.id);
        roster();
        break;
      case 'invite':
        showInvite(event);
        break;
      case 'invited':
        if (!answered) note('Invited ' + event.name + '. Waiting up to 30 seconds.');
        break;
      case 'starting':
        starting = Date.now() + event.ms;
        release();
        if (answered) answered();
        else note('Starting the battle…');
        break;
      case 'invite_result':
        starting = 0;
        if (!inviteResults[event.result]) break;
        if (answered) answered(inviteResults[event.result](event.name));
        else message(inviteResults[event.result](event.name));
        break;
      case 'invite_end':
        starting = 0;
        if (invitation?.id === event.id) invitation = null;
        if (event.result !== 'accepted' && event.result !== 'declined' && event.result !== 'expired')
          event.result === 'moved' ? message(inviteResults.moved(event.name)) : note(event.name + '’s invitation ended.');
        break;
      case 'stop':
        stopViewing(event.message);
        break;
      case 'match':
        openMatch(event);
        break;
      case 'native':
        if (match && event.match === match.id) match.resume = event.key;
        break;
      case 'connection':
        if (!match || event.match !== match.id) break;
        match.waiting = !!event.until;
        if (match.waiting) {
          release();
          match.native?.pause();
          core.pauseGame();
          promptMoves(null);
          message('Waiting up to 60 seconds for the other trainer to reconnect…');
        } else if (plays()) {
          match.cable?.resend();
          core.resumeGame();
          message('Battle resumed.');
          match.native?.resume();
        } else message('Battle resumed.');
        break;
      case 'cable':
        if (match?.cable && event.match === match.id) match.cable.receive(event);
        break;
      case 'gone':
        if (!match || event.match !== match.id) break;
        if (!match.native) { leaveBattle('The other trainer left the battle.'); break; }
        match.waiting = false;
        match.native.gone();
        match.native.resume();
        core.resumeGame();
        message('');
        break;
      case 'forfeit':
        if (match?.native && event.match === match.id && event.seat === 1) {
          match.waiting = false;
          match.native.absent(1);
          match.native.resume();
          core.resumeGame();
        }
        break;
      case 'peer':
        onPeer(event);
        break;
      case 'end': {
        if (opening) {
          closeOpening();
          message(event.message);
          break;
        }
        if (!match) break;
        const result = event.outcome ? cartridge.result(event.outcome, match) : event.message;
        if (match.native && !match.waiting) {
          quitBattle(result);
          break;
        }
        closeBattle();
        if (!stopped) (event.outcome ? note : message)(result);
        break;
      }
    }
  }
  receiveWorld = receive;
  socket.onclose = (event) => {
    if (ws !== socket) return;
    closeOpening();
    invitation = null;
    release();
    players.clear();
    me = null;
    sharing = false;
    stopViewing();
    if (match?.resume && event.code !== 4009) {
      match.waiting = true;
      match.native?.pause();
      promptMoves(null);
    } else closeBattle();
    roster();
    if (stopped) return;
    if (joined) {
      joined.reject(
        Error(
          event.code === 4004
            ? event.reason + ' Try again in a minute.'
            : event.reason || 'Could not reach the world. Check your connection and try again.',
        ),
      );
      joined = null;
      return;
    }
    if (!inWorld) return;
    if (event.code === 4009) return offlineScreen(event.reason, true);
    // Someone took the place while this trainer was away: retry later, spread out so waiting
    // trainers don't all knock at once.
    if (event.code === 4004) {
      offlineScreen(event.reason + ' Rejoining when a place opens…');
      setTimeout(connect, 30000 + Math.random() * 30000);
      return;
    }
    offlineScreen('Lost the connection to the world. Reconnecting…');
    setTimeout(connect, retry);
    retry = Math.min(15000, retry * 2);
  };
}
// The game itself draws, walks and collides the other trainers. It gets the whole list whenever
// it changes: the nearest ones, if there are more than it can take. A trainer keeps the same
// slot and number for as long as they are in the world.
const npcSlots = Array(slotCount).fill(null), npcNumbers = numbers();
// A game paused behind the offline notice can't answer yet.
pauseQueries(() => offline);
let sentNpcs = '';
// The Plaza battles of others, by match: { id, spot, show }. Their Pokémon stand on the map too.
const battles = new Map(), battleRows = Array(battleCount).fill(null);
let sentBattles = '', sentRecords = '', battleNumber = Math.floor(Math.random() * 255);
async function placeNpcs(current, { map, x, y }) {
  if (!current.supportsNpcs) return;
  const away = (p) => Math.abs(p.x - x) + Math.abs(p.y - y);
  const here = Array.from(players.values()).filter((p) => p.id !== me && p.mode === 1 && p.map === map)
    .sort((a, b) => battles.has(b.match) - battles.has(a.match) || away(a) - away(b)).slice(0, slotCount);
  for (const [i, id] of npcSlots.entries()) if (!here.some((p) => p.id === id)) npcSlots[i] = null;
  npcNumbers.keep(players);
  for (const p of here) {
    if (npcSlots.includes(p.id)) continue;
    npcSlots[npcSlots.indexOf(null)] = p.id;
    npcNumbers.give(p.id);
  }
  const npcs = npcSlots.map((id) => {
    const p = players.get(id);
    return p ? { id: npcNumbers.of(p.id), look: opponentLook(p.graphicsId), x: p.x, y: p.y, facing: p.facing } : null;
  });
  const list = { mapGroup: map >> 8, mapNum: map & 255, npcs };
  const key = JSON.stringify(list);
  if (key === sentNpcs) return;
  const reply = await query(current, 'fieldNpcs', list);
  if (reply?.status === 0 && current === box) sentNpcs = key;
}
// A battle keeps its row and number for as long as it runs, and the game plays what is new in it.
// A restored game still knows the battles of an earlier page, and would take one with the same
// number for the same battle, on its old spot. So the first list it gets is empty.
async function placeBattles(current, { map }) {
  if (!current.supportsShow) return;
  const here = map === build.plaza?.map ? battles : new Map();
  for (const [i, row] of battleRows.entries()) if (row && !here.has(row.match)) battleRows[i] = null;
  for (const match of here.keys())
    if (battleRows.includes(null) && !battleRows.some((row) => row?.match === match))
      battleRows[battleRows.indexOf(null)] = { match, id: (battleNumber++ % 255) + 1 };
  const list = { mapGroup: map >> 8, mapNum: map & 255, battles: battleRows.map((row) => sentBattles && row &&
    { id: row.id, spot: here.get(row.match).spot, show: here.get(row.match).show ?? Array(showBytes).fill(0) }) };
  const key = JSON.stringify(list);
  if (key === sentBattles) return;
  const reply = await query(current, 'fieldBattles', list);
  if (reply?.status === 0 && current === box) sentBattles = key;
}
// The three best streaks among the others, for the board in the Plaza lobby.
async function placeRecords(current) {
  if (!current.supportsNpcs) return;
  const records = Array.from(players.values()).filter((p) => p.id !== me && p.best).sort((a, b) => b.best - a.best).slice(0, 3)
    .map((p) => ({ best: p.best, name: encode(p.name.replace(/[^A-Za-z0-9 -]/g, '').slice(0, 7)) }));
  const key = JSON.stringify(records);
  if (key === (sentRecords || '[]')) return;
  const reply = await query(current, 'fieldRecords', { records });
  if (reply?.status === 0 && current === box) sentRecords = key;
}
// The game picks the open tile beside the trainer. It refuses when no walk leads there on the
// same map, and between maps anywhere but towns, routes and the Plaza lobby.
let teleport;
async function teleportNow(current, state) {
  const p = players.get(teleport.id);
  if (!state.free && Date.now() < teleport.until) return;
  teleport = null;
  if (!p || p.mode !== 1) return;
  const reply = await query(current, 'fieldTeleport', { mapGroup: p.map >> 8, mapNum: p.map & 255, x: p.x, y: p.y });
  if (reply?.status) message(reply.status === 4 ? 'No open path to ' + p.name + '.' : 'You can’t teleport right now.');
}
// Ask for a battle and wait for the answer: nothing if it is on, else what to tell the player.
let answered;
const challenge = (p) => () => new Promise((resolve) => {
  answered = (text) => { answered = null; resolve(text); };
  send({ type: 'invite', id: p.id, mode: p.court ? 'arena' : 'duel' });
});
// What another trainer says when the player presses A on them, and what YES does.
function npcDialog() {
  const number = box.read()?.session.npcTalk;
  if (!number) return invitation ? invitationDialog(invitation) : { text: 'The challenge is over.' };
  const p = Array.from(players.values()).find((v) => npcNumbers.of(v.id) === number);
  if (!p) return { text: 'They seem lost in thought.' };
  if (p.match) {
    const text = p.name + ' is battling\n' + p.rival + '.';
    return p.sharing ? { text: text + ' Watch? B stops.', act: () => watchBattle(p) } : { text };
  }
  if (p.busy || p.mode !== 1) return { text: p.name + ' is busy right now.' };
  const run = p.streak > 1 ? p.streak + ' wins in a row.' : '';
  return { text: (p.npc ? 'I’m ' : 'It’s ') + p.name + (run ? ': ' + run : '.') + (p.npc ? '\nHow about a battle?' : '\nChallenge them to a battle?'),
    challenge: challenge(p) };
}
// A rebuilt local ROM cannot open a checkpoint of the one before, only the game's own save. So on
// localhost every field snapshot also carries a save file, built from the game's memory.
let ownSave = null, ownSaveAt = 0;
async function saveLocally(current, state) {
  if (!LOCAL || agent || build.hostProbe || !state.free || restoringField || !progress || Date.now() - ownSaveAt < 10000) return;
  ownSaveAt = Date.now();
  const reply = await query(current, 'fieldSave');
  if (reply?.status === 0 && current === box) ownSave = cartridgeSave(core.getSave(), current.saveParts(reply), saveProfile(build));
}
async function pollField() {
  const current = box, viewed = views;
  polling = true;
  try {
    const state = await fieldState(current);
    if (current === box && !match) field = state;
    if (current === box && !match && state?.mode === 1) {
      // The other trainers stand on the main cartridge's maps, which another one numbers for itself.
      if (build.plaza) {
        await placeBattles(current, state);
        await placeNpcs(current, state);
        await placeRecords(current);
      }
      if (teleport) await teleportNow(current, state);
      else if (invitation && !restoringField && Date.now() < invitation.expires) await callPlayer(current, invitation);
      else await saveLocally(current, state);
    }
  } catch (error) {
    if (current.live() && !current.resetReady() && !match && views === viewed) fail(error);
  } finally {
    polling = false;
  }
}

function tick() {
  if (stopped || offline || !cartridge) return;
  if (box) {
    if (choosing || menuBusy || !box.live()) return;
    if (box.resetReady()) {
      if (!polling) void resetMenu().catch(fail);
      return;
    }
    const exchange = box.exchange();
    if (exchange?.state === 1 && !match) {
      if (!polling) void handleMenu().catch(fail);
      return;
    }
  }
  if (!watching && (!match || (plays() && !match.waiting))) updateSpeed();
  if (match) return battleTick();
  if (watching || (box && !progress)) return;
  const state = read();
  // A match takes over the game's command slot: let the open field query finish and ask no more.
  const standing = opening && state?.ready && state !== opening.field;
  if (box && !polling && !standing) void pollField();
  if (!state) return;
  if (state.mode === 1 && state.free && !state.battle) restoringField = false;
  // The world shows the in-game name from the first field state (or a switched trainer's).
  if (state.mode === 1 && (state.trainer || 'Trainer') !== trainer) {
    trainer = state.trainer || 'Trainer';
    $('worldButton').hidden = false;
    send({ type: 'name', name: trainer });
  }
  if (!me) return;
  if (state.mode === 2 && invitation) {
    send({ type: 'decline', id: invitation.id, busy: true });
    invitation = null;
  }
  if (state.mode !== 2 && sharing) {
    sharing = false;
    roster();
  }
  locationState = state;
  if (opening) {
    // Only a field state read after the World started the match counts.
    if (!standing || polling) return;
    const { data, events } = opening;
    closeOpening();
    beginBattle(data, state);
    for (const event of events) receiveWorld(event);
    return;
  }
  // A bag, party or shop screen hides the field, not the trainer: the others keep seeing them
  // where they stand, and nothing can start until the screen closes.
  const session = state.mode === 0 && shown && box?.read()?.session;
  const inMenu = session && session.mapGroup * 256 + session.mapNum === shown.map &&
    session.x === shown.x && session.y === shown.y;
  const { lead, look, trainer: name, ...publicState } = inMenu ? { ...shown, free: false, ready: false } : state;
  shown = inMenu ? shown : state.mode === 1 ? state : null;
  if (shown) setPlaza(shown.map === build.plaza?.map);
  if (state.mode === 1 && publicState.graphicsId === undefined) publicState.graphicsId = build.trainers[look]?.graphicsId;
  const encoded = JSON.stringify(publicState);
  if (me && encoded !== lastSent) {
    send({ type: 'state', ...publicState });
    lastSent = encoded;
  }
}

// The page signs in and takes a World place before the cartridge boots, then mounts this
// trainer's save so the first boot is already the right one (ADR-001).
async function prepareTrainer(choice) {
  const options = { build, account: choice.account, ownSave: () => ownSave, request: api, report: message,
    canCapture: () => !match && !restoringField && !stopped && !offline && !menuBusy && !choosing };
  try {
    return await openProgress(options);
  } catch (error) {
    if (error.code !== 'OLD_CHECKPOINT' ||
        !confirm('This checkpoint needs the previous cartridge. Start a new game? Your next save will replace this trainer’s progress.')) throw error;
    return openProgress({ ...options, fresh: true });
  }
}

function loadingStep(text) {
  $('loading').replaceChildren(el('i'), document.createTextNode(text));
  $('loading').hidden = false;
}

// A full World (16 trainers) or no connection means no play: wait here until a place opens.
async function joinWorld() {
  for (;;) {
    loadingStep('Joining the shared world…');
    try {
      return await place();
    } catch (error) {
      await new Promise(resolve => {
        $('loading').replaceChildren(document.createTextNode(error.message), button('Try again', resolve));
      });
    }
  }
}

async function bindHost(same) {
  ownSave = null;
  const end = Date.now() + 15000;
  let current;
  while (!(current = same ? same.live() && same.rebind() : host.locate(core.worldMemory(), true))) {
    if (Date.now() > end) throw Error('The native interface did not start.');
    await new Promise(resolve => setTimeout(resolve, 25));
  }
  current.enable();
  while (!current.idle()) {
    if (Date.now() > end) throw Error('The native interface did not answer.');
    await new Promise(resolve => setTimeout(resolve, 25));
  }
  box = current;
  cartridge = adapter(core, box);
  field = shown = undefined;
  sentNpcs = sentBattles = sentRecords = '';
  read = () => field;
  menu = platformMenu({
    box, encode: menuText, active: () => box === current && !stopped,
    npc: npcDialog,
    online: () => !!me && !offline, admit: place, release,
    loaded: () => account,
    stop: () => fail(Error('Your trainer changed in another tab. Reload to continue.')),
  });
  await menu.offer();
}

function clearField() {
  field = locationState = invitation = teleport = shown = null;
  setPlaza(false);
  lastSent = trainer = '';
  previousPace = saveMark = undefined;
  saveSettling = false;
  $('worldButton').hidden = true;
  showPanel(null);
  send({ type: 'state', mode: 0 });
}

// A soft reset returns to the title, which runs TITLE again for the same trainer. The game resets
// again for as long as it sees the buttons down, so one more reset can land after they are released
// here and wipe the new offer. Offer again to the game that comes back.
async function resetMenu() {
  const end = Date.now() + 15000;
  choosing = true;
  titled = false;
  release();
  clearField();
  try {
    for (;;) {
      try {
        return await bindHost(box);
      } catch (error) {
        if (Date.now() > end || (box.live() && !box.resetReady())) throw error;
      }
    }
  } finally {
    choosing = false;
  }
}

async function handleMenu() {
  menuBusy = true;
  let act;
  try {
    const result = await menu.run();
    act = result?.act;
    if (result?.account) titled = true;
    else if (result?.failed && !stopped) message('Could not reach the world. Press Start to try again.');
  } finally {
    menuBusy = false;
    delete game.dataset.invite;
  }
  if (!stopped && !offline) act?.();
}

function fail(err) {
  stopped = true;
  core?.pauseGame();
  // Only a reload plays on from here, so the place in the world is free for someone else.
  leaveWorld();
  showLoadError(err);
}

function showLoadError(error) {
  const load = $('loading');
  load.replaceChildren(document.createTextNode(error.message), button('Reload', () => location.reload()));
  load.hidden = false;
}

async function openTrainer() {
  const choice = await signIn({ ui: signInScreen($('signin')), agent });
  account = choice.account;
  keyed = !!choice.keyed;
  // The World and the save both follow the cartridge, so it is chosen before either.
  build = await chooseCartridge({ build, ui: cartridgeScreen($('cartridges')), agent, storage: lastCartridge });
  await joinWorld();
  loadingStep('Loading your trainer…');
  progress = await prepareTrainer(choice);
  core = await boot(game, { ...build, id: build.id + '-' + crypto.randomUUID() }, (c) => progress.prepare(c),
    async (rom) => (host = await verifyHost(build.manifest, rom, build.revision)).romSha256);
  await bindHost();
  // A field checkpoint resumes past the title; the cartridge restarts its interface after it.
  if (await progress.restore(core, () => box.live())) {
    titled = true;
    await bindHost(box);
  }
  trainerPanel({
    root: $('trainerPanel'),
    current: () => ({ account, get keyed() { return keyed; }, set keyed(value) { keyed = value; } }),
    save: async () => {
      if (!menu?.canUpload()) throw Error('Wait until you’re back in the shared world, then try again.');
      await progress.checkpoint(core, read, false, true);
    },
    leave: () => {
      stopped = true;
      core.pauseGame();
      leaveWorld();
    },
    notify: message,
  });
  $('trainerButton').hidden = false;
  if (!keyed) message('Protect this trainer with a passkey from Your trainer.');
}

async function start() {
  try {
    const response = await fetch('/build.json', { cache: 'no-store' });
    if (!response.ok) throw Error('The cartridge build is unavailable.');
    build = await response.json();
    if (build.protocol !== WORLD_PROTOCOL) throw Error('Reload to get the current World protocol.');
    // A unique ROM filename reserves private checkpoint slots for this tab.
    void loadTrainers(build.trainers).then(roster).catch(error => console.error('Could not load trainer sprites.', error));
    if (build.hostProbe && location.hostname === 'localhost') {
      // The isolated match test supplies fresh, synthetic trainers. No account
      // or production cartridge ever loads this local-only bootstrap.
      await place();
      const { openTrainer: openProbe } = await import('./match-probe.js');
      ({ core, cartridge, read } = await openProbe(game, build, boot, adapter));
    } else await openTrainer();
    // A World place lost while the cartridge loaded keeps it paused behind the notice.
    if (offline) core.pauseGame();
    else $('loading').hidden = true;
    $('sound').disabled = false;
    speedControl.disabled = !cartridge.supportsPacing;
    if (speedControl.disabled) speedControl.title = 'This cartridge runs at 1×';
    if (document.activeElement === document.body) game.focus();
    setInterval(tick, 80);
    setInterval(() => syncSave(), 15000);
    setInterval(watchSave, 750);
    setupVideo();
  } catch (err) {
    fail(err);
    // Another tab can open this trainer without closing this one.
    await progress?.release();
  }
}
void start();

function setupVideo() {
  const broadcast = document.createElement('canvas');
  broadcast.width = 240;
  broadcast.height = 160;
  const capture = broadcast.getContext('2d');
  capture.imageSmoothingEnabled = false;
  let pending = false;
  setInterval(() => {
    const active = match?.host && !match.cabled && match.started && !match.waiting ? match.id : null;
    if (
      pending ||
      (!active && (!sharing || locationState?.mode !== 2)) ||
      socket?.readyState !== 1 ||
      socket.bufferedAmount > 96000
    )
      return;
    capture.drawImage(game, 0, 0, 240, 160);
    pending = true;
    broadcast.toBlob(
      (blob) => {
        pending = false;
        if (
          blob &&
          socket.readyState === 1 &&
          (active ? active === match?.id : sharing && read()?.mode === 2)
        )
          socket.send(blob);
      },
      // Lossless: JPEG smears pixel art.
      'image/png',
    );
  }, 100);
}
