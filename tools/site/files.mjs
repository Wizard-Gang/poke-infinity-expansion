// Lists the files of a packaged site and gives the list two digests.
// sha256 covers the exact bytes that would be uploaded. contentSha256 reads compressed files by what is inside,
// because gzip output depends on the system and on the zlib of the Node build. Compare machines with contentSha256.
import { createHash } from 'node:crypto';
import { readFileSync, readdirSync } from 'node:fs';
import { join, relative, sep } from 'node:path';
import { gunzipSync } from 'node:zlib';

const digest = bytes => createHash('sha256').update(bytes).digest('hex');
const measure = bytes => ({ bytes: bytes.length, sha256: digest(bytes) });
export const measureFile = file => measure(readFileSync(file));

// The build also writes these for the service. Git ignores them, so only the build record ties them to a commit.
export const generatedFiles = ['npc/world.gen.json', 'npc/plaza.gen.json'];
export const measureGenerated = platform => Object.fromEntries(generatedFiles.map(name => [name, measureFile(join(platform, name))]));

export function listSite(dist) {
  const files = {}, contents = {};
  const names = readdirSync(dist, { recursive: true, withFileTypes: true }).filter(entry => entry.isFile())
    .map(entry => relative(dist, join(entry.parentPath, entry.name)).split(sep).join('/')).sort();
  for (const name of names) {
    const bytes = readFileSync(join(dist, name));
    files[name] = contents[name] = measure(bytes);
    if (name.endsWith('.gz')) {
      contents[name] = measure(gunzipSync(bytes));
      files[name] = { ...files[name], content: contents[name] };
    }
  }
  return { files, sha256: digest(JSON.stringify(files)), contentSha256: digest(JSON.stringify(contents)) };
}
