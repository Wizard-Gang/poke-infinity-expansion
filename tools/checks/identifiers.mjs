// Offline audit. Parse only the integer expressions used by the ID headers.
// Never evaluate a header as JavaScript or require a generated game checkout.
import { readFileSync } from 'node:fs';
import { pathToFileURL } from 'node:url';

const header = name => readFileSync('game/include/constants/' + name + '.h', 'utf8');
const registry = () => readFileSync('game/docs/contracts/id-registry.md', 'utf8');
const rows = text => text.replace(/\/\*[\s\S]*?\*\//g, comment => comment.replace(/[^\n]/g, ' '))
  .split('\n').map(line => line.split('//')[0].trim());

function integer(expression, lookup) {
  const tokens = expression.match(/0x[\da-f]+|\d+|[a-z_]\w*|\S/gi) ?? [];
  let i = 0;
  function atom() {
    const token = tokens[i++];
    if (token === '(') {
      const value = sum();
      if (tokens[i++] !== ')') throw Error('missing )');
      return value;
    }
    if (/^0\d/.test(token)) throw Error('ambiguous leading zero ' + token);
    if (/^\d/.test(token)) return Number(token);
    return lookup(token);
  }
  function product() {
    let value = atom();
    while (['*', '%'].includes(tokens[i])) value = tokens[i++] === '*' ? value * atom() : value % atom();
    return value;
  }
  function sum() {
    let value = product();
    while (['+', '-'].includes(tokens[i])) value += tokens[i++] === '+' ? product() : -product();
    return value;
  }
  const value = sum();
  if (i !== tokens.length || !Number.isSafeInteger(value)) throw Error('unsupported expression ' + expression);
  return value;
}

function definitions(read, target) {
  const red = target === 'firered';
  const defs = new Map();
  function define(name, expr, source) {
    const old = defs.get(name);
    if (old && old.expr !== expr) throw Error(name + ' redefined at ' + old.source + ' and ' + source);
    defs.set(name, { name, expr, source });
  }
  let index = 0;
  rows(read('rematches')).forEach((line, i) => {
    if (/^REMATCH_/.test(line)) {
      if (!/^REMATCH_\w+,?$/.test(line)) throw Error('ambiguous rematch ' + line);
      define(line.replace(',', ''), String(index++), 'rematches.h:' + (i + 1));
    }
  });
  const files = ['flags', 'vars', 'opponents', 'opponents_frlg', 'save',
    ...(red ? ['flags_frlg', 'vars_frlg'] : ['flags_kanto', 'flags_johto', 'flags_sinnoh', 'vars_kanto', 'vars_johto', 'vars_sinnoh',
      'opponents_johto', 'opponents_sinnoh'])];
  for (const file of files) {
    let active = true, condition = null, taken = false;
    rows(read(file)).forEach((line, i) => {
      const source = file + '.h:' + (i + 1);
      if (/^#ifndef GUARD_/.test(line)) return;
      if (line === '#if IS_FRLG' || line === '#if TESTING') {
        if (condition) throw Error('nested condition at ' + source);
        condition = line;
        active = taken = line === '#if IS_FRLG' && red;
      } else if (line === '#elif IS_HGSS' && condition === '#if IS_FRLG') {
        active = !taken && target === 'heartgold';
        taken ||= active;
      } else if (line === '#elif IS_DPPT' && condition === '#if IS_FRLG') {
        active = !taken && target === 'platinum';
        taken ||= active;
      } else if (line === '#else' && condition) {
        active = !taken;
      } else if (line === '#endif') {
        active = true;
        condition = null;
      } else if (/^#\s*(if|elif|else|undef)/.test(line)) throw Error('unknown condition at ' + source);
      else if (active) {
        // The audited flag, variable, trainer and cartridge headers declare
        // IDs as macros. A new enum needs an explicit parser like items.h.
        if (/\benum\b/.test(line)) throw Error('unsupported enum at ' + source);
        const match = /^#define\s+(\w+)\s+(.+)$/.exec(line);
        if (match) define(match[1], match[2], source);
        else if (/^#\s*define\s+(FLAG|VAR|TRAINER|CARTRIDGE)_/.test(line) && !line.startsWith('#define TRAINER_PARTNER('))
          throw Error('ambiguous declaration at ' + source);
      }
    });
    if (condition) throw Error('unterminated condition in ' + file);
  }
  const pending = new Set();
  function lookup(name) {
    const entry = defs.get(name);
    if (!entry || pending.has(name)) throw Error('unknown or cyclic ID ' + name);
    if (entry.id === undefined) {
      pending.add(name);
      try { entry.id = integer(entry.expr, lookup); }
      catch (err) { throw Error(entry.source + ' ' + name + ': ' + err.message); }
      pending.delete(name);
    }
    return entry.id;
  }
  return { defs, lookup };
}

export function collisions(entries) {
  const occupied = new Map(), problems = [];
  for (const entry of entries) {
    const { target, kind, id, name, source } = entry;
    const key = [target, kind, id].join('/');
    const label = name + ' at ' + source;
    if (occupied.has(key)) problems.push(key + ': ' + occupied.get(key) + ' conflicts with ' + label);
    else occupied.set(key, label);
  }
  return problems;
}

const markers = new Set(['TRAINER_REGISTERED_FLAGS_START', 'TRAINER_FLAGS_START', 'TRAINER_FLAGS_END',
  'FLAG_HIDDEN_ITEMS_START', 'CARTRIDGE_ID']);

function declarations(read, target) {
  const red = target === 'firered';
  const { defs, lookup } = definitions(read, target);
  const entries = [];
  for (const { name, source, expr } of defs.values()) {
    const [prefix] = name.split('_');
    const kind = { FLAG: 'flag', VAR: 'var', TRAINER: 'trainer', CARTRIDGE: 'cartridge' }[prefix];
    if (!kind || markers.has(name)) continue;
    if (red && kind === 'trainer' && source.startsWith('opponents.h:')) continue;
    const id = lookup(name);
    if (!id) {
      if (name === 'TRAINER_NONE' || name === 'CARTRIDGE_NONE') continue;
      if (/^(flags|vars)(_frlg)?[.]h:/.test(source) && expr === '0') continue;
      throw Error('invalid zero ID ' + name + ' at ' + source);
    }
    if (kind !== 'cartridge' && /^\w+$/.test(expr) && expr.startsWith(prefix + '_')) continue;
    if (red && source.startsWith('flags_frlg.h:') && (
      (id === 0x4002 && name === 'FLAG_SPECIAL_FLAG_UNUSED_0x4002') ||
      (id === 0x4004 && name === 'FLAG_SPECIAL_FLAG_UNUSED_0x4004'))) continue;
    entries.push({ target, kind, id, name, source });
  }
  return { entries, lookup, defs };
}

function items(read) {
  const entries = [], names = new Map();
  const lines = rows(read('items'));
  const end = lines.indexOf('ITEMS_COUNT,');
  if (end < 0 || lines[end + 1] !== 'ITEM_FIELD_ARROW = ITEMS_COUNT,') throw Error('missing item limit or field marker');
  for (const [i, line] of lines.slice(0, end).entries()) {
    if (!/^(ITEM_|FIRST_)/.test(line)) continue;
    const source = 'items.h:' + (i + 1);
    const match = /^(\w+)\s*=\s*(\w+),$/.exec(line);
    if (!match) throw Error('ambiguous item at ' + source);
    const [, name, expr] = match;
    const id = /^\d+$/.test(expr) ? Number(expr) : names.get(expr);
    if (names.has(name) || !Number.isInteger(id)) throw Error('unknown or repeated item ' + name + ' at ' + source);
    names.set(name, id);
    if (name.startsWith('FIRST_') || expr.startsWith('ITEM_')) continue;
    if (id > 873) throw Error('unregistered item ' + name + ' at ' + source);
    entries.push({ target: 'shared', kind: 'item', id, name, source });
  }
  const moves = rows(read('tms_hms'));
  for (const [kind, start, count, active] of [['TM', 582, 100, 95], ['HM', 682, 8, 8]]) {
    const at = moves.findIndex(line => line.startsWith('#define FOREACH_' + kind + '(F)'));
    const seen = new Set();
    for (let i = 1; i <= count; i++) {
      const slot = 'ITEM_' + kind + String(i).padStart(2, '0');
      if (names.get(slot) !== start + i - 1) throw Error('wrong slot ' + slot);
      if (i > active) continue;
      const move = /^F\((\w+)\)/.exec(moves[at + i])?.[1];
      if (!move || seen.has(move)) throw Error('missing or duplicate move at ' + slot);
      seen.add(move);
    }
    if (at < 0 || moves[at + active + 1]?.startsWith('F(')) throw Error('unexpected move count for ' + kind);
  }
  return entries;
}

function graphics(read) {
  const lines = rows(read('event_objects'));
  const end = lines.indexOf('NUM_OBJ_EVENT_GFX,');
  const objects = lines.slice(0, end).filter(line => line.startsWith('OBJ_EVENT_GFX_'));
  if (end < 0 || objects.length !== 388 || new Set(objects).size !== 388 ||
      objects.some(name => !/^OBJ_EVENT_GFX_\w+,$/.test(name)) ||
      !lines.some(line => /^#define OBJ_EVENT_GFX_VARS\s+\(NUM_OBJ_EVENT_GFX \+ 1\)$/.test(line)))
    throw Error('unexpected object graphics range');
  for (let n = 0; n < 16; n++) {
    const hex = n.toString(16).toUpperCase();
    const name = 'OBJ_EVENT_GFX_VAR_' + hex;
    if (!lines.some(line => line.replace(/\s+/g, ' ') === '#define ' + name + ' (OBJ_EVENT_GFX_VARS + 0x' + hex + ')'))
      throw Error('unexpected graphic ' + name);
  }
}

// The regional claims cover numbers that no header declares yet. Every number of
// a listed space has exactly one owner, so an overlap or a gap is a mistake.
const spaces = { Trainers: 4096, 'Reserved variables': 640, 'Reserved flags': 3072, 'Daily flags': 64 };

export function claims(doc = registry()) {
  const problems = [];
  for (const [name, size] of Object.entries(spaces)) {
    const parts = doc.split('\n## ' + name + '\n');
    if (parts.length !== 2) throw Error('missing or repeated claims for ' + name);
    const table = parts[1].split('\n## ')[0].split('\n').filter(line => line.startsWith('|')).slice(2);
    const ranges = table.map(line => {
      const cells = line.split('|').map(cell => cell.trim());
      const match = /^(\d+)(?:-(\d+))?(?:,.*)?$/.exec(cells[1]);
      if (!match || !cells[2]) throw Error('ambiguous claim for ' + name + ': ' + line);
      const low = Number(match[1]), high = Number(match[2] ?? match[1]);
      if (low > high || high >= size) throw Error('impossible range for ' + name + ': ' + cells[1]);
      return { low, high, owner: cells[2] };
    }).sort((a, b) => a.low - b.low);
    let next = 0, last;
    for (const row of ranges) {
      if (row.low < next) problems.push(name + ' ' + row.low + '-' + Math.min(next - 1, row.high) + ': ' +
        last.owner + ' conflicts with ' + row.owner);
      if (row.low > next) problems.push(name + ' ' + next + '-' + (row.low - 1) + ': no owner');
      if (row.high >= next) { next = row.high + 1; last = row; }
    }
    if (next < size) problems.push(name + ' ' + next + '-' + (size - 1) + ': no owner');
  }
  return problems;
}

const fields = ['FLAGS_COUNT', 'VARS_COUNT', 'MAX_TRAINERS_COUNT', 'DAILY_FLAGS_START',
  'RESERVED_FLAGS_START', 'RESERVED_VARS_START', 'CARTRIDGE_ID'];
const cartridges = ['FRLG', 'HGSS', 'EMERALD', 'PLATINUM', 'BLACK_WHITE', 'PLAZA'];
const held = 5; // The first cartridge ID that no target may select.

export function audit(read = header, doc = registry()) {
  const entries = items(read);
  const problems = [];
  graphics(read);
  const table = doc.split('\n').filter(line => line.startsWith('| ')).map(line => line.slice(2, -2).split(' | '));
  for (const target of ['emerald', 'firered', 'heartgold', 'platinum']) {
    const { entries: active, lookup, defs } = declarations(read, target);
    const limits = table.filter(row => row[0] === target && row.length === fields.length + 1);
    if (limits.length !== 1) throw Error('missing or ambiguous limits for ' + target);
    for (const [i, field] of fields.entries()) {
      const actual = defs.has(field) ? String(lookup(field)) : 'none';
      if (limits[0][i + 1] !== actual) problems.push(target + ' ' + field + ' differs from registry: ' + actual);
    }
    if (lookup('TRAINER_FLAGS_START') !== 1280 || lookup('TRAINER_FLAGS_END') !== 1279 + lookup('MAX_TRAINERS_COUNT') ||
        lookup('NUM_DAILY_FLAGS') !== 64) problems.push(target + ' trainer or daily flag range changed');
    const rangesByOwner = new Map();
    for (const [profile, kind, owner, spec] of table.filter(row => row.length === 4)) {
      if (profile !== target) continue;
      const key = kind + '/' + owner;
      if (rangesByOwner.has(key) || !/^\d+-\d+(,\d+-\d+)*$/.test(spec)) throw Error('ambiguous ranges for ' + key);
      const ranges = spec.split(',').map(range => range.split('-').map(Number));
      for (const [low, high] of ranges) {
        if (low > high) throw Error('reversed range for ' + key);
        for (const [other, intervals] of rangesByOwner)
          if (other.startsWith(kind + '/') && intervals.some(([a, b]) => low <= b && high >= a))
            throw Error(target + ' overlapping ranges for ' + key + ' and ' + other);
      }
      rangesByOwner.set(key, ranges);
    }
    for (const { kind, name, source, id } of active) {
      if (kind === 'cartridge') {
        const status = id < held ? 'Claimed' : 'Held';
        if (name !== 'CARTRIDGE_' + cartridges[id - 1] ||
            !table.some(row => row[0] === String(id) && row[2]?.startsWith(status)))
          problems.push('unregistered cartridge ' + name + ' at ' + source);
        continue;
      }
      const owner = source.split('.')[0];
      const ranges = rangesByOwner.get(kind + '/' + owner);
      if (!ranges?.some(([low, high]) => id >= low && id <= high))
        problems.push(target + '/' + kind + '/' + id + ': unregistered ' + name + ' at ' + source);
    }
    for (const key of rangesByOwner.keys())
      if (!active.some(row => row.kind + '/' + row.source.split('.')[0] === key))
        problems.push(target + ' has no declarations for ' + key);
    for (const [index, key] of cartridges.entries())
      if (lookup('CARTRIDGE_' + key) !== index + 1) problems.push('wrong cartridge ID for ' + key);
    if (lookup('FLAGS_COUNT') > lookup('SAVE_FLAGS_COUNT') || lookup('VARS_COUNT') > lookup('SAVE_VARS_COUNT'))
      problems.push(target + ' declarations exceed schema capacity');
    if (lookup('CARTRIDGE_ID') >= held) problems.push(target + ' selects a held cartridge');
    entries.push(...active);
  }
  problems.push(...collisions(entries), ...claims(doc));
  if (new Set(entries.filter(e => e.kind === 'item').map(e => e.id)).size !== 874)
    problems.push('incomplete item range 0-873');
  if (problems.length) throw Error(problems.join('\n'));
  return entries;
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href)
  console.log('Checked ' + audit().length + ' scoped assignments for Emerald, FireRed, HeartGold and Platinum');
