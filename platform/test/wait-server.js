// tools/checks/services.mjs shows these two sentences in the public log, so they hold no other output.
export const startFailures = {
  ended: 'The local test server ended before it answered.',
  silent: 'The local test server did not answer in time.',
};

// Waits until `ready` answers true, for as long as scripts/local.js gives its server. A server that ends fails at once.
export async function waitForServer(server, ready, { log = () => '', wait = 120000, pause = 100 } = {}) {
  const stop = new AbortController();
  let timer;
  const failed = new Promise((_, reject) => {
    const fail = (reason) => reject(Error(startFailures[reason] + '\n' + log().slice(-2000)));
    const ended = () => fail('ended');
    if (server.exitCode !== null || server.signalCode) ended();
    server.once('exit', ended);
    server.once('error', ended);
    timer = setTimeout(() => fail('silent'), wait);
  });
  const answered = async () => {
    while (!stop.signal.aborted) {
      if (await ready(stop.signal).catch(() => false)) return;
      await new Promise((done) => setTimeout(done, pause));
    }
  };
  try {
    await Promise.race([failed, answered()]);
  } finally {
    clearTimeout(timer);
    stop.abort();
  }
}
