import { execFileSync } from 'node:child_process';
import { api } from './api.mjs';
import { mergedTitle, requireThat, subject, validateIssue } from './policy.mjs';

const sha = process.env.GITHUB_SHA;
const message = execFileSync('git', ['log', '-1', '--format=%B'], { encoding: 'utf8' }).trimEnd();
const title = mergedTitle(message, sha, await api('/commits/' + sha + '/pulls'));
const { number } = subject(title);
const issue = await api('/issues/' + number);
validateIssue(issue);
requireThat(issue.title === title, 'Merged subject differs from the issue');
console.log('Verified merge for issue', number);
