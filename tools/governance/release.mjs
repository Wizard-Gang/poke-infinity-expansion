import { execFileSync } from 'node:child_process';
import { appendFileSync } from 'node:fs';
import { api, list } from './api.mjs';
import { requireThat, versionPattern } from './policy.mjs';
import { base, freeze, repository } from './freeze.mjs';
import { readAttempts } from '../release/record.mjs';

const git = (...args) => execFileSync('git', args, { encoding: 'utf8' }).trimEnd();
const env = process.env;
const sha = env.GITHUB_SHA;
const number = Number(env.RELEASE_ISSUE);
requireThat(env.GITHUB_REPOSITORY === repository && env.GITHUB_REF === 'refs/heads/main' &&
  env.GITHUB_REF_PROTECTED === 'true' && env.GITHUB_RUN_ATTEMPT === '1' &&
  git('rev-parse', 'HEAD') === sha, 'Protected main dispatch required');
requireThat(Number.isSafeInteger(number) && number > 0, 'Invalid issue number');
const run = await api('/actions/runs/' + env.GITHUB_RUN_ID);
requireThat(run.head_sha === sha && String(run.id) === env.GITHUB_RUN_ID, 'Dispatch mismatch');
const tags = git('tag', '--list', 'v*', '--sort=-v:refname').split('\n').filter(Boolean);
requireThat(tags.every(tag => versionPattern.test(tag)), 'Unexpected version tag');
requireThat(git('rev-list', '--max-parents=0', sha) === base && !git('ls-tree', base), 'Unexpected bootstrap tree');
const report = await freeze({
  run, issue: await api('/issues/' + number), actor: Number(env.GITHUB_ACTOR_ID),
  history: git('rev-list', '--first-parent', sha).split('\n'),
  tags: tags.map(version => ({ version, sha: git('rev-parse', version + '^{commit}') })), attempts: await readAttempts(),
  live: env.LIVE_RECORD, get: api, list, message: hash => git('show', '-s', '--format=%B', hash),
});
report.tools = { node: process.version, git: git('--version') };
appendFileSync(env.GITHUB_STEP_SUMMARY, '## Candidate only\n\n' + JSON.stringify(report, null, 2)
  .replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;').split('\n').map(l => '    ' + l).join('\n') + '\n');
// Only bounded machine fields cross the public jobs API. Never forward free text.
appendFileSync(env.GITHUB_OUTPUT, 'receipt=' + [report.action, number, report.sha, report.issueDigest, report.previous].join(' ') + '\n');
