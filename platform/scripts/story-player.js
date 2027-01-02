// One disposable trainer in the real client, for the checks that play a cartridge from its first boot.
import assert from 'node:assert/strict';

const DIRS = ['ArrowLeft', 'ArrowDown', 'ArrowRight', 'ArrowUp'];
// With `shots`, shot() writes a screenshot to that directory.
export async function device(browser, name, { passkeys = true, shots } = {}) {
  const context = await browser.newContext(), page = await context.newPage();
  const d = { name, context, page, state: null, world: 0, others: new Map(), roms: [], errors: [], saves: [] };
  page.on('pageerror', e => d.errors.push(e.message));
  page.on('websocket', ws => {
    d.world++;
    ws.on('framesent', ({ payload }) => {
      const event = typeof payload === 'string' && JSON.parse(payload);
      if (event?.type === 'state') d.state = event;
    });
    ws.on('framereceived', ({ payload }) => {
      const event = typeof payload === 'string' && JSON.parse(payload);
      if (event?.type === 'hello') d.others = new Map(event.players.map(p => [p.id, p]));
      if (event?.type === 'player') d.others.set(event.player.id, event.player);
      if (event?.type === 'left') d.others.delete(event.id);
    });
  });
  page.on('request', r => {
    const path = new URL(r.url()).pathname;
    if (path.endsWith('.gz')) d.roms.push(path);
  });
  page.on('response', r => {
    if (r.request().method() === 'PUT' && r.url().includes('/slots/')) d.saves.push(r.status());
  });
  if (passkeys) {
    const cdp = await context.newCDPSession(page);
    await cdp.send('WebAuthn.enable');
    await cdp.send('WebAuthn.addVirtualAuthenticator', { options: {
      protocol: 'ctap2', transport: 'internal', hasResidentKey: true,
      hasUserVerification: true, isUserVerified: true, automaticPresenceSimulation: true,
    } });
  }
  d.shot = label => shots && page.screenshot({ path: shots + '/' + name + '-' + label + '.png' });
  d.press = async (key, wait = 200) => {
    await page.keyboard.press(key, { delay: 80 });
    await page.waitForTimeout(wait);
  };
  // The page hides its notice once the game plays, and shows one when the game stops.
  d.check = async () => {
    assert.deepEqual(d.errors, []);
    assert(await page.locator('#loading').isHidden(), 'the game stopped: ' + await page.locator('#loading').textContent());
  };
  d.loaded = () => page.locator('#loading').waitFor({ state: 'hidden', timeout: 120000 });
  d.until = async (test, label, act = () => page.waitForTimeout(250), tries = 120) => {
    for (let i = 0; i < tries; i++) {
      if (await test()) return;
      await d.check();
      await act(i);
    }
    await d.shot('failed');
    throw Error(name + ': ' + label + ' ' + JSON.stringify(d.state));
  };
  d.inField = () => d.state?.mode === 1 && d.state.free;
  d.at = () => [d.state.map, d.state.x, d.state.y];
  // Start now and then, where A alone would wait, as on the naming screens. On a map it opens the menu, and A
  // then goes from one entry to the next without end. B closes a menu and moves text along. Before the field
  // it comes once in a while too, because A alone never leaves the help menu of a new Johto game.
  d.play = (label, tries = 700) => d.until(d.inField, label, i =>
    d.press(d.state?.mode === 1 || i % 10 === 5 ? 'KeyX' : i % 10 ? 'KeyZ' : 'Enter', 100), tries);
  d.step = async (i, delay = 260) => {
    await page.keyboard.press(DIRS[i % DIRS.length], { delay });
    await page.waitForTimeout(150);
  };
  // SAVE from the menu of a trainer who has only just begun: BAG, the name, SAVE. A opens it, says yes
  // and closes the last message.
  d.save = async () => {
    await d.until(d.inField, 'the field did not come back');
    await d.press('Enter', 700);
    await d.press('ArrowDown', 300);
    await d.press('ArrowDown', 300);
    assert(!d.inField(), 'the menu did not open');
    await d.shot('menu');
    const uploads = d.saves.length;
    await d.until(() => d.saves.length > uploads && d.inField(), 'SAVE did not finish', () => d.press('KeyZ', 600), 60);
    assert(d.saves.every(status => status === 200), 'uploads: ' + d.saves);
  };
  d.signUp = async origin => {
    await page.goto(origin + '/');
    await page.locator('#signin').waitFor({ state: 'visible', timeout: 30000 });
    await page.getByRole('button', { name: passkeys ? 'New trainer' : 'Play on this device only' }).click();
  };
  return d;
}
