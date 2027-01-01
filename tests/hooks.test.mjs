// Runs the agent hooks the way the clients do. Every denied operation here is only text or a fake.
import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import { chmodSync, existsSync, mkdtempSync, readFileSync, rmSync, symlinkSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join, resolve } from 'node:path';
import test from 'node:test';

const root = resolve(import.meta.dirname, '..');
const hook = join(root, '.agents/hooks/run.sh');
const scratch = t => {
  const dir = mkdtempSync(join(tmpdir(), 'hooks-'));
  t.after(() => rmSync(dir, { recursive: true, force: true }));
  return dir;
};
const start = (input, options = {}) => spawnSync('/bin/sh', [hook], { input, encoding: 'utf8', cwd: tmpdir(), ...options });
function decision(command) {
  const { status, stdout, stderr } = start(JSON.stringify({ tool_name: 'Bash', tool_input: { command } }));
  assert.equal(status, 0, stderr);
  return stdout ? JSON.parse(stdout).hookSpecificOutput.permissionDecision : 'pass';
}

const denied = [
  'npx wrangler deploy', 'npx --yes wrangler@4 deploy', 'cd platform && node_modules/.bin/wrangler secret put A',
  'node platform/node_modules/wrangler/bin/wrangler.js rollback', 'npm --prefix platform exec -- wrangler deploy',
  'npm --prefix platform run release', 'npm -C platform run release', 'npm publish', 'pnpm --dir platform release',
  'node platform/scripts/release.js --publish', 'node tools/release/publish.mjs approve', 'npm run publish:site', 'ALLOW_PROD=1 npm test', 'export ALLOW_PROD=1', 'env ALLOW_PROD=1 node x.js',
  "sh -c 'npx wrangler deploy'", 'bash <<EOF\nnpx wrangler deploy\nEOF', 'echo "$(npx wrangler deploy)"', 'timeout 60 npx wrangler deploy',
  'curl -X PUT https://api.cloudflare.com/client/v4/accounts/x', 'curl https://api.cloudflare.com/client/v4/x --data {}',
  'git push --force', 'git push -uf origin work', 'git -C game push --force-with-lease', 'git push origin +work', 'git push origin :old',
  'git push origin --delete old', 'git push --tags', 'git push origin refs/tags/v1.0.0',
  'gh repo delete a/b', 'gh release create v1.0.0', 'gh secret set A', 'gh api -X DELETE repos/a/b', 'gh api repos/a/b/releases -f tag_name=v1.0.0',
  'gh api --method PUT repos/a/b/actions/secrets/A', 'gh api -X PUT repos/a/b/rulesets/1', 'gh api repos/a/b/git/refs -f ref=refs/tags/v1.0.0',
  ['bash', '-lc', 'npx wrangler deploy'], ['git', 'push', '--force'],
  // After text that is not a command: comments, here-strings, heredocs, arithmetic and redirections.
  "# don't push yet\ngit push --force", "npm test # it's fine\nnpx wrangler deploy", 'cat <<< hello\ngit push --force', '# see <<EOF\ngit push --force',
  'echo "<<EOF"\ngit push --force', "cat <<'END OF'\ntext\nEND OF\ngit push --force", 'echo $((1 << 2))\ngit push --force', 'git push --force>log 2>&1',
  '>log git push --force', "echo $'it\\'s'; git push --force",
  // Behind shell keywords.
  'if true; then npx wrangler deploy; fi', 'for b in a b; do git push --force origin $b; done', '{ git push --force; }', '! git push --force',
  'while git push --force; do :; done', 'if false; then :; else git push --force; fi', 'f() { git push --force; }; f', 'function f { git push --force; }',
  'case $x in a) git push --force;; esac',
  // Behind programs that run another command.
  'timeout -k 5 60 npx wrangler deploy', 'timeout --signal KILL 60 npx wrangler deploy', 'sudo -u bob git push --force', 'sudo -nu bob git push --force',
  'env -u X npx wrangler deploy', "env -S 'git push --force'", 'xargs -n 1 git push --force', 'nice -n 5 git push --force', "bash -o pipefail -c 'git push --force'",
  "bash -euo pipefail -c 'git push --force'", "eval 'git push --force'", 'find . -name x -exec git push --force \\;', "bash <<< 'git push --force'",
  'cat <<EOF | sh\ngit push --force\nEOF',
  "trap 'git push --force' EXIT", "trap -- 'npx wrangler deploy' INT TERM", 'coproc git push --force', 'coproc work { git push --force; }', 'coproc work (git push --force)',
  'parallel git push --force ::: a b', "parallel -j 4 'git push --force origin {}' ::: a b", 'parallel git push origin ::: --force', "parallel ::: 'npm test' 'git push --force'",
  "parallel 'X=1 git push --force' ::: a", 'parallel <<EOF\ngit push --force\nEOF', 'sem -j 1 git push --force',
  "ssh host 'git push --force'", 'ssh -p 22 me@host git push --force', "ssh host -p 22 'cd x && npx wrangler deploy'", "ssh host 'X=1 git push --force'",
  'ssh host <<EOF\ngit push --force\nEOF', "ssh host <<< 'git push --force'", "ssh host bash -c \"'git push --force'\"", "sudo ssh host 'git push --force'",
  'pnpm wrangler deploy', 'yarn wrangler deploy', 'pnpm --dir platform wrangler secret put A', 'yarn run wrangler deploy', 'bun wrangler deploy',
  // Inside substitutions.
  'x=$(git push --force)', 'git push $(git remote) --force', 'echo `git push --force`', 'echo "$(echo ")"; git push --force)"', 'cat <<EOF\n$(git push --force)\nEOF',
  'diff <(git push --force) x', 'x=$(case a in a) git push --force;; esac)',
  // Provider writes. Anything that is not a local command or a read-only list is refused.
  'npx wrangler versions upload', 'npx wrangler kv key put a b', 'npx wrangler r2 object put a/b', 'npx wrangler d1 execute db', 'npx wrangler -c dev deploy',
  'npx wrangler dev --remote', 'npx wrangler some-new-command',
];
// The guard cannot tell what these run, so it blocks them.
const unreadable = ["echo 'open\ngit push --force", 'echo "open', 'echo $(git status', 'echo `git status', 'cat <<EOF\nno end'];
const allowed = [
  'npm run check', 'npm run build', 'npm --prefix platform run dev', 'npm --prefix platform test -- world', 'npm --prefix platform run check:release',
  'node platform/scripts/release.js', 'npx wrangler dev', 'git push -u origin id-00042-fix-slots', 'git push origin HEAD', 'git status -s',
  'git commit -m "[ID-00042] [OPS] Describe wrangler deploy"', 'echo "git push --force"', "cat > notes <<'EOF'\nnpx wrangler deploy\nEOF",
  'gh api repos/a/b/releases', 'gh api -X DELETE repos/a/b/issues/1/labels/x', 'gh api repos/a/b/issues -f title=x', 'gh release list',
  'curl https://api.cloudflare.com/client/v4/x', 'make -j8 firered', ['bash', '-lc', 'npm test'],
  "# don't stop\nnpm test", "npm test # it's fine", 'git log --format=%h#%s', 'echo $((1 << 2)) $(( (1 + 2) * 3 ))', 'for f in a b; do echo "$f"; done > log 2>&1',
  `git commit -m "$(cat <<'EOF'\n[ID-00042] [OPS] Don't run (or "quote") git push --force\nEOF\n)"`, "cat <<-EOF\n\tit's git push --force\n\tEOF",
  "python3 - <<'EOF'\nprint('git push --force')\nEOF", 'if [ -f x ]; then npm test; fi', 'case $x in a) echo b;; esac', 'xargs -n 1 echo < list',
  'timeout 60 npm test', 'npx wrangler --version', 'npx wrangler whoami', 'npx wrangler deployments list --config x.json', 'npx wrangler dev --port 8800 --config x.json',
  "trap 'rm -rf build/tmp' EXIT", 'trap - EXIT', 'trap', "echo trap 'git push --force'", 'coproc npm test', 'coproc work { npm test; }',
  "parallel echo ::: 'git push --force' b", "parallel -j 4 'npm test -- {}' ::: world account", 'parallel gzip < list', "parallel echo <<EOF\ngit push --force\nEOF",
  'ssh host', "ssh -p 22 host 'git status'", 'ssh host git push origin HEAD', 'ssh host <<EOF\nnpm test\nEOF', 'git commit -m "ssh host git push --force"',
  'pnpm wrangler dev', 'yarn wrangler whoami', 'yarn test', 'pnpm install wrangler', 'npm install wrangler',
];

