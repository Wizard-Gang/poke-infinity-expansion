import {
  generateRegistrationOptions,
  generateAuthenticationOptions,
  verifyRegistrationResponse,
  verifyAuthenticationResponse,
} from '@simplewebauthn/server';
import { sessionSeconds } from './storage.js';
import { gzip, inspect } from '../web/save-check.js';
// null in every deployed Worker. Only `npm run dev` swaps in scripts/local-login.js.
import localLogin from './local-login.js';

const uuid = /^[0-9a-f]{8}-[0-9a-f]{4}-4[0-9a-f]{3}-[89ab][0-9a-f]{3}-[0-9a-f]{12}$/;
const encoder = new TextEncoder();
const hash = async (value) =>
  Array.from(new Uint8Array(await crypto.subtle.digest('SHA-256', encoder.encode(value))), (byte) =>
    byte.toString(16).padStart(2, '0'),
  ).join('');
const json = (body, status = 200) =>
  Response.json(body, { status, headers: { 'Cache-Control': 'no-store' } });
const problem = (status, error) => json({ error }, status);
const denied = () => problem(401, 'Sign-in could not be verified. Please try again.');
const scope = '/api/v1/';
function cookie(req, name) {
  const key = cookieName(req, name);
  return (
    req.headers
      .get('Cookie')
      ?.split(/;\s*/)
      .find((c) => c.startsWith(key + '='))
      ?.slice(key.length + 1) || ''
  );
}
// Cookies ignore the port, so each local server keeps its own.
const LOCAL = ['localhost', '127.0.0.1', '[::1]'];
function cookieName(req, key) {
  const { hostname, port } = new URL(req.url);
  return LOCAL.includes(hostname) && port ? key + '_' + port : key;
}
function setCookie(response, req, key, value, seconds) {
  const secure = new URL(req.url).protocol === 'https:' ? '; Secure' : '';
  response.headers.append(
    'Set-Cookie',
    cookieName(req, key) +
      '=' +
      value +
      '; Path=' +
      scope +
      '; HttpOnly; SameSite=Strict; Max-Age=' +
      seconds +
      secure,
  );
  return response;
}
async function body(req, max) {
  const reader = req.body?.getReader();
  if (!reader) throw new RangeError();
  const chunks = [];
  let size = 0;
  for (;;) {
    const { value, done } = await reader.read();
    if (done) break;
    size += value.length;
    if (size > max) {
      await reader.cancel();
      throw new RangeError();
    }
    chunks.push(value);
  }
  return new Blob(chunks).arrayBuffer();
}
async function session(req, env) {
  const [account, token] = cookie(req, 'wg_session').split('.');
  if (!uuid.test(account) || !uuid.test(token)) return null;
  const player = env.PLAYERS.getByName(account);
  const digest = await hash(token);
  return (await player.valid(digest)) ? { account, digest, player } : null;
}
const limited = async (req, env, kind) =>
  !(await env.AUTH_LIMIT.limit({ key: kind + ':' + (req.headers.get('CF-Connecting-IP') || 'local') }))
    .success;
const busy = () => problem(429, 'Too many requests. Try again in a minute.');
const owner = (current) => (current ? current.account + '.' + current.digest : '');
// Passkeys and link codes confirm the session that used them, so it can add keys or link devices.
async function signed(req, env, account, current, confirmed = false) {
  const result = setCookie(json({ account }), req, 'wg_flow', '', 0);
  if (current?.account === account) {
    if (confirmed) await current.player.confirm(current.digest);
    return result;
  }
  const token = crypto.randomUUID();
  await env.PLAYERS.getByName(account).openSession(await hash(token), confirmed);
  // Signing in to another account leaves this device's previous trainer behind.
  if (current) await current.player.logout(current.digest);
  return setCookie(result, req, 'wg_session', account + '.' + token, sessionSeconds);
}
const unconfirmed = () =>
  problem(403, "Use this trainer's passkey first, or a link code from a device that has it.");
