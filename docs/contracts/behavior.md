# Native behavior comparisons

Follow the [toolchain setup](../toolchain.md) and run each command from the repository root. They use test cartridges with disposable memory. No personal trainer or browser session is needed.

```sh
node tools/checks/games.mjs emerald
node tools/checks/games.mjs firered
node tools/checks/games.mjs heartgold
```

The comparison uses [native tests](../../game/test). Reproduce its expectations with the inputs below. Each invocation builds the committed game, verifies the host pin, then runs the native tests without the host build flag. FireRed and LeafGreen share one run with BUILD=firered. This evidence covers common code only.

| Profile | Baseline observations | Limit |
| --- | --- | --- |
| Emerald | 12 of 12 named assertions passed, 7 of 7 field samples matched | No regional playthrough |
| FireRed | 12 of 12 named assertions passed, 7 of 7 field samples matched on gen1-frlg | No independent edition selection |
| LeafGreen | Same gen1-frlg results | No additional execution |
| HeartGold / SoulSilver | 12 of 12 named assertions passed, 7 of 7 field samples matched on gen2-hgss | One combined build, so no edition selection. Followers are on in this game. |

## Replay matrix

Each row runs on every target. The runner reports the game, current source revision, baseline revision, expected and observed verdict per case and field sample counts. PASS means the named native assertions below held. Only the field records have a separate byte comparison.

| Input and scenario | Expected observation |
| --- | --- |
| [Avatar](../../game/test/avatar.c) · Set each stylist look for both story genders, save, reload, cycle, surf and return to walking. | The selected walking model, movement art and battle portraits follow the [appearance contract](appearance.md). |
| [Field view](../../game/test/host_field.c) · Place the avatar at (120, 80), face south, north, west and east, then move south and east. Query outside the field and in battle. | Six poses preserve facing, frame, flip, signed screen coordinates, dimensions and graphic ID. The outside view clears those fields. Compare the first 12 bytes of each 48-byte reply in pose order, excluding names, location text and streaks. |
| [Transitions](../../game/test/host_npcs.c) · Request (20, 10) before entering the field, with a gap in the wall, then with the gap sealed. | Reject the first request, land adjacent on the second and refuse the last without locking controls. |
| [Battles](../../game/test/battle/move_effect/fixed_hp_damage.c) · Use Sonic Boom against Rattata and Aron. Separately replay the [host battle](../../game/test/host_npcs.c) send, attack, hit, faint and clear events. | Both opponents lose 20 HP. The attacker returns, the fainted object disappears and the court clears. The fixed damage test is identical to [Emerald Expansion](https://github.com/Wizard-Gang/pokeemerald-expansion/blob/e5c113b4a26c29443b57dfa0cd3ea850e927d4ae/test/battle/move_effect/fixed_hp_damage.c#L10-L29). |
| [Clock](../../game/test/clock.c) · Step across each phase boundary in both profiles, midnight and missed days. Reload and repeat an earlier day. | Early morning begins at minute 301 and late at 420. Daily and weekly callbacks coalesce and do not replay across slots. |
| [Saves](../../game/test/save.c) · Try foreign cartridge and schema values. Write end-of-block markers, clear memory and reload twice. | Incompatible saves are refused. The original markers survive both reloads in their own slot. |
| [Followers](../../game/test/follower.c) · Simulate overlapping map generations, hide and reload, then toggle the interaction profile. | One eligible object remains after refresh. Disabling removes the sprite and suppresses reactions. |

Run `node --test tests/behavior.test.mjs` for the offline failure cases. Missing baselines, missing or duplicate observations, empty filters, unexpected verdicts and changed field samples fail even if another case passes. Investigate differences under the [expansion contract](expansion.md) before changing expectations.

## Limits

The shared engine keeps separate slots and combines two Kanto editions. The HnS progression clock does not establish weekday behavior. Regional warp playthroughs, separate edition choices, browser comparisons and activation of followers remain open. The `Match call` tests cover calls, cooldowns and rematches with made-up regions. No pinned baseline for them exists, because the baseline neither saves nor declines a call. New profiles need explicit evidence before they can pass.
