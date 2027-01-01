// Runs before every shell command of an agent and refuses what only the product owner may do:
// publishing, provider changes, secrets, force pushes, release tags and deleting a repository.
// Only the exact reconcile-agent command may reach the publisher with ALLOW_PROD.
// The publisher checks the owner-issued grant. This hook reads only command text.
// The real limits are the GitHub rules, the credentials a session lacks, and the Mac publisher controls.
import { basename } from 'node:path';
import { pathToFileURL } from 'node:url';
import { commandOf, parse } from './shell.mjs';

// The only wrangler commands an agent may run: local ones and read-only lists.
const providerReads = /^($|(whoami|types|docs|help)$|(deployments|versions) (list|status|view)\b|(kv namespace|kv key|r2 bucket|d1|queues) list\b)/;
const managers = new Set(['npm', 'pnpm', 'yarn', 'bun']);
// Options that take their value as the next word, so that the value is not read as the command.
const valued = {
  npm: new Set(['--prefix', '-C', '--dir', '--cwd', '-w', '--workspace', '-F', '--filter', '-p', '--package']),
  wrangler: new Set(['-c', '--config', '--cwd', '-e', '--env', '--env-file', '--profile']),
  git: new Set(['-C', '-c', '--git-dir', '--work-tree', '--namespace']),
};

function wordsOf(tokens, options = new Set()) {
  const words = [];
  for (let i = 0; i < tokens.length; i++) {
    if (options.has(tokens[i])) i++;
    else if (!tokens[i].startsWith('-')) words.push(tokens[i]);
  }
  return words;
}

// "dev" takes options with values and nothing else, so its other words are left out. With --remote it runs at the provider.
function providerRead(rest) {
  const words = wordsOf(rest, valued.wrangler);
  if (words[0] === 'dev') return !rest.some(t => /^(-r|--remote)(=|$)/.test(t));
  return providerReads.test(words.join(' '));
}

