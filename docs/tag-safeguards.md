# Release tag safeguards

This is an offline proposal. Keep the current production lock and audit pins unchanged.
Run `node --test tests/tag-plan.test.mjs` to exercise the model.

## Permission decision

Use a dedicated GitHub App installed only on the intended repository with Contents write.
Keep installation tokens inside the trusted publisher. Use the reviewed App ID for
the creation exception. A user exemption would also cover other sessions of that
user. A bypass on the current combined rule would also permit moving and deleting
tags. A permanent creation exception would cover future versions.

[Rulesets](https://docs.github.com/en/rest/repos/rules) restrict names and actors.
They cannot bind a tag to a commit. The trusted writer must derive the
[create reference](https://docs.github.com/en/rest/git/refs) request solely from
the verified record. A compromised writer could still choose the wrong commit.
Never expose its credentials to agents, workflows or pull requests.

## Isolated acceptance before activation

1. In a separate test repository, pin the approved issue, version, full commit,
   package digest, deployment creator and App ID independently. Fetch fresh
   readAttempts() results and all fully qualified tag names. Verify the live
   package again. Stop on partial reads or any open attempt.
2. Under an exclusive publisher lock, check the locked policy. Add both exact
   guards and check the staged policy before excluding that single ref from
   the blanket lock. Compare every tag ruleset detail including inherited
   rules and visible bypass lists with checkTagRules at each step.
3. Test denial for another actor and another version. Feed the writer a wrong
   SHA and an unverified attempt and confirm neither makes an API write.
   Recheck the inventory, ledger and window immediately before creation.
   Create only the planned lightweight ref. Reject replacement and deletion
   even as the App. Verify the returned and independently read SHA.
   Retry the same version and confirm refusal. Never retry an ambiguous write.
4. Restore the blanket lock first on every exit. Verify staged protections,
   remove temporary guards and run the locked strict administrative audit.
   Pause releases on discrepancies and reconcile against the serving package.
   Preserve unexpected refs for investigation.

Record sanitized denial results, SHA and audit evidence on the issue that
activates these safeguards. The release writer
now checks each phase with a separate administrative reader. Its normal
entry points remain read-only for tags. No live credentials, grant or
ruleset mutation client is supplied by this change. Require isolated evidence,
independent review of the writer and audit integration, the completed switch to
a single publisher and the recorded verification of the first release before
owner activation. Tag the first release before the
second release proceeds.

## Writer integration and recovery

The trusted caller must hold the publisher lock, check the serving package
and supply independent release pins. Bind the administrative and App clients
to the same repository as the ledger. Verify the installation identity outside
the writer. Keep the administrative credential out of the App process.
The normal repository client reads evidence and maintains the release record.

Supply a dedicated, persistent private folder as `authority.reservations`.
The writer exclusively creates and syncs a marker for the version before
staging any rule change. A refused reservation stops creation across restarts.
After an ambiguous response, read the exact ref. An absent or conflicting ref
requires manual investigation. Never clear the reservation to retry blindly.
An existing matching ref allows repair of missing release metadata only.

Stage adds both guards. Open changes only the blanket exclusion. Restore must
reinstate the blanket lock before removing the guards, including after partial
staging. Check all three transitions with administrative visibility. If a
process dies before restoration, the operator must restore the blanket lock
and audit it before any further release work.

Before using a reviewed revision, update the isolated Mac installation and
trust manifest as described in [preparation](preparation.md). The ledger
imports the tag policy, so both files must be pinned. This branch does not
change the installed watcher or its private trust settings.
