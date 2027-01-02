# One save format for every game

This page records how Emerald, FireRed / LeafGreen and later targets come to share one save format. It describes schema 7, which every target writes. Schema 6 was the first shared format. Schema 7 adds the calls at the end of SaveBlock1. [Saves and identity](saves.md) describes the slots and when a save is accepted.

`tests/contracts.test.mjs` checks the mapping table below against the schema 5 sizes and the recorded layout, and the identity rules with synthetic saves.

## Decision

1. **One layout.** Every target uses the common layout below. It is the schema 5 layout of Emerald with the fields that only FireRed has added at the end of SaveBlock1, followed by the fields that came later.
2. **Start fresh.** Saves are not kept across a change of format. Nothing converts a save of an earlier schema and no reader for one remains. A release or a rollback may purge saves.
3. **Identity stays separate.** A game ID, a slot and a cartridge ID still belong to one game. A shared layout never lets one game load the save of another.

### Alternatives

| Choice | Result |
| --- | --- |
| New slot, no conversion (chosen) | No code for old formats. The new game never meets an old save, and a rollback is not held up by the slot. |
| Same slot, purged first | Same effect for players, but the release needs a step that deletes data. [Recovery](../recovery.md#roll-back) also refuses a rollback when a slot that both releases offer changed its layout. |
| Read or convert schema 5 | Keeps progress. The product decision is that this is not needed, so its code and tests would have no use. |
| Separate layouts | No restart, but every later shared feature keeps two offsets for one field |

Replacing only the expected digest is refused. FireRed would read old variables as flags.

### Consequences to accept

- Players start a new game when the shared format is released, and again whenever a later change raises the schema.
- After a rollback the earlier release offers its own slot again. What it holds is not guaranteed, because saves may have been purged.
- FireRed uses 2,292 more bytes for SaveBlock1 and 140 more for SaveBlock3 in memory. It still fits: the host build uses 241,548 of 262,144 bytes of EWRAM, up from 239,116. IWRAM stays at 28,196 of 32,768 bytes.

## Common layout

| Part | Emerald, schema 5 | FireRed, schema 5 | Common, schema 7 | Capacity | Left |
| --- | --- | --- | --- | --- | --- |
| SaveBlock1 | 18112 | 15880 | 18180 | 27776 | 9596 |
| SaveBlock2 | 3884 | 3884 | 3884 | 3968 | 84 |
| SaveBlock3 | 1412 | 1272 | 1412 | 1972 | 560 |
| PokemonStorage | 34748 | 34748 | 34748 | 35712 | 964 |

The recorded HeartGold layout is the same as Emerald's.

### Flash

This part is the same in every schema since 5. Numbers are little endian.

| Sectors | Content |
| --- | --- |
| 0 | SaveBlock2 |
| 1-7 | SaveBlock1, 3968 bytes in each |
| 8-16 | PokemonStorage, 3968 bytes in each |
| 17-27 | Unused |
| 28-29, 30, 31 | Hall of Fame, Trainer Hill, recorded battle. Same structures in every target. |

| Offset in sectors 0-16 | Size | Content |
| --- | --- | --- |
| 0 | 3968 | The block's part, then zeros |
| 3968 | 116 | The next part of SaveBlock3, by sector ID, then zeros |
| 4084 | 2 | Sector ID |
| 4086 | 2 | Checksum: add bytes 0-4083 as 32-bit numbers, then add the high half of the sum to the low half and keep 16 bits |
| 4088 | 4 | Signature `0x08012025` |
| 4092 | 4 | Save counter, equal in all 17 sectors |

A special sector keeps its own checksum. The schema is at offset 144 of SaveBlock2 and the cartridge ID at 146. The avatar ID at 148 stays 0 until a later change gives it a meaning.

### Mapping

Every byte of SaveBlock1 and SaveBlock3 is in exactly one row, as `offset+size`. A dash means that the game has no such field. SaveBlock2 and PokemonStorage keep every offset, so only the schema number in SaveBlock2 changes. The table shows where the code of each game finds a field after the change.

| Field | Emerald | FireRed | Common | Rule |
| --- | --- | --- | --- | --- |
| Position to object templates | B1 0+4844 | B1 0+4844 | B1 0+4844 | Same field |
| Flags | B1 4844+1280 | B1 4844+288 | B1 4844+1280 | Larger for FireRed |
| Variables | B1 6124+1952 | B1 5132+512 | B1 6124+1952 | Larger for FireRed |
| Game statistics to Walda phrase | B1 8076+10036 | B1 5644+10036 | B1 8076+10036 | Same field |
| Trainer Tower challenge | - | B1 15680+4 | B1 18112+4 | New for Emerald, zeros |
| Trainer Tower records | - | B1 15684+48 | B1 18116+48 | New for Emerald, zeros |
| Rival name | - | B1 15732+8 | B1 18164+8 | New for Emerald, zeros |
| Calls | - | - | B1 18172+8 | New in schema 7, zeros |
| Plaza to win streaks | B3 0+1272 | B3 0+1272 | B3 0+1272 | Same field |
| Route 5 daycare | B3 1272+140 | B1 15740+140 | B3 1272+140 | Same field |

### Fields that move in FireRed

These are the fields of the row "Game statistics to Walda phrase" with their common offsets. Emerald's are the same and FireRed's are 2432 lower. All other offsets are in the mapping, and the full structures are in `game/include/global.h`.

| Offset | Field | Offset | Field |
| --- | --- | --- | --- |
| 8076 | Game statistics | 15256 | Gift ribbons, padding |
| 8332 | Berry trees | 15267 | External event data and flags |
| 9356 | Secret bases | 15308 | Roamers |
| 12556 | Room and secret base decorations | 15336 | Enigma Berry |
| 12732 | TV shows and news | 15388 | Mystery Gift |
| 13696 | Mass outbreak | 16264 | Pokédex seen, then caught at 16393 |
| 13716 | Gabby and Ty | 16524 | Trainer Hill times |
| 13728 | Easy Chat phrases | 16540 | Event script |
| 13776 | Mail | 17544 | Record mixing gift |
| 14352 | Trendy sayings | 17560 | Lilycove lady |
| 14360 | Old man | 17624 | Trainer names |
| 14424 | Dewford trends | 17864 | Union Room texts |
| 14464 | Contest winners | 18076 | Trainer Hill |
| 14880 | Daycare | 18088 | Walda phrase |
| 15168 | Link battle records | | |

### Calls

| Offset | Size | Content |
| --- | --- | --- |
| 18172 | 4 | Minute of the local clock from which a contact may call again |
| 18176 | 2 | The contact whose call waits for a safe moment, plus 1. 0 means none. |
| 18178 | 2 | Unused, 0 |

### Same place, own meaning

One layout does not give a number one meaning. These values depend on the cartridge ID of the save.

| Value | Why |
| --- | --- |
| Flags and variables | FireRed numbers its own from `flags_frlg.h` and `vars_frlg.h`. Emerald and HeartGold use `flags.h` and `vars.h`. |
| Rematches and trainer numbers | Each has its own table |
| Map and warp numbers | They point into the maps of the build |
| Rival name | Only FireRed reads it. A new FireRed game marks an empty name with `0xFF`. Zeros mean that the game has none. |
| Trainer Tower | Emerald and HeartGold keep it in memory and lose it on reset. Storing it there is new behavior and needs its own issue. |
| Waiting call | The number points into the contact list of the build. Kanto has no phone and leaves it at 0. |
| Route 5 daycare | Same meaning in every game. FireRed's moves from SaveBlock1 to SaveBlock3. |

This is why the cartridge ID, and not the layout, decides who may load a save.

## Versions and identity

- Schema 7 names the common layout for every target. Any later change to a field, its size or its meaning raises the number for all targets at once and gives each game a new slot.
- A save of another schema is refused, never read in part. To undo a change of format, go back to the earlier release and its slots.
- New shared fields go at the end of a block. Fields of one game stay reserved in all of them and are never given to another.
- Every target must have the same schema and digest. The game ID, slot and cartridge ID must differ. The slot must refuse a save whose label was replaced, by the cartridge ID inside it.
- Emerald uses the slot `emerald-v8`, FireRed / LeafGreen `gen1-frlg-v3` and HeartGold / SoulSilver `gen2-hgss-v1`. The Sinnoh build is not shipped and has no slot.

## Evidence and limits

Compiled with GCC 13.3.1, Emerald, FireRed, HeartGold and Platinum all give 18180, 3884 and 1412 bytes and the digest `080dcb1494e8026fb166714585e4764c81532c8cca2921508274f806595d4579`. A different digest means that the layout differs from this page.

No real save was used. This page authorizes no purge of live data. That belongs to the release or rollback that needs it.
