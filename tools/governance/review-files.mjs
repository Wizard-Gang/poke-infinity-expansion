// Lists the staged files of one import that need a reviewed digest: npm run review:files -- game
// Look at every new or changed line before committing it. The list records a review. It does not replace one.
import { writeFileSync } from 'node:fs';
import { execFileSync } from 'node:child_process';
import { importRoots, manifestName, requireThat } from './policy.mjs';
import { reviewReason, sha256 } from './tree.mjs';
import { stagedFiles } from './tracked.mjs';

const root = process.argv[2];
requireThat(importRoots.includes(root), 'Expected ' + importRoots.join(' or '));
const manifest = root + '/' + manifestName;
const rows = stagedFiles().filter(f => f.path.startsWith(root + '/') && f.path !== manifest)
  .filter(f => /\.gba$/i.test(f.path) || reviewReason(f.path, f.bytes))
  .map(f => [f.path.slice(root.length + 1), sha256(f.bytes)])
  .sort(([a], [b]) => (a < b ? -1 : 1));
requireThat(rows.length, 'No file needs a reviewed digest');
writeFileSync(manifest, rows.map(([path, digest]) => digest + '  ' + path + '\n').join(''));
execFileSync('git', ['add', manifest]);
console.log('Listed', rows.length, 'files in', manifest);
