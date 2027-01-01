// The command line of the publisher: npm run publish:site -- <step>. publish.mjs starts it, on the trusted Mac.
//   approve <request> <package>                        a release
//   publish <request> <package>
//   approve-rollback <request> <package> <live package>   back to an earlier package, with the request of that release
//   rollback <request> <package> <live package>
//   reconcile
//   reconcile-agent (direct node command only, see docs/publishing.md)
// A request is an entry of the Mac queue, such as 1234-1. A package is a sealed folder on this machine.
import { existsSync, readFileSync, statSync, writeFileSync } from 'node:fs';
import { homedir } from 'node:os';
import { isAbsolute, join, resolve } from 'node:path';
import { createInterface } from 'node:readline/promises';
import * as github from '../governance/api.mjs';
import { siteReader } from './live.mjs';
import { verifyPackage } from './package.mjs';
import { cloudflare } from './publish-cloudflare.mjs';
import { loadRollback, readDestination, savedCheck } from './publish-live.mjs';
import { need, Refusal } from './publish-package.mjs';
import { attemptRecord, loadRelease, queuedRequest } from './publish-record.mjs';
import { openState } from './publish-state.mjs';
import { approve, approveRollback, hostProblems, publish, reconcile, rollback } from './publish.mjs';
import { buildReport, summary } from './report.mjs';

const steps = { approve: 2, publish: 2, 'approve-rollback': 3, rollback: 3, reconcile: 0, 'reconcile-agent': 0 };
const json = file => JSON.parse(readFileSync(file, 'utf8'));

// config.json in the private folder of the publisher. A message names a setting and never its value.
export function readSettings(dir) {
  const file = join(dir, 'config.json');
  need(existsSync(file), 'The private settings are missing');
  need((statSync(file).mode & 0o077) === 0, 'Other users of this machine can read the private settings. Run chmod 600 on them');
  let settings;
  try { settings = json(file); } catch { need(false, 'The private settings are not readable'); }
  const text = value => typeof value === 'string' && value !== '';
  const right = { address: value => text(value) && URL.canParse(value) && new URL(value).protocol === 'https:' && new URL(value).origin === value,
    account: value => /^[0-9a-f]{32}$/.test(value ?? ''), service: value => /^[\w-]+$/.test(value ?? ''), token: text, githubToken: text,
    queue: value => text(value) && isAbsolute(value) && existsSync(value) };
  const wrong = Object.keys(right).filter(name => !right[name](settings?.[name]));
  need(!wrong.length, 'Missing or wrong in the private settings: ' + wrong.join(', '));
  return settings;
}

// Takes the private values out of a text, because an error of the system can name a folder.
const redact = (text, { account, token, githubToken, queue }, dir) =>
  [token, githubToken, account, queue, dir, homedir()].reduce((safe, value) => safe.replaceAll(value, '[private]'), String(text));

async function askOwner(text) {
  need(process.stdin.isTTY && process.stdout.isTTY, 'The approval has to be typed in a terminal');
  const terminal = createInterface({ input: process.stdin, output: process.stdout });
  try { return await terminal.question(text); } finally { terminal.close(); }
}
// Loaded only here, because it needs the packages of platform/.
const visitWorld = async (address, build) => (await import('../../platform/scripts/release.js')).online(address, build);

// `host` is what publish.mjs found out about this process, and `dir` is the private folder. The others are for tests.
export async function run([step, ...args], { host, dir, say = console.log, ask = askOwner, gh = github, fetch, read, visit = visitWorld,
  verifyDir = verifyPackage, now = Date.now, recording = {} }) {
  need(Object.hasOwn(steps, step ?? '') && args.length === steps[step], 'Usage: approve|publish <request> <package>, approve-rollback|rollback <request> <package> <live package>, reconcile or reconcile-agent');
  const settings = readSettings(dir), { address, account, service, token, githubToken, queue } = settings;
  const recoveryHost = step === 'reconcile-agent' ? () => ({ ...host, config: readSettings(dir) }) : undefined;
  if (recoveryHost) {
    const problems = hostProblems(recoveryHost(), step, now());
    need(!problems.length, problems.join('. '));
    const get = fetch ?? globalThis.fetch;
    fetch = (url, options) => {
      need(options?.method === 'GET', 'Reconciliation allows provider reads only');
      return get(url, options);
    };
  }
  try {
    // api.mjs reads it at every request.
    if (gh === github) process.env.GITHUB_TOKEN = githubToken;
    read ??= siteReader(address);
    // The World admits only visitors that name the live build. During a rollback the site may not serve it, so the package does.
    let liveBuild = async () => JSON.parse(await read('build.json'));
    const provider = cloudflare({ account, service, token, fetch, players: async () => visit(address, await liveBuild()) });
    const state = openState(dir, now), date = () => new Date(now()), records = { gh, now: date, ...recording };
    const common = { host, state, provider, now, ask, verify: savedCheck({ provider, read, verifyDir, now: date }) };
    const done = ({ outcome, record }) => {
      say({ live: 'The version is live and verified.', stopped: 'The earlier version is still live. The attempt is closed.', 'already live': 'This package is already live. Nothing was sent.' }[outcome]);
      need(record !== 'missing', 'The record on GitHub is incomplete. Reconcile to repair it');
      return outcome;
    };
    if (step === 'reconcile' || recoveryHost) return done(await reconcile({ ...common, recoveryHost, record: attemptRecord(records) }));

    const prepared = queuedRequest(queue, args[0]), { issue } = prepared, [pack, live] = args.slice(1).map(path => resolve(path));
    if (step.endsWith('rollback')) {
      liveBuild = async () => json(join(live, 'site/build.json'));
      const parts = { ...common, ...loadRollback({ from: live, to: pack, prepared, issue, address, provider, verifyDir, ...records }), verify: common.verify };
      if (step === 'rollback') return done(await rollback(parts));
      await approveRollback(parts);
    } else {
      // Seen again for each step. The approval names the plan, so a site that changed in between needs a new one.
      const manifest = verifyDir(pack), before = await readDestination({ address, provider, pkg: manifest, gh, read, now: date });
      const checks = existsSync(pack + '.checks.json') ? json(pack + '.checks.json') : null;
      const report = buildReport({ manifest, build: json(join(pack, 'site/build.json')), checks, destination: before, now: date() });
      writeFileSync(pack + '.report.json', JSON.stringify(report, null, 2) + '\n', { mode: 0o600 });
      if (!report.ready) say(summary(report));
      const parts = { ...common, ...loadRelease(pack, prepared, issue, { verify: verifyDir, ...records }), saved: { package: pack, before } };
      if (step === 'publish') return done(await publish(parts));
      await approve({ ...parts, report: summary(report) });
    }
    say('Approved once. Run ' + step.replace('approve-', '').replace('approve', 'publish') + ' with the same arguments.');
    return 'approved';
  } catch (error) {
    // The error of a damaged file shows a part of it.
    if (error instanceof SyntaxError) throw new Refusal('A file of the queue, the package or an earlier step is not valid JSON');
    error.message = redact(error.message, settings, dir);
    throw error;
  }
}
