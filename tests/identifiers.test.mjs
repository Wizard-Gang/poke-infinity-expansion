import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import test from 'node:test';
import { audit, claims, collisions } from '../tools/checks/identifiers.mjs';

const read = name => readFileSync('game/include/constants/' + name + '.h', 'utf8');
const change = (file, edit) => name => name === file ? edit(read(name)) : read(name);
const add = (file, line) => change(file, text => text + '\n' + line + '\n');

test('every active scope uses the registry while Kanto numbering differs', () => {
  const entries = audit();
  const ids = name => entries.filter(entry => entry.name === name).map(entry => entry.id);
  assert.deepEqual(ids('TRAINER_YOUNGSTER_BEN'), [865, 1, 865, 865]);
  assert.deepEqual(ids('TRAINER_JOHTO_COOLTRAINER_MEGAN'), [1488, 1488, 1488]);
  assert.deepEqual(ids('FLAG_KANTO_BADGE01_GET'), [5632, 5632, 5632]);
  assert.deepEqual(ids('FLAG_HIDE_LAKE_VERITY_CYRUS'), [7168, 7168, 7168]);
  assert.deepEqual(ids('VAR_TWINLEAF_BEDROOM_TV_STATE'), [16880, 16880, 16880]);
  assert.deepEqual(ids('TRAINER_SINNOH_RIVAL_TURTWIG'), [2240, 2240, 2240]);
  assert.deepEqual(ids('ITEM_TM01'), [582]);
  assert.deepEqual(ids('ITEM_TM100'), [681]);
  assert.deepEqual(ids('ITEM_FIELD_ARROW'), []);
  assert.deepEqual(ids('VAR_TEMP_0'), [16384, 16384, 16384, 16384]);
  assert.deepEqual(ids('FLAG_TEMP_SKIP_GABBY_INTERVIEW'), []);
});

test('an active conflict shows both names, sources and the target namespace', () => {
  assert.throws(() => audit(add('flags_kanto', '#define FLAG_DUPLICATE (KANTO_FLAGS_START + 0)')),
    /emerald\/flag\/5632: FLAG_KANTO_BADGE01_GET at flags_kanto.h:\d+ conflicts with FLAG_DUPLICATE at flags_kanto.h:\d+/);
  assert.throws(() => audit(add('flags_frlg', '#define FLAG_THIRD_NAME 0x4002')),
    /FLAG_ENABLE_MULTI_CORRIDOR_DOOR.*FLAG_THIRD_NAME/);
});

test('reserved offsets 768-779 and daily offsets 51-63 conflict only in a shared scope', () => {
  for (const [base, first, last, region] of [[7168, 768, 779, 'Unova'], [5568, 51, 63, 'Johto']]) {
    const entries = [];
    for (let n = first; n <= last; n++) {
      const row = { target: 'shared', kind: 'flag', id: base + n, name: 'Sinnoh', source: 'fixture A' };
      entries.push(row, { ...row, name: region, source: 'fixture B' });
    }
    const problems = collisions(entries);
    assert.equal(problems.length, last - first + 1);
    assert.ok(problems.every(message => message.includes('Sinnoh at fixture A conflicts with ' + region + ' at fixture B')));
    assert.deepEqual(collisions(entries.map(row => ({ ...row, target: row.name }))), []);
    assert.deepEqual(collisions(entries.map(row => ({ ...row, kind: row.name === region ? 'var' : 'flag' }))), []);
  }
});

test('unregistered, held and zero extension IDs are refused', () => {
  assert.throws(() => audit(add('flags_johto', '#define FLAG_OUTSIDE (JOHTO_FLAGS_START + 768)')), /unregistered FLAG_OUTSIDE/);
  assert.throws(() => audit(add('vars_sinnoh', '#define VAR_OUTSIDE (SINNOH_VARS_START + 160)')), /unregistered VAR_OUTSIDE/);
  assert.throws(() => audit(add('vars_kanto', '#define VAR_OUTSIDE 0')), /invalid zero ID/);
  assert.throws(() => audit(change('save', s => s.replace('CARTRIDGE_ID CARTRIDGE_FRLG', 'CARTRIDGE_ID CARTRIDGE_PLAZA'))),
    /firered selects a held cartridge/);
  assert.throws(() => audit(change('save', s => s.replace('CARTRIDGE_ID CARTRIDGE_PLATINUM', 'CARTRIDGE_ID CARTRIDGE_BLACK_WHITE'))),
    /^Error: platinum CARTRIDGE_ID differs from registry: 5\nplatinum selects a held cartridge$/);
  assert.throws(() => audit(change('save', s => s.replace('CARTRIDGE_ID CARTRIDGE_PLATINUM', 'CARTRIDGE_ID CARTRIDGE_EMERALD'))),
    /platinum CARTRIDGE_ID differs from registry: 3/);
  assert.throws(() => audit(change('items', s => s.replace('ITEMS_COUNT,', 'ITEM_STORED = 874,\n    ITEMS_COUNT,'))),
    /unregistered item ITEM_STORED/);
});

