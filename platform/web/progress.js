import { block3Chunk, flashProblem, gzip, hasNativeSave, isSector, pack, saveProfile, sectorCounter, sectorData, unpack, writeFooter } from './save-check.js';

async function openStore() {
  const db = await new Promise((resolve, reject) => {
    const req = indexedDB.open('wizardgang-progress', 1);
    req.onupgradeneeded = () => req.result.createObjectStore('saves');
    req.onsuccess = () => resolve(req.result);
    req.onerror = () => reject(req.error);
  });
  return (key, data) =>
    new Promise((resolve, reject) => {
      const tx = db.transaction('saves', data ? 'readwrite' : 'readonly');
      const store = tx.objectStore('saves');
      const req = data ? store.put(data, key) : store.get(key);
      tx.oncomplete = () => resolve(req.result);
      tx.onabort = () => reject(tx.error);
    });
}

// A save file as SAVE would write it over flash, from the parts of a fieldSave reply.
export function cartridgeSave(flash, [block3, ...parts], profile) {
  const { flashSize, sectorSize, sectors } = profile;
  const out = new Uint8Array(Math.max(flashSize, flash?.length ?? 0)).fill(255);
  if (flash) out.set(flash);
  const view = new DataView(out.buffer);
  let counter = 0;
  for (let i = 0; i < sectors; i++)
    if (isSector(view, i * sectorSize, profile)) counter = Math.max(counter, sectorCounter(view, i * sectorSize, profile));
  counter++;
  parts.forEach((data, id) => {
    const at = id * sectorSize;
    out.fill(0, at, at + sectorSize);
    out.set(data, at);
    out.set(block3.subarray(id * block3Chunk, (id + 1) * block3Chunk), at + sectorData(profile));
    writeFooter(view, at, profile, id, counter);
  });
  return out;
}

async function takeLock(key) {
  let release;
  let request;
  const held = new Promise((r) => {
    release = r;
  });
  await new Promise((resolve, reject) => {
    request = navigator.locks.request(key, { ifAvailable: true }, (lock) => {
      if (!lock) return reject(Error('This trainer is already open in another tab.'));
      resolve();
      return held;
    });
    request.catch(reject);
  });
  return () => {
    release();
    return request;
  };
}

