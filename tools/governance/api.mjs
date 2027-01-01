import { readFileSync } from 'node:fs';
import { requireThat } from './policy.mjs';

const repo = process.env.GITHUB_REPOSITORY || 'Wizard-Gang/poke-infinity-expansion';
requireThat(/^[\w.-]+\/[\w.-]+$/.test(repo), 'Invalid repository');
export const event = () => JSON.parse(readFileSync(process.env.GITHUB_EVENT_PATH, 'utf8'));
export async function api(path, method = 'GET', body, source = repo) {
  requireThat(/^[\w.-]+\/[\w.-]+$/.test(source) && (source === repo || method === 'GET'), 'Invalid source repository');
  const headers = { Accept: 'application/vnd.github+json', 'X-GitHub-Api-Version': '2022-11-28' };
  if (process.env.GITHUB_TOKEN) headers.Authorization = 'Bearer ' + process.env.GITHUB_TOKEN;
  const res = await fetch('https://api.github.com/repos/' + source + path, {
    headers, method, body: JSON.stringify(body), redirect: 'error', signal: AbortSignal.timeout(20000),
  });
  requireThat(res.ok, 'GitHub request failed (' + res.status + ')');
  return res.status === 204 ? null : res.json();
}

export async function list(path) {
  const rows = [];
  for (let page = 1; page <= 30; page++) {
    const items = await api(path + (path.includes('?') ? '&' : '?') + 'per_page=100&page=' + page);
    rows.push(...items);
    if (items.length < 100) return rows;
  }
  throw new Error('Too many entries to validate completely');
}
