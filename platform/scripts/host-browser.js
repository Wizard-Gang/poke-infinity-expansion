import { readFileSync } from 'node:fs';
import { chromium } from 'playwright-core';
import { emulatorAsset, emulatorFiles } from './emulator.js';

// Disposable profile. All requests are fulfilled from verified local files.
export async function withHostPage(rom, run, extra = []) {
  const assets = new Map([
    ['/', '<canvas width="240" height="160"></canvas>'],
    ['/bridge.js', readFileSync('web/bridge.js')],
    ['/adapter.js', readFileSync('adapters/emerald/client.js')],
    ['/host.js', readFileSync('adapters/emerald/host.js')],
    ['/platform.js', readFileSync('web/platform.js')],
    ['/account.js', readFileSync('web/account.js')],
    ['/progress.js', readFileSync('web/progress.js')],
    ['/save-check.js', readFileSync('web/save-check.js')],
    ['/save-policy.js', readFileSync('web/save-policy.js')],
    ['/game.gz', rom],
    ...extra,
    ...emulatorFiles.map(file => ['/' + file, emulatorAsset(file)]),
  ]);
  const browser = await chromium.launch({ channel: 'chrome', headless: true, args: ['--mute-audio'] });
  try {
    const page = await browser.newPage();
    page.on('pageerror', err => console.error(err.message));
    await page.route('**/*', route => {
      const { origin, pathname } = new URL(route.request().url());
      if (origin !== 'http://localhost' || !assets.has(pathname)) return route.abort();
      return route.fulfill({
        body: assets.get(pathname),
        contentType: pathname === '/' ? 'text/html' : pathname.endsWith('.js') ? 'text/javascript' :
          pathname.endsWith('.wasm') ? 'application/wasm' : 'application/octet-stream',
        headers: {
          'Cross-Origin-Opener-Policy': 'same-origin',
          'Cross-Origin-Embedder-Policy': 'require-corp',
          'Cross-Origin-Resource-Policy': 'same-origin',
        },
      });
    });
    await page.goto('http://localhost/');
    return await run(page);
  } finally {
    await browser.close();
  }
}
