// Agent consoles for MCP clients (stdio). The tools are the shared commands (npc/commands.js)
// that browser consoles answer (npc/browser.js); dumb NPCs run the same commands from their
// fixed AI. profiles lists the agent profiles (npc/profiles/), and open {profile} applies one.
import { Server } from '@modelcontextprotocol/sdk/server/index.js';
import { StdioServerTransport } from '@modelcontextprotocol/sdk/server/stdio.js';
import { CallToolRequestSchema, ListToolsRequestSchema } from '@modelcontextprotocol/sdk/types.js';
import { commands, slotPattern } from '../npc/commands.js';
import { call, closeAll } from '../npc/browser.js';
import { findProfile, loadProfiles } from '../npc/profiles.js';

const slot = { type: 'string', pattern: slotPattern, default: 'agent-a', description: 'Agent console; each has its own account.' };
const tools = [
  ...commands
    .filter((c) => c.on.includes('browser'))
    .map((c) => ({
      name: c.name,
      description: c.description,
      inputSchema: {
        type: 'object',
        properties: { slot, ...c.params },
        required: c.required ?? [],
        additionalProperties: false,
      },
    })),
  {
    name: 'profiles',
    description: 'The agent profiles: each one’s trainer name, runtime (world NPC, runner NPC or MCP agent), slot and purpose.',
    inputSchema: { type: 'object', properties: {}, additionalProperties: false },
  },
];

async function run(name, args) {
  if (name === 'profiles')
    return loadProfiles().map(({ file, name, runs, purpose, enabled, slot }) => ({ profile: file, name, runs, purpose, enabled, slot }));
  const profile = name === 'open' && args.profile ? findProfile(args.profile) : undefined;
  if (profile && profile.runs === 'world') throw Error('World NPCs run inside the World, not on a console.');
  return call(name, args, profile);
}

const server = new Server({ name: 'wizardgang', version: '1.1.0' }, { capabilities: { tools: {} } });
server.setRequestHandler(ListToolsRequestSchema, () => ({ tools }));
server.setRequestHandler(CallToolRequestSchema, async ({ params }) => {
  try {
    const result = await run(params.name, params.arguments ?? {});
    if (result.image) return { content: [{ type: 'image', data: result.image, mimeType: 'image/png' }] };
    return { content: [{ type: 'text', text: JSON.stringify(result) }] };
  } catch (err) {
    return { isError: true, content: [{ type: 'text', text: err.message }] };
  }
});
async function shutdown() {
  await closeAll();
  process.exit(0);
}
process.stdin.on('close', shutdown);
process.on('SIGINT', shutdown);
process.on('SIGTERM', shutdown);
await server.connect(new StdioServerTransport());
