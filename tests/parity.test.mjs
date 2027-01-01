import assert from 'node:assert/strict';
import { test } from 'node:test';
import { compareRecords } from '../tools/toolchain/parity.mjs';

const record = () => ({
  commit: 'c1', node: 'v26.7.0',
  games: [{ id: 'emerald', key: { compiler: '13.3.1', compilerBuild: 'Arm 13.3.1' }, files: { 'emerald.gba': { bytes: 4, sha256: 'aa' } } }],
  site: { contentSha256: 'dd', files: {
    'game.gz': { bytes: 2, sha256: 'bb', content: { bytes: 4, sha256: 'aa' } }, 'index.html': { bytes: 3, sha256: 'cc' } } },
});
const check = change => { const other = record(); change(other); return compareRecords(record(), other); };

test('equal builds match, and only Node and compression differences are explained', () => {
  assert.deepEqual(check(() => {}), { problems: [], explained: [] });
  const { problems, explained } = check(other => { other.node = 'v26.10.0'; other.site.files['game.gz'].sha256 = 'be'; });
  assert.deepEqual(problems, []);
  assert.equal(explained.length, 2);
});

test('any other difference blocks parity', () => {
  for (const [name, change] of Object.entries({
    'another commit': other => { other.commit = 'c2'; },
    'a changed compiler': other => { other.games[0].key.compilerBuild = 'xPack 13.3.1'; },
    'a changed or stale game': other => { other.games[0].files['emerald.gba'].sha256 = 'ab'; },
    'a missing game': other => { other.games = []; },
    'other content in a download': other => { other.site.files['game.gz'].content.sha256 = 'ab'; },
    'a changed page': other => { other.site.files['index.html'].sha256 = 'ce'; },
    'a missing page': other => { delete other.site.files['index.html']; },
    'an extra page': other => { other.site.files['new.html'] = { bytes: 1, sha256: 'ff' }; },
    'another content digest': other => { other.site.contentSha256 = 'de'; },
  })) assert.notEqual(check(change).problems.length, 0, name);
});
