import test from 'node:test';
import assert from 'node:assert/strict';
import { execFileSync, spawnSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const script = fileURLToPath(new URL('../tools/governance/check-staged.mjs', import.meta.url));
const form = '.github/ISSUE_TEMPLATE/change.yml';
const marker = 'PRIVATE_FIXTURE_DO_NOT_PRINT';

function fixture(t) {
  const cwd = mkdtempSync(join(tmpdir(), 'disclosure-'));
  t.after(() => rmSync(cwd, { recursive: true, force: true }));
  // Hooks can export GIT_INDEX_FILE. Never let a test write to the caller's index.
  const env = { PATH: process.env.PATH, HOME: cwd, GIT_CONFIG_NOSYSTEM: '1' };
  const git = (args, input) => execFileSync('git', args, { cwd, env, input, encoding: 'utf8' }).trim();
  function write(path, data) {
    mkdirSync(dirname(join(cwd, path)), { recursive: true });
    writeFileSync(join(cwd, path), data);
  }
  function stage(path, data) {
    write(path, data);
    git(['add', '-f', '--', path]);
  }
  function check(expected, ...args) {
    const { status, stdout, stderr } = spawnSync(process.execPath, [script, ...args], { cwd, env, timeout: 15000, encoding: 'utf8' });
    assert.equal(status, expected ? 1 : 0, stderr);
    if (expected) assert.match(stderr, expected);
    assert.ok(!(stdout + stderr).includes(marker));
  }
  git(['init', '-q']);
  for (const file of ['AGENTS.md', 'CONTRIBUTING.md', 'docs/contracts/README.md', '.github/pull_request_template.md'])
    write(file, 'safe');
  write(form, readFileSync(new URL('../' + form, import.meta.url)));
  git(['add', '.']);
  return { git, write, stage, check };
}

test('enforce privacy on the actual Git index alongside the required tree check', () => {
  execFileSync(process.execPath, [script, '--privacy-only'], { timeout: 60000 });
});

test('credentials remain blocked inside opaque data during the privacy pass', t => {
  const { stage, check } = fixture(t);
  stage('game/sprite.dat', '\0' + marker + 'gh' + 'p_' + 'x'.repeat(36));
  check(/Possible secret/, '--privacy-only');
  check(/Possible secret/);
});

test('the index wins over an unstaged cleanup or an unstaged edit', t => {
  const { stage, write, check } = fixture(t);
  const path = 'game/source with spaces.c';
  const fake = marker + ' gh' + 'p_' + 'x'.repeat(36);
  stage(path, fake);
  write(path, 'safe');
  check(/Possible secret/);
  stage(path, 'safe');
  write(path, fake);
  check();

});

test('the contributor contract stays required, including the agent entry point', t => {
  const { git, check } = fixture(t);
  check();
  for (const file of ['AGENTS.md', 'CONTRIBUTING.md', 'docs/contracts/README.md', '.github/pull_request_template.md']) {
    git(['rm', '-q', '--cached', '--', file]);
    check(/Missing contributor contract/);
    git(['add', '--', file]);
  }
  check();
});

test('the issue form is read from the same snapshot', t => {
  const { stage, write, check } = fixture(t);
  stage(form, marker);
  write(form, readFileSync(new URL('../' + form, import.meta.url)));
  check(/Missing type/);
});

const png = Buffer.from([0x89, 0x50, 0, 1]);
const row = (path, data) => createHash('sha256').update(data).digest('hex') + '  ' + path + '\n';
const manifest = 'game/reviewed-files.txt';

test('exact reviewed digests pass, including an embedded program and a large source', t => {
  const { stage, check } = fixture(t);
  const large = Buffer.alloc(1024 * 1024 + 1, 65);
  stage('game/a.png', png);
  stage('game/data/mb_ereader.gba', png);
  stage('game/large.c', large);
  check(/Restricted artifact|Binary input|exceeds/);
  stage(manifest, row('a.png', png) + row('data/mb_ereader.gba', png) + row('large.c', large));
  check();
  stage('game/a.png', Buffer.concat([png, Buffer.from(marker)]));
  check(/Reviewed file changed/);
});

test('a long review manifest is read in full, and hides nothing', t => {
  const { stage, check } = fixture(t);
  const empty = row('', '').slice(0, 66);
  const rows = Array.from({ length: 13000 }, (_, i) => empty + 'data/' + String(i).padStart(12, '0') + '\n').join('');
  assert.ok(rows.length > 1024 * 1024);
  stage(manifest, rows);
  check();
  stage(manifest, rows + marker + '\n');
  check(/Invalid review manifest/);
});

test('a manifest approves only its staged entries in its own import', t => {
  const { stage, write, check } = fixture(t);
  stage('game/a.png', png);
  write(manifest, row('a.png', png));
  check(/Binary input/);
  stage(manifest, row('a.png', png));
  check();
  stage('platform/a.png', png);
  check(/Binary input/);
});

test('a reviewed digest excuses no credential, other cartridge or malformed entry', t => {
  const { stage, check } = fixture(t);
  const secret = '\0' + marker + 'gh' + 'p_' + 'x'.repeat(36);
  stage('game/x.bin', secret);
  stage(manifest, row('x.bin', secret));
  check(/Possible secret/);
  stage('game/x.bin', png);
  stage(manifest, row('*.bin', png));
  check(/Invalid review manifest/);
  stage(manifest, row('other.gba', png) + row('x.bin', png));
  stage('game/other.gba', png);
  check(/Restricted artifact/);
});

for (const [path, data, expected] of [
  ['game/hidden.GBA', 'safe', /Restricted artifact/],
  ['game/data/mb_ereader.gba', 'safe', /Restricted artifact/],
  ['docs/credit.md', marker + 'name+tag' + String.fromCharCode(64) + 'example.org', /personal contact/],
  ['platform/.npmrc', marker, /Restricted configuration/],
  ['game/too-big.c', Buffer.alloc(1024 * 1024 + 1, 65), /exceeds/],
  ['game/binary.c', Buffer.from([65, 0, 65]), /Binary input/],
  ['platform/raw.txt', Buffer.from([255, 254]), /UTF-8/],
  ['platform/bad.json', '{"secret":' + marker, /Invalid JSON/],
  ['game/secret.c', '-----BEGIN ' + 'PRIVATE KEY-----' + marker, /Possible secret/],
  ['platform/id.js', 'AK' + 'IA' + 'X'.repeat(16), /Possible secret/],
  ['.github/workflows/unsafe.yml', '    - uses: actions/checkout@main', /pinned/],
]) {
  test('reject ' + path + ' without disclosing content', t => {
    const { stage, check } = fixture(t);
    stage(path, data);
    check(expected);
  });
}

test('reject links even when the working copy is regular', t => {
  const { git, write, check } = fixture(t);
  const oid = git(['hash-object', '-w', '--stdin'], marker);
  git(['update-index', '--add', '--cacheinfo', '120000,' + oid + ',link']);
  write('link', 'safe');
  check(/Links and submodules/);
});

test('the two client links pass only with their exact target', t => {
  const { git, check } = fixture(t);
  const link = (path, target) => git(['update-index', '--add', '--cacheinfo', '120000,' + git(['hash-object', '-w', '--stdin'], target) + ',' + path]);
  for (const path of ['.claude', '.codex']) link(path, '.agents');
  check();
  check(undefined, '--privacy-only');
  link('.codex', marker);
  check(/Links and submodules/);
  check(/Links and submodules/, '--privacy-only');
});

test('unmerged index entries block disclosure review', t => {
  const { git, check } = fixture(t);
  const oid = git(['hash-object', '-w', '--stdin'], 'clean');
  git(['update-index', '--index-info'], '100644 ' + oid + ' 2\tconflict\n');
  check(/unmerged/);
});

test('scan past the batch boundary including empty and exact-limit blobs', t => {
  const { git, stage, check } = fixture(t);
  const oid = git(['hash-object', '-w', '--stdin'], '');
  git(['update-index', '--index-info'], Array.from({ length: 520 }, (_, i) => '100644 ' + oid + '\tfile-' + i + '\n').join(''));
  stage('z.txt', 'a'.repeat(1024 * 1024));
  check();
  stage('z.txt', '\0');
  check(/Binary input/);
});
