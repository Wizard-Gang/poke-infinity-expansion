# Headless coordination

Start with [#3](https://github.com/Wizard-Gang/poke-infinity-expansion/issues/3) and [#2](https://github.com/Wizard-Gang/poke-infinity-expansion/issues/2). Use trusted main and the authenticated writer account. Keep requests, branch work and reviews in separate sessions. A fresh session under the author account cannot approve the PR.

## Find one action

After intake, verification or game checks finish, the read-only **Agent coordination** observer recomputes one suggestion from GitHub. It checks out the default-branch revision of the event, ignores the triggering branch and artifacts, and never assigns or posts. An empty queue produces no message. No timer or worker service is installed.

For a session-specific read, supply the existing GitHub client environment with `GITHUB_REPOSITORY=Wizard-Gang/poke-infinity-expansion` and an authenticated user token in `GITHUB_TOKEN`. Never print the token or pass it to proposed code.

```sh
node tools/coordination/dispatch.mjs next
```

| Suggestion | Next check |
| --- | --- |
| hold | Verify both main push runs at the reported revision. Resolve failures first. |
| review | Check eligibility, linked issue, current PR head, live validation and all required checks. |
| recheck | Inspect the actual reviews, material issue edits, threads, checks and moving main. An observed verdict cannot authorize merge. |
| unblock or reconcile | Check the current writer and last safe revision at the source before acting. |
| candidate | Check requirements, branches, path overlap, dependencies, issue comments and board before requesting a claim. |

P0 work comes first after main health. Prefer outstanding reviews and existing work before new claims. Ready candidates sort by priority then issue number. The observer has no worker identity. A personal read skips self-review. References, releases and ambiguous work never become candidates.

## Opt in on the work issue

Record the analysis in the normal issue fields. Include one Acceptance line per behavior, for example `- AC1 | Empty queue | request work | no output |` followed by a backtick-quoted check. For autonomous pickup include these six lines exactly once in Controls alongside the safeguards. Replace the examples with the actual scope and a full commit hash.

```text
Paths: docs/guide.md, tests/example.test.mjs
Requires: none
References: [guide](https://github.com/Wizard-Gang/poke-infinity-expansion/blob/<full-commit>/AGENTS.md)
Baseline: The queue accepts a claim without source context.
Environment: Node 22 or later, Git and locked platform packages per docs/setup.md.
Evidence: Replay offline queue fixtures, verify rejection without writes and report counts on the PR and #2.
```

Read #2, the goal on the [goal board #4](https://github.com/Wizard-Gang/poke-infinity-expansion/issues/4) that holds the issue, then priority within eligible work. Start from GitHub alone. Put one or more pinned Markdown links to repository files on the References line, separated by spaces. The queue checks structure without fetching links or executing issue text. A writer must independently verify each source against current main, confirm prerequisite evidence and identify missing tools before editing. Explain any prior findings, new fixtures to create, reproducible checks, expected results, failure cases, rollback and next role. Keep unverified checks pending. Reconcile incomplete packages on the issue. Use #3 manually for interrupted claims that predate this requirement.

List literal repository paths or directories, without globs. Use comma-separated issue references such as `#12, #34` for completed prerequisites. Verify dependency decisions and main evidence separately. Use manual coordination under #3 for merge-only conditions, discussion, unknown scopes, existing branches or claim conflicts. Never infer that a writer has gone away.

## Request and verify ownership

Only the intended writer requests a claim for the selected candidate. Use a fresh random request ID per session, for example the output of `node -p "crypto.randomBytes(16).toString('hex')"`. Keep it in the current session for retries. It identifies an attempt and grants no access.

Send a [repository dispatch](https://docs.github.com/en/rest/repos/repos#create-a-repository-dispatch-event) to this repository using the authenticated writer. The JSON shape below uses placeholders. Take issue, base and content directly from the fresh candidate. Never interpolate public text into shell commands.

```json
{
  "event_type": "agent-claim",
  "client_payload": {
    "issue": 42,
    "base": "<full main SHA>",
    "content": "<16 hex digits from the candidate>",
    "request": "<32 fresh hex digits>"
  }
}
```

All requests use one concurrency group. Only the trusted claim job can write issues here. It checks live write permission, records a request on the issue, adds the sender, sets the active status, reconciles intake and posts one TAKING on #2. It reads back each step. Pending requests can be superseded. An accepted event or job result alone never permits editing.

Confirm the assignment, source receipt and TAKING. Prepare a clean, isolated `id-00042-work` branch at the claimed main SHA using the actual ID. **Before editing**, from that worktree, run the following with the exact client_payload JSON as one argument.

```sh
node tools/coordination/dispatch.mjs verify "$claim_payload"
```

Stop on any nonzero exit. Recheck overlapping claims before expanding scope. After the first edit or push, use the existing branch and evidence under #3. The pre-edit check deliberately refuses a dirty tree, a published work branch or a moved base.

## Interruptions and handoffs

A lost response requires a fresh read. Only the same writer in possession of the original request may redeliver the same payload to finish a partial claim. Never start a second session with a copied request. On a lost ID, changed issue, handoff, new main or competing writer, preserve the branch and reconcile on the source issue. Post BLOCKED or HANDOFF on #2 with the last safe revision, evidence, remaining check and next role. Wait for explicit confirmation. No lease expires.

All subsequent handoffs follow #2. Skip duplicate issue, transition and revision combinations. Require the normal independent review, squash, closure and both main runs. The coordinator cannot approve, merge, change rules or publish. Stop sending dispatches if it malfunctions. Recover via #3 and a reviewed revert.

Run `node --test tests/coordination.test.mjs` to replay fixtures without GitHub writes.
