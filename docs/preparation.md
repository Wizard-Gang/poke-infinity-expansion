# Freeze a release for local testing

Preparation has no publishing permission. Follow the [release gates](releases.md) before requesting a real candidate.

1. Confirm the previous live record independently. For the first release from this repository use `live-2b549ae87a797268` and a version above v1.0.0, as explained in [release records](releases.md#first-release-from-this-repository). Thereafter use the tag of the version that is live, which is an earlier one after a rollback. `npm run release:record -- show` lists every attempt, and the last verified one is live. Put the same record into `live` in the Mac's `trust.json`. The new version must be higher than every earlier one, also than one that was rolled back. Complete the [tag safeguards](tag-safeguards.md) before preparing another release after the first. The job stops while the tag of a verified release is pending.
2. Assign the open RELEASE issue to the authorized operator alone. The operator must dispatch **Prepare release record** once from protected main with the issue number and the previous record. Do not rerun an attempt. A new candidate needs a new dispatch.
3. Inspect the summary. Selection walks first parents from the dispatch commit, ignoring any tip whose main verification or fast game contract checks had not succeeded by the request time. It never follows later merges. The summary lists the excluded hashes, the check runs, every included PR and issue since the live version or the empty root, tool versions, omissions and rollback reference. A matching live version is a no-op. No change can be picked individually.
4. For a new candidate, the second job checks out the SHA in the frozen receipt, which can precede the dispatch commit. It stages every game once, tests each native target and runs every [service group](setup.md#service-and-save-checks) with only loopback available. Missing or failed checks stop preparation. Correct the cause through review and make a fresh request. Only an already-live no-op skips the suite.
5. The Mac requires both jobs to finish successfully before it accepts the structured receipt. The issue title and body are bound by a digest. Changing either, closing the issue, changing its assignment or blocking it invalidates the handoff. The receipt carries no commands or approval.

## Offline shared engine rehearsal

Run from the repository root with the setup guide's dependencies. Use only
disposable reports. No dispatch, pin edit, personal save or upload is needed.

```sh
node --test tests/freeze.test.mjs tests/services.test.mjs tests/games.test.mjs
python3 -I -B tests/watch_test.py
npm run check
```

### One frozen candidate

Record the receipt SHA, prior verified tag and digest, job results, and
each suite's SHA, status, passed and total counts. Require one row per
suite at the receipt SHA, even if the dispatch tip is newer. Require
positive totals and all tests passing. The counts below are synthetic.

| Evidence | Required coverage | Fixture |
| --- | --- | --- |
| Emerald | Host, Plaza, Save, Avatar, Clock, Follower | 2/2 each |
| FireRed | Host, Save, Avatar, Clock, Follower | 2/2 each, no Plaza |
| HeartGold / SoulSilver | The same as FireRed and the Johto test files | 2/2 each, no Plaza |
| Services | Account, checkpoint, keyboard and world | 12/12 |
| Slots | Every isolated game slot | 3/3 |
| Login | Reconnect and World admission | 1/1 group |
| Matches | Duel, restore and pause | 3/3 |

At the same frozen SHA repeat the repository checks for save layouts,
avatar state, identifier collisions and target registrations. Keep
[capacity evidence](contracts/budgets.md) separate from the synthetic
counts. Missing measurements and an unset timing limit remain pending.
For each High risk change verify independent approval of its actual PR
head before merge and its recovery instructions. A missing review blocks
selection even when the aggregate checks are green.

Both preparation jobs must succeed. Only an already-live no-op permits
a skipped suite. The receipt and queue fixtures exercise this distinction.
The offline matrix also rejects missing or duplicate rows, mixed revisions,
empty counts, cancellation and failure. Preserve the last verified build
and tag on rejection. Correct the inputs through review and repeat the
rehearsal. This fixture does not run the full suite or grant approval.

### Party follower rehearsal

Run the Follower filter on every target. Emerald and FireRed keep party
followers off. HeartGold / SoulSilver has them on. Disposable enabled and disabled profiles exercise leader
selection, collision, movement restrictions, escort priority and reactions.
The warp fixture creates two live party objects before refreshing and
requires just one afterwards. It tests the refresh and removal hooks
without playing through a map transition or enabling saved NPC state.

### Clock rehearsal

Use the Clock filter on every target. The shipped phase boundaries remain
06:00, 10:00, 19:00 and 20:00 local time. Tint transitions stay separate.
Time-specific encounters are on in HeartGold / SoulSilver only, and evolution uses the current phase.
No new event content or weekly rewards are enabled by default.

Each slot keeps its existing saved day. The scheduler does nothing before
clock setup, inside a healing center or on a reported clock failure. A
backward jump never lowers the saved day. A forward jump dispatches once
per configured cadence with elapsed days or Sunday boundaries, then
reloading that day cannot replay the event. A disabled profile leaves its
slot unchanged. The calendar starts on Saturday. Synthetic profiles test
different minute boundaries without enabling the simulated RTC in a save.

## Trusted Mac

After the reviewed workflow change lands, the operator must compare the new `.github/workflows/release.yml` blob on main with the reviewed version and refresh that pin before requesting a candidate. An old pin rejects the new workflow. Keep the existing verification and authorization process.

The Mac uses the rehearsed isolated Docker builder. Keep the installation, trust settings, logs and package evidence outside all checkouts in an owner-only directory. Never install code from a request. Update the pins only after reviewing a change to the preparation workflow or its dependencies.

- Install `tools/release/watch.py` as `watch.py` and `tools/release/queued.py` as `worker.py` alongside the trusted local `worker92.py` adapter. Use Python 3 in isolated mode. The two launch agents run these files every 60 and 30 seconds respectively. The builder holds an exclusive lock and invokes the fixed local build command with only the validated SHA and numeric request key. The adapter runs the checks and Docker build, validates the local package and stops at owner review. The package and publishing gates remain separate.
- Keep a private `trust.json` with numeric `owner` (the authorized GitHub account ID), `live` (verified previous record), `after` (numeric run ID floor, zero for a new installation with no prior runs), boolean `build_enabled` and `blobs`. Map every path in `watch.PINS` to its Git blob ID from the reviewed revision (`git rev-parse REV:path`). Never learn pins or authority from a run. Validate the installed files and pins against reviewed main before use.
- The public GitHub GETs require no credentials. The poller spaces idle reads one to five minutes apart, aiming to leave room for a request and a replacement. After listing runs it needs 24 reads left to admit one request. Each independent check uses at most ten, the builder reads the run once more, and three are left in reserve. Each pass compares every pin against the root tree and the two small subtrees at the dispatch commit. A truncated tree or a changed pin stops validation. If capacity is short the poller keeps its place until the reset plus five seconds. The builder checks the budget again because other clients can share the same limit. The poller persists the next page, backoff and requests in `status.json`. It rescans the history to catch late completions after sleep. The worker independently validates the receipt and current issue again, then records each run and attempt in `requests/`. A failed second validation permanently invalidates that request and leaves the next one eligible. The adapter records the building state before invoking Docker. Polls cannot restart a built, failed, invalidated or interrupted request. Wait for the next permitted poll after rate limiting.
- Review the frozen SHA and local checks at `awaiting owner approval`. Complete the [prerelease checks](releases.md#prerelease-checks) on this package. Compare the exact package digest, save impact, prior live version and transfer plan separately. A local state file grants no upload authority.

## Recovery

Set `build_enabled` to false to leave only polling enabled. Stop the builder agent and confirm any running Docker job has stopped before changing state. Preserve logs and mark the request record's `state` as `invalidated`. Keep that record to prevent replay. Treat an interrupted build as untrusted. Restore the reviewed tools, verify the live reference, correct the cause and require a fresh request. Leave the current live package in place.

Run `node --test tests/freeze.test.mjs` for the offline rehearsal. It includes Python queue tests and uses no dispatch token or publishing endpoint.
