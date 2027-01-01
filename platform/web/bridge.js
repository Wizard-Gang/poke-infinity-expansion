import createMGBA from './mgba.wrapper.js';

const sha256 = async (rom) =>
  Array.from(new Uint8Array(await crypto.subtle.digest('SHA-256', rom)), (b) => b.toString(16).padStart(2, '0')).join('');

// `verify` checks the ROM's bytes and returns their hash. A caller that checks more than the hash passes its
// own, so the 32 MB are hashed once and never read back.
export async function boot(canvas, build, prepareSave, verify = sha256) {
  if (!crossOriginIsolated) throw Error('Open this page directly in a current browser.');
  const context = canvas.getContext.bind(canvas);
  canvas.getContext = (type, options) => context(type, { ...options, preserveDrawingBuffer: true });
  const [core, response] = await Promise.all([
    createMGBA({ canvas }),
    fetch('/' + (build.file ?? 'game.gz') + '?v=' + build.hash),
  ]);
  if (!response.ok) throw Error('The cartridge could not be loaded.');
  await core.FSInit();
  const data = await response.arrayBuffer();
  const rom = new Uint8Array(
    data.byteLength === build.size
      ? data
      : await new Response(
          new Blob([data]).stream().pipeThrough(new DecompressionStream('gzip')),
        ).arrayBuffer(),
  );
  const hash = await verify(rom);
  if (hash !== build.hash) throw Error('Cartridge verification failed. Reload to retry.');
  // Scope emulator snapshots to the ROM revision. The cartridge save persists across releases.
  const gamePath = '/' + build.id + '-' + hash.slice(0, 12) + '.gba';
  core.FS.writeFile(gamePath, rom);
  const settings = {
    rewindEnable: false,
    autoSaveStateEnable: false,
    restoreAutoSaveStateOnLoad: false,
  };
  core.setCoreSettings(settings);
  const savePath = (await prepareSave?.(core, gamePath)) || '/data/saves/' + build.id + '.sav';
  const loaded = core.loadGame(gamePath, savePath);
  if (!loaded) throw Error('Could not start mGBA.');
  core.setCoreSettings(settings);
  core.toggleInput(false);
  core.setVolume(0);
  return core;
}
