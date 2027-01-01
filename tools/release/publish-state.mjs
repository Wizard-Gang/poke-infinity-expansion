// What the one publishing Mac remembers, outside every checkout: the lock, the approval and the open attempt.
// All worktrees share this folder, so two of them can't publish at the same time.
import { randomUUID } from 'node:crypto';
import { chmodSync, existsSync, mkdirSync, readdirSync, readFileSync, renameSync, rmSync, writeFileSync } from 'node:fs';
import { homedir } from 'node:os';
import { join } from 'node:path';
import { acquire, release, self } from '../../platform/scripts/runs.js';
import { need } from './publish-package.mjs';

export const stateFolder = () => join(homedir(), 'Library/Application Support/pokeinfinity/publisher');
export const approvalMinutes = 30;

export function openState(dir, now = Date.now) {
  mkdirSync(join(dir, 'used'), { recursive: true, mode: 0o700 });
  chmodSync(dir, 0o700);
  const at = name => join(dir, name), approvalFile = at('approval.json'), attemptFile = at('attempt.json');
  const read = file => existsSync(file) ? JSON.parse(readFileSync(file, 'utf8')) : null;
  const write = (file, value) => {
    const temp = file + '.' + process.pid + '.tmp';
    writeFileSync(temp, JSON.stringify(value, null, 2) + '\n', { mode: 0o600 });
    renameSync(temp, file);
  };
  return {
    lock() {
      const id = randomUUID(), file = at('publish.lock');
      need(acquire(file, { ...self, id }), 'Another publisher is running on this machine');
      return () => release(file, id);
    },
    approve(subject) {
      write(approvalFile, { id: randomUUID(), createdAt: now(), subject });
    },
    // Throws unless the owner approved exactly this subject, a short time ago, and it was never used.
    approval(subject) {
      const approval = read(approvalFile);
      need(approval, 'The owner has not approved this publish');
      need(/^[0-9a-f-]{36}$/.test(approval.id) && !existsSync(at('used/' + approval.id + '.json')), 'This approval was already used');
      const age = now() - approval.createdAt;
      need(age >= 0 && age < approvalMinutes * 60000, 'The approval has expired');
      for (const [name, value] of Object.entries(subject)) need(approval.subject?.[name] === value, 'The approval is for another ' + name);
      return approval;
    },
    // The rename is the moment an approval is spent. It happens before the first write to the provider.
    spend(approval) {
      need(!existsSync(at('used/' + approval.id + '.json')) && read(approvalFile)?.id === approval.id, 'This approval was already used');
      renameSync(approvalFile, at('used/' + approval.id + '.json'));
    },
    attempt: () => read(attemptFile),
    closed: () => readdirSync(at('used')).filter(name => /^attempt-.*\.json$/.test(name)).map(name => read(at('used/' + name))),
    saveAttempt: attempt => write(attemptFile, attempt),
    closeAttempt(attempt) {
      write(at('used/attempt-' + attempt.id + '.json'), attempt);
      rmSync(attemptFile, { force: true });
    },
  };
}
