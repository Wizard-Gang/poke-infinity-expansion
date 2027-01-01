import { test } from 'node:test';
import assert from 'node:assert/strict';
import { readdirSync, readFileSync } from 'node:fs';

const source = new URL('../game/src/', import.meta.url), read = name => readFileSync(new URL(name, source), 'utf8');

// Arithmetic or an order on a badge flag only works while the flags have consecutive numbers.
const flag = String.raw`FLAG_(?:KANTO_)?BADGE0\d_GET`;
const consecutive = new RegExp(String.raw`${flag}\s*(?:[-+]|[<>]=?)|(?:[-+]|[<>]=?)\s*${flag}|\w+\s*=\s*${flag}\s*[;,]`);
const walks = text => text.replace(/\/\/.*|\/\*[^]*?\*\//g, '').split('\n').filter(line => consecutive.test(line)).map(line => line.trim());

test('the search finds every way the engine used to walk over badge flags', () => {
  for (const line of [
    'for (i = FLAG_BADGE01_GET; i < last; i++)',
    'for (i = 0, flag = FLAG_BADGE01_GET, n = 0; n < 8; n++)',
    'return FlagGet(FLAG_KANTO_BADGE01_GET + badge - 1);',
    'return FlagGet(info.arg + FLAG_BADGE01_GET);',
    '#define FLAG_TO_BADGE(flag) flag - FLAG_BADGE01_GET',
    'while (flag <= FLAG_BADGE08_GET)',
  ]) assert.deepEqual(walks(line), [line]);
  for (const line of ['    FLAG_BADGE01_GET,', '{FLAG_BADGE01_GET, 15},', 'if (FlagGet(FLAG_BADGE05_GET) == TRUE)',
    'return FLAG_KANTO_BADGE01_GET;', '// FLAG_BADGE01_GET + 1']) assert.deepEqual(walks(line), []);
});

test('no engine source walks over consecutive badge flags', () => {
  const files = readdirSync(source, { recursive: true }).filter(name => /\.[ch]$/.test(name));
  assert.ok(files.length > 300, 'Only ' + files.length + ' files were read');
  assert.deepEqual(files.flatMap(name => walks(read(name)).map(line => name + ': ' + line)), []);
});

test('every reader of a badge count or number uses the table of the running game', () => {
  for (const name of ['shop_criteria', 'menu', 'main_menu', 'tv', 'battle_script_commands'])
    assert.match(read(name + '.c'), /\bCountBadges\(gBadgeFlags\)/, name);
  for (const name of ['trainer_card', 'field_move', 'battle_util']) assert.match(read(name + '.c'), /\bFlagGet\(gBadgeFlags\[/, name);
});

test('both shipped games run the native badge tests', () => {
  const { targets } = JSON.parse(readFileSync(new URL('../docs/contracts/targets.json', import.meta.url), 'utf8'));
  for (const [name, { tests }] of Object.entries(targets)) assert.ok(tests.includes('Badge'), name);
});
