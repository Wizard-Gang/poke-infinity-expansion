# Contributing

Every change starts with a GitHub issue. This includes documentation, automation, emergency fixes and changes to these rules. One implementation issue leads to one pull request and one reviewed squash commit. Create a separate linked issue for each independently mergeable change.

## 1. Register the outcome

Use the [issue form](https://github.com/Wizard-Gang/pokeinfinity-expansion/issues/new/choose). Give it a short action title. The intake workflow turns issue #42 into `[ID-00042] [FIX] Isolate save slots by cartridge`. Never reserve an ID by counting issues. Gaps are normal because GitHub also numbers pull requests.

Set one goal from the [goal board #4](https://github.com/Wizard-Gang/pokeinfinity-expansion/issues/4) as the parent of the new issue. Work that affects more than one goal belongs to Goal 0, #5. Plans, coverage tables and later slices stay on the goal. Do not open another plan issue.

| Field | Required content |
| --- | --- |
| ID | `ID-` and the five-digit, zero-padded issue number. Keep the ID for the life of the issue. |
| Priority | P0 immediate, P1 next available, P2 normal or P3 deferred |
| Impact | Affected users, data or systems and the consequence of the current behavior |
| Risk | Low, Medium or High, plus what could fail when the change lands |
| Type | One type from the table below |

Describe scope, observable acceptance criteria, relevant failure cases and safeguards. High risk requires a specific rollback target or corrective action. Use High for governance, release permissions, data compatibility and changes that can remove access to saved progress.

| Type | Use |
| --- | --- |
| INIT, FEAT, FIX | Initial setup, behavior or defect repair |
| SEC, API, DB | Security, interfaces or storage |
| A11Y, I18N, AI | Accessibility, localization or agent behavior |
| OPS, BUILD, PERF | Operations, build tooling or performance |
| TEST, DOCS, REFACTOR, CHORE | Tests, documentation, restructuring or maintenance |
| REVERT | Recovery through a new reviewed change |
| RELEASE | On-demand release tracking only |

### Map acceptance to evidence

Before claiming implementation, put one line per acceptance criterion in Acceptance. Use a unique positive AC number, initial state, action, expected result and a reproducible command or manual check in backticks. Keep pipe characters out of cells. Cover success and a boundary or failure.

```markdown
- AC1 | Isolated slots | Reload a save | Progress returns | `node --test tests/contracts.test.mjs`
- AC2 | Different game | Load the same save | Write refused | `node --test tests/contracts.test.mjs`
```

In PR Evidence, use one corresponding line such as `- AC1 | Both saves reloaded at the original tile.` for each ID. Include actual counts, revision and omissions. Review the check before running it. The validator treats text as data and cannot judge whether the result proves the claim. Each reviewer must do that.

Do not add a row for playing the built game or for comparing Emerald and FireRed with their pins. Both belong to the [prerelease checks](docs/releases.md#prerelease-checks).

### Change a classification

Intake keeps one **Issue controls** comment on each issue. It lists every correction an invalid issue needs and records each accepted change. An invalid issue is set to `status:blocked`. Correct all listed fields, then select `status:ready`.

To change Priority, Risk, Type or Impact, edit the field and add a line to a `### Classification history` section at the end of the issue in the same edit. Add new lines at the bottom and never change earlier ones.

```markdown
### Classification history

- Risk: Medium to High. The change now affects the save layout.
- Impact: revised. Players on both games are affected.
- Controls: reassessed. The existing isolation checks cover the wider scope.
```

After a claim, a change to Scope needs the `Controls: reassessed` line. Review Controls, Risk and Recovery against the new scope before adding it.

An edit to any required field or Recovery after an approval blocks the merge. Get a new review, or have a maintainer dismiss the old one. Then rerun the failed **Live issue validation** run.

### Close a decision

Use the type of the affected system for decisions, research and incidents. Record material decisions on an issue with alternatives, impact, rationale and acceptance. Decide shared contracts and reserve identifiers before implementation. Keep active specifications in [contracts](docs/contracts/README.md).

Close an issue that ends in a decision, without a pull request, only when all of these are true:

- A comment on the issue states the outcome, the alternatives, the reason and the evidence against each acceptance criterion.
- An account other than the writer confirmed the evidence for a High risk decision.
- Every follow-up change has its own linked issue, and affected issues show the new scope or prerequisites.
- No repository file needs to change. A decision that updates a specification closes through its pull request.

Close it as completed when the decision stands and as not planned when the question was dropped. Reopen the same issue if the decision is revisited. It keeps its ID and needs a new claim.

## 2. Claim and isolate the work

Check live `main`, open PRs and overlapping claims. Wait for valid metadata. Assign exactly one GitHub account as writer and select `status:in-progress`. Leave a short claim containing the branch, starting SHA, affected paths and dependencies. An agent starts its claim with the line described below. Use an isolated branch or worktree, prepared as in [the setup guide](docs/setup.md). It also covers local services, which checks to choose and common failures. Hand off explicitly before a second session touches a shared file.

Several agents can work under one GitHub account, so the first line of an agent's claim names both accounts:

```text
claude1-octocat claimed it
```

`claude1` is the handle of the agent's own client account and `octocat` is the GitHub login that is assigned. A handle has 1 to 20 lowercase letters or digits and no hyphen. It is public, so never use an email address, a personal name or an account ID. An agent without a handle takes the next `claudeN`, or the same form for another client, that no claim uses yet and keeps it in its private memory. Keep one handle per client account.

The line is a label and proves nothing. Resume a claim only if both accounts match and you can show that it is yours, for example from its branch or your own session. Two sessions that share both accounts write the same line, so stop if another one holds the claim. Claims from before this rule stay as they are.

Use `id-00042-isolate-save-slots` as the branch pattern. Write one-line commit subjects such as `[ID-00042] [FIX] Validate the selected slot`. Every commit must use the issue's ID and type. Keep the reason, controls and evidence in the issue and PR. Start from current main. Never force push. A branch that is only behind main needs no update. If it conflicts, merge main into it and ask for a new review. See [how work stays mergeable](docs/governance.md#while-main-moves).

## 3. Verify and review

For changes to games, shared systems, tools or platform behavior, follow the [expansion compatibility contract](docs/contracts/expansion.md). Identify affected editions in the issue and include comparison results and any reviewed exceptions in PR Evidence. Explain why a boundary is unaffected when skipping its checks.

Run `npm run check` and `git diff --check`. Add focused checks for each affected caller and host interface. Report passed and total counts. A filter that selects zero tests is a failure. Explain any omitted checks. Rehearse recovery for high-risk changes.

Open the PR against `main` from the assigned account. Copy the canonical issue title exactly. Use `Closes #42` in the Issue field. Fill every section and remove template comments. Select `status:in-review`. An eligible account other than the PR author must review and approve the current changes and resolve discussions. The [final push policy](docs/governance.md#who-may-approve) allows designated maintainers to approve updates they push to another author’s PR. Review the proposed squash subject and keep its body empty. Automatic merges may carry the contributor trailers that GitHub adds. Only merge after all required checks pass. The issue closes on merge. Check the main run before treating the commit as releasable.

Two agents whose `<handle>-<GitHub login>` pairs differ may review each other's PRs. An agent starts its review with `claude2-octocat reviewed it`, in its own pair. What the review counts for depends on the login:

| Reviewer compared with the PR author | May review | May approve |
| --- | --- | --- |
| Different GitHub login, same or different handle | Yes | Yes, if the account is eligible |
| Same GitHub login, different handle | Yes, as a comment | No. GitHub refuses an approval from the PR author |
| Same pair | No | No |

A review from the author's login helps to find problems but never replaces the required approval from another login.

## 4. Write for the project

Explain the change, reason and effect. Omit personal names, handles, requester credits, chat links, private paths and copied conversations. Keep genuine authorship in Git and approvals in GitHub. Preserve required attribution and licenses. Inspect the entire staged diff before pushing to this public repository. Automated patterns cover only part of this review. Imports into `game/` and `platform/` follow [the approved source rules](SECURITY.md#approved-product-source).

The release record links all verified changes since the previous version. Merging never authorizes publication. See [the release process](docs/releases.md).
