import assert from 'node:assert/strict';
import test from 'node:test';
import { npcsPayload } from '../adapters/emerald/host.js';
import { numbers, pauseQueries, query } from '../web/query.js';

test('trainers keep a unique number while hundreds of others come and go', () => {
  const given = numbers(), row = (id, x) => ({ id: given.of(id), look: 0, x, y: 1, facing: 1 });
  given.give('neighbor');
  const mine = given.of('neighbor');
  const seen = [];
  for (let i = 0; i < 600; i++) {
    const visitor = 'visitor' + i;
    given.keep(new Map([['neighbor'], [visitor]]));
    given.give(visitor);
    assert.equal(given.of('neighbor'), mine);
    assert.equal(given.of('visitor' + (i - 1)), undefined);
    assert(npcsPayload({ mapNum: 1, npcs: [row('neighbor', 1), row(visitor, 2)] }));
    seen.push(given.of(visitor));
  }
  // A number that was just given back is not the next one out.
  assert.equal(new Set(seen.slice(0, 254)).size, 254);
});

test('a command waits for its reply while the game is paused', async (t) => {
  t.mock.timers.enable({ apis: ['setTimeout'] });
  let now = 0, paused = true, reply;
  t.mock.method(performance, 'now', () => now);
  pauseQueries(() => paused);
  t.after(() => pauseQueries(() => false));
  const box = { send: () => 1, live: () => true, resetReady: () => false, take: () => reply };
  const pass = async (ms) => {
    for (const end = now + ms; now < end;) {
      now += 10;
      t.mock.timers.tick(10);
      await new Promise(setImmediate);
    }
  };
  let answer = query(box, 'fieldView');
  await pass(60000);
  paused = false;
  await pass(14000);
  reply = { status: 0 };
  await pass(20);
  assert.deepEqual(await answer, { status: 0 });

  reply = undefined;
  answer = assert.rejects(query(box, 'fieldView'), /No reply to fieldView/);
  await pass(15100);
  await answer;
});
