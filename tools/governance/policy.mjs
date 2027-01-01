// Pure validation, shared by local tests, pull requests, intake and release planning.
export const types = 'INIT FEAT FIX SEC API A11Y I18N AI DB OPS TEST DOCS REFACTOR PERF BUILD REVERT CHORE RELEASE'.split(' ');
export const risks = ['Low', 'Medium', 'High'];
export const priorities = ['P0', 'P1', 'P2', 'P3'];
export const stages = ['ready', 'in-progress', 'blocked', 'in-review'];
export const versionPattern = /^v(?:0|[1-9]\d*)\.(?:0|[1-9]\d*)\.(?:0|[1-9]\d*)$/;

// Messages are fixed text, so trusted workflows can repeat them in public guidance.
// Never put a submitted value into one.
export class PolicyError extends Error {}

export function requireThat(ok, message) {
  if (!ok) throw new PolicyError(message);
}

export function idFor(number) {
  requireThat(Number.isSafeInteger(number) && number > 0 && number <= 99999, 'Issue number outside ID-00001 to ID-99999');
  return 'ID-' + String(number).padStart(5, '0');
}

export function checkProse(text) {
  // Keep diagnostics generic. Never echo rejected content into a public log.
  requireThat(!/(?:^|\s)(?:\/(?:Users|home)\/[^/\s]+\/|[A-Z]:\\Users\\)|(?:https?:\/\/)?(?:claude\.ai|chatgpt\.com)\/(?:c\/|share\/|code\/|chat\/)|(?:^|\s)@[\w-]+|(?<![\w.+-])[\w.+-]+@[\w.-]+\.[a-z]{2,}/im.test(text), 'Remove private paths, personal contact details, mentions or chat links');
  requireThat(!/\b(?:requested|approved|decided|authored|suggested|generated|reviewed|signed-off|co-authored)[ -]by\b|\b[\p{L}-]+['’]s\s+(?:decision|request|instructions?|approval)\b|\b(?:per|as requested by)\s+[A-Z][a-z]+(?:['’]s)?\s+(?:request|instructions?|decision)\b/iu.test(text), 'Describe the change without personal attribution');
  requireThat(!/[\u0000-\u0008\u000b\u000c\u000e-\u001f\u007f\u202a-\u202e\u2066-\u2069]/.test(text), 'Unexpected control characters');
}

export function subject(title) {
  checkProse(title);
  const match = /^\[ID-(\d{5})\] \[([A-Z0-9]+)\] (\S[^\r\n]{3,108}\S)$/.exec(title);
  requireThat(match && !/[\r\n]/.test(title), 'Expected [ID-XXXXX] [TYPE] Summary, with a summary of 5 to 110 characters');
  const [, digits, type, summary] = match;
  const number = Number(digits);
  requireThat(types.includes(type), 'Unknown change type');
  requireThat(!/\[ID-\d+\]/i.test(summary), 'Use one primary change ID');
  if (type === 'RELEASE') requireThat(versionPattern.test(summary), 'Release summary must be vMAJOR.MINOR.PATCH');
  return { id: idFor(number), number, type, summary };
}

const placeholder = /^(?:[-*] )?(?:_?no response_?|n\/a|not applicable|none|tb[acd]|to be (?:added|confirmed|decided|determined)|todo|unknown|placeholder|select.*|[-.?]+|\s*)[.!]?$/i;

