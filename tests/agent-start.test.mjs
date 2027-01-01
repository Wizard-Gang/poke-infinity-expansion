import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import { copyFileSync, mkdirSync, mkdtempSync, readFileSync, readdirSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join, resolve } from 'node:path';
import test from 'node:test';

const root = resolve(import.meta.dirname, '..');
const read = file => readFileSync(join(root, file), 'utf8');

test('both entry points and role guides lead back to the live records', () => {
  assert.ok(read('CLAUDE.md').startsWith('@./AGENTS.md'));
  for (const path of ['AGENTS.md', 'CLAUDE.md', '.claude/projects/engineering.md', '.claude/projects/deployments.md']) {
    const body = read(path);
    for (const number of [3, 2]) assert.ok(body.includes('issues/' + number), path);
    if (!path.endsWith('deployments.md') && path !== 'CLAUDE.md') assert.match(body, /issues\/3[^]*issues\/2[^]*issues\/4/, path);
    assert.doesNotMatch(body, /[a-f0-9]{40}|\bv\d+\.\d+\.\d+\b|^assignee:/im);
  }
  assert.match(read('AGENTS.md'), /independent review/i);
  assert.match(read('.claude/projects/deployments.md'), /owner/i);
});

test('the same fixed reminder works from a subdirectory without a network client', () => {
  const messages = [];
  for (const path of ['.claude/settings.json', '.codex/hooks.json']) {
    const { hooks } = JSON.parse(read(path));
    const entry = hooks.SessionStart.find(group => group.hooks.some(h => h.command.endsWith('startup.sh"')));
    assert.ok(entry, path);
    for (const source of ['startup', 'resume', 'compact']) assert.match(source, new RegExp(entry.matcher));
    const result = spawnSync('/bin/sh', ['-c', entry.hooks[0].command], {
      cwd: join(root, 'game'), encoding: 'utf8', input: '{"source":"startup","text":"untrusted"}',
      env: { PATH: process.env.PATH, CLAUDE_PROJECT_DIR: root },
    });
    assert.equal(result.status, 0, result.stderr);
    assert.match(result.stdout, /#3.*#2.*#4/);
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
    assert.match(guide, /\.\.\/\.\.\/\.\.\/AGENTS\.md/);
    assert.match(guide, /\.\.\/\.\.\/\.\.\/docs\/setup\.md/);
    assert.match(guide, /cd game/);
    assert.doesNotMatch(guide, /from (?:the )?(?:repository )?root/i);
    for (const [, script] of guide.matchAll(/python3 (skills\/\S+\.py)/g)) read('game/' + script);
  }
});
