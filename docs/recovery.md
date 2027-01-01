# Check a release and recover from a failed one

For the operator, after an attempt to publish. The tools only read and decide. They never publish, retry or go back by themselves. `tests/release-live.test.mjs` runs every case below with made-up packages and a made-up provider.

## What is live

`tools/release/live.mjs` reads the provider's active versions, the active service and every site file past the caches. It then compares them with the sealed package. An observation stays on the machine, because it names provider versions.

| Outcome | Meaning | Recorded as |
| --- | --- | --- |
| `verified` | Only the new version is active, and every file, game, save slot and the service are the package's | `verified` |
| `unchanged` | Only the earlier version is active, and the site is as it was | `failed` |
| `partial` | Two versions share the traffic, or the new one serves something that belongs to neither | `unknown` |
| `stale` | Only the new version is active, but some answers are still the earlier ones | `unknown` |
| `other` | A version is active that this attempt did not make | `unknown` |
| `unknown` | Something could not be read, or the provider and the site disagree | `unknown` |

`_headers` and `_redirects` are settings of the version, not served files. The provider's digest of the service must cover them.

Cloudflare adds a script of its own to the page, and it differs on every answer. The reader removes exactly that script and notes the page under `cleaned`. Anything else that was added counts as an unexpected file. If Cloudflare rewrites its script, a good release shows as `partial` with only `index.html`. Compare the script by hand and update its digest through a reviewed change.

An activation without an answer can still arrive. Until an hour after it was sent, the earlier version counts as `unknown` and not as `unchanged`.

Only `verified` is a success. A release note, a tag or an upload without errors is not.

## What comes next

`nextStep` in `tools/release/recover.mjs` names one step. Until the outcome is settled and recorded, no other attempt may start.

| Situation | Step |
| --- | --- |
| `verified`, but the GitHub record has gaps | Repair the record. Do not publish again. |
| `unchanged` | Record the attempt as failed. Then ask the provider which files it holds. A new attempt sends only the others and needs a new approval. |
| `stale` or `unknown` | Check again, with a longer wait each time. After five checks, open an incident. |
| `partial` or `other` | Open an incident at once. |

## Open an incident

1. Leave the publishing lock in place. Start no other attempt, and prepare no new release.
2. Open a FIX issue with priority P0 and risk High. Give the outcome, the time, the release and what players notice. Leave out provider names, versions and addresses, logs and account details.
3. Observe once more, and keep both observations on the machine.
4. Choose one way out, and record it on the issue.

| Way out | When |
| --- | --- |
| Repair the record | The package is live and only GitHub is behind |
| Roll back | The earlier package fits, as described below, and waiting for a fix would hurt players |
| Fix forward | The rollback is refused, or the fault is also in the earlier package. The fix is a normal reviewed change and a new release. |

The incident closes when an observation is `verified` and recorded.

## Roll back

A rollback is an attempt of its own. It needs a separate approval from the product owner that names the digest of its plan. The approval of the release does not cover it. Check the result again afterwards.

`planRollback` refuses when one of these is not certain:

- Both versions have a sealed package, and the live site is the one to go back from.
- The provider still has the earlier version and every one of its files, so nothing is built or sent.
- The service has the same storage, migrations and other settings. Only the compatibility date and flags and the way files are served may differ.
- Each save slot that both versions offer belongs to the same game, with the same schema and layout.

A slot that the earlier version does not offer is no refusal. Its saves stay stored, but players cannot load them until a later release offers the slot again. The plan lists each one, and the approval covers that list.

Going back changes code, not data. Accounts and saves stay as the live version left them.

The Emerald-only version from before this repository has no sealed package, so `planRollback` refuses it. Going back to it needs its own rehearsed steps before the first release, under [#26](https://github.com/Wizard-Gang/pokeinfinity/issues/26).
