// The issue controls comment remembers the last accepted classification, so a later run can
// tell what changed. It holds digests, dates and fixed values only, never submitted text.
import { createHash } from 'node:crypto';
import { inspectIssue, priorities, risks, types } from './policy.mjs';

const marker = '<!-- issue-controls:v1 ';
const allowed = { Type: types, Priority: priorities, Risk: risks };
const reviewed = ['Type', 'Priority', 'Impact', 'Risk', 'Risk rationale', 'Scope', 'Acceptance', 'Controls', 'Recovery'];
const hex = /^[a-f0-9]{16}$/, date = /^\d{4}-\d\d-\d\dT\d\d:\d\d:\d\dZ$/;
const digest = text => createHash('sha256').update(text.replace(/\s+/g, ' ').trim()).digest('hex').slice(0, 16);
const claimed = stage => ['in-progress', 'in-review'].includes(stage);

function snapshot(issue) {
  const { problems, field, history } = inspectIssue(issue);
  if (problems.length) return { problems };
  return { problems, history, values: {
    Type: field('Type'), Priority: field('Priority'), Risk: field('Risk'),
    Impact: digest(field('Impact')), Scope: digest(field('Scope')),
    content: digest(JSON.stringify(reviewed.map(name => field(name, 0).replace(/\s+/g, ' ')))),
    entries: history.map(entry => digest(entry.line)),
  } };
}

// Where no comment exists yet, use the text before this edit, or else the mirrored labels.
export function startingPoint(issue, before) {
  if (typeof before === 'string') {
    const { values } = snapshot({ ...issue, body: before, title: retitle(issue, before) });
    if (values) return { ...values, changedAt: null, active: false, log: [] };
  }
  const values = {};
  for (const [name, choices] of Object.entries(allowed)) {
    const found = issue.labels.map(l => l.name).filter(n => n.startsWith(name.toLowerCase() + ':'));
    const value = found[0]?.slice(name.length + 1);
    if (found.length !== 1 || !choices.includes(value)) return null;
    values[name] = value;
  }
  // Labels cannot show which history lines were accepted, so entries stays unknown.
  return { ...values, Impact: null, Scope: null, content: null, entries: null, changedAt: null, active: false, log: [] };
}

// A type edit changes the title too, so give the earlier text the title it had.
function retitle(issue, body) {
  const type = /^### Type\s+([A-Z0-9]+)\s*$/m.exec(body)?.[1];
  return issue.title.replace(/^(\[ID-\d+\] )\[[A-Z0-9]+\]/, '$1[' + type + ']');
}

// Compare the live issue with the last accepted record. An unexplained change is a problem,
// and the accepted record stays as it was until a correction arrives.
export function reconcile(issue, accepted, { stage, at = issue.updated_at } = {}) {
  const { problems, history, values } = snapshot(issue);
  if (problems.length) return { problems, record: accepted };
  const active = claimed(stage);
  const known = accepted?.entries ?? [];
  const append = known.every((entry, i) => entry === values.entries[i]);
  if (!append) problems.push('Restore the earlier Classification history lines. Only add new lines below them');
  const added = append ? history.slice(known.length) : [];
  const log = [...(accepted?.log ?? [])];
  for (const name of ['Type', 'Priority', 'Risk']) {
    let steps = added.filter(entry => entry.name === name);
    if (accepted && !accepted.entries) {
      const start = accepted[name] === values[name] ? -1 : steps.findLastIndex(step => step.from === accepted[name]);
      steps = start < 0 ? [] : steps.slice(start);
    }
    const from = accepted?.[name] ?? steps[0]?.from ?? values[name];
    const end = steps.reduce((value, step) => (value === step.from ? step.to : null), from);
    if (append && end !== values[name]) {
      problems.push(from === values[name]
        ? 'The new Classification history lines for ' + name + ' do not match the field'
        : 'Add a Classification history line "- ' + name + ': ' + from + ' to ' + values[name] + '." followed by the reason');
    }
    for (const step of steps) log.push({ at, name, from: step.from, to: step.to, line: history.indexOf(step) + 1 });
  }
  const note = name => added.find(entry => entry.name === name);
  const changed = name => accepted?.[name] && accepted[name] !== values[name];
  if (append && changed('Impact') && !note('Impact'))
    problems.push('Impact changed. Add a Classification history line "- Impact: revised." followed by the reason');
  // The accepted record keeps the claim, so a block caused by this rule does not lift it.
  if (append && changed('Scope') && (active || accepted.active) && !note('Controls'))
    problems.push('Scope changed after the claim. Review Controls and Recovery, then add a Classification history line "- Controls: reassessed." followed by the result');
  if (problems.length) return { problems, record: accepted };
  for (const name of ['Impact', 'Controls']) for (const step of added.filter(entry => entry.name === name)) {
    const text = name === 'Impact' && accepted?.Impact;
    log.push({ at, name, from: text || null, to: text ? values.Impact : null, line: history.indexOf(step) + 1 });
  }
  const same = accepted && (!accepted.content || accepted.content === values.content);
  return { problems, record: { ...values, active, log,
    changedAt: same ? accepted.changedAt : at } };
}

