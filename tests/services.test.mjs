import { test } from 'node:test';
import assert from 'node:assert/strict';
import { EventEmitter } from 'node:events';
import { failure, groups, passed, verify } from '../tools/checks/services.mjs';
import { releaseProfiles } from '../platform/scripts/candidate.js';
import { startFailures, waitForServer } from '../platform/test/wait-server.js';

const ok = {
  service: '# tests 12\n# pass 12',
  slots: '# tests ' + releaseProfiles.length + '\n# pass ' + releaseProfiles.length,
  login: 'A lost connection paused the game, and it rejoined.\nA full World refused play before the cartridge loaded, and Try again admitted.',
  matches: '\nduel {}\nrestore {}\nSnapshot unavailable, host paused safely.\npause {}',
};

test('service checks reject empty, skipped and partial results even after a zero exit', () => {
  for (const name of Object.keys(ok)) assert.equal(passed(name, ''), 0);
  for (const count of [releaseProfiles.length - 1, releaseProfiles.length + 1]) assert.equal(passed('slots', '# tests ' + count + '\n# pass ' + count), 0);
  assert.equal(passed('service', '# tests 3\n# pass 2'), 0);
  assert.equal(passed('matches', ok.matches.replace('restore', '')), 0);
  assert.equal(passed('login', ok.login.split('\n')[0]), 0);
});

test('every failed command stops verification without printing browser data', () => {
  for (const failure of Object.keys(ok)) {
    const seen = [];
    assert.throws(() => verify(name => {
      seen.push(name);
      return { status: name === failure ? 1 : 0, stdout: ok[name] + '\nprivate diagnostic' };
    }, () => {}), error => error.message.startsWith(failure + ' failed') && !error.message.includes('private diagnostic'));
    assert.equal(seen.at(-1), failure);
  }
});

test('the required service check runs every slot, World admission and three match modes', () => {
  const calls = {}, results = [];
  verify((name, args) => {
    calls[name] = args;
    return { status: 0, stdout: ok[name] };
  }, line => results.push(line));
  assert.deepEqual(calls.service.slice(2), ['account', 'checkpoint', 'keyboard', 'world']);
  assert.ok(calls.slots.includes('scripts/check-slots.js'));
  assert.deepEqual(calls.login, ['login']);
  assert.deepEqual(calls.matches, ['matches', 'duel', 'restore', 'pause']);
  assert.deepEqual(results, [
    'service: 12/12 passed', 'slots: 3/3 passed', 'login: 1/1 passed', 'matches: 3/3 passed',
  ]);
});

test('a run takes only known groups, each once, and runs no other', () => {
  const seen = [], run = name => {
    seen.push(name);
    return { status: 0, stdout: ok[name] };
  };
  verify(run, () => {}, ['matches', 'service']);
  assert.deepEqual(seen, ['service', 'matches']);
  for (const wanted of [[], ['slot'], ['slots', 'slots'], ['service login']])
    assert.throws(() => verify(run, () => {}, wanted), /Expected some of these groups/);
  assert.deepEqual(groups, Object.keys(ok));
  assert.equal(seen.length, 2);
});

test('a failed group names its failed tests and counts, and nothing else of its output', () => {
  const source = "test('a match pauses', ...); test('issue #7 stays fixed', ...); test(mode + ' seats resume privately', ...)";
  const output = ['ok 1 - a save loads', '# Subtest: a match pauses', '    not ok 1 - trainer AgentA lost slot 3', 'not ok 2 - a match pauses', "  error: 'private diagnostic'",
    'not ok 3 - issue \\#7 stays fixed # TODO later', 'not ok 4 - /home/someone/platform/test/world.test.js', 'not ok 5 - duel seats resume privately',
    '# tests 6', '# pass 1'].join('\n');
  assert.equal(failure({ status: 1, stdout: output }, source),
    'ran to its end, 1 of 6 tests passed. Failed: "a match pauses", "issue #7 stays fixed", world.test.js, "… seats resume privately", 1 with a name that is not in the source');
  assert.throws(() => verify(() => ({ status: 1, stdout: output }), () => {}, ['service']), error =>
    /^service failed or incomplete: ran to its end, 1 of 6/.test(error.message) && !/private diagnostic|AgentA|someone/.test(error.message));
});

test('a timeout, a stopped process, an early end and a missing success message are told apart', () => {
  const end = result => failure({ status: null, stdout: 'ok 1 - private diagnostic', ...result }, '');
  assert.equal(end({ signal: 'SIGTERM', error: Object.assign(Error('private diagnostic'), { code: 'ETIMEDOUT' }) }), 'timed out');
  assert.equal(end({ error: Object.assign(Error('private diagnostic'), { code: 'ENOBUFS' }) }), 'could not run to its end (ENOBUFS)');
  assert.equal(end({ signal: 'SIGKILL' }), 'was stopped by SIGKILL');
  assert.equal(end({ status: 1 }), 'ended without a test summary (exit code 1)');
  assert.equal(end({ status: 0 }), 'ended without a test summary');
});

const server = () => Object.assign(new EventEmitter(), { exitCode: null, signalCode: null });

test('a test server that starts slowly is waited for, longer than the ten seconds it once had', async t => {
  t.mock.timers.enable({ apis: ['setTimeout'] });
  const clock = { now: 0 }, tick = async ms => {
    for (const end = clock.now + ms; clock.now < end; clock.now += 100) {
      t.mock.timers.tick(100);
      await new Promise(setImmediate);
    }
  };
  let done = false;
  const slow = waitForServer(server(), async () => {
    if (clock.now < 30000) throw Error('refused');
    return true;
  }).then(() => done = true);
  await tick(29000);
  assert.equal(done, false);
  await tick(2000);
  await slow;
  assert.ok(done);

  // One that never answers, even with a request left open, fails after two minutes.
  const silent = assert.rejects(waitForServer(server(), () => new Promise(() => {}), { log: () => 'private diagnostic' }), error => error.message.startsWith(startFailures.silent));
  await tick(121000);
  await silent;
});

test('a test server that ends early fails at once', { timeout: 5000 }, async () => {
  const refused = async () => { throw Error('refused'); };
  const ended = error => error.message.startsWith(startFailures.ended);
  await assert.rejects(waitForServer({ ...server(), exitCode: 1, once() {} }, refused), ended);
  for (const event of ['exit', 'error']) {
    const process = server(), waiting = assert.rejects(waitForServer(process, refused), ended);
    process.emit(event);
    await waiting;
  }
});

test('the public log tells a server that did not start from failed tests', () => {
  for (const reason of Object.values(startFailures)) {
    const stdout = "not ok 1 - a save loads\n  error: |-\n    " + reason + "\n    private diagnostic\n# tests 1\n# pass 0";
    assert.equal(failure({ status: 1, stdout }, "test('a save loads', ...)"),
      'ran to its end, 0 of 1 tests passed. ' + reason + ' Failed: "a save loads"');
  }
});
