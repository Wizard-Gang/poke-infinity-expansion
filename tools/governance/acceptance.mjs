import { requireThat, sections } from './policy.mjs';

// Use immutable GitHub numbers. Labels and issue text can change or be copied.
const references = new Set([
  2, 3, // Message board and walkthrough
  4, 5, 6, 7, 8, 9, 10, // Goal board and its six goals
]);

export function isReference(number) {
  return references.has(number);
}

// Use the same placeholder rules as the issue form.
const filled = value => sections('### Cell\n' + value.replaceAll('`', '').trim())('Cell', 0).length > 0;

// Validate structure only. Never run issue text or include it in diagnostics.
// Keep this out of validateIssue so decisions and historical releases stay readable.
export function acceptanceIds(issue) {
  const ids = new Set();
  for (const line of sections(issue.body)('Acceptance').split('\n').filter(line => line.trim())) {
    const [key, ...parts] = line.trim().split('|').map(value => value.trim());
    const id = /^- (AC[1-9]\d*)$/.exec(key)?.[1];
    requireThat(id && !ids.has(id) && parts.length === 4 &&
      parts.every(filled) && /^`[^`]+`$/.test(parts[3]),
      'Use unique acceptance rows with initial state, action, expected result and a backtick-quoted check');
    ids.add(id);
  }
  requireThat(ids.size, 'Missing acceptance rows');
  return ids;
}

export function checkEvidence(issue, pr) {
  requireThat(!isReference(issue.number), 'A standing or archived reference cannot be an implementation issue');
  const evidence = sections(pr.body)('Evidence');
  const remaining = acceptanceIds(issue);
  for (const line of evidence.split('\n').map(line => line.trim())) {
    if (!/^-\s+AC\d/i.test(line)) continue; // Counts and revision notes may follow the results.
    const row = /^- (AC[1-9]\d*)\s*\|\s*(.+)$/.exec(line);
    requireThat(row && remaining.delete(row[1]) && filled(row[2]),
      'Use one evidence row with an observed result per acceptance ID');
  }
  requireThat(!remaining.size, 'Missing evidence for an acceptance ID');
}