// GitHub dismisses approvals after a push but not after an issue edit.
// Every standing approval must therefore be newer than the last change to the reviewed fields.
export function staleApproval(record, reviews) {
  if (!record?.changedAt) return false;
  const latest = new Map();
  for (const review of reviews)
    if (['APPROVED', 'CHANGES_REQUESTED', 'DISMISSED'].includes(review.state)) latest.set(review.user?.id, review);
  return [...latest.values()].some(review => review.state === 'APPROVED' &&
    Date.parse(review.submitted_at) <= Date.parse(record.changedAt));
}

function validRecord(value) {
  const text = v => v === null || hex.test(v), time = v => v === null || date.test(v);
  return value && Object.entries(allowed).every(([name, choices]) => choices.includes(value[name])) &&
    [value.Impact, value.Scope, value.content].every(text) && time(value.changedAt) && typeof value.active === 'boolean' &&
    (value.entries === null || (Array.isArray(value.entries) && value.entries.every(v => hex.test(v)))) && Array.isArray(value.log) &&
    value.log.every(row => date.test(row.at) && Number.isSafeInteger(row.line) &&
      (allowed[row.name] ? [row.from, row.to].every(v => allowed[row.name].includes(v))
        : ['Impact', 'Controls'].includes(row.name) && [row.from, row.to].every(text)));
}

// Only the workflow account can supply the record. Copies in other comments are ignored.
export function findRecord(comments) {
  const comment = comments.find(c => c.user?.login === 'github-actions[bot]' && c.user.type === 'Bot' && c.body?.startsWith(marker));
  if (!comment) return {};
  try {
    const record = JSON.parse(comment.body.slice(marker.length, comment.body.indexOf(' -->')));
    if (record === null || validRecord(record)) return { comment, record };
  } catch { /* A damaged record counts as missing. */ }
  return { comment };
}

export function renderRecord(record, problems = [], notice) {
  const lines = [marker + JSON.stringify(record ?? null) + ' -->', '### Issue controls', ''];
  if (problems.length) {
    lines.push('**Correction needed.** This issue is blocked, and its pull request cannot merge, until these are fixed:', '',
      ...problems.map(text => '- ' + text), '',
      'Edit the issue to correct them. Then set `status:ready`, and claim it again if work had started.');
  } else lines.push('**Valid.** The fields are complete and every classification change is recorded.');
  if (notice) lines.push('', '**Claim not accepted.** ' + notice);
  if (record?.log.length) {
    lines.push('', '| Accepted (UTC) | Field | Previous | New | Reason |', '| --- | --- | --- | --- | --- |');
    const value = (row, side) => (allowed[row.name] ? row[side] : row[side] ? 'Text `' + row[side].slice(0, 8) + '`' : row.name === 'Controls' ? 'Reassessed' : 'Text');
    for (const row of record.log)
      lines.push('| ' + [row.at, row.name, row.name === 'Controls' ? 'Before the scope change' : value(row, 'from'), value(row, 'to'),
        'Classification history, line ' + row.line].join(' | ') + ' |');
  }
  lines.push('', 'The edit history of this issue shows the account, time and text of each change. Do not edit this comment.');
  return lines.join('\n');
}
