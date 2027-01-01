import assert from 'node:assert/strict';
import { mkdirSync, mkdtempSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { test } from 'node:test';
import { gzipSync } from 'node:zlib';
import { listSite } from '../tools/site/files.mjs';

const game = Buffer.from('game '.repeat(2000));
function site(t, packed, page = 'page') {
  const dist = mkdtempSync(join(tmpdir(), 'site-'));
  t.after(() => rmSync(dist, { recursive: true, force: true }));
  mkdirSync(join(dist, 'fonts'));
  writeFileSync(join(dist, 'game.gz'), packed);
  writeFileSync(join(dist, 'index.html'), page);
  writeFileSync(join(dist, 'fonts/a.woff2'), 'font');
  return listSite(dist);
}

test('a game compressed on another system or by another zlib keeps the content digest', t => {
  const here = gzipSync(game, { level: 8 }), system = Buffer.from(here), zlib = gzipSync(game, { level: 1 });
  system[9] = here[9] === 19 ? 3 : 19; // the operating system in the gzip header
  assert.notDeepEqual(zlib.subarray(10), here.subarray(10));
  const wanted = site(t, here);
  assert.deepEqual(Object.keys(wanted.files), ['fonts/a.woff2', 'game.gz', 'index.html']);
  assert.equal(wanted.files['game.gz'].content.bytes, game.length);
  for (const other of [system, zlib].map(packed => site(t, packed))) {
    assert.notEqual(other.sha256, wanted.sha256);
    assert.equal(other.contentSha256, wanted.contentSha256);
  }
});

test('another game, another page or a damaged download never passes as the same content', t => {
  const packed = gzipSync(game), wanted = site(t, packed).contentSha256;
  assert.notEqual(site(t, gzipSync(Buffer.concat([game, Buffer.from('!')]))).contentSha256, wanted);
  assert.notEqual(site(t, packed, 'other page').contentSha256, wanted);
  assert.throws(() => site(t, packed.subarray(0, -9)));
});
