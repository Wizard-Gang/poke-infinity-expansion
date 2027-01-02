# Saves and identity

How the site decides which game a save belongs to. `tests/contracts.test.mjs` checks every value and refusal below with saves it makes itself.

## Each game's identity

| | Emerald | FireRed / LeafGreen | HeartGold / SoulSilver |
| --- | --- | --- | --- |
| Build target | `emerald` | `firered` | `heartgold` |
| Game ID on the site | `emerald` | `gen1-frlg` | `gen2-hgss` |
| Save slot (`saveId`) | `emerald-v8` | `gen1-frlg-v3` | `gen2-hgss-v1` |
| Cartridge ID inside the save | 3 | 1 | 2 |
| Save schema | 7 | 7 | 7 |

[targets.json](targets.json) holds these with the save layout digest. All targets have the same schema and layout. Two games never share a game ID, a slot or a cartridge ID, so one game never loads the save of another.

[One save format for every game](save-compatibility.md) describes the shared layout and why it started fresh.

These are separate names on purpose. The game ID stays for the life of a game. A slot gets a new ID when old saves can no longer load. The cartridge ID travels inside the save and is never reused.

## Where each value lives

| Value | Owner | Must agree with |
| --- | --- | --- |
| Schema and cartridge ID | `game/include/constants/save.h` | The save profile, the game profile and the [ID registry](../../game/docs/contracts/id-registry.md) |
| Accepted layout | `game/tools/host/save_layouts.json` | The host manifest and the save profile |
| Game ID, slot and schema | `platform/profiles/<game>.json` | `targets.json` |
| Flash format, header positions and accepted layouts | `platform/profiles/saves/<saveId>.json` | The built game |

## When a save is accepted

An account has one slot for each `saveId`, and the service offers only the slots of the games it was built with. A save must pass all of these. A refused save never replaces the one in the slot.

1. Its label names this slot, this schema and a layout from the save profile.
2. Its flash is whole: every sector once, unbroken and from the same save.
3. The schema and cartridge ID inside the flash match the profile. The game checks these two again when it loads.

The ROM hash is recorded and does not decide. A rebuilt game keeps its players' saves while the schema and layout stay the same. The emulator's own snapshot resumes only on the same ROM. Otherwise the game starts from the flash save.

## Saves of earlier formats

| Slot | Schema | Why the current game refuses it |
| --- | --- | --- |
| `emerald-v5`, from the Emerald-only release | 4 | The checksums do not cover every byte, and there is no cartridge ID |
| `emerald-v6`, `gen1-frlg` | 5 | Each game had its own layout |
| `emerald-v7`, `gen1-frlg-v2` | 6 | The layout has no room for the waiting call and the time of the next one |

- Trainers keep their account and start a new game in `emerald-v8` and `gen1-frlg-v3`.
- The earlier slots are not offered. Nothing converts them, and a release or a rollback may purge them.
- Returning to an earlier release offers its own slots again, with whatever they still hold. All releases use the same account storage.

## Changing a contract

Decide on an issue first. Then change every place in the same pull request.

| Change | Do this |
| --- | --- |
| New item, flag, variable, trainer or cartridge ID | Claim it in the ID registry before using it. Never reuse one, also not after its content is removed. |
| Field moved, resized or given a new meaning | Raise `SAVE_SCHEMA`, note the reason beside it and run `make accept-save-layout BUILD=<target>` in `game/` for every target. The layout check cannot see a new meaning in the same place. |
| New schema or layout | It applies to every target at once. Give each game a new `saveId` and save profile. Add a layout to an existing profile only after showing that its saves load. Update `targets.json`. |
| New game | Claim a cartridge ID. Add a game profile, a save profile, a contract entry and a build check. |
| Game removed | A release refuses to drop a game that the live site has, because its saves would be stranded. |

After any of these, run `node --test tests/contracts.test.mjs` and the game check for each target. `npm run pin` records the new build.
