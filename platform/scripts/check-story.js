// One cartridge, from its first boot: a new trainer starts a game, saves it and finds it again, on a
// scratch Worker. ROM_PROFILE names the cartridge, FireRed's by default. check:cartridges covers a build of two.
// Every trainer is disposable, with a virtual authenticator for its passkey.
import assert from 'node:assert/strict';
import { chromium } from 'playwright-core';
import { device } from './story-player.js';

const origin = process.env.WG_ORIGIN, [shots] = process.argv.slice(2);
assert.equal(new URL(origin).hostname, 'localhost');
const WALK_MS = 60000;
const browser = await chromium.launch({ channel: 'chrome', args: ['--mute-audio'] });
try {
  const build = await (await fetch(origin + '/build.json')).json();
  assert(!build.others?.length, 'check:cartridges covers a build of two cartridges');
  console.log('Cartridge', build.id, build.hash);

  // 1. A new trainer signs in, and the title goes on to a new game.
  const first = await device(browser, 'first', { shots });
  await first.signUp(origin);
  await first.loaded();
  await first.shot('title');
  await first.play('no new game');
  await first.shot('new-game');
  const born = first.at();
  console.log('A new game started at', first.state.place, ...born);

  // 2. A minute of walking: the page polls the field and builds its local save all the while.
  const seen = new Set();
  for (let i = 0, end = Date.now() + WALK_MS; Date.now() < end; i++) {
    // Steps to the right stay short: Emerald starts in a truck, and a long scene follows its door on that side.
    await first.step(i, i % 4 === 2 ? 260 : 300 + i % 3 * 400);
    if (first.inField()) seen.add(first.at().join());
    await first.check();
  }
  assert(seen.size > 2, 'the trainer hardly walked: ' + [...seen].join(' '));
  console.log('Walked for a minute over', seen.size, 'tiles.');

  // 3. SAVE in the game reaches the account.
  await first.save();
  // The account's own copy, judged as the page and the Worker judge it. On localhost every field
  // checkpoint carries such a save, so only CONTINUE in step 5 proves that the game wrote one.
  const stored = await first.page.evaluate(async saveId => {
    const { unpack, flashProblem, hasNativeSave, saveProfile } = await import('/save-check.js');
    const build = await (await fetch('/build.json')).json(), profile = saveProfile(build);
    const get = (path, account) => fetch('/api/v1/' + path, { headers: { 'X-Game': 'wizardgang-v1', 'X-Profile': account } });
    const { account } = await (await get('session', 'local')).json();
    const reply = await get('slots/' + saveId, account);
    if (!reply.ok) return { status: reply.status };
    const { sav } = await unpack(await reply.blob(), build);
    return { saved: hasNativeSave(sav, profile), problem: flashProblem(sav, profile) };
  }, build.saveId);
  assert.deepEqual(stored, { saved: true, problem: null });
  console.log('SAVE finished, and the account holds a whole save.');

  // 4. A reload puts the trainer back where they stood, with the steps after SAVE as well.
  const savedAt = first.at().join();
  for (let i = 0; i < 12 && first.at().join() === savedAt; i++) await first.step(i);
  assert.notEqual(first.at().join(), savedAt, 'the trainer could not walk after SAVE');
  await first.page.waitForTimeout(20000);
  await first.until(first.inField, 'the field did not settle');
  const stood = first.at();
  first.state = null;
  await first.page.reload();
  await first.loaded();
  await first.until(first.inField, 'the game did not reopen');
  assert.deepEqual(first.at(), stood);
  await first.shot('reloaded');
  console.log('A reload reopened the game at', first.state.place, ...stood, 'with no button pressed.');

  // 5. A soft reset goes to the title, and CONTINUE loads the SAVE from step 3.
  const combo = ['KeyZ', 'KeyX', 'Enter', 'ShiftRight'];
  for (const key of combo) await first.page.keyboard.down(key);
  await first.page.waitForTimeout(900);
  for (const key of combo) await first.page.keyboard.up(key);
  await first.until(() => first.state?.mode === 0, 'the reset did not leave the field');
  // An offer that gets no answer fails after 3 seconds, so wait past that before playing on.
  await first.page.waitForTimeout(3500);
  await first.check();
  await first.play('CONTINUE did not load the save', 200);
  assert.equal(first.at().join(), savedAt);
  await first.shot('continued');
  console.log('After a soft reset, CONTINUE loaded the save at', first.state.place, ...first.at());

  // 6. The same trainer on a second device, by a link code.
  await first.page.locator('#trainerButton').click();
  await first.page.locator('[data-trainer="link"]').click();
  const shown = first.page.locator('[data-trainer="code"]');
  await shown.waitFor({ state: 'visible' });
  const code = (await shown.textContent()).slice(0, 9);
  const second = await device(browser, 'second', { passkeys: false, shots });
  await second.page.goto(origin + '/');
  await second.page.locator('#signin').waitFor({ state: 'visible', timeout: 30000 });
  await second.page.getByText('Use another device').click();
  await second.page.locator('#linkInput').fill(code);
  await second.page.getByRole('button', { name: 'Join' }).click();
  await second.loaded();
  await second.play('the second device has no progress', 200);
  assert.equal(second.state.map, stood[0]);
  assert.notEqual(second.at().join(), born.join(), 'the second device started a new game');
  await second.shot('linked');
  assert.deepEqual([...first.errors, ...second.errors], []);
  console.log('A link code opened the same progress on a second device at', second.state.place, ...second.at());
} finally {
  await browser.close();
}
