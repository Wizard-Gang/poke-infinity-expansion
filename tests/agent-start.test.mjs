import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import { copyFileSync, mkdirSync, mkdtempSync, readFileSync, readdirSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join, resolve } from 'node:path';
import test from 'node:test';

const root = resolve(import.meta.dirname, '..');
const read = file => readFileSync(join(root, file), 'utf8');

const removed = ['AGENTS.md', 'CLAUDE.md', '.claude/projects/engineering.md', '.claude/projects/deployments.md', 'docs/coordination.md'];

test('agents coordinate only through the issues, so no second set of rules exists or is linked', () => {
  const git = (...args) => spawnSync('git', args, { cwd: root, encoding: 'utf8', maxBuffer: 64 * 1024 * 1024 });
  const files = git('ls-files', '-z').stdout.split('\0');
  assert.ok(files.includes('tools/hooks/startup.sh'));
  for (const path of removed) assert.ok(!files.includes(path), path);
  // Any directory counts, because a client also reads these names below the root.
  assert.deepEqual(files.filter(path => /(?:^|\/)(?:AGENTS|CLAUDE)(?:\.\w+)?\.md$/i.test(path)), []);
  // The High risk rule in policy.mjs writes the names as a pattern, so it does not match here.
  const found = git('grep', '-lIF', ...removed.flatMap(path => ['-e', path.replace('.claude/projects/', 'projects/')]),
    '-e', '.claude/projects', '--', ':!tests/agent-start.test.mjs');
  assert.equal(found.status, 1, found.stdout + found.stderr);
});

test('both clients start every session with the same fixed pointer to #3, #2 and #4', () => {
  const messages = [];
  for (const path of ['.claude/settings.json', '.codex/hooks.json']) {
    const { hooks } = JSON.parse(read(path));
    const entry = hooks.SessionStart.find(group => group.hooks.some(h => h.command.endsWith('startup.sh"')));
    assert.ok(entry, path);
    for (const source of ['startup', 'resume', 'clear', 'compact', 'fork']) assert.match(source, new RegExp(entry.matcher));
    const result = spawnSync('/bin/sh', ['-c', entry.hooks[0].command], {
      cwd: join(root, 'game'), encoding: 'utf8', input: '{"source":"startup","text":"untrusted"}',
      env: { PATH: process.env.PATH, CLAUDE_PROJECT_DIR: root },
    });
    assert.equal(result.status, 0, result.stderr);
    assert.match(result.stdout, /Wizard-Gang\/pokeinfinity-expansion.*#3.*#2.*#4/);
    assert.doesNotMatch(result.stdout, /untrusted/);
    messages.push(result.stdout);
  }
  assert.equal(messages[0], messages[1]);
});

test('remote setup reports both failed installs and still allows manual diagnosis', t => {
  const dir = mkdtempSync(join(tmpdir(), 'agent-setup-'));
  t.after(() => rmSync(dir, { recursive: true, force: true }));
  mkdirSync(join(dir, 'tools/hooks'), { recursive: true });
  const setup = join(dir, 'tools/hooks/session-start.sh');
  copyFileSync(join(root, 'tools/hooks/session-start.sh'), setup);
  for (const name of ['arm-none-eabi-gcc', 'sudo', 'npm'])
    writeFileSync(join(dir, name), '#!/bin/sh\nexit 1\n', { mode: 0o755 });
  const result = spawnSync('/bin/sh', [setup], { encoding: 'utf8',
    env: { PATH: dir + ':/usr/bin:/bin', CLAUDE_CODE_REMOTE: 'true' } });
  assert.equal(result.status, 0);
  assert.match(result.stdout, /NOT installed.*setup-toolchain/);
  assert.match(result.stdout, /NOT installed.*setup-platform/);
});

test('game skills identify the game directory, setup and lifecycle before their examples', () => {
  const skills = readdirSync(join(root, 'game/skills')).filter(name => name.startsWith('emerald-'));
  assert.ok(skills.length >= 6);
  for (const name of skills) {
    const guide = read('game/skills/' + name + '/SKILL.md');
    assert.match(guide, /\.\.\/\.\.\/\.\.\/CONTRIBUTING\.md/);
    assert.match(guide, /\.\.\/\.\.\/\.\.\/docs\/setup\.md/);
    assert.match(guide, /cd game/);
    assert.doesNotMatch(guide, /from (?:the )?(?:repository )?root/i);
    for (const [, script] of guide.matchAll(/python3 (skills\/\S+\.py)/g)) read('game/' + script);
  }
});
