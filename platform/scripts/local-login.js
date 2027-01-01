// The local dev server's login: any trainer name, no passphrase. Bundled only by scripts/local.js
// in dev mode, in place of api/local-login.js. A name always leads to the same account, and a new
// name gets a synthetic trainer called that, standing in the Plaza lobby.
import fixture from './local-trainer.json';
import { trainerFlash } from './local-trainer.js';
import { gzip, inspect, pack } from '../web/save-check.js';

export default async function (env, name) {
  const text = String(name).replace(/[^A-Za-z0-9]/g, '').slice(0, 7);
  if (!text) return crypto.randomUUID();
  const hash = new Uint8Array(await crypto.subtle.digest('SHA-256', new TextEncoder().encode('trainer:' + text.toLowerCase())));
  hash[6] = (hash[6] & 15) | 64;
  hash[8] = (hash[8] & 63) | 128;
  const hex = Array.from(hash.subarray(0, 16), (b) => b.toString(16).padStart(2, '0')).join('');
  const account = hex.replace(/^(.{8})(.{4})(.{4})(.{4})(.{12})$/, '$1-$2-$3-$4-$5');
  const player = env.PLAYERS.getByName(account);
  const token = 'local-' + crypto.randomUUID();
  await player.openSession(token, false);
  const { save, build, profile } = fixture;
  if (!(await player.readSlot(token, build.saveId, 0)).revision) {
    const flash = trainerFlash(Uint8Array.from(atob(save), (c) => c.charCodeAt(0)), text, profile);
    const checkpoint = pack({ ...build, hash: 'local-trainer' }, 'Lobby', flash, new Uint8Array());
    const slot = await inspect(await checkpoint.arrayBuffer(), build.saveId, profile);
    if (slot.problem) throw Error(slot.problem);
    await player.writeSlot(token, build.saveId, 0, slot, await (await gzip(checkpoint)).arrayBuffer());
  }
  await player.logout(token);
  return account;
}
