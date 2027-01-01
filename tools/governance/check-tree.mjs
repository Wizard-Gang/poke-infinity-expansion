import { readFileSync } from 'node:fs';
import { requireThat, types } from './policy.mjs';
import { checkFiles } from './tree.mjs';
import { stagedFiles } from './tracked.mjs';

const staged = stagedFiles();
const files = staged.map(file => file.path);
requireThat(files.length > 0, 'No tracked files');
const reviewed = checkFiles(staged);
for (const { path, bytes } of staged) {
  if (!path.startsWith('.github/workflows/')) continue;
  for (const match of bytes.toString().matchAll(/^\s*-?\s*uses:\s*(\S+)/gm))
    requireThat(/^actions\/checkout@[a-f0-9]{40}$/.test(match[1]), 'Use reviewed actions pinned to a full commit');
}
const template = readFileSync('.github/ISSUE_TEMPLATE/change.yml', 'utf8');
for (const t of types) requireThat(template.includes('        - ' + t + '\n'), 'Missing type in issue form');
for (const path of ['CONTRIBUTING.md', 'AGENTS.md', '.github/pull_request_template.md', 'docs/contracts/README.md'])
  requireThat(files.includes(path), 'Missing contributor contract');
console.log('Checked', files.length, 'tracked files,', reviewed, 'by reviewed digest');
