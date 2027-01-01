// Host catalog v1.0. Resolve names once at import, retaining the engine's IDs
// across changes to array order, enabled flags and presentation order.
function check(ok, field) {
  if (!ok) throw Error('Invalid Expansion catalog ' + field);
}

const uint = (n, max = 65535) => Number.isInteger(n) && n >= 0 && n <= max;
const list = (values, size) => Array.isArray(values) && values.length === size;
const unique = values => new Set(values).size === values.length;

function constants(catalog) {
  const ids = Object.create(null);
  for (const [table, prefix] of Object.entries({
    species: 'SPECIES_', moves: 'MOVE_', items: 'ITEM_', natures: 'NATURE_', types: 'TYPE_', abilities: 'ABILITY_',
  })) {
    const rows = catalog[table];
    check(rows && typeof rows === 'object' && !Array.isArray(rows) && Object.keys(rows).length, table);
    const used = new Set();
    for (const [key, row] of Object.entries(rows)) {
      check(uint(row?.id) && !used.has(row.id), table + ' ID');
      used.add(row.id);
      const aliases = row.aliases ?? [];
      check(Array.isArray(aliases), key);
      for (const name of [key, ...aliases]) {
        check(typeof name === 'string' && name.startsWith(prefix) && /^[A-Z0-9_]+$/.test(name) &&
          !Object.hasOwn(ids, name), table + ' key ' + name);
        ids[name] = row.id;
      }
    }
  }
  return ids;
}

function checkMap(map) {
  check(map && /^MAP_[A-Z0-9_]+$/.test(map.id) && uint(map.group, 255) && uint(map.num, 255) &&
    map.value === (map.group << 8 | map.num) && uint(map.width) && uint(map.height), 'map ID');
  for (const area of ['court', 'lobby']) {
    const b = map[area], entry = map[area + 'Entry'];
    check(b && entry && b.x0 === 0 && b.x1 === map.width - 1 &&
      uint(b.y0, b.y1) && uint(b.y1, map.height - 1) &&
      uint(entry.x, b.x1) && uint(entry.y, b.y1) && entry.y >= b.y0, area + ' bounds');
  }
  check(map.court.y0 === 0 && map.court.y1 + 1 === map.lobby.y0 &&
    map.lobby.y1 === map.height - 1, 'court/lobby boundary');
  // Where battles are acted out: side 0 looks east at side 1, on one row of the court.
  check(map.spots === undefined || (Array.isArray(map.spots) && map.spots.length && map.spots.length <= 4 &&
    map.spots.every(spot => list(spot, 2) && spot.every(p => uint(p?.x, map.court.x1) && uint(p.y, map.court.y1)) &&
      spot[0].y === spot[1].y && spot[0].x < spot[1].x && spot[0].facing === 4 && spot[1].facing === 3)), 'battle spots');
}

function checkLooks(looks) {
  check(Array.isArray(looks) && looks.length && unique(looks.map(l => l.graphicsId)) &&
    unique(looks.map(l => l.order)), 'appearance IDs');
  for (const look of looks) {
    check(uint(look.graphicsId, 65534) && look.trainerLook === look.graphicsId + 1 &&
      uint(look.order, looks.length - 1) && /^OBJ_EVENT_GFX_/.test(look.graphics) &&
      uint(look.frontPic?.id) && uint(look.backPic?.id) &&
      [look.frontPic, look.backPic].every(pic => /^TRAINER_/.test(pic.pic)), 'paired appearance');
  }
}

function checkFormat(f, c) {
  check(f?.battle === 'singles' && f.level === 50 && f.rentals === 6 && f.bans === 0 && f.picks === 3 &&
    f.pickOrder === 'ordered' && f.leadFirst === true, 'battle format');
  check(c?.movesPerRental === 4 && c.distinctMoves === true && c.evPerStat === 252 && c.evTotal === 510 &&
    c.ivMax === 31 && c.natureCount === 25 && c.abilitySlots === 3 && c.reservedMustBeZero === true &&
    c.duplicatesAcrossSlots === true && c.itemOptional === true && list(c.statOrder, 6) &&
    c.statOrder.join(',') === 'hp,atk,def,spe,spa,spd' && c.teamNameBytes === 10 && c.savedTeamSlots === 6 &&
    c.wire?.rentalBytes === 28 && c.wire.teamBytes === 180 && c.wire.byteOrder === 'little', 'build constraints');
}