export function sections(body) {
  const entries = new Map();
  for (const part of (body ?? '').replace(/\r\n?/g, '\n').split(/^### /m).slice(1)) {
    const [head, ...rest] = part.split('\n');
    const key = head.trim().toLowerCase();
    requireThat(!entries.has(key), 'Remove the repeated field. Each heading may appear once');
    const value = rest.join('\n').replace(/<!--[\s\S]*?-->/g, '').trim();
    entries.set(key, placeholder.test(value) ? '' : value);
  }
  return (name, min = 1) => {
    const value = entries.get(name.toLowerCase()) ?? '';
    requireThat(value.length >= min, 'Complete the ' + name + ' field. It is missing, too short or still a placeholder');
    return value;
  };
}

// GitHub assigns the number. Only the intake workflow may construct or repair a title.
function summaryOf(issue) {
  const text = issue.title.replace(/^\[ID-\d+\]\s*(?:\[[A-Z0-9]+\]\s*)?/i, '').trim();
  return text;
}

export function numberedTitle(issue) {
  return ('[' + idFor(issue.number) + '] ' + summaryOf(issue)).trim();
}

export function canonicalTitle(issue) {
  const type = sections(issue.body)('Type');
  requireThat(types.includes(type), 'Choose a Type from the table in CONTRIBUTING.md');
  const summary = summaryOf(issue);
  const title = '[' + idFor(issue.number) + '] [' + type + '] ' + summary;
  subject(title);
  return title;
}

const tracked = { Type: types, Priority: priorities, Risk: risks };
const historyFormat = 'Write each Classification history line as "- Risk: Medium to High. Reason", ' +
  '"- Impact: revised. Reason" or "- Controls: reassessed. Reason"';

// The writer keeps one line for each classification change, oldest first. GitHub's edit
// history holds the account and time of every line, so the record needs neither.
export function classificationHistory(field) {
  const text = field('Classification history', 0).split(/^---$/m)[0]; // A footer may follow the list.
  if (!text) return [];
  return text.split('\n').filter(line => line.trim()).map(line => {
    const match = /^- (?:(Type|Priority|Risk): (\w+) to (\w+)|(Impact): revised|(Controls): reassessed)\. (\S.*)$/.exec(line.trimEnd());
    requireThat(match, historyFormat);
    const [, name, from, to, impact, controls, reason] = match;
    requireThat(reason.length >= 10 && !placeholder.test(reason), 'Give a reason of at least 10 characters on each Classification history line');
    if (name) requireThat(from !== to && tracked[name].includes(from) && tracked[name].includes(to),
      'Use two different valid values on each Classification history line');
    return { name: name || impact || controls, from, to, line: line.trimEnd() };
  });
}

// Report every problem at once, so one edit can correct them all.
export function inspectIssue(issue) {
  const problems = [];
  const attempt = check => {
    try { return check(); } catch (err) {
      if (!(err instanceof PolicyError)) throw err;
      if (!problems.includes(err.message)) problems.push(err.message);
    }
  };
  attempt(() => requireThat(!issue.pull_request, 'Reference an issue, not a pull request'));
  const record = attempt(() => subject(issue.title));
  if (record) attempt(() => requireThat(record.number === issue.number, 'ID must match the GitHub issue number'));
  attempt(() => checkProse(issue.body ?? ''));
  const field = attempt(() => sections(issue.body));
  if (!field) return { problems };
  const [type, priority, risk] = ['Type', 'Priority', 'Risk'].map(name => attempt(() => field(name)));
  if (type) attempt(() => requireThat(types.includes(type), 'Choose a Type from the table in CONTRIBUTING.md'));
  if (type && record) attempt(() => requireThat(type === record.type, 'Issue type does not match title'));
  if (priority) attempt(() => requireThat(priorities.includes(priority), 'Priority must be P0, P1, P2 or P3'));
  if (risk) attempt(() => requireThat(risks.includes(risk), 'Risk must be Low, Medium or High'));
  for (const name of ['Impact', 'Risk rationale', 'Scope', 'Acceptance', 'Controls']) attempt(() => field(name, 10));
  if (risk === 'High') attempt(() => field('Recovery', 12));
  const history = attempt(() => classificationHistory(field));
  return { problems, field, history, record: { ...record, priority, risk } };
}

export function validateIssue(issue) {
  const { problems, record } = inspectIssue(issue);
  requireThat(!problems.length, problems[0]);
  return record;
}

// GitHub always requires a reviewer other than the PR author. Limit who can
// supply the final revision so ordinary reviewers cannot approve their own push.
export function checkPusher(pr, activity, trusted = '') {
  const ids = trusted ? trusted.split(',') : [];
  requireThat(!ids.length || (ids.length === 2 && ids[0] !== ids[1] &&
    ids.every(id => /^[1-9]\d*$/.test(id))), 'Invalid trusted pusher configuration');
  const ref = 'refs/heads/' + pr.head.ref;
  const update = activity.find(row => row.ref === ref &&
    ['push', 'branch_creation', 'branch_deletion', 'force_push', 'pr_merge'].includes(row.activity_type));
  requireThat(update?.after === pr.head.sha && Number.isSafeInteger(update?.actor?.id),
    'Cannot verify the latest push for this revision. Retry after GitHub activity updates.');
  requireThat(update.actor.id === pr.user.id || ids.includes(String(update.actor.id)),
    'The assigned PR author or a designated maintainer must supply the final revision');
}

export function validatePull(pr, issue, commits, paths) {
  const expected = validateIssue(issue);
  const change = subject(pr.title);
  requireThat(pr.title === issue.title && change.type !== 'RELEASE', 'PR title must match its implementation issue');
  requireThat(pr.base.ref === 'main' && issue.state === 'open', 'Target main and link an open issue');
  const owners = issue.assignees ?? [];
  requireThat(owners.length === 1 && owners[0].login.toLowerCase() === pr.user.login.toLowerCase(), 'PR author must be the sole issue assignee');
  const state = (issue.labels ?? []).map(l => l.name).filter(n => n.startsWith('status:'));
  requireThat(state.length === 1 && ['status:in-progress', 'status:in-review'].includes(state[0]), 'Claim the issue and use one active status');
  const branch = pr.head.ref;
  requireThat(branch.startsWith(change.id.toLowerCase() + '-') && /^id-\d{5}-[a-z0-9]+(?:-[a-z0-9]+)*$/.test(branch), 'Branch must be id-xxxxx-short-description');
  const body = pr.body ?? '';
  checkProse(body);
  const fields = sections(body);
  requireThat(fields('Issue') === 'Closes #' + issue.number, 'Link the issue with Closes #number');
  requireThat((body.match(/\b(?:close[sd]?|fix(?:es|ed)?|resolve[sd]?)\s+(?:[^\s#]*#\d+|https?:\/\/)/gi) ?? []).length === 1, 'Only close the primary issue');
  for (const name of ['Change', 'Validation', 'Evidence', 'Release note']) fields(name, 10);
  requireThat(!/\b0\s*(?:of|\/)\s*0\b|no tests found/i.test(fields('Evidence')), 'Test evidence includes an empty selection');
  requireThat(fields('Risk') === expected.risk, 'PR and issue risk disagree');
  if (expected.risk === 'High') fields('Recovery', 12);
  requireThat(commits.length > 0 && commits.length === pr.commits && commits.at(-1).sha === pr.head.sha, 'Incomplete or stale PR commit list');
  for (const commit of commits) {
    // GitHub's own update button writes this message. Commits from any other branch still fail below.
    if (commit.parents.length === 2 && commit.commit.message === "Merge branch 'main' into " + branch) continue;
    const c = subject(commit.commit.message.trimEnd());
    requireThat(c.id === change.id && c.type === change.type, 'All commit subjects must match the issue ID and type');
    requireThat([1, 2].includes(commit.parents.length), 'Merge only main into an issue branch');
  }
  // Above the listing limit the count is a floor, because the Git trees are the complete record.
  requireThat(paths.length > 0 && (paths.length === pr.changed_files ||
    (pr.changed_files >= 3000 && paths.length > pr.changed_files)), 'Incomplete file list');
  if (paths.some(p => /^(?:\.github\/|tools\/governance\/|AGENTS\.md|CLAUDE\.md|CONTRIBUTING\.md|package\.json)/.test(p)))
    requireThat(expected.risk === 'High', 'Policy and workflow changes need High risk and recovery steps');
  for (const path of paths) validatePath(path);
  return expected;
}

// The build embeds these three programs. Any other cartridge image stays restricted.
const cartridgeInputs = ['berry_fix', 'colosseum', 'ereader'].map(name => 'game/data/mb_' + name + '.gba');

export const importRoots = ['game', 'platform'];
export const manifestName = 'reviewed-files.txt';

// Each line is a SHA-256, two spaces and a path relative to the manifest, sorted by path.
// It names single files only. A directory or a pattern can never be approved.
export function parseManifest(root, text) {
  requireThat(importRoots.includes(root), 'Reviewed files belong to game or platform');
  const entries = new Map();
  let last = '';
  requireThat(text.endsWith('\n'), 'Incomplete review manifest');
  for (const line of text.slice(0, -1).split('\n')) {
    const match = /^([a-f0-9]{64})  ([^\\*?\u0000-\u001f]+)$/.exec(line);
    requireThat(match && !match[2].split('/').some(part => ['', '.', '..'].includes(part)), 'Malformed review entry');
    requireThat(match[2] > last, 'Review entries must be sorted and unique');
    last = match[2];
    entries.set(root + '/' + last, match[1]);
  }
  return entries;
}

export function validatePath(path) {
  if (cartridgeInputs.includes(path)) return;
  requireThat(!/(?:^|\/)(?:\.env(?:\..*)?|\.dev\.vars.*|\.runs|node_modules|dist|build|\.wrangler|credentials|secrets?)(?:\/|$)|\.(?:gba|gbc|nds|3ds|sav|srm|elf|map|key|p12|pfx|pem|zip|7z|tar|tgz|log|tfstate)$/i.test(path), 'Restricted artifact, data or credential path');
}

// GitHub may append the PR number when squashing. Accept only the verified suffix.
export function mergedTitle(message, sha, pulls) {
  const match = pulls.find(pr => pr.merged_at && pr.base.ref === 'main' && pr.merge_commit_sha === sha);
  requireThat(match, 'Expected a squash merge into main');
  // GitHub adds these trailers to an automatic squash merge when several accounts wrote commits.
  const reviewed = message.replace(/\n(?:\nCo-authored-by: [^\n<>]+ <[^\s<>]+>)+$/, '');
  requireThat(reviewed === match.title || reviewed === match.title + ' (#' + match.number + ')',
    'Merge subject differs from reviewed title');
  subject(match.title);
  return match.title;
}

export function releaseNotes(release, changes) {
  const record = validateIssue(release);
  requireThat(record.type === 'RELEASE' && release.state === 'open', 'An open RELEASE issue is required');
  requireThat(changes.length > 0, 'No verified changes to release');
  const included = new Set();
  return [release.title, '', ...changes.map(({ message, issue }) => {
    const item = validateIssue(issue);
    const change = subject(message.trimEnd());
    requireThat(item.type !== 'RELEASE' && item.id === change.id && item.type === change.type && issue.title === message.trimEnd(), 'Release entry must match its original issue');
    requireThat(issue.state === 'closed' && issue.state_reason === 'completed', 'Release includes unfinished work');
    requireThat(!included.has(change.id), 'Duplicate change ID in release');
    included.add(change.id);
    return '- ' + issue.title;
  })].join('\n');
}
