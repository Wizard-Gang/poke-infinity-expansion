import { test } from 'node:test';
import assert from 'node:assert/strict';
import { parseManifest, validatePath } from '../tools/governance/policy.mjs';
import { checkFiles, sha256 } from '../tools/governance/tree.mjs';
import { emptyTree, treePaths } from '../tools/governance/pull.mjs';

const file = (path, bytes, mode = '100644') => ({ path, mode, bytes: Buffer.from(bytes) });
const png = [0x89, 0x50, 0, 1];
const listed = (path, bytes) => sha256(Buffer.from(bytes)) + '  ' + path + '\n';
const manifest = text => file('game/reviewed-files.txt', text);

test('ordinary source needs no digest', () =>
  assert.equal(checkFiles([file('game/src/main.c', 'int main;\n'), file('platform/tool.sh', 'true\n', '100755')]), 0));
test('a reviewed binary passes with its exact bytes', () =>
  assert.equal(checkFiles([manifest(listed('a.png', png)), file('game/a.png', png)]), 1));
test('reject an unlisted binary', () =>
  assert.throws(() => checkFiles([manifest(listed('a.png', png)), file('game/a.png', png), file('game/b.png', png)]), /Binary input/));
test('reject changed bytes', () =>
  assert.throws(() => checkFiles([manifest(listed('a.png', png)), file('game/a.png', [...png, 2])]), /changed/));
test('reject a listed file that is missing', () =>
  assert.throws(() => checkFiles([manifest(listed('a.png', png))]), /missing/));
test('reject unreviewed and extreme sizes', () => {
  const large = Buffer.alloc(1024 * 1024 + 1, 'a');
  assert.throws(() => checkFiles([file('game/large.c', large)]), /Oversized/);
  assert.equal(checkFiles([manifest(listed('large.c', large)), file('game/large.c', large)]), 1);
  const huge = Buffer.alloc(8 * 1024 * 1024 + 1, 'a');
  assert.throws(() => checkFiles([manifest(listed('huge.c', huge)), file('game/huge.c', huge)]), /over 8 MiB/);
});
test('reject symlinks and submodules, also when listed', () => {
  for (const mode of ['120000', '160000'])
    assert.throws(() => checkFiles([manifest(listed('link', 'main.c')), file('game/link', 'main.c', mode)]), /regular files/);
});
test('only the two client folders may be links, and only to .agents', () => {
  assert.equal(checkFiles(['.claude', '.codex'].map(path => file(path, '.agents', '120000'))), 0);
  for (const target of ['/etc', '../.agents', '.agents/', 'tools'])
    assert.throws(() => checkFiles([file('.claude', target, '120000')]), /must lead to/);
  for (const path of ['.cursor', 'game/.claude', '.claude/skills', '.agents'])
    assert.throws(() => checkFiles([file(path, '.agents', '120000')]), /regular files/);
});
test('a reviewed digest never excuses a credential', () => {
  for (const secret of ['ghp_' + 'a'.repeat(36), '-----BEGIN ' + 'PRIVATE KEY-----', 'AKIA' + 'A'.repeat(16)])
    for (const bytes of [Buffer.from(secret), Buffer.from('\0' + secret)])
      assert.throws(() => checkFiles([manifest(listed('x.bin', bytes)), file('game/x.bin', bytes)]), /secret/);
});
test('reject directory, pattern, escaping, repeated and unsorted entries', () => {
  const digest = 'a'.repeat(64) + '  ';
  for (const path of ['graphics/', '*', 'graphics/*.png', '../platform/a.png', './a.png', '/a.png', 'a//b.png', ''])
    assert.throws(() => parseManifest('game', digest + path + '\n'), Error, path);
  assert.throws(() => parseManifest('game', digest + 'b\n' + digest + 'a\n'));
  assert.throws(() => parseManifest('game', digest + 'a\n' + digest + 'a\n'));
  assert.throws(() => parseManifest('game', digest + 'a'));
  assert.throws(() => parseManifest('tools', digest + 'a\n'));
});
test('a manifest covers only its own import', () =>
  assert.throws(() => checkFiles([manifest(listed('a.png', png)), file('game/a.png', png), file('platform/a.png', png)]), /Binary/));
test('only the three embedded programs may be cartridge images, with a digest', () => {
  for (const path of ['game/data/mb_other.gba', 'game/pokeemerald.gba', 'platform/data/mb_ereader.gba', 'game/player.sav'])
    assert.throws(() => validatePath(path));
  const path = 'game/data/mb_ereader.gba';
  assert.throws(() => checkFiles([file(path, 'text')]), /Cartridge input/);
  assert.equal(checkFiles([manifest(listed('data/mb_ereader.gba', 'text')), file(path, 'text')]), 1);
});
test('large pull requests are listed from Git trees', async () => {
  const blob = (path, sha) => ({ path, sha, mode: '100644', type: 'blob' });
  const tree = (path, sha) => ({ path, sha, mode: '040000', type: 'tree' });
  const trees = {
    before: [blob('README.md', '1'), blob('gone', '2'), tree('same', 's'), tree('docs', 'd1')],
    after: [blob('README.md', '3'), tree('same', 's'), tree('docs', 'd2'), tree('game', 'g')],
    d1: [blob('a', '4')], d2: [blob('a', '4'), blob('b', '5')],
    'g?recursive=1': [tree('src', 'x'), blob('src/main.c', '6')],
  };
  const get = async path => ({ tree: trees[path.slice('/git/trees/'.length)], truncated: false });
  assert.deepEqual((await treePaths('before', 'after', get)).sort(), ['README.md', 'docs/b', 'game/src/main.c', 'gone']);
  await assert.rejects(treePaths('before', 'after', async () => ({ tree: [], truncated: true })));
});
test('only the empty Git tree counts as an empty base', async () => {
  // GitHub answers 404 for the empty tree, so it must never be requested.
  const get = async path => {
    if (path !== '/git/trees/after') throw new Error('GitHub request failed (404)');
    return { tree: [{ path: 'README.md', sha: '1', mode: '100644', type: 'blob' }], truncated: false };
  };
  assert.deepEqual(await treePaths(emptyTree, 'after', get), ['README.md']);
  for (const missing of ['before', emptyTree.slice(0, -1) + '5', emptyTree.slice(0, 7)])
    await assert.rejects(treePaths(missing, 'after', get), /404/);
  await assert.rejects(treePaths(emptyTree, 'missing', get), /404/);
});