// Encode only an enabled template. The last three bytes stay zero, including
// the two padding bytes now checked by STAGE_TEAM.
function encodeSet(rental, catalog, ids) {
  const { constraints: c } = catalog;
  const { id, species, template: t, legalMoves } = rental;
  const mon = catalog.species[species];
  check(mon?.enabled === true && ids[species] > 0 && t && Array.isArray(legalMoves) && unique(legalMoves) &&
    legalMoves.every(k => Object.hasOwn(catalog.moves, k) && ids[k] > 0), 'rental ' + id);
  check(list(t.moves, c.movesPerRental) && unique(t.moves) && t.moves.every(k => legalMoves.includes(k)), 'moves ' + id);
  check(t.item === null || (Object.hasOwn(catalog.items, t.item) && ids[t.item] > 0), 'item ' + id);
  check(Object.hasOwn(catalog.natures, t.nature) && uint(ids[t.nature], c.natureCount - 1), 'nature ' + id);
  check(mon.abilities.some(a => a.slot === t.abilitySlot), 'ability ' + id);
  const evs = c.statOrder.map(stat => t.evs?.[stat]);
  const ivs = c.statOrder.map(stat => t.ivs?.[stat]);
  check(evs.every(n => uint(n, c.evPerStat)) && evs.reduce((sum, n) => sum + n) <= c.evTotal &&
    ivs.every(n => uint(n, c.ivMax)), 'stats ' + id);
  const bytes = new Uint8Array(c.wire.rentalBytes);
  const view = new DataView(bytes.buffer);
  view.setUint16(0, t.item === null ? 0 : ids[t.item], true);
  t.moves.forEach((move, i) => view.setUint16(2 + 2 * i, ids[move], true));
  bytes.set([id, ids[t.nature], t.abilitySlot, ...evs, ...ivs], 10);
  return Array.from(bytes);
}

export function readCatalog(host, catalog) {
  check(catalog?.catalog?.major === 1 && catalog.catalog.minor === 0, 'version');
  check(catalog.revision === host.revision && catalog.romSha256 === host.romSha256, 'build identity');
  check([0, 2, 3, 4, 5, 6, 7].includes(catalog.saveSchema), 'native save schema');
  check(/^0x[0-9a-f]{8}$/.test(catalog.rulesDigest), 'rules digest');
  const { format, constraints, looks, map, rentals, presets } = catalog;
  checkFormat(format, constraints);
  checkMap(map);
  checkLooks(looks);
  const ids = constants(catalog);
  for (const table of ['species', 'moves']) {
    const keys = catalog.world?.[table];
    check(Array.isArray(keys) && unique(keys) && keys.every(k => Object.hasOwn(catalog[table], k) && ids[k] > 0),
      'World ' + table);
  }
  check(Object.keys(catalog.natures).length === constraints.natureCount &&
    Object.values(catalog.natures).every(n => n.id < constraints.natureCount), 'natures');
  for (const row of Object.values(catalog.species)) {
    check(Array.isArray(row.types) && row.types.length && row.types.every(k => Object.hasOwn(catalog.types, k)) &&
      Array.isArray(row.abilities) && unique(row.abilities.map(a => a.slot)) &&
      row.abilities.every(a => uint(a.slot, constraints.abilitySlots - 1) &&
        Object.hasOwn(catalog.abilities, a.ability)), 'species references');
  }
  for (const rows of [rentals, presets]) {
    check(Array.isArray(rows) && rows.length && unique(rows.map(r => r.id)) &&
      rows.every(r => uint(r.id, 255)), 'stable IDs');
  }
  const sets = [], names = [], teams = [];
  for (const rental of rentals) {
    check(typeof rental.enabled === 'boolean', 'enabled flag');
    if (!rental.enabled) continue;
    sets[rental.id] = encodeSet(rental, catalog, ids);
    names[rental.id] = catalog.species[rental.species].name;
  }
  for (const preset of presets) {
    check(typeof preset.valid === 'boolean', 'preset validity');
    if (!preset.valid) continue;
    check(list(preset.rentals, format.rentals) && preset.rentals.every(id => uint(id, 255) && sets[id]), 'preset ' + preset.id);
    teams[preset.id] = preset.rentals;
  }
  check(teams.length, 'playable presets');
  return { ids, plaza: { ...catalog, sets, names, teams } };
}
