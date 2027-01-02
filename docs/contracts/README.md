# Shared contracts

The issue contains the decision and rationale. The implementation PR updates the current specification, callers, compatibility checks and test evidence together. Treat unresolved dependencies as blocked.

| Boundary | Evidence before activation |
| --- | --- |
| [Expansion compatibility](expansion.md) | Pinned tool and gameplay comparisons per affected edition, with tested exceptions |
| [Shared identifiers](../../game/docs/contracts/id-registry.md) | A registry entry with scope and collision checks before use |
| [Appearance](appearance.md) | Shared appearance identity and compatibility checks |
| Host interface | Versioned capabilities, target list and rejection of incompatible inputs |
| [Saves](saves.md) | Schema, layout digest and slot identity per target, including rejection of cross-target saves |
| Build | Compiler, source revision, target, mode, hashes and maximum size |
| [Delivery](release-package.md) | Independent verification, fixed source commit, package identity and recovery target |

These contracts were compared with the live Emerald-only release and with the rebuilt two-game package. They grant no new identifiers. Keep private material outside this public repository.

## Supported games

[targets.json](targets.json) names every game that a release ships, and what the platform relies on for each. `tools/checks/games.mjs` checks registration before staging, then compares a fresh build with it.

Run `node --test tests/games.test.mjs tests/contracts.test.mjs` without building a game. Each release profile must resolve to one engine target, host build, pinned handoff, site choice and save slot. Games share the schema and layout digest but have distinct game IDs, cartridge numbers and save IDs. Engine-only names stay outside the release. The extra profile in the test exists only in memory and reserves no ID.

| Field | Meaning |
| --- | --- |
| `interface` | Host interface version and region layout, the same for every game |
| `size` | ROM size that warns and size that is rejected, in bytes |
| `game`, `saveId`, `cartridge` | The game's ID on the site, its save slot and the ID inside its saves. See [saves and identity](saves.md). |
| `capabilities` | Exact host capability bits. 7935 is every bit that `game/include/host_interface.h` defines, 0 to 7 and 9 to 12. Bit 8 is reserved. |
| `catalog` | Battle Plaza catalog version, or `null` for a game without one |
| `saveSchema`, `saveLayoutSha256` | Save format that the save slot holds |
| `tests` | Name prefixes or files of the native tests to run. Each must select at least one test. |

A pull request that changes one of these values changes the contract, so its issue needs the decision first. A new game also needs a native check in the receipt job of `.github/workflows/release.yml`. The required `games` job checks target coverage on each PR and main push.
