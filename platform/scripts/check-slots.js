// Run through scripts/local.js test with every game of a release staged. Use a new browser profile per game.
import assert from 'node:assert/strict';
import { test } from 'node:test';
import { readFileSync } from 'node:fs';
import { chromium } from 'playwright-core';
import { releaseProfiles } from './candidate.js';
import { device } from './story-player.js';
import { inspect, pack, unpack } from '../web/save-check.js';

const origin = process.env.WG_ORIGIN;
assert.match(origin ?? '', /^http:\/\/localhost:\d+$/);
const main = await (await fetch(origin + '/build.json')).json();
const games = [main, ...main.others];
const shipped = releaseProfiles.map(file => JSON.parse(readFileSync(file)).id);
assert.deepEqual(games.map(game => game.id), shipped);
assert.equal(new Set(games.map(game => game.saveId)).size, games.length);

async function choose(d, game) {
  const list = d.page.locator('#cartridges');
  await list.waitFor({ state: 'visible' });
  assert.equal(await list.locator('button').count(), games.length);
  assert.deepEqual(d.roms, []);
  d.state = null;
  await list.locator('[data-cartridge="' + game.id + '"]').click();
  await d.loaded();
  // Speed up the intro, then return to normal speed for the menu.
  const speed = d.page.locator('#speed');
  if (await speed.isEnabled()) {
    await speed.click();
    await speed.click();
  }
  await d.page.locator('canvas').first().click();
  await d.until(d.inField, 'did not reach the field', async i => {
    if (d.state?.mode === 1) await d.page.waitForTimeout(300);
    else await d.press(i % 10 ? 'KeyZ' : 'Enter', 100);
  }, 600);
  for (let i = 0; i < 4 && await speed.isEnabled() && await speed.getAttribute('value') !== '1'; i++)
    await speed.click();
  assert.deepEqual(d.roms, ['/' + (game.file || 'game.gz')]);
  await d.check();
}

async function verifySlots(d, game, others) {
  const request = d.page.request;
  const api = origin + '/api/v1/';
  const headers = { Origin: origin, 'X-Game': 'wizardgang-v1', 'X-Profile': 'local' };
  const session = await request.get(api + 'session', { headers });
  headers['X-Profile'] = (await session.json()).account;
  const get = id => request.get(api + 'slots/' + id, { headers });
  const saved = await get(game.saveId);
  assert.equal(saved.status(), 200);
  const bytes = await saved.body();
  const valid = await inspect(bytes, game.saveId, main.saveProfiles[game.saveId]);
  assert.ok(valid.flash);
  assert.equal(valid.rom, game.hash);
  const { sav } = await unpack(new Blob([bytes]), game);
  const put = async (id, data) => (await request.put(api + 'slots/' + id, {
    headers: { ...headers, 'X-Revision': '0', 'Content-Type': 'application/octet-stream' }, data,
  })).status();
  for (const other of others) {
    assert.equal((await get(other.saveId)).status(), 204);
    assert.equal(await put(other.saveId, bytes), 422);
    // Also exercise the cartridge ID inside native flash with a valid destination header.
    const relabeled = pack(other, 'Field', sav, new Uint8Array());
    assert.equal(await put(other.saveId, Buffer.from(await relabeled.arrayBuffer())), 422);
    assert.equal((await get(other.saveId)).status(), 204);
  }
  assert.equal(await put('unknown-test-profile', bytes), 404);
}

for (const [index, game] of games.entries()) {
  test(game.id + ' resumes its own fresh save and cannot write to another slot', { timeout: 300000 }, async t => {
    const browser = await chromium.launch({ channel: 'chrome', args: ['--mute-audio'] });
    t.after(() => browser.close());
    const d = await device(browser, 'Agent' + 'EFGH'[index]);
    await d.signUp(origin);
    await choose(d, game);
    // A silent restart at the spawn tile must not count as a resume.
    const start = d.at();
    for (const direction of [0, 2, 3, 1]) {
      await d.step(direction, 200);
      await d.until(d.inField, 'field did not settle');
      if (d.at().join() !== start.join()) break;
    }
    assert.notDeepEqual(d.at(), start);
    await d.save();
    const at = d.at();
    await verifySlots(d, game, games.filter(other => other !== game));
    d.roms.length = 0;
    await d.page.reload();
    await choose(d, game);
    assert.deepEqual(d.at(), at);
  });
}