async function begin(req, env, current, data) {
  const kind = data.operation;
  if (!['register', 'login'].includes(kind)) return problem(400, 'Choose an available sign-in method.');
  if (await limited(req, env, 'passkey')) return busy();
  // A keyed trainer adds another passkey only from a session that proved it holds a key.
  if (kind === 'register' && current && !(await current.player.unlocked(current.digest)))
    return unconfirmed();
  const nonce = crypto.randomUUID();
  const id = await hash(nonce);
  const rpID = new URL(req.url).hostname;
  const subject = current?.account || crypto.randomUUID();
  const options =
    kind === 'register'
      ? await generateRegistrationOptions({
          rpID,
          rpName: 'WizardGang',
          userID: encoder.encode(subject),
          userName: 'Trainer ' + subject.slice(0, 8),
          attestationType: 'none',
          authenticatorSelection: { residentKey: 'required', userVerification: 'required' },
        })
      : await generateAuthenticationOptions({ rpID, userVerification: 'required' });
  await env.IDENTITY.getByName(id.slice(0, 2)).begin(id, kind, options.challenge, owner(current), subject);
  return setCookie(json(options), req, 'wg_flow', id.slice(0, 2) + '.' + nonce, 120);
}
async function finish(req, env, current, data) {
  const [bucket, nonce] = cookie(req, 'wg_flow').split('.');
  if (!/^[a-f0-9]{2}$/.test(bucket) || !uuid.test(nonce)) return denied();
  const flow = await env.IDENTITY.getByName(bucket).consume(await hash(nonce), owner(current));
  if (!flow || flow.kind === 'link') return denied();
  const url = new URL(req.url);
  const checks = {
    response: data,
    expectedChallenge: flow.proof,
    expectedOrigin: url.origin,
    expectedRPID: url.hostname,
    requireUserVerification: true,
  };
  let account;
  try {
    if (flow.kind === 'register') {
      const result = await verifyRegistrationResponse(checks);
      if (!result.verified) return denied();
      account = flow.subject;
      if (!(await env.PLAYERS.getByName(account).addKey(result.registrationInfo.credential)))
        return denied();
    } else {
      account = atob(data.response.userHandle.replace(/-/g, '+').replace(/_/g, '/'));
      if (!uuid.test(account)) return denied();
      const player = env.PLAYERS.getByName(account);
      const key = await player.key(data.id);
      if (!key) return denied();
      const result = await verifyAuthenticationResponse({
        ...checks,
        credential: { ...key, publicKey: new Uint8Array(key.publicKey) },
      });
      if (
        !result.verified ||
        !(await player.advance(key.id, key.counter, result.authenticationInfo.newCounter))
      )
        return denied();
    }
  } catch {
    return denied();
  }
  return signed(req, env, account, current, true);
}

// A link code moves this device's trainer to another device for five minutes. It has eight
// characters from 32 that cannot be misread (no 0, O, 1 or I); guesses are rate limited per IP.
const alphabet = '23456789ABCDEFGHJKLMNPQRSTUVWXYZ';
const linkSeconds = 300;
async function linkStart(req, env, current) {
  if (!current) return denied();
  if (await limited(req, env, 'link')) return busy();
  if (!(await current.player.unlocked(current.digest))) return unconfirmed();
  const code = Array.from(crypto.getRandomValues(new Uint8Array(8)), (b) => alphabet[b & 31]).join('');
  const id = await hash(code);
  await env.IDENTITY.getByName(id.slice(0, 2)).begin(id, 'link', '', '', current.account);
  return json({ code, seconds: linkSeconds });
}
async function linkVerify(req, env, current, data) {
  if (await limited(req, env, 'link')) return busy();
  const code = typeof data.code === 'string' ? data.code.toUpperCase().replace(/[^0-9A-Z]/g, '') : '';
  const id = /^[2-9A-HJ-NP-Z]{8}$/.test(code) ? await hash(code) : '';
  const flow = id && (await env.IDENTITY.getByName(id.slice(0, 2)).consume(id, ''));
  if (!flow || flow.kind !== 'link') return problem(401, 'That link code is wrong or has expired.');
  return signed(req, env, flow.subject, current, true);
}

