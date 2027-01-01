// Connects the publisher with the check of the live site and the rollback plan (#25). Nothing here writes to a provider or to GitHub.
import * as github from '../governance/api.mjs';
import { destination, judge, observe } from './live.mjs';
import { verifyPackage } from './package.mjs';
import { need } from './publish-package.mjs';
import { attemptRecord, checkPreparation, releaseRequest } from './publish-record.mjs';
import { liveAttempt, readAttempts } from './record.mjs';
import { planRollback } from './recover.mjs';

const names = (...packages) => packages.flatMap(({ site }) => Object.keys(site.files));

// The active version, with the commit and digest of the last verified attempt if the provider's version carries that digest.
async function recorded(provider, gh) {
  const live = liveAttempt(await readAttempts(gh)), active = await provider.active();
  need(active.length === 1, 'Traffic is split between versions');
  const [{ version, digest }] = active;
  return live && digest === live.digest ? { version, commit: live.commit, digest } : { version, commit: null, digest: null };
}

// destination.json for the report of a package.
export async function readDestination({ address, provider, pkg, gh = github, ...options }) {
  const live = await recorded(provider, gh);
  return destination(await observe({ address, provider, names: names(pkg), ...options }), live.digest ? [live] : []);
}

// `verify` of the publisher. `before` is the destination from before the attempt.
export const liveCheck = ({ pkg, before, provider, ...options }) => async ({ subject: { commit, digest }, prior, version, activatedAt = null }) =>
  judge({ pkg, attempt: { commit, digest, previous: prior }, version, activatedAt, before,
    seen: await observe({ address: before.address, provider, names: names(pkg, before), ...options }) });

// The same from what publish.mjs saved with the attempt, so it also works after a restart.
export const savedCheck = ({ verifyDir = verifyPackage, ...options }) => async attempt => {
  const { package: dir, before } = attempt.saved;
  return liveCheck({ pkg: verifyDir(dir), before: { ...before, version: attempt.subject.priorVersion }, ...options })(attempt);
};

// `plan` of a rollback from the sealed package `live` to `target`. It reads the provider and the records and not the site, because
// a site that needs a rollback may not answer as it should.
export const rollbackPlan = ({ live, target, address, provider, gh = github }) => async () => {
  const { version, digest } = await recorded(provider, gh), versions = await provider.versions();
  const earlier = versions.find(found => found.digest === target.digest && found.version !== version);
  // A version keeps its own list of site files, so the provider holds them for as long as it holds the version.
  return planRollback({ live, target: { version: earlier?.version, package: target }, destination: { address, version, digest },
    versions: versions.map(found => found.version), held: Object.values(target.site.files).map(file => file.sha256) });
};

// Everything that approveRollback and rollback need besides the state and the provider. `prepared` and `issue` are those of the
// release to go back to.
export function loadRollback({ from, to, prepared, issue, address, provider, gh = github, verifyDir = verifyPackage, read, ...deps }) {
  const live = verifyDir(from), target = verifyDir(to);
  checkPreparation(prepared, target, issue);
  return { issue, plan: rollbackPlan({ live, target, address, provider, gh }), request: releaseRequest(prepared, gh), record: attemptRecord({ prepared, gh, ...deps }),
    // The live package says what was served before. The site itself may answer wrongly.
    saved: { package: to, before: { address, commit: live.commit, digest: live.digest, site: live.site, service: { sha256: live.service.sha256 } } },
    verify: savedCheck({ provider, verifyDir, ...read && { read } }) };
}
