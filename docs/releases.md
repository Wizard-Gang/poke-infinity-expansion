# Release records

Open a RELEASE issue with a version such as `v1.2.3` as its summary. The resulting title follows `[ID-0100] [RELEASE] v1.2.3`. Record impact, priority, risk, controls and recovery. The issue number and version have different purposes. A new release gets a new ID. A retry keeps the same candidate identity.

On explicit request, follow [the preparation procedure](preparation.md) with the issue number and verified previous live record. The job freezes the latest main ancestor with both required check runs successful by dispatch time, including the dispatch commit if eligible. It checks every first-parent change since the version that is live, or since the empty base for the first release. After a rollback this includes the changes of the version that was rolled back. No selection or cherry-picking. A change without a matching completed issue and merged PR blocks preparation.

The main checks establish eligibility for selection. For a new candidate, the receipt job builds both games at the selected SHA and runs native, browser, service and save checks. The Mac accepts only a successful, pinned preparation. A failed candidate needs a correction and a new request. Publication remains a separate owner decision.

The job summary contains the version, frozen commit, previous tag, release issue and included change IDs with their original subjects. Example entry:

`[ID-0042] [FIX] Isolate save slots by cartridge`

## Publication stays disabled

Preparation never creates a release, pushes a tag or publishes a service. Release tags matching `v*` cannot be created, changed or deleted during setup. Introducing a trusted publisher requires a separate high-risk change, independent review and explicit production authorization.

Before enabling delivery, prove clean builds, artifact hashes, save compatibility, a single publisher, zero active players and a recoverable target. Verify the exact live package before recording success. Investigate an ambiguous result before retrying. Record each attempt independently and never treat a release note as proof of deployment. [Check a release and recover from a failed one](recovery.md) explains the outcomes, incidents and rollbacks.

## Record of each attempt

`tools/release/record.mjs` keeps the record. It never contacts the provider and does not publish. Each attempt is one GitHub Deployment at the frozen commit, with its RELEASE issue, package digest, preparation run, previous version, planned transfer and included issues. A prepared candidate has no Deployment, so it cannot be mistaken for an approved attempt.

| State | Meaning | Next |
| --- | --- | --- |
| `authorized` | Approved, nothing sent | Start, or stop as `failed` |
| `started` | Sending may have begun | A result |
| `verified` | The live site was seen to serve this commit and digest | Final |
| `failed` | Nothing was sent, or the previous version was seen to be live still | Retry as a new attempt with the same package and a new approval |
| `unknown` | Neither was seen | Check the live site. No attempt can start before that. |

Each event is saved on the publishing machine first, in `~/.pokeinfinity/releases/`, and then on GitHub. The evidence, the approval's reference and the provider's own version name stay on the machine. GitHub gets a digest of the evidence and of the reference. A comment on the RELEASE issue repeats the attempts for readers.

If GitHub cannot be reached, the deployment is not repeated. Repair its record instead:

```sh
npm run release:record -- show
npm run release:record -- repair v1.2.3-1
```

The repair adds only what is missing and needs a `GITHUB_TOKEN` that can write deployments and issues. If GitHub and the machine disagree, it writes nothing. Compare both with the live site and the frozen package before going on.

A tag is never proof of a release, and a missing tag never means that a release failed. While release tags are locked, the record shows the tag as pending. The first release has no earlier record, so a return to the version before it is not a recorded rollback.

## What each release sends

A release from another commit always sends the service, about 0.8 MB, even when only a style file changed. The service contains its commit, which keeps a page of one build out of the World of another. The provider also documents new site files only together with the service. Unchanged games and site files are reused, and an identical package sends nothing.

## First release from this repository

Follow the [release checklist](https://github.com/Wizard-Gang/pokeinfinity/issues/3). Keep two evidence records separate.

- Use the observed live service, site, games and save profiles to assess compatibility and recovery. Verify the actual target list against the serving package.
- Use the unpublished two-game package to check reproducibility. Compare both game hashes and host manifests with the recorded inputs and explain site and revision differences. A matching build cannot establish what players received.

Stop on missing or conflicting evidence within either record. Document differences between the records before relying on them. Keep live save identities in effect.

Before requesting the first production release, rehearse delivery and recovery (#26), reconcile late changes (#28) and complete the single-publisher handoff (#29). Repeat affected checks after any late change. Reference fork maintenance can proceed independently after handoff. Audit the first verified deployment under #33.

The package report, attempt record, publisher and live checks (#22 to #25) can be written at the same time against fixtures and fake providers. Merge them in their recorded order, after #21, and repeat the affected checks on current main first.

Release tags stay locked through the first release. Record that release by its deployment record and exact commit, and mark its tag as pending. Verify protected tag creation (#27) and create the pending tag before preparing the second release, because preparation finds the previous version by its tag. Preparation reads the deployment records and stops while a verified version has no tag, while its tag names another commit, or while an attempt has no final result.

The Mac poller consumes successful preparation runs. Local Docker builds and tests the frozen commit without publishing credentials. Review the tested digest, destination, prior version and transfer plan before granting one-time approval. Only the Mac host may send changed content to Cloudflare. A changed candidate or destination requires a new review. Keep publishing disabled until the controls above are verified and production is explicitly authorized.
