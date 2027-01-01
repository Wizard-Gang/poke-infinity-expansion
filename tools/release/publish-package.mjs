// The sealed package and its report (#22), read once into memory. What was checked is exactly what is sent.
import { createHash } from 'node:crypto';
import { readFileSync } from 'node:fs';
import { join } from 'node:path';
import { verifyPackage } from './package.mjs';

export const sha256 = bytes => createHash('sha256').update(bytes).digest('hex');
export class Refusal extends Error {}
export function need(ok, message) {
  if (!ok) throw new Refusal(message);
}
export const isDigest = value => /^[0-9a-f]{64}$/.test(value ?? '');
// The provider takes these with the settings of a version, so the plan never lists them as files.
export const settingFiles = ['_headers', '_redirects'];
const sorted = list => [...list].sort();
const same = (a, b) => JSON.stringify(sorted(a)) === JSON.stringify(sorted(b));

function readFiles(dir, files) {
  return new Map(Object.entries(files).map(([name, { bytes, sha256: digest }]) => {
    need(name && !name.startsWith('/') && !name.split('/').includes('..'), 'The package names a file outside its folder: ' + name);
    const content = readFileSync(join(dir, name));
    need(content.length === bytes && sha256(content) === digest, 'The package was changed after it was tested: ' + name);
    return [name, content];
  }));
}

// `verify` measures the whole package against its own list and the games' contracts (#22), and returns package.json.
export function readPackage(dir, report, verify = verifyPackage) {
  const pack = verify(dir);
  need(report.format === 1, 'Unknown report format');
  need(report.digest === pack.digest && report.commit === pack.commit, 'The report is about another package');
  need(report.ready === true && report.problems?.length === 0, 'The report has unsolved problems');
  need(report.checks?.length > 0 && report.checks.every(({ passed, total }) => total > 0 && passed === total), 'The package did not pass every check');
  need(!report.usage?.some(({ state }) => state === 'over'), 'The upload would exceed a free allowance');
  need(report.destination?.version && report.destination.address, 'The report names no destination');
  const { plan } = report, site = readFiles(join(dir, 'site'), pack.site.files), service = readFiles(join(dir, 'service'), pack.service.files);
  need(isDigest(plan?.sha256) && ['upload', 'reuse'].includes(plan.service), 'The report has no usable plan');
  need(same([...plan.upload, ...plan.reuse], [...site.keys()].filter(name => !settingFiles.includes(name))), 'The plan does not cover the package');
  const planned = plan.upload.reduce((sum, name) => sum + site.get(name).length, 0) +
    (plan.service === 'upload' ? [...service.values()].reduce((sum, { length }) => sum + length, 0) : 0);
  need(plan.bytes === planned, 'The plan has a wrong transfer size');
  // A version holds the service, its settings and the list of site files together.
  need(plan.service === 'upload' || unchanged({ plan }), 'Changed site files need a new version, which includes the service');
  return { commit: pack.commit, digest: pack.digest, site, service, serviceDigest: pack.service.sha256, settings: pack.service.settings, plan, destination: report.destination };
}

export const unchanged = ({ plan }) => !plan.upload.length && !plan.remove.length && plan.service === 'reuse';
// Everything that an approval is bound to. Changing any of it needs a new approval.
export const subjectOf = ({ commit, digest, destination, plan }, issue) =>
  ({ kind: 'release', issue, address: destination.address, priorVersion: destination.version, commit, digest, plan: plan.sha256 });
