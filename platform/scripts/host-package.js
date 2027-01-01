import { writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { gzipSync } from 'node:zlib';

// The largest static file of a Worker.
const maxAsset = 25 * 1024 * 1024;

// Keep the exact bytes verified by hostInput, including manifest whitespace.
// The caller supplies a lane's output directory and owns the browser assets.
export function writeHostPackage(dir, { rom, manifestBytes, host }, { file = 'game.gz', manifestFile = 'pokeemerald-host.manifest.json' } = {}) {
  const packed = gzipSync(rom, { level: 8 });
  if (packed.length > maxAsset) throw Error(file + ' is ' + packed.length + ' bytes. Cloudflare serves at most ' + maxAsset + '.');
  writeFileSync(join(dir, file), packed);
  writeFileSync(join(dir, manifestFile), manifestBytes);
  return { hash: host.romSha256, revision: host.revision, size: rom.length };
}
