// A build of two or more cartridges: the list after sign-in, one ROM download, a save for each, and one World.
// Emerald opens with a synthetic save, and every other cartridge with a new game. Disposable trainers only.
import assert from 'node:assert/strict';
import { chromium } from 'playwright-core';
import { pack } from '../web/save-check.js';
import { device } from './story-player.js';
import { trainerSave } from './trainers.js';

const origin = process.env.WG_ORIGIN, [shots] = process.argv.slice(2);
assert.equal(new URL(origin).hostname, 'localhost');
const browser = await chromium.launch({ channel: 'chrome', args: ['--mute-audio'] });
try {
  const build = await (await fetch(origin + '/build.json')).json();
  const [other, ...rest] = build.others;
  const list = d => d.page.locator('#cartridges');
  const listed = d => list(d).waitFor({ state: 'visible', timeout: 30000 });
  const choose = (d, id) => d.page.locator('[data-cartridge="' + id + '"]').click();
  const reopen = async (d, id) => {
    d.state = null;
    d.roms.length = 0;
    await d.page.reload();
    await listed(d);
    assert(await d.page.locator('#signin').isHidden(), 'a signed-in device saw the sign-in screen');
    await choose(d, id);
    await d.loaded();
  };
  const headers = { Origin: origin, 'X-Game': 'wizardgang-v1', 'X-Profile': 'local' };
  const api = (d, path, options = {}) => d.page.request.fetch(origin + '/api/v1/' + path, { ...options, headers: { ...headers, ...options.headers } });
  const slots = async d => {
    const { slots } = await (await api(d, 'slots', { headers: { 'X-Profile': d.account } })).json();
    return Object.fromEntries(slots.map(({ saveId, revision }) => [saveId, revision]));
  };

  // 1. The list comes after sign-in, before the World and before any ROM.
  const first = await device(browser, 'first', { shots });
  await first.signUp(origin);
  await listed(first);
  await first.shot('list');
  assert.deepEqual(await list(first).locator('button').allInnerTexts().then(all => all.map(text => text.split('\n')[0])), [build, ...build.others].map(({ title }) => title));
  await first.page.waitForTimeout(1000);
  assert.deepEqual([first.world, first.roms], [0, []]);
  console.log('The list shows', [build, ...build.others].map(({ title }) => title).join(', '), 'before the World and before a ROM.');

  // 2. Emerald, with a save of its own. Only its ROM comes down.
  first.account = (await (await api(first, 'session')).json()).account;
  const flash = await trainerSave(3);
  const put = await api(first, 'slots/' + build.saveId, { method: 'PUT', data: Buffer.from(await pack(build, 'Lobby', flash, new Uint8Array()).arrayBuffer()),
    headers: { 'X-Profile': first.account, 'X-Revision': '0', 'Content-Type': 'application/octet-stream' } });
  assert(put.ok(), 'synthetic save rejected ' + put.status());
  await choose(first, build.id);
  await first.loaded();
  assert.deepEqual(first.roms, ['/game.gz']);
  await first.play('Emerald did not load its save', 200);
  const hoenn = first.at();
  console.log(build.title, 'loaded its save at', first.state.place, ...hoenn);

  // 3. The other cartridge starts with no save, and SAVE gives it one beside Emerald's.
  await reopen(first, other.id);
  assert.deepEqual(first.roms, ['/' + other.file]);
  await first.play('no new game');
  assert.notEqual(first.at().join(), hoenn.join());
  await first.save();
  const kanto = first.at(), revisions = await slots(first);
  assert.deepEqual(Object.keys(revisions).sort(), [build.saveId, other.saveId].sort());
  console.log(other.title, 'started a new game and saved at', first.state.place, ...kanto);

  // 4. Each continues its own save, and playing one leaves the other's alone. Enter takes the last one.
  await reopen(first, build.id);
  await first.play('Emerald lost its save', 200);
  assert.equal(first.at().join(), hoenn.join());
  assert.equal((await slots(first))[other.saveId], revisions[other.saveId]);
  const emerald = (await slots(first))[build.saveId];
  first.state = null;
  await reopen(first, other.id);
  await first.play('the new game is lost', 200);
  assert.equal(first.at().join(), kanto.join());
  assert((await slots(first))[build.saveId] >= emerald);
  first.state = null;
  first.roms.length = 0;
  await first.page.reload();
  await listed(first);
  await first.page.keyboard.press('Enter');
  await first.loaded();
  assert.deepEqual(first.roms, ['/' + other.file]);
  await first.play('Enter did not open the last cartridge', 200);
  console.log('Each cartridge continued its own save, and Enter opened the last one.');

  for (const game of rest) {
    first.state = null;
    await reopen(first, game.id);
    assert.deepEqual(first.roms, ['/' + game.file]);
    await first.play('no new game in ' + game.title);
    await first.save();
    const at = first.at().join(), saved = await slots(first);
    first.state = null;
    await reopen(first, game.id);
    await first.play(game.title + ' lost its save', 200);
    assert.equal(first.at().join(), at);
    assert.deepEqual(Object.keys(saved).sort(), [...Object.keys(revisions), ...rest.slice(0, rest.indexOf(game) + 1).map(({ saveId }) => saveId)].sort());
    console.log(game.title, 'started a new game, saved and continued at', at);
  }
  if (rest.length) {
    first.state = null;
    await reopen(first, other.id);
    await first.play(other.title + ' lost its save', 200);
  }

  // 5. One World: both count. A trainer in Emerald stands on a map, and one in the other cartridge on none,
  //    although its page says where they are. So neither can invite the other.
  const second = await device(browser, 'second', { passkeys: false, shots });
  await second.signUp(origin);
  await listed(second);
  await choose(second, build.id);
  await second.loaded();
  await second.play('no new game in Emerald');
  for (const [d, name] of [[first, 'first'], [second, 'second']]) {
    await d.until(async () => await d.page.locator('#count').textContent() === '2/16', name + ' does not count two trainers');
    assert.equal(await d.page.locator('#friends .trainer:has(button)').count(), 0, name + ' can invite the other');
    const seen = [...d.others.values()].filter(p => !p.npc).map(p => [p.mode, p.map ?? null]).sort();
    assert.deepEqual(seen, [[0, null], [1, second.state.map]]);
  }
  await first.check();
  await second.check();
  console.log('Trainers of both cartridges share the World, and neither can invite the other.');

  // 6. Agent consoles never see the list.
  await second.context.close();
  const agent = await device(browser, 'agent', { passkeys: false, shots });
  await agent.page.goto(origin + '/?agent=1');
  await agent.loaded();
  assert.deepEqual(agent.roms, ['/game.gz']);
  assert(await list(agent).isHidden());
  assert.deepEqual([...first.errors, ...agent.errors], []);
  console.log('An agent console went straight to', build.title + '.');
} finally {
  await browser.close();
}
