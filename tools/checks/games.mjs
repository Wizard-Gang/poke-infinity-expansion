// Builds one supported game from this commit and checks it against docs/contracts/targets.json:
//   node tools/checks/games.mjs <target>
// Compares the target list, interface, catalog, save layout and size, then runs the target's native tests.
// The build stays on this machine. Only digests, sizes and test counts are printed.
import { execFileSync } from 'node:child_process';
import { appendFileSync, mkdirSync, readdirSync, readFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';
import { catalogTests, runFile } from './platform.mjs';
import { cartridges } from '../../platform/web/cartridges.js';
import { releaseProfiles } from '../../platform/scripts/candidate.js';
import { battleCase, compareBehavior } from './behavior.mjs';
import { buildKey } from '../../platform/scripts/game.js';

const root = fileURLToPath(new URL('../../', import.meta.url)), platform = join(root, 'platform');
const read = file => JSON.parse(readFileSync(file, 'utf8'));
export const readContract = () => read(join(root, 'docs/contracts/targets.json'));

// Every game that a release ships has a contract, and every contract is for a game that it ships.
export function checkTargetNames(contract, shipped) {
  const wanted = Object.keys(contract.targets);
  if (!wanted.length) throw Error('The contract names no target');
  const missing = wanted.filter(name => !shipped.includes(name)), extra = shipped.filter(name => !wanted.includes(name));
  if (missing.length) throw Error('A release does not ship ' + missing.join(', '));
  if (extra.length) throw Error('No contract for ' + extra.join(', '));
  if (new Set(shipped).size !== shipped.length) throw Error('A release ships a target twice');
}

// Read the same release order and artifact mapping as the site builder. Do not
// stage a ROM or promote a Makefile-only target into the release.
export function readRegistrations(revision) {
  const text = file => readFileSync(join(root, file), 'utf8');
  const engine = [...text('game/Makefile').matchAll(/^\s*BUILD_NAME\s*[:?]=\s*(\w+)\s*$/gm)].map(m => m[1]);
  const header = text('game/include/host_interface.h').replace(/\\\r?\n/g, ' ');
  const bits = new Map([...header.matchAll(/^#define (HOST_CAP_\w+)\s+\(1 << (\d+)\)/gm)].map(m => [m[1], Number(m[2])]));
  const caps = /^#define HOST_CAPS\s+\(([^)]+)\)/m.exec(header)?.[1].split('|').map(name => bits.get(name.trim()));
  if (!caps?.length || caps.some(bit => bit === undefined || bit >= 32) || new Set(caps).size !== caps.length)
    throw Error('Unknown or duplicate host capability');
  const host = {
    major: Number(/^#define HOST_MAJOR\s+(\d+)$/m.exec(header)?.[1]),
    minor: Number(/^#define HOST_MINOR\s+(\d+)$/m.exec(header)?.[1]),
    capabilities: caps.reduce((mask, bit) => mask + 2 ** bit, 0),
  };
  const release = releaseProfiles.map(file => {
    const profile = read(join(platform, file));
    return { file, profile, key: buildKey(profile.artifact, revision) };
  });
  const saves = join(platform, 'profiles/saves');
  const slots = Object.fromEntries(readdirSync(saves).filter(file => file.endsWith('.json'))
    .map(file => [file.slice(0, -5), read(join(saves, file))]));
  return { engine, host, release, slots, layouts: read(join(root, 'game/tools/host/save_layouts.json')),
    pins: read(join(platform, 'test/fixtures/host-v1/builds.json')) };
}

export function checkTargets(contract, { engine, host, release, slots, layouts, pins }) {
  const names = release.map(({ key }) => key.target);
  checkTargetNames(contract, names);
  const targets = Object.values(contract.targets);
  for (const field of ['game', 'cartridge', 'saveId'])
    if (new Set(targets.map(t => t[field])).size !== targets.length) throw Error('Duplicate ' + field);
  for (const field of ['saveSchema', 'saveLayoutSha256'])
    if (new Set(targets.map(t => t[field])).size !== 1) throw Error('Different ' + field);
  for (const field of ['major', 'minor'])
    if (contract.interface[field] !== host[field]) throw Error('Host interface ' + field + ' mismatch');
  const [first, ...others] = release.map(entry => entry.profile);
  const site = cartridges({ ...first, others });
  for (const field of ['file', 'artifact']) {
    const values = release.map(entry => field === 'file' ? entry.file : entry.profile.artifact);
    if (values.some(value => !value) || new Set(values).size !== values.length)
      throw Error('Missing or repeated ' + field);
  }
  const handoffs = new Set();
  for (const [index, { file, profile, key }] of release.entries()) {
    const name = key.target, target = contract.targets[name], slot = slots[target.saveId];
    if (engine.filter(id => id === name).length !== 1) throw Error(name + ': expected one engine target');
    const build = key.flags.filter(flag => flag.startsWith('BUILD='));
    if (key.mode !== 'host' || !key.flags.includes('HOST=1') || build.length > 1 ||
        (build[0]?.slice(6) ?? engine[0]) !== name) throw Error(name + ': wrong host build flags');
    if (host.capabilities !== target.capabilities || (host.capabilities & 255) !== 255)
      throw Error(name + ': host capabilities mismatch');
    if (!profile || profile.id !== target.game || profile.saveId !== target.saveId || profile.saveSchema !== target.saveSchema ||
        profile.adapter !== release[0].profile.adapter || !profile.adapter || !profile.title || !profile.world)
      throw Error(name + ': invalid site profile ' + file);
    if (!target.game || !target.saveId || !Number.isInteger(target.cartridge) ||
        site.filter(item => item.id === target.game && item.saveId === target.saveId).length !== 1)
      throw Error(name + ': ambiguous site selection');
    const pin = pins[profile.handoff];
    if (!pin?.manifestSha256 || !pin.romSha256 || handoffs.has(profile.handoff)) throw Error(name + ': missing or repeated pin');
    handoffs.add(profile.handoff);
    if (Boolean(pin.catalogSha256) !== (target.catalog !== null) || (index > 0 && target.catalog !== null))
      throw Error(name + ': invalid catalog registration');
    if (layouts[name]?.saveSchema !== target.saveSchema || layouts[name]?.saveLayoutSha256 !== target.saveLayoutSha256)
      throw Error(name + ': missing or incompatible engine layout');
    if (slot?.schema?.value !== target.saveSchema || slot.cartridge?.value !== target.cartridge ||
        slot.layouts?.length !== 1 || slot.layouts[0] !== target.saveLayoutSha256)
      throw Error(name + ': missing or incompatible slot ' + target.saveId);
  }
  const extra = Object.keys(slots).filter(id => !targets.some(t => t.saveId === id));
  if (extra.length) throw Error('Unregistered save slots: ' + extra.join(', '));
  return { shipped: names, notShipped: engine.filter(name => !names.includes(name)) };
}

// The free end of a ROM is filled with 0xff, so the last other byte is a floor for what the manifest reports.
export function usedBytes(rom, reported) {
  let end = rom.length;
  while (end && rom[end - 1] === 0xff) end--;
  if (!Number.isInteger(reported) || reported < end || reported > rom.length) throw Error('The manifest reports a wrong ROM size');
  return reported;
}

export function compare(name, contract, { manifest, catalog, rom }) {
  const { interface: shared, size, targets } = contract, target = targets[name], problems = [], warnings = [];
  const expect = (what, actual, wanted) => {
    if (actual !== wanted) problems.push(what + ' is ' + actual + ', the contract has ' + wanted);
  };
  expect('Target', manifest.target, name);
  for (const field of ['major', 'minor', 'layoutSha256']) expect('Interface ' + field, manifest[field], shared[field]);
  for (const field of ['capabilities', 'saveSchema', 'saveLayoutSha256']) expect(field, manifest[field], target[field]);
  expect('Catalog version', catalog ? catalog.catalog?.major + '.' + catalog.catalog?.minor : null, target.catalog);
  if (catalog) expect('Catalog save schema', catalog.saveSchema, target.saveSchema);
  const used = usedBytes(rom, manifest.romBytes), mib = (used / 2 ** 20).toFixed(2) + ' MiB';
  if (used >= size.rejectBytes) problems.push('The ROM takes ' + mib + ', the limit is below ' + size.rejectBytes / 2 ** 20 + ' MiB');
  else if (used >= size.warnBytes) warnings.push('The ROM takes ' + mib + ' and is rejected from ' + size.rejectBytes / 2 ** 20 + ' MiB');
  return { problems, warnings, used };
}

// The test runner exits with 0 when a filter matches nothing, so its totals decide.
export function testCounts(log) {
  const end = log.replace(/\x1b\[\d*m/g, '').trimEnd().split('\n').slice(-12).join('\n');
  const count = word => Number(new RegExp('^- Tests ' + word + ':\\s+(\\d+)', 'm').exec(end)?.[1] ?? 0);
  const total = count('TOTAL'), passed = count('PASSED');
  return { total, passed, ok: total > 0 && passed === total };
}

export function runTests(filters, run) {
  if (!filters?.length) throw Error('The contract selects no native tests');
  const results = filters.map(filter => ({ filter, ...testCounts(run(filter)) }));
  const bad = results.filter(({ ok }) => !ok);
  if (bad.length) throw Error(bad.map(({ filter, passed, total }) =>
    total ? filter + ' tests: ' + passed + ' of ' + total + ' passed' : 'No test matches ' + filter).join('. '));
  return results;
}

async function check(name) {
  const contract = readContract();
  if (!Object.hasOwn(contract.targets, name)) throw Error('Expected one target of ' + Object.keys(contract.targets).join(', '));
  process.chdir(platform);
  const { gameBuild, make, sourceCommit } = await import('../../platform/scripts/game.js');
  const { stage } = await import('../../platform/scripts/stage.js');
  const revision = sourceCommit();
  const registrations = readRegistrations(revision);
  const { notShipped } = checkTargets(contract, registrations);
  if (notShipped.length) console.log('Engine targets not shipped: ' + notShipped.join(', '));
  const { profile, key, file } = registrations.release.find(entry => entry.key.target === name);

  // Staging builds the game and compares every byte with its pin.
  const { input } = await stage(profile, revision);
  const { problems, warnings, used } = compare(name, contract, input);
  const lines = [name + ' ' + input.host.romSha256, 'ROM ' + used + ' bytes, save schema ' + input.manifest.saveSchema];
  for (const text of warnings) console.log((process.env.GITHUB_ACTIONS ? '::warning::' : 'warning: ') + name + ': ' + text);
  if (problems.length) throw Error(problems.join('\n'));

  // Packaging checks the save profile, and the catalog's callers read what it writes.
  const out = join(platform, '.runs/check-' + name);
  const env = { ROM_PROFILE: file, WG_DIST: join(out, 'dist'),
    WG_WORLD_GEN: join(out, 'world.gen.json'), WG_PLAZA_GEN: join(out, 'plaza.gen.json') };
  mkdirSync(out, { recursive: true });
  execFileSync(process.execPath, ['scripts/build.js'], { env: { ...process.env, ...env }, stdio: 'inherit' });
  if (input.catalog) {
    process.env.WG_PLAZA_GEN = env.WG_PLAZA_GEN;
    for (const file of catalogTests) {
      const { ok, passed, total, output } = runFile('test/' + file, platform);
      if (!ok) throw Error(file + ': ' + passed + ' of ' + total + ' passed\n' + output);
      lines.push(file + ': ' + passed + ' of ' + total + ' passed');
    }
  }

  // The tests build their own ROM without HOST=1, which would leave out their battle hook.
  const { dir } = gameBuild(profile, revision), flags = key.flags.filter(flag => flag !== 'HOST=1');
  const logs = new Map();
  for (const { filter, passed, total } of runTests([...contract.targets[name].tests, battleCase], filter => {
    const log = 'check-' + name + '-' + filter.replace(/\W+/g, '-') + '.log'; // A filter can be a test file.
    make(dir, log, 'check', 'TESTS=' + filter, ...flags);
    const output = readFileSync(join(dir, 'build', log), 'utf8');
    logs.set(filter, output);
    return output;
  })) lines.push(filter + ' tests: ' + passed + ' of ' + total + ' passed');
  lines.push(...compareBehavior(name, profile.id, revision, logs));
  console.log(lines.join('\n'));
  if (process.env.GITHUB_STEP_SUMMARY) appendFileSync(process.env.GITHUB_STEP_SUMMARY, lines.map(line => '- ' + line + '\n').join(''));
}

if (process.argv[1] && import.meta.url === pathToFileURL(resolve(process.argv[1])).href) {
  try {
    if (process.argv.length !== 3) throw Error('Usage: node tools/checks/games.mjs <target>');
    await check(process.argv[2]);
  } catch (error) {
    console.error(error.message);
    process.exitCode = 1;
  }
}