function api(rest) {
  const flag = rest.findIndex(t => /^(-X|--method)$/.test(t));
  const named = flag >= 0 ? rest[flag + 1] : /^(?:-X|--method=)(.+)$/.exec(rest.find(t => /^(-X.|--method=)/.test(t)) ?? '')?.[1];
  const fields = rest.some(t => /^(-f|-F|--field|--raw-field|--input)/.test(t));
  const method = (named ?? (fields ? 'POST' : 'GET')).toUpperCase();
  if (method === 'GET') return null;
  const path = (rest.find(t => /^\/?(repos|orgs)\//.test(t)) ?? '').replace(/^\//, '').split('?')[0];
  if (method === 'DELETE' && /^repos\/[^/]+\/[^/]+$/.test(path)) return 'deleting a repository';
  if (/^repos\/[^/]+\/[^/]+\/releases(\/|$)/.test(path)) return 'changing a release';
  if (/\/(secrets|variables)(\/|$)/.test(path)) return 'changing a secret or variable';
  if (/\/rulesets(\/|$)|\/branches\/[^/]+\/protection/.test(path)) return 'changing the repository rules';
  if (/\/git\/(refs\/tags|tags)(\/|$)/.test(path) || rest.some(t => /^ref=refs\/tags\//.test(t))) return 'changing a release tag';
  if (/\/git\/refs\//.test(path) && rest.some(t => /^force=true$/.test(t))) return 'a force push';
  return null;
}

export function risky(tokens) {
  let [head = '', ...rest] = tokens;
  head = basename(head);
  if (head === 'export' && rest.some(t => /^ALLOW_PROD=/.test(t))) return 'allowing publication';
  if (['npx', 'pnpx', 'bunx'].includes(head)) [head = '', ...rest] = dropOptions(rest);
  else if (managers.has(head)) {
    const [verb, ...more] = wordsOf(rest, valued.npm);
    if (['exec', 'x', 'dlx'].includes(verb)) [head = '', ...rest] = dropOptions(rest.slice(rest.indexOf(verb) + 1));
    else {
      if (verb === 'publish') return 'publishing a package';
      const script = ['run', 'run-script'].includes(verb) ? more[0] : head === 'npm' ? undefined : verb;
      // Every manager but npm also runs an installed program by its name.
      if (head === 'npm' || !/^wrangler(@|$)/.test(script)) return script && /^(deploy|release|publish)(:|$)/.test(script) ? 'the ' + script + ' script' : null;
      [head, rest] = ['wrangler', rest.slice(rest.indexOf(script) + 1)];
    }
  }
  if (head === 'node') {
    const at = rest.findIndex(t => !t.startsWith('-'));
    const script = basename(rest[at] ?? '');
    if (script === 'release.js' && rest.includes('--publish')) return 'publishing the site';
    if (script === 'publish.mjs') return 'publishing the site';
    if (/^wrangler(\.js)?$/.test(script)) [head, rest] = ['wrangler', rest.slice(at + 1)];
  }
  head = head.replace(/^(wrangler)@.*$/, '$1');
  if (head === 'wrangler' && !providerRead(rest)) return 'a provider change';
  if (head === 'curl' && rest.some(t => t.includes('api.cloudflare.com')) &&
      rest.some(t => /^(-X|--request|-d|--data|--json|-F|--form|-T|--upload-file)/.test(t))) return 'a provider change';
  if (head === 'git') {
    const [verb, ...more] = wordsOf(rest, valued.git);
    if (verb !== 'push') return null;
    const args = rest.slice(rest.indexOf('push') + 1);
    if (args.some(t => /^(--force|--force-with-lease|--force-if-includes|--delete|--mirror|--prune)(=|$)|^-[a-z]*[fd][a-z]*$/.test(t)) || more.some(w => /^[+:]/.test(w)))
      return 'a force push or remote deletion';
    if (args.some(t => /^--(follow-)?tags$/.test(t)) || more.some(w => w === 'tag' || w.includes('refs/tags/'))) return 'pushing a release tag';
  }
  if (head === 'gh') {
    const [group, action] = wordsOf(rest, new Set(['-R', '--repo']));
    if (group === 'repo' && ['delete', 'archive', 'rename', 'edit'].includes(action)) return 'changing the repository itself';
    if (group === 'release' && !['list', 'view', 'download'].includes(action)) return 'changing a release';
    if (['secret', 'variable'].includes(group) && !['list', 'get'].includes(action)) return 'changing a secret or variable';
    if (group === 'api') return api(rest);
  }
  return null;
}

function dropOptions(tokens) {
  let i = 0;
  while (tokens[i]?.startsWith('-')) i += valued.npm.has(tokens[i]) ? 2 : 1;
  return tokens.slice(i);
}

export function check(command) {
  if (command === 'ALLOW_PROD=1 node tools/release/publish.mjs reconcile-agent') return null;
  for (const { env, tokens } of parse(command)) {
    if (env.ALLOW_PROD) return 'allowing publication';
    const why = risky(tokens);
    if (why) return why;
  }
  return null;
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
  try {
    let raw = '';
    for await (const chunk of process.stdin) raw += chunk;
    const command = commandOf(JSON.parse(raw).tool_input);
    if (command === undefined) throw Error('no command');
    const why = check(command);
    if (why) process.stdout.write(JSON.stringify({ hookSpecificOutput: { hookEventName: 'PreToolUse', permissionDecision: 'deny',
      permissionDecisionReason: 'Guard: ' + why + ' is not available to an agent session. Stop and leave this step to the product owner. See docs/setup.md.' } }));
  } catch {
    // Exit code 2 blocks the command. A guard that cannot read its input must not let it through.
    process.stderr.write('Guard: the command could not be read, so it was refused. See docs/setup.md.\n');
    process.exitCode = 2;
  }
}
