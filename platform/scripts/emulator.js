import { readFileSync } from 'node:fs';

export const emulatorFiles = ['mgba.wasm', 'mgba.data', 'mgba.wrapper.js', 'mgba.js'];

// Keep the live host check on exactly the same wrapper as the playable build.
export function emulatorAsset(file) {
  const bytes = readFileSync('node_modules/@thenick775/mgba-wasm/dist/' + file);
  if (file !== 'mgba.js') return bytes;
  const core = bytes.toString();
  const hook = 'Module.loadGame=';
  if (core.split(hook).length !== 2) throw Error('Unexpected emulator wrapper');
  return core.replace(hook, 'Module.worldMemory=()=>HEAPU8;' + hook);
}
