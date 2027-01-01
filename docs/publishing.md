# Publishing from the Mac

`tools/release/publish.mjs` is the one command that will send a release to the live site. It is disabled until the owner turns it on in the private settings of that Mac, so today it only refuses. The platform release script only checks candidates. Never publish from archived repositories or their checkouts.

## What it needs

- The Mac that the owner enabled for publishing. CI, containers and agents cannot publish. Agents can only reconcile an active release with the separate grant below.
- An open RELEASE issue, read from GitHub at that moment. Notes, memory and earlier releases do not count. An edit after [the preparation](preparation.md) stops the publish.
- The request that the Mac queue validated for that issue (one entry of `candidates` in its `status.json`). It must name the commit of the package, and its `previous` must still be the live version. A request that was marked `invalidated` in `requests/<run>-1.json` keeps its entry in `status.json`, so `queuedRequest` reads both files.
- The [sealed package](contracts/release-package.md) and its report, with every check passed.
- `ALLOW_PROD=1` and an approval typed on that Mac.

## Private settings

`~/Library/Application Support/pokeinfinity/publisher/config.json` on the Mac, readable by its owner alone (`chmod 600`). It is outside every checkout. No value of it belongs in this repository, an issue or a log. A missing or wrong setting stops every step, and the message names only the setting.

| Setting | Value |
| --- | --- |
| `enabled` | `true` turns the publisher on. Keep it `false` unless the owner separately authorizes production use. |
| `address` | The site, such as `https://example.test`, without a path |
| `account`, `service` | The provider's ID of the account and the name of the service |
| `token` | A token of the provider that can change only this service |
| `githubToken` | A GitHub token that can write the attempt record |
| `queue` | The full path of the folder of the Mac queue, with `status.json` and `requests/` |

The number of players comes from the World at `address`, by a short visit as an agent, so it needs the packages of `platform/` (`npm --prefix platform ci`). When the World does not answer, the number is unknown.

## Commands

Run them in a terminal on the Mac, at the root of a checkout that has the commit of the package. A request is an entry of the Mac queue, such as `1234-1`. A package is its sealed folder.

```sh
npm run publish:site -- approve <request> <package>
npm run publish:site -- publish <request> <package>
npm run publish:site -- approve-rollback <request> <package> <live package>
npm run publish:site -- rollback <request> <package> <live package>
npm run publish:site -- reconcile
```

`approve` and `publish` each look at the live site and write a new report. If the plan changed in between, `publish` refuses the approval. A rollback takes the request of the release to go back to, the package of that release and the package that is live.

## Approval

The owner reads the report and types a phrase that contains the package digest. The approval names the release issue, the destination, the live version, the commit, the package digest and the plan of changed files. It lasts 30 minutes and works once. A change to any of these needs a new report and a new approval.

## Order of a publish

1. Take the machine-wide lock. It is outside the checkouts, so all worktrees share it.
2. Read every file of the package once and compare it with its digest. These bytes are the ones that are sent.
3. Check the request, the approval, the live version and the number of players. An unknown number stops the publish. Then check that the live service has every setting that the package states, and that the preparation still follows the last recorded release.
4. Spend the approval and [record the attempt](releases.md) on GitHub. If GitHub does not show it as started, nothing is sent.
5. Upload the files that the provider lacks. Stop if it lacks one that the plan reuses.
6. Add the new version without traffic. It always includes the service, because a version holds the service and the list of site files together. It inherits every binding from the live version. It stops if a detail that the package states about a binding differs from the live one, or if a storage migration is needed. A detail that only the live binding has is kept without a notice.
7. Repeat the checks of step 3, then send all traffic to the new version.
8. Verify what is served, then record the result.

An identical package ends after step 3 and writes nothing. The provider has no way to say "only if this version is still live", so a few moments remain between the last check and the switch. Do not publish from anywhere else at the same time.

## When it stops

