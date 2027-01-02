# How the gates work

| Gate | Automated evidence |
| --- | --- |
| Issue intake | The trusted main workflow applies the issue number and type, mirrors classifications to labels, blocks invalid submissions and lists the corrections in the issue controls comment. |
| Pull request | `issue-policy` reads the current issue, author, labels, branch, title, structured PR record, all commit subjects and changed paths. |
| Verification | `verification` runs policy tests, inspects the staged tree against the reviewed digests, runs the platform tests that need no game build and checks the active GitHub rules against the committed JSON. |
| Games | Every PR and main push runs the required `games` job. It checks [target contracts](contracts/README.md#supported-games), disposable save identity, cross-game rejection and test runner failure handling. Builds and browser services run during release preparation. |
| Merge | Main requires `issue-policy`, `verification` and `games` from GitHub Actions, a current base, an independent approval of the latest changes, resolved threads and a squash merge. |
| After merge | The push run checks the issue and corresponding merged PR, then reruns the repository checks. |
| Release | A manual run checks the release request and included changes. The receipt job builds the frozen commit, checks native behavior and requires every [isolated service and save group](setup.md#service-and-save-checks) before the local queue accepts a new candidate. Release tags stay locked during bootstrap. |

## Push rules

GitHub checks the ID and type on every pushed commit, requires numbered work branches and rejects common personal attribution phrases and home directory paths. These rules apply to all branches in this repository. Actions verifies the actual relationship between the ID and the issue, including for PRs from forks.

The canonical title is the same on the issue and PR. A squash commit may include GitHub’s own trailing PR number only when it matches the verified merge. An automatic merge may also end with GitHub’s contributor trailers. Any other body text fails. Release notes use the canonical title.

## Who may approve

GitHub requires approval from an eligible account other than the PR author. New changes dismiss prior approvals. The issue check verifies the latest push against the source repository’s activity for the exact branch and SHA. Only the author or one of two designated maintainers can supply that revision. A designated maintainer may approve a change they pushed to someone else’s PR. They cannot approve their own PR.

Release preparation checks every High risk change again. It counts only approvals from the accounts in `reviewers` in `tools/governance/freeze.mjs`, listed by account ID. GitHub shows a private member of the organization as an ordinary contributor to some readers, so that label decides nothing. To add or remove a reviewer, change the list in a reviewed pull request and update the pins on the Mac. Keep an account in the list while a release still has to include changes that it approved.

The Actions repository variable `TRUSTED_PUSHER_IDS` stores the two numeric GitHub account IDs separated by a comma. If absent, only author pushes qualify. If malformed or if GitHub has not yet reported the new SHA, validation stops. Check the variable and rerun the workflow after the activity appears. This exception grants no ruleset bypass, publication rights or approval on behalf of another account.

## While main moves

Other merges and releases do not stop reviewed work. A base counts as current in either of these cases.

- The branch contains the latest main.
- The reviewer merged the branch with the latest main locally, ran `npm run check` on the result and recorded the main SHA and test counts in the review. Changes that wait together are tested together.

GitHub cannot check the second case, so the live main ruleset does not require branches to be up to date, and the audit does not pin that setting. If main moved after the review, compare the new commits. Repeat the combined check when they touch the same files, interfaces or rules.

The **Update branch** button on a pull request is accepted. GitHub blocks a merge that conflicts. Resolve it by merging main into the branch locally with `git merge origin/main -m "[ID-00042] [FIX] Merge main"`, using the issue's own ID and type, because the push rules reject Git's default message. Never merge another issue branch. Check that the approval still covers the latest revision after either update.

The run on main after each merge checks the actual combination. If it fails, hold further merges and fix or revert the cause first. Releases use a verified main SHA, so later merges do not change a candidate.

## Authority and timing

The issue title owns ID and type. The named body fields own priority, risk, impact and rationale. Labels mirror those choices. Use exactly one status while open. Intake runs after GitHub creates an issue. Correct invalid fields and move blocked work back to ready. Edits to a linked issue trigger a fresh status check against the PR head. After correcting a previous failure, rerun the failed PR workflow as needed.

The trusted workflow runs from main once it has landed. The first PR uses the same validator through the read-only PR workflow. The only base commit is an empty tree associated with the setup issue. No application change goes directly to main.

GitHub [blocks `pull_request_target` by default](https://docs.github.com/en/actions/reference/security/securely-using-pull_request_target) in public repositories. An administrator allows it with an event policy under **Settings**, **Actions**, **Policies**. The policy must have exactly these values:

| Setting | Value |
| --- | --- |
| Target workflow | `.github/workflows/ledger.yml` only |
| Allowed events | `issues` and `pull_request_target` |

Without the target, every workflow could use the event, which can give it write access and secrets. The rules audit does not read this policy, so an administrator compares it with this table after each change to it or to the workflow's triggers. If trusted runs end in `startup_failure` without jobs, check the policy first. Removing it blocks the event again. Issue events and the read-only `issue-policy` job keep working without it.

Administrators apply repository settings separately. The JSON files describe expected live rules. Editing them cannot grant permissions. Verify the bypass lists and Actions defaults using `STRICT_AUDIT=1` with an administrative read token in a trusted environment. Never pass it to proposed code.

## Reference issues and acceptance

The message board (#2), walkthrough (#3), goal board (#4), its six goals (#5 to #10) cannot back an implementation PR. `isReference` in `tools/governance/acceptance.mjs` holds the only list. Intake clears any writer on an open reference and keeps it at `status:blocked` to exclude it from the ready queue. After rollout, re-run intake by setting the open references to blocked. Verify their assignments, labels and controls. Never claim them or use their labels to decide whether work is available.

Both PR validators require the [acceptance map](../CONTRIBUTING.md#map-acceptance-to-evidence). An existing implementation PR with prose acceptance must update the issue and evidence and obtain renewed review after a material edit. Decision records and release history retain the existing issue format.

## Classification record

The issue controls comment stores the last accepted classification. Intake compares every later version of the issue with it, so an unexplained change stays blocked even if someone resets the label or an event is lost. The comment holds fixed values, dates and digests. It points to the reason in the issue and never copies submitted text. The issue's edit history remains the evidence for who changed what and when.

An issue without the comment gets one at its next event or pull request check. The starting point is the text before that edit or the mirrored labels. The read-only `issue-policy` job accepts a missing comment, because only the trusted workflow can create it. The commit status from the trusted workflow does not.

GitHub does not dismiss approvals when an issue changes. The issue check therefore fails while any standing approval is older than the last change to a required field or Recovery.

Maintainers can edit or delete the comment, and GitHub shows an edit in its history. Treat a missing or edited comment as a reason to compare the issue with its edit history before approving. To recover from a faulty validator, revert it through review, suspend the affected claims, then edit or relabel each issue changed during the failure so that intake checks it again.

## Independent review

Reviewers must assess the truth of impact, evidence, risk ratings and recovery steps. Verify personal references are absent, especially in release notes. Look at any changes to workflows, validators and repository rules directly. An automated check cannot determine whether a risk explanation is truthful or recognize every personal reference.

The prerelease game suite needs no provider credentials and uploads nothing. Its log holds digests, sizes and test counts. Run one game locally with `node tools/checks/games.mjs` and its target, such as `emerald`, after `npm ci --ignore-scripts` in `platform/`. It needs a committed `game/` and [the compiler](toolchain.md). This single-game command omits browser play, standalone builds and cross-game saves. Do not treat these checks as formal certification.

If `games` misreports, pause merges and restore the last reviewed check through a pull request. Then run the check again for each commit that merged meanwhile. When the list of required checks changes, an administrator updates the live main ruleset and the pull request updates `.github/main.ruleset.json`. `verification` fails until both agree, so make the live change once the pull request is approved, rerun `verification` and merge. Other open branches then need main merged in to get the new check.

To run the same platform tests locally, use `npm ci --ignore-scripts` in `platform/`, then `node tools/checks/platform.mjs` from the root. New test files are included automatically. The script lists each exclusion with its reason. Remove an exclusion when its cause is fixed.