test('the guard refuses publishing, provider, secret, release and history changes', () => {
  for (const command of denied) assert.equal(decision(command), 'deny', String(command));
});

test('the guard lets ordinary work through', () => {
  for (const command of allowed) assert.equal(decision(command), 'pass', String(command));
});

test('a command the guard cannot read is blocked', () => {
  const commands = unreadable.map(command => JSON.stringify({ tool_input: { command } }));
  for (const input of ['', 'not json', '{}', '{"tool_input":{}}', '{"tool_input":{"command":5}}', ...commands]) {
    const { status, stderr } = start(input);
    assert.equal(status, 2, input);
    assert.match(stderr, /refused/);
  }
});

test('without Node the guard still blocks risky commands and nothing else', t => {
  const bin = scratch(t);
  for (const name of ['grep', 'dirname']) symlinkSync(spawnSync('/bin/sh', ['-c', 'command -v ' + name], { encoding: 'utf8' }).stdout.trim(), join(bin, name));
  const run = command => start(JSON.stringify({ tool_input: { command } }), { env: { PATH: bin } }).status;
  assert.equal(run('npx wrangler deploy'), 2);
  assert.equal(run('git push --force'), 2);
  assert.equal(run('ls'), 0);
});

test('the retired platform command cannot publish even without a hook', t => {
  const dir = scratch(t), called = join(dir, 'called');
  // Fakes stand in for every program that could reach a live service.
  for (const name of ['wrangler', 'npx', 'curl']) {
    writeFileSync(join(dir, name), '#!/bin/sh\necho x >> "' + called + '"\n');
    chmodSync(join(dir, name), 0o755);
  }
  const source = readFileSync(join(root, 'platform/scripts/release.js'), 'utf8');
  assert.doesNotMatch(source, /wrangler|liveConfig|ALLOW_PROD/);
  if (!existsSync(join(root, 'platform/node_modules/ws'))) return t.diagnostic('The publisher was only read, because the platform packages are not installed.');
  for (const account of ['', 'a'.repeat(32)]) {
    const { status, stderr } = spawnSync(process.execPath, ['scripts/release.js', '--publish'], { cwd: join(root, 'platform'), encoding: 'utf8',
      env: { PATH: dir + ':' + process.env.PATH, HOME: dir, CLOUDFLARE_ACCOUNT_ID: account, HTTPS_PROXY: 'http://127.0.0.1:9' } });
    assert.equal(status, 1);
    assert.match(stderr, /Platform publishing is retired/);
  }
  assert.ok(!existsSync(called));
});

