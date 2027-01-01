import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { importRoots, manifestName, parseManifest, validatePath, checkProse, requireThat, types, PolicyError } from './policy.mjs';
import { clientLinkTarget, isClientLink } from './tree.mjs';

// The strict local command accepts an unusual file only by the exact path and digest
// in a staged review manifest, as the tree check does. The additional CI pass
// enforces privacy even on assets subject to a separate provenance review.
const privacyOnly = process.argv.length === 3 && process.argv[2] === '--privacy-only';
const limit = 8 * 1024 * 1024, sourceLimit = 1024 * 1024;
const template = '.github/ISSUE_TEMPLATE/change.yml';
const required = [template, 'CONTRIBUTING.md', 'AGENTS.md', '.github/pull_request_template.md', 'docs/contracts/README.md'];
const manifests = importRoots.map(root => root + '/' + manifestName);
const decode = bytes => new TextDecoder('utf-8', { fatal: true, ignoreBOM: true }).decode(bytes);
const git = (args, input) => execFileSync('git', ['--no-replace-objects', ...args], {
  input, maxBuffer: 256 * 1024 * 1024, stdio: ['pipe', 'pipe', 'pipe'],
});

function entries() {
  const items = decode(git(['ls-files', '--stage', '-z'])).split('\0').filter(Boolean);
  const files = items.map((item, index) => {
    const tab = item.indexOf('\t');
    const [mode, oid, stage] = item.slice(0, tab).split(' ');
    const path = item.slice(tab + 1);
    requireThat(stage === '0', 'Resolve unmerged index entries');
    requireThat(['100644', '100755'].includes(mode) || isClientLink(path, mode), 'Links and submodules require separate review');
    requireThat(!/[\x00-\x1f\x7f]/.test(path), 'Unexpected control character in path');
    try { validatePath(path); } catch { throw Error('Restricted artifact or private path'); }
    requireThat(!/(?:^|\/)(?:\.ssh|\.aws|\.npmrc|\.netrc|\.git-credentials|\.docker|\.kube)(?:\/|$)|\.(?:p8|sqlite3?|gz|xz|bz2|rar)$/i.test(path), 'Restricted configuration or archive path');
    return { path, mode, oid, index };
  });
  const paths = new Set(files.map(file => file.path));
  requireThat(required.every(path => paths.has(path)), 'Missing contributor contract');
  return files;
}

// Read from the index, so an unstaged manifest approves nothing.
function reviewedDigests(files) {
  const reviewed = new Map();
  for (const root of importRoots) {
    const file = files.find(f => f.path === root + '/' + manifestName);
    if (!file) continue;
    let entries;
    try { entries = parseManifest(root, decode(git(['cat-file', 'blob', file.oid]))); } catch { throw Error('Invalid review manifest'); }
    for (const [path, digest] of entries) reviewed.set(path, digest);
  }
  return reviewed;
}

function inspect(path, bytes, digest, mode) {
  if (isClientLink(path, mode)) {
    requireThat(bytes.toString() === clientLinkTarget, 'Links and submodules require separate review');
    return;
  }
  requireThat(!/-----BEGIN [A-Z0-9 ]*PRIVATE KEY-----|gh[pousr]_[A-Za-z0-9]{30,}|github_pat_[A-Za-z0-9_]{40,}|(?:AKIA|ASIA)[A-Z0-9]{16}/.test(bytes.toString('latin1')), 'Possible secret');
  if (privacyOnly && path !== template && !path.startsWith('.github/workflows/')) return;
  // The credential scan above has no exception. The manifests were parsed in full already.
  if (!privacyOnly && manifests.includes(path)) return;
  if (digest !== undefined && !privacyOnly) {
    requireThat(createHash('sha256').update(bytes).digest('hex') === digest, 'Reviewed file changed');
    return;
  }
  if (!privacyOnly) {
    requireThat(!/\.gba$/i.test(path), 'Restricted artifact in strict preflight');
    requireThat(bytes.length <= sourceLimit, 'Source file exceeds the inspection limit');
  }
  requireThat(!bytes.includes(0), 'Binary input requires a separate provenance review');
  let body;
  try { body = decode(bytes); } catch { throw Error('Expected UTF-8 source'); }
  if (/\.(?:md|txt)$/i.test(path)) checkProse(body);
  if (/\.json$/i.test(path)) {
    try { JSON.parse(body); } catch { throw Error('Invalid JSON'); }
  }
  if (path.startsWith('.github/workflows/')) {
    for (const match of body.matchAll(/^\s*-?\s*uses:\s*(\S+)/gm))
      requireThat(/^actions\/checkout@[a-f0-9]{40}$/.test(match[1]), 'Use reviewed actions pinned to a full commit');
  }
  if (path === template) {
    for (const type of types) requireThat(body.includes('        - ' + type + '\n'), 'Missing type in issue form');
  }
}

// Bound each read, including maliciously oversized blobs. Never invoke a checkout filter.
function checkIndex(files, reviewed) {
  const sizes = decode(git(['cat-file', '--batch-check'], files.map(f => f.oid + '\n').join(''))).split('\n');
  let batch = [], total = 0;
  function flush() {
    const data = git(['cat-file', '--batch'], batch.map(f => f.oid + '\n').join(''));
    let cursor = 0;
    for (const file of batch) {
      const end = data.indexOf(10, cursor);
      requireThat(end >= cursor && data.toString('ascii', cursor, end) === sizes[file.index], 'Unexpected Git object');
      cursor = end + 1;
      inspect(file.path, data.subarray(cursor, cursor + file.size), reviewed.get(file.path), file.mode);
      cursor += file.size;
      requireThat(data[cursor++] === 10, 'Incomplete Git object');
    }
    requireThat(cursor === data.length, 'Unexpected Git data');
    batch = [];
    total = 0;
  }
  for (const file of files) {
    const [oid, kind, size] = sizes[file.index].split(' ');
    requireThat(oid === file.oid && kind === 'blob', 'Missing staged file');
    file.size = Number(size);
    requireThat(Number.isSafeInteger(file.size) && file.size >= 0 && file.size <= limit, 'Source file exceeds the inspection limit');
    if (total + file.size > 8 * limit || batch.length >= 512) flush();
    batch.push(file);
    total += file.size;
  }
  if (batch.length) flush();
}

try {
  requireThat(process.argv.length === 2 || privacyOnly, 'Usage: node tools/governance/check-staged.mjs [--privacy-only]');
  const files = entries();
  checkIndex(files, privacyOnly ? new Map() : reviewedDigests(files));
  console.log(privacyOnly ? 'Privacy scan only' : 'Strict preflight', files.length, 'staged files');
} catch (error) {
  // Git, filesystem and parser diagnostics can contain sensitive paths or content.
  const reason = [Error, PolicyError].includes(error.constructor) && !error.code && !error.stderr
    ? error.message : 'Unable to read trusted source. Check Git state and file access.';
  console.error('Disclosure check failed:', reason);
  process.exitCode = 1;
}