// The save vault. Every body it takes or returns is one checkpoint, and none is stored unchecked.
const maxSave = 2 * 1024 * 1024;
async function unzip(bytes) {
  const unpacked = new Blob([bytes]).stream().pipeThrough(new DecompressionStream('gzip'));
  return body({ body: unpacked }, maxSave).catch((err) => {
    throw err instanceof RangeError ? err : new SyntaxError('Invalid save.');
  });
}
async function slots(req, path, current, profiles) {
  if (!current) return denied();
  const { player, digest } = current;
  if (path === 'slots') {
    if (req.method !== 'GET') return null;
    const list = await player.listSlots(digest);
    return list.status ? denied() : json({ slots: list.slots.filter(({ saveId }) => Object.hasOwn(profiles, saveId)) });
  }
  const [, saveId, action] = path.match(/^slots\/([a-z0-9-]+)(\/restore)?$/) || [];
  // Only this build's cartridges have a slot, and each is judged by its own profile.
  if (!saveId || !Object.hasOwn(profiles, saveId) || !(action ? ['POST'] : ['GET', 'PUT']).includes(req.method)) return null;
  if (req.method === 'GET') {
    const tag = req.headers.get('If-None-Match')?.match(/^"(\d{1,15})"$/);
    const row = await player.readSlot(digest, saveId, tag ? Number(tag[1]) : 0);
    if (row.status === 401) return denied();
    return new Response(row.bytes || null, {
      status: row.status || (row.revision ? 200 : 204),
      encodeBody: 'manual',
      headers: {
        'Cache-Control': 'private, no-store',
        'X-Revision': String(row.revision),
        ETag: '"' + row.revision + '"',
        'Content-Type': 'application/octet-stream',
        ...(row.bytes && { 'Content-Encoding': 'gzip' }),
      },
    });
  }
  const rev = req.headers.get('X-Revision');
  if (!/^(0|[1-9]\d{0,14})$/.test(rev)) return problem(400, 'Invalid save revision.');
  let packed;
  if (action) {
    const row = await player.readPrevious(digest, saveId);
    if (row.status) return denied();
    if (!row.bytes) return problem(404, 'There is no earlier save to restore.');
    packed = row.bytes;
  } else {
    packed = await body(req, maxSave);
    if (!packed.byteLength) return problem(400, 'Empty save.');
  }
  // The 2 MB limit applies to the unpacked save, and only gzip's own magic is unpacked.
  const view = new Uint8Array(packed);
  const zipped = (action || req.headers.get('Content-Encoding') === 'gzip') && view[0] === 0x1f && view[1] === 0x8b;
  const bytes = zipped ? await unzip(packed) : packed;
  const slot = await inspect(bytes, saveId, profiles[saveId]);
  if (slot.problem) return problem(422, slot.problem);
  if (!zipped) packed = await (await gzip(new Blob([bytes]))).arrayBuffer();
  const result = await player.writeSlot(digest, saveId, Number(rev), slot, packed);
  return result.status ? problem(result.status, 'Save or session changed. Reload to resume.') : json(result);
}

export async function playerApi(req, env, profiles) {
  const url = new URL(req.url);
  const path = url.pathname.slice(scope.length);
  const local = LOCAL.includes(url.hostname);
  if (
    (!local && url.origin !== env.APP_ORIGIN) ||
    req.headers.get('X-Game') !== 'wizardgang-v1' ||
    (req.method !== 'GET' && req.headers.get('Origin') !== url.origin)
  )
    return problem(403, 'Invalid origin.');
  const current = await session(req, env);
  if (path === 'session' && req.method === 'GET')
    return json({
      account: current?.account || null,
      keyed: !!current && (await current.player.keyed()),
      ...(local && localLogin && { names: true }),
    });
  // The first Press Start mints an anonymous account. Passkeys later become its keys.
  if (path === 'session' && req.method === 'POST') {
    if (current) return json({ account: current.account, keyed: await current.player.keyed() });
    if (local && localLogin) {
      const { name } = JSON.parse(new TextDecoder().decode(await body(req, 1024)));
      return signed(req, env, name ? await localLogin(env, name) : crypto.randomUUID(), null);
    }
    if (await limited(req, env, 'session')) return busy();
    return signed(req, env, crypto.randomUUID(), null);
  }
  if (req.headers.get('X-Profile') !== (current?.account || 'local'))
    return problem(401, 'The active trainer changed. Return to the title screen.');
  if (path === 'logout' && req.method === 'POST') {
    if (current) await current.player.logout(current.digest);
    return setCookie(json({}), req, 'wg_session', '', 0);
  }
  try {
    if (path === 'slots' || path.startsWith('slots/')) {
      const response = await slots(req, path, current, profiles);
      if (response) return response;
    }
    if (
      req.method === 'POST' &&
      ['link/start', 'link/verify', 'passkeys/options', 'passkeys/verify'].includes(path)
    ) {
      const data = JSON.parse(new TextDecoder().decode(await body(req, 32768)));
      if (!data || typeof data !== 'object') return problem(400, 'Invalid sign-in request.');
      if (path === 'link/start') return linkStart(req, env, current);
      if (path === 'link/verify') return linkVerify(req, env, current, data);
      return path === 'passkeys/verify'
        ? finish(req, env, current, data)
        : begin(req, env, current, data);
    }
  } catch (err) {
    if (err instanceof RangeError) return problem(413, 'Request exceeds size limit.');
    if (err instanceof SyntaxError) return problem(400, 'Invalid request.');
    throw err;
  }
  return problem(404, 'Unknown endpoint.');
}
