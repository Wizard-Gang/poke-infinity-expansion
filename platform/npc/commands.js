// The one command API for every agent. LLM agents call these as MCP tools (scripts/mcp.js);
// dumb NPCs call the same commands from their fixed AI (npc/ai.js), on a browser console
// (npc/browser.js: the real client in headless Chrome) or a World console (npc/world.js: a
// server-side NPC inside the World Durable Object). Both consoles return the same state shape
// (npc/view.js).

export const buttons = ['up', 'down', 'left', 'right', 'a', 'b', 'start', 'select', 'l', 'r'];
export const chord = '^(' + buttons.join('|') + ')(\\+(' + buttons.join('|') + '))*$';
export const slotPattern = '^[a-z0-9-]{1,16}$';
const player = { type: 'string', description: 'A player id from state.players.' };

// on: which consoles answer the command. A World NPC has no ROM of its own, so it cannot press
// buttons, take pictures or share a battle; it walks with move instead.
export const commands = [
  {
    name: 'open',
    on: ['browser'],
    description:
      'Open the game in a headless Chrome console and wait for the title screen. The page signs in and joins the world first (a new console mints its own account). With profile, the profile sets the slot, origin and speed, and the result carries its purpose.',
    params: {
      origin: { type: 'string', default: 'http://localhost:8787', description: 'http://localhost:8787 or https://wizardgang.ai' },
      profile: { type: 'string', description: 'A profile name from the profiles tool.' },
    },
  },
  {
    name: 'press',
    on: ['browser'],
    description:
      'Press game buttons in order, as a player would; "a+b" presses buttons together. Hold a direction longer to walk further. Look at the screen before repeating A: on the naming screen A types letters. A Plaza match is played with buttons on the game’s own screens, from the team preview to the result. In any other shared battle only the host can press, and only A (to advance text).',
    params: {
      buttons: { type: 'array', items: { type: 'string', pattern: chord }, minItems: 1, maxItems: 40 },
      hold_ms: { type: 'integer', minimum: 30, maximum: 3000, default: 100 },
    },
    required: ['buttons'],
  },
  {
    name: 'screen',
    on: ['browser'],
    description: 'A picture of the game screen as the player sees it (the host’s frames while you are a guest or a spectator).',
  },
  {
    name: 'state',
    on: ['browser', 'world'],
    description: 'Structured state: field telemetry, players in the world, invite, shared battle with action choices, last result, notices.',
  },
  {
    name: 'set_speed',
    on: ['browser'],
    description: 'Set the game speed outside battles (battles always run at 1x).',
    params: { speed: { enum: [1, 2, 4, 8] } },
    required: ['speed'],
  },
  {
    name: 'move',
    on: ['world'],
    description: 'Stand on another tile of the same map (World NPCs only; consoles walk with press).',
    params: {
      x: { type: 'integer' },
      y: { type: 'integer' },
      facing: { type: 'integer', minimum: 1, maximum: 4 },
    },
    required: ['x', 'y'],
  },
  {
    name: 'invite',
    on: ['browser', 'world'],
    description: 'Invite a player to a duel, team battle or Battle Plaza match. Arena matches require both trainers to be checked in.',
    params: { player, mode: { enum: ['duel', 'coop', 'arena'] } },
    required: ['player', 'mode'],
  },
  { name: 'accept', on: ['browser', 'world'], description: 'Accept the open invite.' },
  { name: 'decline', on: ['browser', 'world'], description: 'Decline the open invite.' },
  {
    name: 'choose_move',
    on: ['browser', 'world'],
    description: 'Choose a move from state.battle.choices in a duel or team battle.',
    params: { option: { type: 'integer', minimum: 0, maximum: 15 } },
    required: ['option'],
  },
  { name: 'leave_battle', on: ['browser', 'world'], description: 'Leave (forfeit) the shared battle.' },
  {
    name: 'watch',
    on: ['browser'],
    description: 'Watch a player who is sharing a CPU or Battle Plaza battle.',
    params: { player },
    required: ['player'],
  },
  { name: 'stop_watching', on: ['browser'], description: 'Stop watching a shared CPU battle.' },
  {
    name: 'share',
    on: ['browser'],
    description: 'Start or stop sharing your own CPU battle.',
    params: { on: { type: 'boolean' } },
    required: ['on'],
  },
  { name: 'close', on: ['browser'], description: 'Leave the page (its autosave runs) and close the console.' },
];

export function command(name, consoleKind) {
  const c = commands.find((c) => c.name === name);
  if (!c) throw Error('Unknown command ' + name + '.');
  if (!c.on.includes(consoleKind))
    throw Error(consoleKind === 'world' ? name + ' is not available to a World NPC.' : name + ' works only for World NPCs.');
  return c;
}
