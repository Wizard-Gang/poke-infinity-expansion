import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import { copyFileSync, existsSync, mkdirSync, mkdtempSync, readFileSync, readdirSync, readlinkSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join, resolve } from 'node:path';
import test from 'node:test';

const root = resolve(import.meta.dirname, '..');
const read = file => readFileSync(join(root, file), 'utf8');

const tracked = spawnSync('git', ['ls-files', '-z'], { cwd: root, encoding: 'utf8', maxBuffer: 64 * 1024 * 1024 }).stdout.split('\0');

test('AGENTS.md is the only entry point and both client folders are links to .agents', () => {
  assert.ok(tracked.includes('.agents/hooks/run.sh'));
  // Other files below a client folder would mean that it is a real folder with its own copies.
  assert.deepEqual(tracked.filter(path => /(?:^|\/)(?:\.claude|\.codex)(?:\/|$)|(?:^|\/)(?:AGENTS|CLAUDE)(?:\.\w+)?\.md$/i.test(path)),
    ['.claude', '.codex', 'AGENTS.md', 'CLAUDE.md']);
  for (const path of ['.claude', '.codex']) assert.equal(readlinkSync(join(root, path)), '.agents');
  assert.equal(read('CLAUDE.md'), '@./AGENTS.md\n');
  const body = read('AGENTS.md');
  assert.match(body, /issues\/3[^]*issues\/2[^]*issues\/4/);
  assert.match(body, /independent review/i);
  assert.doesNotMatch(body, /[a-f0-9]{40}|\bv\d+\.\d+\.\d+\b|^assignee:/im);
  for (const [, path] of body.matchAll(/`(\.agents\/[\w./-]*)/g)) assert.ok(existsSync(join(root, path)), path);
  for (const [, path] of body.matchAll(/\]\((?!https:)([^)#]+)/g)) assert.ok(existsSync(join(root, path)), path);
});

test('the guard of both clients refuses the harmless check command', () => {
  for (const path of ['.claude/settings.json', '.codex/hooks.json']) {
    const result = spawnSync('/bin/sh', ['-c', JSON.parse(read(path)).hooks.PreToolUse[0].hooks[0].command], { cwd: join(root, 'game'), encoding: 'utf8',
      input: JSON.stringify({ tool_input: { command: 'ALLOW_PROD=1 true' } }), env: { PATH: process.env.PATH, CLAUDE_PROJECT_DIR: root } });
    assert.match(result.stdout, /"deny"/, path + result.stderr);
  }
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
  mkdirSync(join(dir, '.agents/hooks'), { recursive: true });
  const setup = join(dir, '.agents/hooks/session-start.sh');
  copyFileSync(join(root, '.agents/hooks/session-start.sh'), setup);
  for (const name of ['arm-none-eabi-gcc', 'sudo', 'npm'])
    writeFileSync(join(dir, name), '#!/bin/sh\nexit 1\n', { mode: 0o755 });
  const result = spawnSync('/bin/sh', [setup], { encoding: 'utf8',
    env: { PATH: dir + ':/usr/bin:/bin', CLAUDE_CODE_REMOTE: 'true' } });
  assert.equal(result.status, 0);
  assert.match(result.stdout, /NOT installed.*setup-toolchain/);
  assert.match(result.stdout, /NOT installed.*setup-platform/);
});

test('game skills identify the game directory, setup and lifecycle before their examples', () => {
  const skills = readdirSync(join(root, '.agents/skills')).filter(name => name.startsWith('emerald-'));
  assert.ok(skills.length >= 6);
  for (const name of skills) {
    const guide = read('.agents/skills/' + name + '/SKILL.md');
    assert.match(guide, /\.\.\/\.\.\/\.\.\/AGENTS\.md/);
    assert.match(guide, /\.\.\/\.\.\/\.\.\/docs\/setup\.md/);
    assert.match(guide, /cd game/);
    assert.doesNotMatch(guide, /from (?:the )?(?:repository )?root/i);
    for (const [, script] of guide.matchAll(/python3 \.\.\/(\S+\.py)/g)) read(script);
  }
});
