# Set up a checkout

Use one worktree for each task. Every worktree has its own packages, builds and local service, so two sessions never share output.

```sh
git worktree add ../work -b id-00042-isolate-save-slots origin/main
cd ../work
npm --prefix platform ci --ignore-scripts
npm run check
```

Node 22 or later is enough for the repository checks. Building a game also needs GCC 13.3.1 and libpng, described in [the toolchain guide](toolchain.md). A disposable cloud session installs both, and the platform packages, when it starts. A personal machine is never changed by that step.

## Run it locally

Run these from the repository root. Commit a change in `game/` first, because a game is built from the commit.

| Goal | Command |
| --- | --- |
| Build Emerald for local use | `npm run stage` |
| Build every game and package the site | `npm run build` |
| Serve the site until Ctrl-C | `npm --prefix platform run dev > build/dev.log 2>&1` |
| Serve it beside another session | `npm --prefix platform run dev -- --beside` |

The local service prints its address. It uses test settings, keeps its data outside the repository and knows no live account. `dev` stops earlier local services of this project unless you add `--beside`. It serves Emerald unless `ROM_PROFILE` names another profile, and needs that game staged first. For FireRed / LeafGreen, put `ROM_PROFILE=profiles/gen1-frlg.json` in front of both `npm run stage` and the `dev` command.

