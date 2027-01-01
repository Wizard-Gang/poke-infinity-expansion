import { decide } from './ai.js';

function sleep(ms, signal, onWake) {
  return new Promise((resolve) => {
    if (signal?.aborted) return resolve();
    const timer = setTimeout(done, ms);
    onWake?.(() => setTimeout(done, Math.min(ms, 400)));
    function done() {
      clearTimeout(timer);
      signal?.removeEventListener('abort', done);
      resolve();
    }
    signal?.addEventListener('abort', done, { once: true });
  });
}

// The loop every dumb NPC runs, on any console: read state, let the fixed AI decide, run its
// commands, wait (the AI may set memory.wait for this once). log(profile, command, args or error) reports what happened.
export async function drive(console, profile, signal, log = () => {}, onWake) {
  const memory = {};
  const think = profile.ai?.think_ms ?? 1500;
  while (!signal?.aborted) {
    memory.wait = null;
    try {
      const state = await console.call('state', {});
      for (const { name, args = {} } of decide(profile, state, memory)) {
        if (signal?.aborted) break;
        try {
          await console.call(name, args);
          if (name !== 'press' && name !== 'move') log(profile, name, args);
        } catch (err) {
          log(profile, name, args, err.message);
        }
      }
    } catch (err) {
      log(profile, 'state', {}, err.message);
    }
    await sleep(memory.wait ?? think, signal, onWake);
  }
}