Before step 7 has begun, no traffic has moved. The attempt is closed as stopped once the earlier version is seen to be live. In every other case an error leaves the attempt open and every later publish is refused. Reconciling reads what is live and closes the attempt. It never uploads or activates anything. It also completes a GitHub record that could not be written before. Open an incident if a third version is live.

To turn the publisher off, set `enabled` to `false` in its private settings on the Mac.

## Go back to an earlier version

A rollback activates a version that the provider still has. It builds and uploads nothing. `planRollback` in `tools/release/recover.mjs` decides whether the earlier version fits.

It is an attempt of its own, with the same host checks, lock, player check, record and verification as a publish. Its approval names the digest of the rollback plan, which also lists the saves that players could no longer load. An approval of a release never allows a rollback, and the other way round. The plan is made again just before the change, so a version that has disappeared or no longer fits is refused.

It uses the RELEASE issue and the preparation of the version to go back to. Reopen that issue and leave its text as it is, because an edit makes the preparation invalid. The records must show that this version was verified as live, and that the version live now is the last one recorded.

The plan reads the provider and the records, not the site, so it also works while the site answers wrongly. The World still has to answer, because the number of players must be known. It finds the earlier version by the package digest that the publisher attached to it.

### After a release that was not verified

A release that is live but failed its verification leaves its attempt open, and the command then refuses a rollback too. Reconcile first: the check may pass later. If it does not, prepare a forward fix, or let the product owner approve going back by hand as described below. An hour after the activation, reconciling sees the earlier version and closes the attempt as stopped.

### After the first release

The Emerald-only version from before this repository has no sealed package. The command refuses it, and the attempt record can't describe it. A forward fix is the normal answer to a fault in the first release.

If the site can't be used and a fix would take too long, the product owner can go back by hand:

1. Open an incident as a FIX issue. Get a separate approval for this step, and start no other publish.
2. Compare the storage of the two versions. The service must have the same bindings and migrations. If they differ, stop and fix forward.
3. Wait until nobody is online.
4. On the provider's dashboard, open the deployments of the service. Choose the version that was live before the first release, as saved with the attempt on the Mac, and roll back to it. The provider keeps only recent versions and may delete one after 30 days.
5. Compare every served file with the destination that the first release's report saved. Note the result on the incident.
6. Prepare the fix as the next release, with the first release as its previous live record. The publisher accepts the earlier version as live only under the name that the closed attempt on the Mac saved, and only while the first release is the only one that was ever verified. After the fix is live, going back to the Emerald-only version again leaves no release possible, so go back to a recorded release or fix forward. So keep the publisher's private folder. The record of the fix names the earlier version as its previous one and lists every change since the empty base.

Accounts stay. Emerald saves from before the release load again, because the first release uses a new Emerald slot. Progress made after the release, in Emerald or FireRed, stays stored but can't be loaded until a later release offers those slots again. These steps have to be rehearsed in #26 before the first release.

## One-attempt agent reconciliation

Use only from reviewed code on the trusted Mac. The owner keeps `enabled` false
and adds `agentReconcile` to the private settings after checking the open
attempt against the intended release. Copy `attempt.json` fields `id` and
`subject.digest` into `agentReconcile.attempt` and `agentReconcile.digest`.
Set `issuedAt` and `expiresAt` inside that object to integer Unix milliseconds
covering at most 30 minutes. Never post the private files or grant.

Only the owner may create, renew or change the grant. An agent must never
write its own grant. The grant is a plain entry in a file writable by the
same Mac account. It limits the command but cannot prove who issued it.
Keep the Mac account and any processes running under it trusted.

The only agent command for this grant is
`ALLOW_PROD=1 node tools/release/publish.mjs reconcile-agent`.
It requires the active phase, reads the provider with GET only and checks
the live package again before recording success. It cannot approve, upload,
activate, roll back or mark an earlier version as stopped. If verification
fails, keep the attempt open. If the record write fails, retry within the
grant window. Remove the grant after use or to revoke access. Owner-only
reconciliation remains available for other phases.
