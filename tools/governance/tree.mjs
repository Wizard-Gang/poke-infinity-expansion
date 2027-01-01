import { createHash } from 'node:crypto';
import { checkProse, importRoots, manifestName, parseManifest, requireThat, validatePath } from './policy.mjs';

const MiB = 1024 * 1024;
export const sha256 = bytes => createHash('sha256').update(bytes).digest('hex');
const secret = /-----BEGIN (?:[A-Z]+ )?PRIVATE KEY-----|gh[pousr]_[A-Za-z0-9]{30,}|github_pat_[A-Za-z0-9_]{40,}|AKIA[0-9A-Z]{16}/;
const isManifest = path => importRoots.some(root => path === root + '/' + manifestName);

// The only links that may be tracked. Claude Code and Codex read their own folder names, and both lead to .agents.
const clientLinks = ['.claude', '.codex'];
export const isClientLink = (path, mode) => mode === '120000' && clientLinks.includes(path);
export const clientLinkTarget = '.agents';

// Why a file needs its own reviewed digest, or null when the ordinary checks cover it.
export function reviewReason(path, bytes) {
  if (bytes.length > MiB) return 'Oversized input';
  if (bytes.includes(0)) return 'Binary input';
  let body;
  try { body = new TextDecoder('utf-8', { fatal: true }).decode(bytes); } catch { return 'Input is not UTF-8'; }
  try {
    if (/\.(?:md|txt)$/i.test(path)) checkProse(body);
    if (path.endsWith('.json')) JSON.parse(body);
  } catch (err) { return err.message; }
  return null;
}

// files is a list of { path, mode, bytes }. The modes are those that Git tracks.
export function checkFiles(files) {
  const reviewed = new Map();
  for (const { path, bytes } of files)
    if (isManifest(path)) for (const [name, digest] of parseManifest(path.split('/')[0], bytes.toString())) reviewed.set(name, digest);
  const used = new Set();
  for (const { path, mode, bytes } of files) {
    validatePath(path);
    if (isClientLink(path, mode)) {
      requireThat(bytes.toString() === clientLinkTarget, 'Client link must lead to ' + clientLinkTarget + ': ' + path);
      continue;
    }
    requireThat(['100644', '100755'].includes(mode), 'Only regular files may be tracked: ' + path);
    // Review of a digest never excuses a credential.
    requireThat(!secret.test(bytes.toString('latin1')), 'Possible secret in ' + path);
    if (isManifest(path)) continue;
    if (reviewed.has(path)) {
      requireThat(reviewed.get(path) === sha256(bytes), 'Reviewed file changed: ' + path);
      requireThat(bytes.length <= 8 * MiB, 'Reviewed file over 8 MiB: ' + path);
      used.add(path);
      continue;
    }
    const reason = /\.gba$/i.test(path) ? 'Cartridge input' : reviewReason(path, bytes);
    requireThat(!reason, reason + ' without a reviewed digest: ' + path);
  }
  for (const path of reviewed.keys()) requireThat(used.has(path), 'Reviewed file is missing: ' + path);
  return used.size;
}
