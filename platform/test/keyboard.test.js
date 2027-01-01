import { test, before, after, afterEach } from 'node:test';
import assert from 'node:assert/strict';
import { chromium } from 'playwright-core';
import { setSpeed } from '../npc/page.js';
// npm test (scripts/local.js) sets WG_ORIGIN to its own server; run alone, it defaults to 8787.
const origin = process.env.WG_ORIGIN || 'http://localhost:8787';

let browser, page;
before(async () => {
  browser = await chromium.launch({ channel: 'chrome', headless: true, args: ['--mute-audio'] });
  page = await (await browser.newContext({ hasTouch: true })).newPage();
  // An agent console skips the sign-in screen.
  await page.goto(origin + '/?agent=1');
  // The title screen: the cartridge is running and the keyboard drives it.
  await page.waitForSelector('#loading', { state: 'hidden', timeout: 60000 });
  await page.focus('#game');
});
after(() => browser?.close());
// Each test starts with no keys down, even when the one before it failed midway.
afterEach(async () => {
  for (const key of ['Control', 'KeyA']) await page.keyboard.up(key);
});

// Physical A is GBA L; the on-screen L button shows whether the game holds it.
const holdsL = () => page.$eval('[data-key="l"]', (node) => node.classList.contains('pressed'));

test('a held key releases even when a modifier came down after it', async () => {
  await page.keyboard.down('KeyA');
  assert.equal(await holdsL(), true);
  await page.keyboard.down('Control');
  await page.keyboard.up('KeyA');
  assert.equal(await holdsL(), false);
  await page.keyboard.up('Control');
  assert.equal(await holdsL(), false);
});

test('L still presses and releases, and a modified press stays a browser shortcut', async () => {
  await page.keyboard.down('KeyA');
  assert.equal(await holdsL(), true);
  await page.keyboard.up('KeyA');
  assert.equal(await holdsL(), false);
  await page.keyboard.down('Control');
  await page.keyboard.down('KeyA');
  assert.equal(await holdsL(), false);
  await page.keyboard.up('KeyA');
  await page.keyboard.up('Control');
  assert.equal(await holdsL(), false);
});

test('the delivered trainer sheets give a face by graphics ID in any menu order', async () => {
  const ids = await page.evaluate(async () => {
    const { trainers } = await (await fetch('/build.json')).json();
    const { loadTrainers, drawFace } = await import('/scene.js');
    await loadTrainers(trainers.reverse());
    const canvas = document.createElement('canvas');
    canvas.width = 16;
    canvas.height = 16;
    const ctx = canvas.getContext('2d', { willReadFrequently: true });
    return trainers.filter(({ graphicsId }) => {
      ctx.clearRect(0, 0, 16, 16);
      drawFace(ctx, graphicsId);
      const pixels = ctx.getImageData(0, 0, 16, 16).data;
      return pixels.some((v, i) => i % 4 === 3 && v);
    }).map(t => t.graphicsId);
  });
  assert.deepEqual(ids.sort((a,b) => a-b), [0,89,134,135,230,231,235,236]);
});

test('switching speed, losing focus and tapping L always release the game button', async () => {
  const controls = page.locator('#controlsButton');
  const enabled = await controls.getAttribute('aria-pressed') === 'true';
  if (!enabled) await controls.click();
  const speed = page.locator('#speed');
  const previous = await speed.getAttribute('value');
  const l = page.locator('[data-key="l"]');
  try {
    await page.focus('#game');
    await page.keyboard.down('KeyA');
    await speed.focus();
    await page.keyboard.up('KeyA');
    assert.equal(await holdsL(), false);
    await setSpeed(page, 4);
    await page.keyboard.down('KeyA');
    assert.equal(await holdsL(), true);
    await page.evaluate(() => window.dispatchEvent(new Event('blur')));
    assert.equal(await holdsL(), false);
    await page.keyboard.up('KeyA');
    await l.tap();
    await page.locator('[data-key="l"].pressed').waitFor({ state: 'hidden' });
    assert.equal(await speed.getAttribute('value'), '4');
    await page.locator('#sound').click();
    assert.equal(await page.locator('#sound').getAttribute('aria-label'), 'Mute');
    await page.locator('#sound').click();
    assert.equal(await page.locator('#sound').getAttribute('aria-label'), 'Unmute');
  } finally {
    await setSpeed(page, previous);
    if (!enabled) await controls.click();
  }
});