For Emerald, any trainer name signs in, and the same name always opens the same trainer. A new one is a test trainer: press Start at the title and choose CONTINUE to stand in the Battle Plaza lobby. The first `dev` run for a build makes the test trainers in Google Chrome, which takes about half a minute. They stay in the ignored `platform/.runs/trainers/` folder and no save enters the repository. See [test trainers](../platform/README.md#test-trainers).

## Choose the checks

Test what the change touches and each caller of it. Run a full suite only on request.

| Change | Check |
| --- | --- |
| Any file | `npm run check` |
| Hooks or tool settings | `node --test tests/hooks.test.mjs tests/agent-start.test.mjs` |
| Platform code that needs no game | `node tools/checks/platform.mjs` |
| One platform feature | `npm --prefix platform test -- world`. Without a name it lists the features. |
| A game rule | `make -j8 check TESTS="Spikes"` in `game/`. A name that matches nothing still exits 0, so read the count. |

Find callers with `git grep -n` on the symbol. A change to the host interface in `game/` affects `platform/adapters/`, `platform/web/` and the pinned builds in `platform/test/fixtures/host-v1/`. A change to a save affects `platform/profiles/saves/` and every supported game.

### Reproduce the two-game save check

In a separate checkout at the PR head, run `node --test tests/contracts.test.mjs` from the repository root. The suite makes disposable saves for every supported game. It reloads each save with a simulated change of build hash and checks that each game rejects the saves of the others. No ROM or personal profile is needed.

Report the commit, passed and total counts, and any skipped checks. If either the reload or cross-game rejection test is missing or skipped, stop and rerun the unfiltered command at the reviewed commit. Repeat the check after any push to the PR. This check covers the save contract. Browser gameplay is checked separately.

## Agent tools

[AGENTS.md](../AGENTS.md) is the entry point for every client, and `CLAUDE.md` only imports it. `.agents/` holds the shared hooks, skills and settings. `.claude` and `.codex` are links to it, so Claude Code reads `.agents/settings.json` and Codex reads `.agents/hooks.json` and `.agents/config.toml` under the names they expect. Codex loads them once the project is trusted, and its hooks must be approved with `/hooks`. On Windows, turn on Developer Mode and `git config core.symlinks true` before you clone. Otherwise the links become text files and no hook runs.

Switching a checkout from before this layout replaces its real `.claude` folder with the link. **Git deletes ignored content inside the old folder without asking.** That includes `settings.local.json` and whole worktrees with uncommitted work when `.claude/worktrees/` is ignored. First copy the local files out and move each worktree elsewhere with `git worktree move`.

Both clients run a local [startup reminder](../.agents/hooks/startup.sh) on startup and resume. It reads no external state. Check [the walkthrough](https://github.com/Wizard-Gang/pokeinfinity-expansion/issues/3) and [handoffs](https://github.com/Wizard-Gang/pokeinfinity-expansion/issues/2) manually if hooks are unavailable. Only remote Claude setup attempts installation. Check the logs on failure and leave missing checks pending. Verify Node, dependencies and any required compiler in each worktree.

Both clients also configure these tools.

- **The guard**, `.agents/hooks/run.sh`, runs before each shell command. It refuses publishing, secrets, force pushes, release tags, deleting a remote branch by push, and repository deletion. Of the `wrangler` commands it allows only local ones and read-only lists. The product owner takes those steps outside an agent session. The only exception for the publisher command is [agent reconciliation](publishing.md#one-attempt-agent-reconciliation) with an owner-issued grant and publishing disabled.
- **The game consoles**, `platform/scripts/mcp.js`, let an agent play in a headless browser. Pass the address of your local service to `open`. Use only disposable agent slots.

GitHub deletes a work branch when its pull request merges, so a session never has to.

The guard catches mistakes and does not replace permissions. It reads the text of a command, so a script, a variable or a Git alias can hide an operation from it. It also cannot tell that `git push origin v1.0.0` names a tag. The GitHub tag rule refuses that push. The limits that hold without it are the GitHub rules, the missing provider credentials, the local settings in `platform/wrangler.jsonc`, which name no live service, and the [Mac publisher controls](publishing.md).

## When something fails

| Sign | Cause and next step |
| --- | --- |
| `Guard: ... is not available` | The command is reserved. Leave it to the product owner. If it was harmless, file an issue with the command. |
| `Guard: Node is missing` | Install Node 22 or later. The guard blocks what it cannot check. |
| `Guard: the command could not be read` | Look for a quote, substitution or heredoc that never closes. |
| `ERR_MODULE_NOT_FOUND` from the platform or the consoles | Run `npm --prefix platform ci --ignore-scripts` in this worktree. |
| A digest or compiler is refused while staging | Compare `arm-none-eabi-gcc -dumpfullversion` with 13.3.1. Then delete the three build folders named in [the platform guide](../platform/README.md#build) and stage again. |
| A local service or test does not start | Read the end of the logs in `platform/.runs/`. |
| Setup of a cloud session failed | Read the end of `build/setup-toolchain.log` or `build/setup-platform.log`. |

To turn the agent tools off after a fault, revert `.agents/` and `.mcp.json` through review. Check that the guard still refuses the commands in `tests/hooks.test.mjs` before you turn them on again.

## Service and save checks

The required PR and main `games` job runs `node --test tests/games.test.mjs tests/contracts.test.mjs tests/services.test.mjs` without building a game. Its service fixtures check the runner and error handling. The following real browser checks run on the frozen release candidate. Use them locally for focused diagnosis on request.

Use a clean checkout with Google Chrome, the game compiler and the locked platform packages. Run `npm run build`, then `node tools/checks/services.mjs`. Add group names, such as `slots`, to run only those. The second command uses the staged games and starts a separate local Worker with scratch storage for each group. Run only trusted revisions on a personal machine.

1. Run the account, checkpoint, keyboard and World tests.
2. Sign in with a separate disposable browser profile for each game. Select the cartridge, leave the starting tile, save, reload and return to the saved tile. The other slots must stay empty after receiving both the original save and one with a substituted header. An unknown slot must refuse the write.
3. Check sign-in, reconnect and full World refusal with `check:login`.
4. Run duel, restore and pause with `check:matches`.

Read the counts in the job summary. For a failure, replay locally and inspect `build/service-checks/`. Keep those logs private. A failed or incomplete group blocks the release receipt. This gate omits phone testing, NPC routes, co-op and optional match scenarios. It never publishes a package.
