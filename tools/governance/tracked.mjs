import { execFileSync } from 'node:child_process';

const git = (args, input) => execFileSync('git', args, { input, maxBuffer: 2 ** 31 - 1 });

// Reads what is staged, so the check sees exactly what a commit would publish.
export function stagedFiles() {
  const rows = git(['ls-files', '--stage', '-z']).toString().split('\0').filter(Boolean).map(row => {
    const [, mode, id, stage, path] = /^(\d+) ([a-f0-9]+) (\d)\t([^]+)$/.exec(row);
    if (stage !== '0') throw new Error('Unmerged file: ' + path);
    return { path, mode, id };
  });
  const blobs = rows.filter(row => row.mode !== '160000');
  const out = git(['cat-file', '--batch'], blobs.map(row => row.id + '\n').join(''));
  let at = 0;
  for (const row of blobs) {
    const end = out.indexOf(10, at);
    const size = Number(out.toString('latin1', at, end).split(' ')[2]);
    row.bytes = out.subarray(end + 1, end + 1 + size);
    at = end + 2 + size;
  }
  for (const row of rows) row.bytes ??= Buffer.alloc(0);
  return rows;
}
