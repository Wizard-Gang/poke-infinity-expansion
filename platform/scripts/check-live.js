// A fresh boot of the pinned ROM in headless Chrome. No account, Worker, save or persistent browser profile.
import { readFileSync } from 'node:fs';
import { checkPlatform } from './check-platform.js';
import { hostInput } from './host-input.js';

const { rom, host, manifest } = await hostInput(process.argv[2] || JSON.parse(readFileSync('profiles/emerald.json')).handoff);
await checkPlatform({ rom, host, manifest });
