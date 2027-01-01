// Profiles (npc/profiles/<name>.json) give every agent its trainer, runtime, AI and purpose.
//   runs: 'world'  a World NPC inside the World Durable Object (always on, battles as the guest)
//         'runner' a dumb NPC on a browser console, run by `npm run npcs`
//         'mcp'    an LLM agent; `open {profile}` sets its slot, origin and speed
// Node only: the build compiles the World profiles into npc/world.gen.json for the Worker.
import { readdirSync, readFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
import { pinnedPlaza } from '../scripts/plaza.js';
import { inside } from './arena.js';
import { checkAi } from './ai.js';
import { encodeLead } from './lead.js';
import { slotPattern } from './commands.js';

const dir = fileURLToPath(new URL('./profiles/', import.meta.url));
const keys = ['name', 'runs', 'purpose', 'enabled', 'local', 'ai', 'team', 'arena', 'spot', 'slot', 'origin', 'speed', 'boot', 'save'];

export function checkProfile(file, p, catalog) {
  const fail = (why) => {
    throw Error('npc/profiles/' + file + '.json: ' + why);
  };
  for (const key of Object.keys(p)) if (!keys.includes(key)) fail('unknown key ' + key);
  if (typeof p.name !== 'string' || !/^[A-Za-z0-9 _-]{1,14}$/.test(p.name)) fail('name is 1 to 14 letters or digits');
  if (!['world', 'runner', 'mcp'].includes(p.runs)) fail('runs is world, runner or mcp');
  if (typeof p.purpose !== 'string' || !p.purpose) fail('purpose says what the agent is for');
  if (p.enabled !== undefined && typeof p.enabled !== 'boolean') fail('enabled is true or false');
  if (p.local !== undefined && typeof p.local !== 'boolean') fail('local is true or false');
  try {
    checkAi(p.ai, p.runs);
  } catch (err) {
    fail(err.message);
  }
  if (p.arena !== undefined && typeof p.arena !== 'boolean') fail('arena is true or false');
  if (p.runs === 'world') {
    if (p.arena !== true && (!Array.isArray(p.team) || !p.team.length)) fail('a World NPC needs a team (its first member is the lead)');
    const s = p.spot;
    if (p.arena) {
      const { map, looks } = catalog;
      if (!s || s.map !== map.id || !inside(map.court, s.x, s.y) || p.team ||
          !looks.some(l => l.graphicsId === s.graphicsId) ||
          [...(p.ai?.patrol ?? []), ...(p.ai?.roam?.route ?? [])].some(([x, y]) => !inside(map.court, x, y)))
        fail('Plaza agents use a paired look and a patrol inside the court, with no story team');
      p = { ...p, spot: { ...s, map: map.value } };
    }
    if (!s || !['map', 'x', 'y', 'gender', 'facing'].every(k => Number.isInteger(p.spot[k]) && Math.abs(p.spot[k]) < 65536))
      fail('a World NPC needs a spot {map, x, y, gender, facing, place}');
    if (typeof s.place !== 'string') fail('spot.place is the place name shown in the roster');
  } else {
    if (p.team || p.spot || p.arena) fail('team and spot are for World NPCs; a console plays its own save');
    if (p.slot !== undefined && !new RegExp(slotPattern).test(p.slot)) fail('slot is a-z, 0-9 or -');
    if (p.runs === 'runner' && !p.slot) fail('a runner needs a slot that already holds a trainer');
    if (p.origin !== undefined && !/^https?:\/\/[\w.:-]+$/.test(p.origin)) fail('origin is like http://localhost:8787');
    if (p.speed !== undefined && ![1, 2, 4, 8].includes(p.speed)) fail('speed is 1, 2, 4 or 8');
    if (p.save !== undefined && (p.runs !== 'runner' || ![1, 2, 3, 4].includes(p.save))) fail('save is a synthetic trainer, 1 to 4, for a runner');
    if (p.boot !== undefined && !(Array.isArray(p.boot) && p.boot.every((b) => typeof b === 'string'))) fail('boot is a list of buttons');
  }
  return { file, enabled: true, ...p };
}

export function loadProfiles(catalog = pinnedPlaza()) {
  return readdirSync(dir)
    .filter((f) => f.endsWith('.json'))
    .sort()
    .map((f) => checkProfile(f.slice(0, -5), JSON.parse(readFileSync(dir + f, 'utf8')), catalog));
}

export function findProfile(name) {
  const p = loadProfiles().find((p) => p.file === name);
  if (!p) throw Error('No profile ' + name + '. Profiles: ' + loadProfiles().map((p) => p.file).join(', '));
  return p;
}

// World profiles with each lead encoded from the verified catalog's constants. A species or move
// the engine does not know fails the build.
export function worldProfiles(ids, catalog) {
  return loadProfiles(catalog)
    .filter((p) => p.runs === 'world')
    .map(({ file, name, purpose, enabled, local, ai, team, arena, spot }) => {
      let lead;
      try {
        if (!arena) lead = encodeLead(team[0], ids);
      } catch (err) {
        throw Error('npc/profiles/' + file + '.json: ' + err.message);
      }
      return { file, name, purpose, enabled, local: !!local, ai: ai ?? {}, spot, arena, lead };
    });
}
