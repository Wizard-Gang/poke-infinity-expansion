import { DurableObject } from 'cloudflare:workers';
import { flashOnly, gunzip, gzip } from '../web/save-check.js';

const minute = 60000;
export const sessionSeconds = 365 * 86400;

// Hash prefixes distribute short-lived passkey ceremonies and link codes.
export class IdentityShard extends DurableObject {
  constructor(ctx, env) {
    super(ctx, env);
    this.sql = ctx.storage.sql;
    this.sql.exec(`CREATE TABLE IF NOT EXISTS flows
      (id TEXT PRIMARY KEY, kind TEXT, proof TEXT, owner TEXT, subject TEXT, expires INTEGER, tries INTEGER);
      CREATE INDEX IF NOT EXISTS expiry ON flows(expires);
      DROP TABLE IF EXISTS emails;
      DROP TABLE IF EXISTS cooldowns`);
  }

  begin(id, kind, proof, owner, subject) {
    const now = Date.now();
    this.sql.exec('DELETE FROM flows WHERE expires <= ?', now);
    this.sql.exec(
      'INSERT INTO flows VALUES (?,?,?,?,?,?,0)',
      id,
      kind,
      proof,
      owner,
      subject,
      now + (kind === 'link' ? 5 : 2) * minute,
    );
  }

  consume(id, owner) {
    return this.ctx.storage.transactionSync(() => {
      const flow = this.sql
        .exec('SELECT * FROM flows WHERE id=? AND owner=? AND expires>?', id, owner, Date.now())
        .toArray()[0];
      if (flow) this.sql.exec('DELETE FROM flows WHERE id=?', id);
      return flow || null;
    });
  }
}

// One object owns one player's credentials, sessions and save slots.
// An account with no passkey is anonymous: only its session cookies and link codes reach it.
// A session that just used a passkey or link code stays confirmed for five minutes.
export class PlayerAccount extends DurableObject {
  constructor(ctx, env) {
    super(ctx, env);
    this.sql = ctx.storage.sql;
    this.sql.exec(`CREATE TABLE IF NOT EXISTS sessions (digest TEXT PRIMARY KEY, expires INTEGER);
      CREATE TABLE IF NOT EXISTS passkeys (id TEXT PRIMARY KEY, publicKey BLOB, counter INTEGER);
      CREATE TABLE IF NOT EXISTS slots (saveId TEXT PRIMARY KEY, revision INTEGER, layout TEXT, schema INTEGER,
        rom TEXT, place TEXT, digest TEXT, flash TEXT, savedAt INTEGER, bytes BLOB, previousAt INTEGER, previous BLOB);
      CREATE TABLE IF NOT EXISTS confirmed (digest TEXT PRIMARY KEY, until INTEGER);
      DROP TABLE IF EXISTS emails`);
  }

  valid(digest) {
    return !!this.sql
      .exec('SELECT 1 FROM sessions WHERE digest=? AND expires>?', digest, Date.now())
      .toArray().length;
  }

  openSession(digest, confirmed) {
    this.sql.exec('DELETE FROM sessions WHERE expires<=?', Date.now());
    this.sql.exec('INSERT INTO sessions VALUES (?,?)', digest, Date.now() + sessionSeconds * 1000);
    if (confirmed) this.confirm(digest);
  }

  confirm(digest) {
    this.sql.exec('DELETE FROM confirmed WHERE until<=?', Date.now());
    this.sql.exec('INSERT OR REPLACE INTO confirmed VALUES (?,?)', digest, Date.now() + 5 * minute);
  }

  // An unkeyed trainer is open to its sessions; a keyed one only to a confirmed session.
  unlocked(digest) {
    return (
      !this.keyed() ||
      !!this.sql
        .exec('SELECT 1 FROM confirmed WHERE digest=? AND until>?', digest, Date.now())
        .toArray().length
    );
  }