test('unknown, cyclic and ambiguous expressions cannot pass as aliases', () => {
  assert.throws(() => audit(add('vars', '#define VAR_MISSING VAR_UNDECLARED')), /unknown or cyclic ID/);
  assert.throws(() => audit(add('vars', '#define VAR_LOOP VAR_LOOP')), /unknown or cyclic ID/);
  assert.throws(() => audit(add('flags', '#define FLAG_SHIFT (1 << 3)')), /missing \)|unsupported expression/);
  for (const file of ['flags', 'vars_frlg', 'opponents_johto', 'save'])
    assert.throws(() => audit(add(file, 'enum { EXTRA_ID = 1 };')), /unsupported enum at/);
  assert.throws(() => audit(add('flags', '#define FLAG_BLANK')), /ambiguous declaration/);
  assert.throws(() => audit(add('vars', '#if NEW_TARGET\n#define VAR_EXTRA 2\n#endif')), /unknown condition/);
});

test('registry drift, missing moves and changes to graphic ranges fail', () => {
  const doc = readFileSync('game/docs/contracts/id-registry.md', 'utf8');
  assert.throws(() => audit(read, doc.replace('| 912 |', '| 913 |')), /firered DAILY_FLAGS_START/);
  assert.throws(() => audit(change('tms_hms', s => s.replace('F(OVERHEAT)', 'F(ROAR)'))), /duplicate move/);
  assert.throws(() => audit(change('event_objects', s => s.replace('NUM_OBJ_EVENT_GFX,', 'OBJ_EVENT_GFX_EXTRA,\n    NUM_OBJ_EVENT_GFX,'))),
    /unexpected object graphics range/);
});

test('a missing owner, overlapping ranges or insufficient shared storage cannot pass', () => {
  const doc = readFileSync('game/docs/contracts/id-registry.md', 'utf8');
  assert.throws(() => audit(change('flags_johto', text => text.replace(/^#define FLAG_.*$/gm, ''))), /no declarations for flag\/flags_johto/);
  assert.throws(() => audit(read, doc.replace('flags_kanto | 5632-6399', 'flags_kanto | 5632-6400')), /overlapping ranges/);
  assert.throws(() => audit(change('save', text => text.replace('SAVE_VARS_COUNT  976', 'SAVE_VARS_COUNT  975'))), /exceed schema capacity/);
});

test('every claimed number has one owner and both old collisions are refused', () => {
  const doc = readFileSync('game/docs/contracts/id-registry.md', 'utf8');
  const edit = (from, to) => {
    assert.equal(doc.split(from).length, 2, from);
    return doc.replace(from, to);
  };
  assert.deepEqual(claims(doc), []);
  assert.deepEqual(claims(edit('| 0-767, block 1 | Sinnoh', '| 0-779 | Sinnoh')),
    ['Reserved flags 768-779: Sinnoh conflicts with Unova']);
  assert.deepEqual(claims(edit('| 30-63 | Sinnoh', '| 51-63 | Johto | Old claim |\n| 30-63 | Sinnoh')),
    ['Daily flags 51-63: Sinnoh conflicts with Johto']);
  assert.throws(() => audit(read, edit('| 0-767, block 1 | Sinnoh', '| 0-779 | Sinnoh')), /Sinnoh conflicts with Unova/);
  assert.deepEqual(claims(edit('| 160-319 | Sinnoh', '| 160-318 | Sinnoh')), ['Reserved variables 319-319: no owner']);
  assert.deepEqual(claims(edit('| 480-639 | Free', '| 480-638 | Free')), ['Reserved variables 639-639: no owner']);
});

test('a reversed, oversized, unreadable or missing claim is refused', () => {
  const doc = readFileSync('game/docs/contracts/id-registry.md', 'utf8');
  for (const range of ['319-160', '160-640', 'about 160', ''])
    assert.throws(() => claims(doc.replace('| 160-319 | Sinnoh', '| ' + range + ' | Sinnoh')), /impossible range|ambiguous claim/);
  assert.throws(() => claims(doc.replace('| 160-319 | Sinnoh |', '| 160-319 | |')), /ambiguous claim/);
  assert.throws(() => claims(doc.replace('## Daily flags', '## Daily')), /missing or repeated claims for Daily flags/);
});
