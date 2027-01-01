// The provider client of the publisher. Only the Mac host makes one, with a token that Docker and the poller never get.
// It uploads site files that the provider lacks, adds a version next to the live one, and activates it as a separate step.
// It never creates storage, routes or bindings: a new version inherits every binding of the live one.
import { extname } from 'node:path';
import { isDeepStrictEqual } from 'node:util';
import { need, settingFiles, sha256 } from './publish-package.mjs';

const types = { '.html': 'text/html; charset=utf-8', '.css': 'text/css; charset=utf-8', '.js': 'text/javascript; charset=utf-8',
  '.mjs': 'text/javascript; charset=utf-8', '.json': 'application/json', '.wasm': 'application/wasm', '.gz': 'application/gzip',
  '.png': 'image/png', '.svg': 'image/svg+xml', '.woff2': 'font/woff2', '.txt': 'text/plain; charset=utf-8' };
// The provider's name for a file: up to 32 hex characters. The type belongs to it, because it is stored with the bytes.
export const assetHash = (name, bytes) => sha256(sha256(bytes) + extname(name)).slice(0, 32);

// The bindings that a package asks for, in the provider's words. The package has them as the Worker configuration does,
// and leaves out the address, which has to be the one that was approved.
function bindingsOf({ settings, destination }) {
  const { compatibility_date, compatibility_flags, migrations, durable_objects, ratelimits, assets, ...others } = settings;
  need(!Object.keys(others).length, 'The publisher does not know the service setting ' + Object.keys(others).join(', '));
  need(assets && compatibility_date && compatibility_flags, 'The package does not state its service settings');
  return [...(durable_objects?.bindings ?? []).map(binding => ({ type: 'durable_object_namespace', ...binding })),
    ...(ratelimits ?? []).map(binding => ({ type: 'ratelimit', ...binding })), ...assets?.binding ? [{ name: assets.binding, type: 'assets' }] : [],
    { name: 'APP_ORIGIN', type: 'plain_text', text: new URL(destination.address).origin }];
}

