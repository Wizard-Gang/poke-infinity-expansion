// Browser consoles: each slot is the real web client in headless Chrome, with its own Chrome
// profile under .agents/<slot>/ and so its own cookie account. Commands only press buttons and
// click the page as a player would; the ROM runs the game and the Worker sees an ordinary
// player that joined with ?agent=1 (or auto: the game's own AI plays its Plaza battles). State comes from the page's own world socket frames
// (npc/view.js) and its DOM, never from a separate API. Node only.
import { mkdirSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
import { chromium } from 'playwright-core';
import { buttons as buttonNames, chord, command, slotPattern } from './commands.js';
import { pack } from '../web/save-check.js';
import { answerInvite, setSpeed } from './page.js';
import { trainerSave } from '../scripts/trainers.js';
import { battleName, closed, createView, received, sent, summary } from './view.js';

const root = fileURLToPath(new URL('../.agents/', import.meta.url));
export const DEFAULT_ORIGIN = 'http://localhost:8787';
// The same keyboard map as web/app.js.
const keys = {
  up: 'ArrowUp',
  down: 'ArrowDown',
  left: 'ArrowLeft',
  right: 'ArrowRight',
  a: 'KeyZ',
  b: 'KeyX',
  start: 'Enter',
  select: 'ShiftRight',
  l: 'KeyA',
  r: 'KeyS',
};
const consoles = new Map();
const sleep = (ms) => new Promise((resolve) => setTimeout(resolve, ms));
const parse = (text) => {
  try {
    return JSON.parse(text);
  } catch {
    return null;
  }
};

// Mirror the world messages the page sends and receives.
function mirror(c, ws) {
  ws.on('framereceived', ({ payload }) => {
    if (typeof payload !== 'string') return void c.frames++;
    received(c.view, parse(payload));
  });
  ws.on('framesent', ({ payload }) => {
    if (typeof payload === 'string') sent(c.view, parse(payload));
  });
  ws.on('close', () => closed(c.view));
}

async function open(slot, origin, profile) {
  const existing = consoles.get(slot);
  if (existing) {
    if (existing.origin !== origin) throw Error('Slot ' + slot + ' is open on ' + existing.origin + '. Close it first.');
    return existing;
  }
  // A profile with a synthetic save starts from it every time, in a temporary Chrome profile.
  if (profile?.save && new URL(origin).hostname !== 'localhost') throw Error('Synthetic trainers play on localhost only.');
  if (!profile?.save) mkdirSync(root + slot, { recursive: true });
  const context = await chromium.launchPersistentContext(profile?.save ? '' : root + slot, {
    channel: 'chrome',
    headless: true,
    // #screen fills the width: a 480 × 320 picture, like a 2× Game Boy Advance.
    viewport: { width: 480, height: 640 },
    args: ['--mute-audio', '--autoplay-policy=no-user-gesture-required'],
  });
  const c = { slot, origin, profile, context, view: createView(), toasts: [], notes: [], frames: 0 };
  try {
    await context.exposeBinding('__wgToast', (_, text) => {
      c.toasts.push(new Date().toISOString().slice(11, 19) + ' ' + text);
      c.toasts.splice(0, c.toasts.length - 12);
    });
    await context.addInitScript(() =>
      addEventListener('DOMContentLoaded', () => {
        const toast = document.getElementById('toast');
        if (toast)
          new MutationObserver(() => toast.textContent && window.__wgToast(toast.textContent)).observe(toast, {
            childList: true,
            characterData: true,
            subtree: true,
          });
      }),
    );
    // Keeps the page's world socket, for the messages that need no screen (say, below).
    await context.addInitScript(() => {
      window.WebSocket = class extends WebSocket {
        constructor(...args) {
          super(...args);
          window.__wgSocket = this;
        }
      };
    });
    c.page = context.pages()[0] || (await context.newPage());
    c.page.on('websocket', (ws) => new URL(ws.url()).pathname === '/world' && mirror(c, ws));
    c.page.on('pageerror', (err) => c.notes.push('Page error: ' + err.message));
    // A confirm() (an old checkpoint offering a new game) is declined, as Cancel would be.
    c.page.on('dialog', (dialog) => {
      c.notes.push('Declined dialog: ' + dialog.message());
      void dialog.dismiss();
    });
    await c.page.goto(origin + '/?agent=' + (profile?.ai?.battle === 'game' ? 'auto' : '1'));
    await c.page.waitForSelector('#loading', { state: 'hidden', timeout: 120000 });
    if (profile?.save) await mountTrainer(c, profile.save);
    if (profile?.speed) await setSpeed(c.page, profile.speed);
  } catch (err) {
    await context.close().catch(() => {});
    throw err;
  }
  consoles.set(slot, c);
  return c;
}

// Gives a new local account one of the synthetic trainers the tests use, then opens the page again.
async function mountTrainer({ page, origin }, n) {
  const url = origin + '/api/v1/', headers = { Origin: origin, 'X-Game': 'wizardgang-v1', 'X-Profile': 'local' };
  const build = await (await page.request.get(origin + '/build.json')).json();
  const { account } = await (await page.request.get(url + 'session', { headers })).json();
  const flash = await trainerSave(n);
  const saved = await page.request.put(url + 'slots/' + build.saveId, {
    data: Buffer.from(await pack(build, 'Lobby', flash, new Uint8Array()).arrayBuffer()),
    headers: { ...headers, 'X-Profile': account, 'X-Revision': '0', 'Content-Type': 'application/octet-stream' },
  });
  if (!saved.ok()) throw Error('Could not store the synthetic trainer: ' + saved.status());
  await page.reload();
  await page.waitForSelector('#loading', { state: 'hidden', timeout: 120000 });
}

function get(slot) {
  const c = consoles.get(slot);
  if (!c) throw Error('Slot ' + slot + ' is not open. Call open first.');
  return c;
}

// Which of the game's own screens a hosted Plaza match shows, from a few areas of the picture:
// message, action (Fight, Bag, ...), move, yesno, party, menu (over the party), summary or null.
function readScene() {
  const canvas = document.createElement('canvas');
  canvas.width = 240;
  canvas.height = 160;
  const ctx = canvas.getContext('2d', { willReadFrequently: true });
  ctx.drawImage(document.getElementById('game'), 0, 0, 240, 160);
  const share = (x, y, w, h, is) => {
    const { data } = ctx.getImageData(x, y, w, h);
    let n = 0;
    for (let i = 0; i < data.length; i += 4) n += is(data[i], data[i + 1], data[i + 2]);
    return n / (w * h);
  };
  const white = (r, g, b) => r > 225 && g > 225 && b > 225;
  const olive = (r, g, b) => g > b + 40 && r > b + 40 && Math.abs(r - g) < 40;
  const teal = (r, g, b) => g > r + 25 && b > r + 25 && Math.abs(g - b) < 40;
  const purple = (r, g, b) => r > g + 40 && b > g + 40;
  const left = [12, 120, 100, 32], right = [170, 122, 56, 28];
  if (share(2, 80, 8, 30, olive) > 0.6) return share(...right, white) > 0.5 ? 'menu' : 'party';
  if (share(100, 1, 60, 10, purple) > 0.4) return 'summary';
  if (share(...left, teal) > 0.5)
    return share(...right, white) > 0.5 ? 'action' : share(200, 86, 30, 22, white) > 0.5 && share(188, 80, 4, 30, white) < 0.5 ? 'yesno' : 'message';
  return share(...left, white) > 0.5 && share(...right, white) > 0.5 ? 'move' : null;
}

async function snapshot(c) {
  const dom = await c.page.evaluate(() => {
    const $ = (id) => document.getElementById(id);
    const shown = (id) => !!$(id) && !$(id).hidden;
    return {
      notice: shown('loading') ? $('loading').textContent.trim() : null,
      connection: $('connected').textContent,
      battle: shown('battle')
        ? {
            name: $('battleName').textContent,
            choices: Array.from($('choices').querySelectorAll('button'), (b) => b.textContent),
          }
        : null,
      hostFrames: shown('stream'),
      watching: shown('stop'),
      share: shown('share') ? $('share').textContent : null,
      speed: Number($('speed').value),
    };
  });
  const v = c.view;
  const scene = v.match?.host && v.match.mode === 'arena' ? await c.page.evaluate(readScene) : undefined;
  return {
    console: 'browser',
    slot: c.slot,
    origin: c.origin,
    ...(c.profile && { profile: c.profile.file }),
    notice: dom.notice,
    connection: dom.connection,
    ...summary(v),
    invite: v.invite ? { id: v.invite.id, name: v.invite.name, mode: v.invite.mode } : null,
    battle: v.match && {
      ...v.match,
      name: dom.battle?.name || battleName(v.match.mode),
      choices: (dom.battle?.choices ?? []).map((label, option) => ({ option, label })),
      hostFrames: dom.hostFrames,
      ...(scene !== undefined && { scene }),
    },
    watching: dom.watching,
    share: dom.share,
    speed: dom.speed,
    toasts: c.toasts.slice(-6),
    notes: c.notes.splice(0),
  };
}

async function openPanel(c) {
  if (await c.page.locator('#worldPanel').isHidden()) {
    if (await c.page.locator('#worldButton').isHidden()) throw Error('The shared world opens once the trainer is in the field.');
    await c.page.click('#worldButton');
  }
}

// Roster rows follow the page's player order, which the mirror sees in the same frames.
async function row(c, id) {
  const others = Array.from(c.view.players.values()).filter((p) => p.id !== c.view.me);
  const index = others.findIndex((p) => p.id === id);
  if (index < 0) throw Error('No player with that id is in the world.');
  await openPanel(c);
  const node = c.page.locator('#friends .trainer').nth(index);
  if ((await node.locator('strong').textContent({ timeout: 2000 })) !== others[index].name)
    throw Error('The roster changed. Read state and try again.');
  return node;
}

async function click(locator, missing) {
  if (!(await locator.count()) || !(await locator.first().isVisible())) throw Error(missing);
  await locator.first().click({ timeout: 3000 });
}

async function press(c, combos, hold) {
  const active = await c.page.evaluate(() => document.activeElement?.id);
  if (active !== 'game') await c.page.focus('#game');
  // "a+b+start+select" presses the buttons together (a soft reset).
  for (const combo of combos) {
    const held = combo.split('+').map((b) => keys[b]);
    for (const key of held) await c.page.keyboard.down(key);
    await sleep(hold);
    for (const key of held.reverse()) await c.page.keyboard.up(key);
    await sleep(60);
  }
}

// Invitations are plain World messages, sent as the page would send them. They do not
// depend on which screen, the game's or the page's, offers them to a player.
async function say(c, msg) {
  const open = await c.page.evaluate((text) => {
    if (window.__wgSocket?.readyState !== 1) return false;
    window.__wgSocket.send(text);
    return true;
  }, JSON.stringify(msg));
  if (!open) throw Error('The world is not connected.');
}

export async function close(slot) {
  const c = get(slot);
  consoles.delete(slot);
  // Leaving the page runs the client's own autosave on pagehide.
  await c.page.goto('about:blank').catch(() => {});
  await sleep(1500);
  await c.context.close();
}

export const closeAll = () => Promise.allSettled(Array.from(consoles.keys(), close));

// Run one command (npc/commands.js) on a slot. args.slot picks the console ('agent-a' by default).
// profile, when given, is a loaded profile (npc/profiles.js) for open.
export async function call(name, args = {}, profile) {
  command(name, 'browser');
  const s = args.slot ?? profile?.slot ?? 'agent-a';
  if (!new RegExp(slotPattern).test(s)) throw Error('Invalid slot.');
  if (name === 'open') {
    const origin = new URL(args.origin ?? profile?.origin ?? DEFAULT_ORIGIN).origin;
    const state = await snapshot(await open(s, origin, profile));
    return profile ? { ...state, purpose: profile.purpose } : state;
  }
  if (name === 'close') {
    await close(s);
    return { closed: s };
  }
  const c = get(s);
  const page = c.page;
  if (name === 'screen') return { image: (await page.locator('#screen').screenshot()).toString('base64') };
  if (name === 'press') {
    if (!Array.isArray(args.buttons) || !args.buttons.length || args.buttons.some((b) => !new RegExp(chord).test(b)))
      throw Error('Unknown button. Use ' + buttonNames.join(', ') + ', or a chord such as a+b.');
    await press(c, args.buttons.slice(0, 40), Math.min(3000, Math.max(30, args.hold_ms ?? 100)));
  } else if (name === 'set_speed') {
    if (![1, 2, 4, 8].includes(args.speed)) throw Error('Speed is 1, 2, 4 or 8.');
    await setSpeed(page, args.speed);
    await page.focus('#game');
  } else if (name === 'invite') {
    if (!['duel', 'coop', 'arena'].includes(args.mode)) throw Error('Mode is duel, coop or arena.');
    if (!c.view.players.has(args.player)) throw Error('No player with that id is in the world.');
    if (c.view.match) throw Error('Not while in a shared battle.');
    await say(c, { type: 'invite', id: args.player, mode: args.mode });
  } else if (name === 'accept' || name === 'decline') {
    if (!c.view.invite) throw Error('No invite is open.');
    await answerInvite(page, name === 'accept');
  } else if (name === 'choose_move') {
    await openPanel(c);
    await click(page.locator('#choices button').nth(args.option), 'That move is not on offer now.');
  } else if (name === 'leave_battle') {
    if (!c.view.match) throw Error('Not in a shared battle.');
    await page.evaluate(() => document.getElementById('leave').click()); // out of sight in the Plaza
  } else if (name === 'watch') {
    await click((await row(c, args.player)).getByRole('button', { name: 'Watch battle', exact: true }), 'That player is not sharing a battle you can watch. In the Plaza, press A on them instead.');
  } else if (name === 'stop_watching') {
    if (await page.evaluate(() => document.getElementById('stop').hidden)) throw Error('Not watching.');
    await press(c, ['b'], 100);
  } else if (name === 'share') {
    await openPanel(c);
    const button = page.locator('#share');
    if (!(await button.isVisible())) throw Error('Sharing works only during your own CPU battle.');
    if ((await button.textContent()) === (args.on ? 'Share CPU battle' : 'Stop sharing')) await button.click();
  }
  if (name !== 'state') await sleep(250);
  return snapshot(c);
}

// A console bound to one slot, for npc/drive.js.
export const consoleFor = (slot) => ({ call: (name, args = {}) => call(name, { ...args, slot }) });