  logout(digest) {
    this.sql.exec('DELETE FROM sessions WHERE digest=?', digest);
    this.sql.exec('DELETE FROM confirmed WHERE digest=?', digest);
  }

  addKey(credential) {
    return !!this.sql.exec(
      'INSERT OR IGNORE INTO passkeys VALUES (?,?,?)',
      credential.id,
      credential.publicKey,
      credential.counter,
    ).rowsWritten;
  }

  keyed() {
    return !!this.sql.exec('SELECT 1 FROM passkeys LIMIT 1').toArray().length;
  }

  key(id) {
    return this.sql.exec('SELECT * FROM passkeys WHERE id=?', id).toArray()[0] || null;
  }

  advance(id, previous, next) {
    return !!this.sql.exec(
      'UPDATE passkeys SET counter=? WHERE id=? AND counter=?',
      next,
      id,
      previous,
    ).rowsWritten;
  }

  // One slot per cartridge. `bytes` is the current checkpoint and `previous` the last save the cartridge
  // held before it, without its mGBA state. Both are gzipped checkpoints that passed the whole-save check.
  listSlots(token) {
    if (!this.valid(token)) return { status: 401 };
    return { slots: this.sql.exec('SELECT saveId,revision,layout,schema,rom,place,savedAt,previousAt FROM slots').toArray() };
  }

  readSlot(token, saveId, cachedRevision) {
    if (!this.valid(token)) return { status: 401 };
    if (cachedRevision && this.slot(saveId)?.revision === cachedRevision)
      return { status: 304, revision: cachedRevision };
    return this.sql.exec('SELECT revision,bytes FROM slots WHERE saveId=?', saveId).toArray()[0] || { revision: 0 };
  }

  readPrevious(token, saveId) {
    if (!this.valid(token)) return { status: 401 };
    return this.sql.exec('SELECT previous AS bytes FROM slots WHERE saveId=?', saveId).toArray()[0] || {};
  }

  slot(saveId) {
    return this.sql.exec('SELECT revision,digest,flash,savedAt FROM slots WHERE saveId=?', saveId).toArray()[0];
  }

  // `slot` is what inspect() in web/save-check.js found in the checkpoint, and `bytes` the gzipped checkpoint.
  async writeSlot(token, saveId, revision, slot, bytes) {
    if (!this.valid(token)) return { status: 401 };
    const old = this.slot(saveId);
    let previous = null;
    if ((old?.revision ?? 0) === revision) {
      // Field checkpoints repeat the flash of the last in-game SAVE. Only another save moves the good copy on.
      if (old?.flash && old.flash !== slot.flash) {
        const { bytes: before } = this.sql.exec('SELECT bytes FROM slots WHERE saveId=?', saveId).one();
        previous = await (await gzip(await flashOnly(await gunzip(new Blob([before]))))).arrayBuffer();
      }
      const values = [slot.layout, slot.schema, slot.rom, slot.place, slot.digest, slot.flash, Date.now(), bytes];
      // The copy above lets other requests run, so the write checks the revision again.
      const result = old
        ? this.sql.exec(
            `UPDATE slots SET revision=revision+1,layout=?,schema=?,rom=?,place=?,digest=?,flash=?,savedAt=?,bytes=?,
              previousAt=COALESCE(?,previousAt),previous=COALESCE(?,previous) WHERE saveId=? AND revision=?`,
            ...values, previous && old.savedAt, previous, saveId, revision)
        : this.sql.exec('INSERT OR IGNORE INTO slots VALUES (?,1,?,?,?,?,?,?,?,?,NULL,NULL)', saveId, ...values);
      if (result.rowsWritten) return { revision: revision + 1 };
    }
    // A retry after a lost response can acknowledge an already committed upload.
    const now = this.slot(saveId);
    return now?.revision === revision + 1 && now.digest === slot.digest ? { revision: revision + 1 } : { status: 409 };
  }
}
