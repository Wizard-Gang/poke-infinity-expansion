# Reference sync

The reference is a comparison source only. The product extends expansion
1.18.1 as recorded in [game source](../game/README.md). The imported game
tree at f795d16212a9a7ebb5940356ca1558a236ba756f is
3867e411fbe14419305f010bc6e086fa5da1e642. Build from the reviewed product
commit. Keep frozen candidates pinned to their original commits.

## Daily check

From a reviewed checkout on macOS, run the following as the operator.

```sh
python3 tools/reference/install.py
job=ai.wizardgang.reference-sync
domain=gui/$(id -u)
launchctl bootstrap "$domain" "$HOME/Library/LaunchAgents/$job.plist"
launchctl kickstart "$domain/$job"
launchctl print "$domain/$job"
```

The user job runs at 05:17 local time. It checks public repository IDs,
parent and master tips without a token. It starts at the verified replacement
tip and remembers each verified result. Equal tips require no fetch or push.
A changed upstream triggers a temporary bare fetch and ancestry check.
Comparison mode stops before writing.

For automatic advances, link an operator-managed executable named
`credential` next to the installed script. Git invokes this helper only
for authentication. The helper must issue a short-lived GitHub App token
for repository 1517077313 with Contents write and default metadata only.
Check the installation identity, permissions and single returned repository
before returning the token to Git on standard output. Keep the signing key
outside the job directory. Never run the helper interactively or log its
output. Verify authentication with a dry run against the unchanged tip.
Unload the job with
`launchctl bootout "$domain/$job"`, rerun the installer with `--advance`
and repeat bootstrap and kickstart. An equal comparison does not test write permission.

Only a normal push of the observed upstream SHA to the reference master is
allowed. A pre-push hook checks the advertised old and new IDs. Git checks
the old ID again at update time. The job verifies both tips afterwards.

## Investigating a stop

Inspect `sync.log`, `error.log`, `verified` and `STOP` under
`~/Library/Application Support/pokeinfinity/reference-sync`. An exception
or interruption leaves STOP in place so subsequent runs do no work.
Unload the job, open a separate investigation issue and compare both
repository identities and tips with the last verified SHA. Keep building
from the product commit. If a push may have succeeded, reconcile its exact
result before changing the checkpoint. After investigation archive STOP
and reload the job. Never reset the fork to conceal divergence.

## Adoption

Open a separate classified product issue specifying the verified SHA,
the proposed changes, license review, affected games, save compatibility,
tests and recovery. Import only permitted changes on the issue branch,
update the product revision record and obtain independent PR review.
A reference update never selects a new release candidate.