const entryKey = (build, account) => build.saveId + ':account-' + account;
// Field snapshots stay on this device every 15 s of play; the account gets one at most every
// 2 minutes of play, on the in-game SAVE, and when the tab is hidden or closed.
export const cloudInterval = 120000;
// Browsers cap the body of a request that outlives its page at 64 KiB.
const keepaliveLimit = 65536;
export async function openProgress({ build, account, fresh, request, report, canCapture = () => true, ownSave = () => null }) {
  const key = entryKey(build, account), profile = saveProfile(build);
  const release = await takeLock('wg:' + key);
  try {
    const store = await openStore();
    const path = 'slots/' + build.saveId;
    let entry = await store(key);
    // Validate before retrying a dirty upload or replacing an existing slot.
    let saved = entry ? await unpack(entry.body, build) : null;
    // A save that was cut off never goes up and never boots. The account's last good one replaces it.
    const damaged = !!saved && !!flashProblem(saved.sav, profile);
    if (damaged) {
      await store(key + ':recovery', entry);
      entry = saved = null;
    }
    const upload = async (target, blob, revision, leaving = false) => {
      // The account keeps the gzipped body as it arrives.
      const body = await gzip(blob);
      const headers = { 'X-Revision': String(revision), 'Content-Type': 'application/octet-stream', 'Content-Encoding': 'gzip' };
      // Leaving: within the limit the upload finishes after the page is gone. A larger save goes
      // normally; this device's dirty copy finishes it on the next open.
      const keepalive = leaving && body.size <= keepaliveLimit;
      const response = await request(path, target, { method: 'PUT', body, keepalive, headers });
      return (await response.json()).revision;
    };
    // An upload whose reply was lost may have reached the account. `sent` is the entry it carried. Once a
    // newer checkpoint replaces that entry, its exact bytes stay beside the new ones as `pending`.
    let sent = null;
    // The server acknowledges an identical retry, so the pending write is settled before the newest one goes up.
    const uploadEntry = async (leaving) => {
      if (entry.pending) {
        try {
          entry.revision = await upload(account, entry.pending, entry.revision, leaving);
        } catch (err) {
          // Refused, so it never landed. The newest checkpoint still can.
          if (err.status !== 422) throw err;
        }
        delete entry.pending;
        await store(key, entry);
      }
      try {
        entry.revision = await upload(account, entry.body, entry.revision, leaving);
      } catch (err) {
        if (!(err.status >= 400 && err.status < 500)) sent = entry;
        throw err;
      }
      sent = null;
      entry.dirty = false;
      await store(key, entry);
    };
    if (entry?.dirty) {
      try {
        await uploadEntry();
      } catch (err) {
        if (err.status !== 409 && err.status !== 422) throw err;
        await store(key + ':recovery', entry);
        report((err.status === 409 ? 'A newer account save exists.' : 'Your account did not accept the save on this device.') +
          ' Your previous local checkpoint was kept.');
      }
    }
    const remote = await request(path, account, {
      headers:
        entry?.revision && !entry.dirty ? { 'If-None-Match': '"' + entry.revision + '"' } : {},
    });
    const revision = Number(remote.headers.get('X-Revision'));
    if (remote.status !== 304 && revision && (entry?.dirty || revision !== entry?.revision)) {
      const body = await remote.blob();
      saved = await unpack(body, build);
      entry = { body, revision };
      await store(key, entry);
    }
    if (damaged) report('The save on this device was damaged' + (saved ? ', so your last good account save was loaded.' : ' and your account has no other. It was set aside.'));
    if (fresh) saved = null;
    if (saved && saved.rom !== build.hash && !hasNativeSave(saved.sav, profile)) {
      throw Object.assign(Error('This checkpoint needs the previous cartridge.'), { code: 'OLD_CHECKPOINT' });
    }
    let edited = !saved,
      blocked = '',
      queue = Promise.resolve(),
      slot,
      lastPush = 0,
      lastNative,
      place = saved?.place || build.world;
    function prepare(core) {
      const bytes = saved?.sav.length ? saved.sav : null;
      // This file is private to the running emulator. IndexedDB owns the durable, scoped copy.
      const savePath = '/session.sav';
      if (bytes) core.FS.writeFile(savePath, bytes);
      else if (core.FS.analyzePath(savePath).exists) core.FS.unlink(savePath);
      lastNative = bytes;
      return savePath;
    }
    function writeSlot(core) {
      if (!core.saveState(1)) throw Error('Could not create a checkpoint.');
      if (!slot) {
        const dir = core.filePaths().saveStatePath;
        const names = core.FS.readdir(dir).filter((f) => f.endsWith('.ss1'));
        // The game runs with a unique filename on each boot.
        const name = names.find((f) =>
          f.includes(
            core.gameName
              .split('/')
              .pop()
              .replace(/\.gba$/, ''),
          ),
        );
        if (!name) throw Error('Could not find this game’s checkpoint.');
        slot = dir + '/' + name;
      }
      return slot;
    }
    async function restore(core, read) {
      if (saved?.rom !== build.hash || !saved.state.length) return;
      const end = Date.now() + 15000;
      while (!read()) {
        if (Date.now() > end) throw Error('Timed out restoring the game.');
        await new Promise((r) => setTimeout(r, 50));
      }
      core.pauseGame();
      core.FS.writeFile(writeSlot(core), saved.state);
      if (!core.loadState(1)) throw Error('Could not restore this checkpoint.');
      saved = null;
      core.resumeGame();
      return true;
    }
    async function save(core, read, force, flush, leaving) {
      // Recheck at execution time. A queued pagehide can run after LINEUP
      // but before the engine leaves the field, even with changed flash.
      if (canCapture()) await take(core, read(), force);
      if (blocked) {
        if (force || flush) throw Error(blocked);
        return;
      }
      // The pending checkpoint is always from the field, so it can go up during a battle too.
      if (entry?.dirty && (force || flush || leaving || Date.now() - lastPush >= cloudInterval))
        await push(leaving);
    }
    // A snapshot comes only from the field while the player can walk: never a battle, a shared
    // match, a script or the swirl into a battle, so a reload resumes just outside them.
    async function take(core, state, force) {
      const sav = core.getSave() || new Uint8Array();
      // The in-game Save menu can finish writing flash before the player returns to the field.
      const nativeChanged =
        hasNativeSave(sav, profile) && !flashProblem(sav, profile) &&
        sav.subarray(0, profile.flashSize).some((value, index) => value !== lastNative?.[index]);
      const field = state?.mode === 1 && state.free && !state.battle;
      const snapshot = field && (edited || force || nativeChanged);
      if (snapshot || nativeChanged) {
        // On localhost a field snapshot carries a save as fresh as its state (web/app.js).
        const flash = (snapshot && ownSave()) || sav;
        // The game is still writing this save. Keep the last good one and look again.
        if (flashProblem(flash, profile)) {
          if (force) throw Error('The game is still saving. Try again in a moment.');
          return;
        }
        const bytes = snapshot ? core.FS.readFile(writeSlot(core)) : new Uint8Array();
        place = state?.place || place;
        const body = pack(build, place, flash, bytes);
        const next = { body, revision: entry?.revision || 0, dirty: true };
        const pending = entry?.pending || (sent && sent.body);
        if (pending) next.pending = pending;
        edited = false;
        try {
          await store(key, next);
        } catch (err) {
          edited = true;
          throw err;
        }
        entry = next;
        lastNative = sav.slice();
      } else if (force && !field) {
        throw Error('Return to the field to save your game.');
      }
    }
    async function push(leaving = false) {
      lastPush = Date.now();
      try {
        await uploadEntry(leaving);
      } catch (err) {
        if (err.status === 409)
          blocked = 'Another device saved this trainer. New progress stays on this device only. Reload to open the account’s save.';
        else if (err.status === 401)
          blocked = 'You were signed out. New progress stays on this device. Reload to sign in and sync it.';
        // The notice stays up, because the game goes on and later checkpoints no longer reach the account.
        if (blocked) report(blocked, true);
        throw Error(blocked || 'Saved on this device. Cloud sync will retry.');
      }
    }
    return {
      hasData: !!saved,
      prepare,
      restore,
      release,
      changed() {
        edited = true;
      },
      checkpoint(core, read, force = false, flush = false, leaving = false) {
        const task = queue.then(() => save(core, read, force, flush, leaving));
        queue = task.catch(() => {});
        return task;
      },
    };
  } catch (err) {
    await release();
    throw err;
  }
}
