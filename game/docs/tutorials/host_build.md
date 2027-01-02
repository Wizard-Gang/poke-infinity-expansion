# The Battle Plaza and the optional host build

This fork builds each cartridge from one source tree, with or without the host interface. Neither needs another repository.

| Build | Command | Output |
| --- | --- | --- |
| Standalone | `make -j8` | `pokeemerald.gba`, with none of the host interface linked, and `pokeemerald.manifest.json` |
| Host-enabled | `make tidyhost && make -j8 HOST=1` | `pokeemerald-host.gba`, `.manifest.json` and `.catalog.json` |
| Host-enabled FireRed | `make -j8 firered HOST=1` | `pokefirered-host.gba` and `.manifest.json`. No catalog, because Kanto has no Battle Plaza |

`HOST=1` defines `HOST_INTERFACE=1` and uses its own object folder. The host manifest and catalog name the commit they were built from, so they are refused for a tree with uncommitted changes. `make check` compiles the interface for its tests without `HOST=1`. Helpers used only by tests sit behind `TESTING` and are in neither cartridge.

## Manifest

`tools/host/host_manifest.py` writes a manifest for every target, `make firered` and the others included. `HOST=1` adds the interface fields below.

| Field | Contents |
| --- | --- |
| `target`, `revision`, `romSha256` | What was built. `revision` is null for a standalone build of a tree with uncommitted changes |
| `romBytes`, `freeBytes` | Bytes used and left of the 32 MB cartridge |
| `largest` | The 20 object files that take the most ROM |
| `saveSchema`, `saveLayoutSha256`, `saveBytes` | The save layout, see [Saves](#saves) |

The build warns from 30 MB and fails from 31 MB (1 MB is 1048576 bytes). Either way it prints the 20 largest files. A failed build leaves its ROM but no manifest, so the next `make` checks it again.

## Interface

A host finds the descriptor and the mailbox through the manifest, in this order:

1. Check the ROM's SHA-256 against `romSha256`.
2. Read `descriptorOffset`, `mailboxAddress`, `capabilities` and `regions`. Addresses move between builds, so never hard-code them.
3. Check `layoutSha256`, which covers the region names, offsets, sizes and writers.
4. Write the capability bits the host supports.

- **Version** 1.0, little-endian, one 768-byte mailbox in EWRAM. Each region has one writer. Region sizes stay fixed when a capability is absent.
- **Capabilities** must be set on both sides. `HOST_CAPS` in `include/host_interface.h` lists all twelve bits (7935). Bit 8 is kept for text entry. A host that sets only the old 255 gets the old behavior.
- **Commands** are written payload first and `seq` last. The reply echoes `seq` and gives a status: 0 OK, 1 unknown id, 2 bad length, 3 wrong state or missing capability, 4 invalid payload, 5 stale lineup or match.
- **Without a host** the host-enabled cartridge keeps the native menus and never waits for a reply.

Payloads are specified next to the code that reads them:

| Header | Contents |
| --- | --- |
| `include/host_interface.h` | Regions, command ids, statuses, session and pacing |
| `include/host_field.h` | `FIELD_VIEW` and `RENTALS` |
| `include/host_npcs.h` | `FIELD_NPCS`: up to eight other trainers as field objects, and what A on one does; `FIELD_TELEPORT`; `FIELD_CALL`, a message or question from the host |
| `include/host_battles.h` | `FIELD_BATTLES`: Plaza battles acted out on the court |
| `include/host_cable.h` | The link cable between two games |
| `include/host_platform.h` | Menu offers, dialogs, trainer id and identity |
| `include/plaza_exhibition.h` | Lineups, matches, field matches and battle actions |
| `include/plaza_transport.h` | The v1 rental and team records |

`FIELD_VIEW` (`0x0026`) reports whether the player is free, which matches could start, the avatar as drawn on screen, the trainer name and the map label. `RENTALS` (`0x0011`) returns the live checked-in build in two chunks, with a check value that shows an edit between them. Both are read-only.

No command sets the random number generator. Tests set their own seeds.

## Catalog

`tools/host/host_catalog.py` reads the game data back from the finished ROM: rentals, presets, looks, species, moves, items and the format rules. Rental and preset ids are append-only, and `tools/host/plaza_ids.json` is their ledger. `--check` verifies any tree. `--fixtures DIR` also writes the shared samples.

## Saves

`SAVE_SCHEMA` in `include/constants/save.h` is **7**, the same for every cartridge. It is published in the catalog and kept in SaveBlock2. Bump it when the meaning or layout of a saved field changes, and choose a fresh save namespace. A native save can survive a compatible rebuild. An emulator checkpoint needs the exact ROM.

SaveBlock2, sector 0 of the save, starts its header at 0x90:

| Offset | Field | Holds |
| --- | --- | --- |
| 0x90 | `u16 saveSchema` | `SAVE_SCHEMA` |
| 0x92 | `u16 cartridgeId` | Which cartridge wrote the save, see the [ID registry](../contracts/id-registry.md#cartridges) |
| 0x94 | `u16 avatarId` | Reserved for the shared avatar, 0 for now |
| 0x96 | 2 bytes | 0 |

The game treats a save as corrupt, and offers no CONTINUE, when any of these is true:

- It has another schema or cartridge ID.
- A sector is damaged. The checksum in each sector's footer covers the 4084 bytes before the footer: 3968 bytes of data and 116 of SaveBlock3.
- Its 17 sectors do not all have the same save counter, as after a save that was cut short.

`saveLayoutSha256` is a fingerprint of the offset and size of every saved field, and of what the checksum covers, taken from the compiler (`tools/host/save_layout.py`). Names, comments and other code do not change it. The accepted fingerprint and schema of each target are in `tools/host/save_layouts.json`, and the build fails if they do not match:

1. The layout changed by accident: undo it.
2. The layout has to change: that needs a decision in an issue first. Then bump `SAVE_SCHEMA` and run `make accept-save-layout BUILD=firered` for each target. It refuses a changed layout under an old schema number.
3. The target is new: the same command records its first entry.

The fingerprint cannot see a field that gets a new meaning at the same place and size, or a flag or variable number that moves. Bump the schema for those by hand.

## The test area

- **EV training.** The old party EV editor is gone. EVs and IVs are now set on checked-in rentals, through the Plaza's own menus. Changes apply at once, within 252 per stat and 510 in total.

## Tests

```
make -j8 check TESTS="Host"
make -j8 check TESTS="Plaza"
make -j8 check TESTS="Test area"
make -j8 check TESTS="test/save.c"
```

These cover the interface, the match and battle flow, the test area, and which saves the game refuses. No browser or host program is needed.