export function cloudflare({ account, service, token, players, fetch = globalThis.fetch }) {
  need(/^[0-9a-f]{32}$/.test(account ?? '') && /^[\w-]+$/.test(service ?? '') && token, 'The provider account, service or token is missing');
  const base = 'https://api.cloudflare.com/client/v4/accounts/' + account + '/workers', script = '/scripts/' + service;
  async function call(path, { method = 'GET', bearer = token, headers, body } = {}) {
    const response = await fetch(base + path, { method, body, redirect: 'error', signal: AbortSignal.timeout(120000),
      headers: { ...headers, Authorization: 'Bearer ' + bearer } });
    const answer = await response.json().catch(() => null);
    // Only the status and the code: a message of the provider can hold account details.
    if (!response.ok || answer?.success !== true)
      throw Error('The provider refused ' + method + ' (' + [response.status, ...(answer?.errors ?? []).map(({ code }) => code)].join(', ') + ')');
    return answer.result;
  }
  const json = value => ({ body: JSON.stringify(value), headers: { 'Content-Type': 'application/json' } });
  const deployed = async () => (await call(script + '/deployments')).deployments?.[0]?.versions ?? [];
  const versionOf = id => call(script + '/versions/' + id);
  // What addVersion attached. A version from another publisher has none of it.
  const attached = ({ annotations }) => {
    const [, digest = null, service = null] = /^Package ([0-9a-f]{64}), service ([0-9a-f]{64})$/.exec(annotations?.['workers/message'] ?? '') ?? [];
    return { digest, service };
  };
  // Null while traffic is split.
  async function liveVersion() {
    const live = await deployed();
    return live.length === 1 && live[0].percentage === 100 ? live[0].version_id : null;
  }

  return {
    // `active` is null while traffic is split. `players` is null when the count could not be read.
    async look() {
      const [active, online] = await Promise.all([liveVersion(), players().catch(() => null)]);
      return { active, players: Number.isSafeInteger(online) ? online : null };
    },
    // For the live check and the rollback plan (#25). These three only read.
    active: async () => Promise.all((await deployed()).map(async ({ version_id: version, percentage }) => ({ version, percentage, digest: attached(await versionOf(version)).digest }))),
    service: async version => attached(await versionOf(version)).service,
    // The versions that can still be activated, newest first.
    versions: async () => (await call(script + '/versions?deployable=true')).items.map(version => ({ version: version.id, digest: attached(version).digest })),
    // Asks which files are missing. The upload session changes nothing that is served.
    async open({ site }) {
      const files = new Map([...site].filter(([name]) => !settingFiles.includes(name)).map(([name, bytes]) => [name, assetHash(name, bytes)]));
      const manifest = Object.fromEntries([...files].map(([name, hash]) => ['/' + name, { hash, size: site.get(name).length }]));
      const { jwt, buckets } = await call(script + '/assets-upload-session', { method: 'POST', ...json({ manifest }) });
      const byHash = new Map([...files].map(([name, hash]) => [hash, name]));
      const missing = (buckets ?? []).map(bucket => bucket.map(hash => byHash.get(hash)));
      need(jwt && missing.flat().every(Boolean), 'The provider asked for an unknown file');
      return { jwt, buckets: missing, files, missing: [...files].filter(([, hash]) => buckets?.flat().includes(hash)).map(([name]) => name) };
    },
    // `sent` is told how many files and bytes each request carried.
    async upload({ site }, session, sent = () => {}) {
      let completion = session.buckets.length ? null : session.jwt;
      for (const bucket of session.buckets) {
        const body = new FormData();
        for (const name of bucket) {
          const hash = session.files.get(name);
          body.append(hash, new File([site.get(name).toString('base64')], hash, { type: types[extname(name)] ?? 'application/null' }), hash);
        }
        const result = await call('/assets/upload?base64=true', { method: 'POST', bearer: session.jwt, body });
        sent(bucket.length, bucket.reduce((sum, name) => sum + site.get(name).length, 0));
        completion = result?.jwt ?? completion;
      }
      need(completion, 'The provider did not confirm the upload');
      return completion;
    },
    // Do the approved settings fit the live service? Reads only, and returns the names of the live bindings.
    async fits({ settings, destination }) {
      const wanted = bindingsOf({ settings, destination });
      need(await liveVersion() === destination.version, 'The live version changed since the report');
      const { resources } = await versionOf(destination.version);
      // The new version takes the live bindings over, so every detail that the package states must already be live.
      // A package never holds a secret, and the provider doesn't show the value of one.
      const live = new Map(resources.bindings.map(binding => [binding.name, binding]));
      for (const binding of wanted)
        need(live.has(binding.name) && Object.entries(binding).every(([key, value]) => isDeepStrictEqual(live.get(binding.name)[key], value)),
          'The package has another setting than the live service for the binding ' + binding.name);
      for (const [name, { type }] of live)
        need(type === 'secret_text' || wanted.some(binding => binding.name === name), 'The live service has a binding that the package lacks: ' + name);
      need(resources.script_runtime?.migration_tag === settings.migrations?.at(-1)?.tag, 'The package needs a storage migration, which this publisher never runs');
      return [...live.values()].map(({ name, type }) => ({ name, type }));
    },
    // Adds the version without sending any traffic to it, and returns its ID.
    async addVersion(candidate, completion) {
      const { site, service: files, serviceDigest, settings, digest, destination } = candidate, live = await this.fits(candidate);
      const [main, ...others] = files.keys(), { binding, ...assets } = settings.assets;
      need(main && !others.length, 'Expected the service in one file');
      const module = (name, bytes, content_type) => ({ name, content_type, content_base64: bytes.toString('base64') });
      // Only this address of the provider can inherit from a named version. The older one always takes the newest version,
      // which may never have been live.
      const { id } = await call('/workers/' + service + '/versions?deploy=false', { method: 'POST', ...json({
        main_module: main, modules: [module(main, files.get(main), 'application/javascript+module'), ...settingFiles.filter(name => site.has(name)).map(name => module(name, site.get(name), 'text/plain'))],
        compatibility_date: settings.compatibility_date, compatibility_flags: settings.compatibility_flags,
        // The site files are new, so their binding is not taken from the live version.
        bindings: live.map(({ name, type }) => type === 'assets' ? { name, type } : { name, type: 'inherit', version_id: destination.version }),
        assets: { jwt: completion, config: assets },
        // The check of the live site (#25) reads both digests back.
        annotations: { 'workers/tag': digest.slice(0, 12), 'workers/message': 'Package ' + digest + ', service ' + serviceDigest } }) });
      return id;
    },
    async activate(version, { commit }) {
      await call(script + '/deployments', { method: 'POST', ...json({ strategy: 'percentage', versions: [{ version_id: version, percentage: 100 }],
        annotations: { 'workers/message': 'Commit ' + commit } }) });
    },
  };
}