test('client settings start only files in this repository, from any folder', () => {
  const read = path => readFileSync(join(root, path), 'utf8');
  const [claude, mcp, codex, hooks] = ['.agents/clients/claude-settings.json', '.mcp.json', '.agents/clients/codex-config.toml', '.agents/clients/codex-hooks.json'].map(read);
  for (const text of [claude, mcp, codex, hooks]) {
    assert.doesNotMatch(text, /\/Users\/|\/home\/|\/opt\/|~\/|[0-9a-f]{32}/);
    for (const [path] of text.matchAll(/(?:\.agents|tools|platform)\/[\w./-]+/g)) assert.ok(existsSync(join(root, path)), path);
  }
  assert.match(JSON.parse(mcp).mcpServers.pokeinfinity.args[0], /^\$\{CLAUDE_PROJECT_DIR:-\.\}\//);
  assert.match(codex, /git rev-parse --show-toplevel/);
  assert.ok(JSON.parse(claude).hooks.PreToolUse[0].hooks[0].command.endsWith('.agents/hooks/run.sh'));
  assert.ok(JSON.parse(hooks).hooks.PreToolUse[0].hooks[0].command.includes('.agents/hooks/run.sh'));
});

test('session setup changes nothing on a personal machine', () => {
  const { status, stdout, stderr } = spawnSync('/bin/sh', [join(root, '.agents/hooks/session-start.sh')], { encoding: 'utf8', env: { PATH: process.env.PATH } });
  assert.deepEqual([status, stdout, stderr], [0, '', '']);
});

test('only the exact reconciliation command has the production environment exception', () => {
  const command = 'ALLOW_PROD=1 node tools/release/publish.mjs reconcile-agent';
  assert.equal(decision(command), 'pass');
  for (const other of [command + ' publish', command + ' && npm run publish:site', command.replace('reconcile-agent', 'publish'),
    command.replace('reconcile-agent', 'reconcile'), command.replace('node ', 'node --import preload ')])
    assert.equal(decision(other), 'deny');
});
