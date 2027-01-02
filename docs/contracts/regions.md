# Games and regions

One engine source builds every game. A game is one build target in `game/Makefile`. Every target has its own identity.

`game/include/constants/game_description.h` has one block per target, and `constants/global.h` includes it for every file. Engine code that differs by game reads a field from that block. New code does not test for a game by name. Older `IS_FRLG` tests move over when their code changes.

| Field | Meaning |
| --- | --- |
| `GAME_REGION` | Home region. It must match the map set that mapjson builds for the target. |
| `GAME_START_MAP`, `GAME_START_X`, `GAME_START_Y` | Where a new game begins. -1 for both is the middle of the map. |
| `GAME_START_IN_TRUCK` | Whether the moving truck scene plays first |
| `GAME_START_HEAL` | Where the player wakes after fainting until a script sets another place. `HEAL_LOCATION_NONE` when a script in the first map sets it. |
| `GAME_USES_MACHINE_CLOCK` | Whether the game goes by the clock of the machine. A new game then starts the daily events itself, and resets the clock only if it does not work. In the other games a new game on an empty save resets the clock, and the story starts the daily events. |
| `GAME_DEX_ENDS_AT_DEOXYS` | Whether the complete Pokédex stops at Deoxys and leaves out Lugia and Ho-Oh |
| `GAME_HAS_CRIES` | Whether the cartridge holds the Pokémon cries, about 9 MB. The HeartGold / SoulSilver and Sinnoh builds go without them for now, and [#22](https://github.com/Wizard-Gang/pokeinfinity-expansion/issues/22) brings them back. |
| `GAME_HAS_TIME_ENCOUNTERS` | Whether wild Pokémon depend on the time of day. Only the HeartGold / SoulSilver build has it on. |
| `GAME_HAS_FOLLOWERS` | Whether the lead Pokémon walks behind the player. Only the HeartGold / SoulSilver build has it on. A scene where it would stand in the way starts with `startfollowerscene` and runs `endfollowerscene` before every way out. |

Other parts of a region already have one source. Do not copy them into the description.

| Part | Source |
| --- | --- |
| Maps and layouts | `region` in each `map.json`, `layout_version` in `layouts.json` and `rom_maps` in `game/tools/mapjson/mapjson.cpp`. Layouts of a later region go at the end, and a game without them leaves their rows out. |
| Map groups | `group_order` in `game/data/maps/map_groups.json` for Hoenn and Kanto, `region_groups` for every later region. Region groups are only ever added at the end. Their maps have the same number in every game, and a game without them keeps the same ROM. |
| Respawn points | `game/src/data/heal_locations.json`. `only_in` limits an entry to one game, such as `IS_DPPT`. |
| Place names | `regions` in `game/src/data/region_map/region_map_sections.json`. Each region after Kanto reuses the same numbers, and only its own games know its names. A save keeps a place in one byte, which leaves each of these regions 43 names. |
| Region map | `gRegionMapInfos` and `GetMapSecIdAt` in `game/src/region_map.c`. The rectangle of a place in `region_map_sections.json` must cover its squares in `region_map_layout_*.h`, or in `region_map_johto.h` for Johto. Sinnoh has no second table: its rectangles are the squares, and `node tools/checks/regions.mjs` refuses a place without squares of its own. A region without a map of its own shows Hoenn's. |
| Wild Pokémon | `game/src/data/wild_encounters.json`, and the guard for each table in `game/tools/wild_encounters/wild_encounters_to_header.py`. A label that ends in `_Morning`, `_Day`, `_Evening` or `_Night` is the table for that time. A map without an evening table uses the day's, and any other missing time uses the morning's. A label without a time counts as the morning's. |
| Trainers, flags, variables and items | [Shared identifiers](../../game/docs/contracts/id-registry.md), checked by `tools/checks/identifiers.mjs` |
| Site profile, slot and cartridge ID | [targets.json](targets.json) and `platform/profiles` |

## Combined builds

Games of one pair or trio can share a build. HeartGold and SoulSilver are one combined build, and so are Diamond, Pearl and Platinum. A combined build is one game here: one target, one description, one game ID, one cartridge ID and one save slot, with the content of every game in it. Cartridge ID 2 serves HeartGold and SoulSilver, and 4 serves Diamond, Pearl and Platinum. FireRed and LeafGreen already share one build.

Do not add a target or an identity for a single game of a combined build. When the originals contradict each other, the issue that brings the content decides what the build does. Black and White have no decision yet.

One game never loads the save of another. The cartridge ID in the save is what the engine compares, so no two targets may share one.

## The HeartGold / SoulSilver build

`make -C game heartgold` builds HeartGold and SoulSilver as one unreleased game. A new game starts in the player's bedroom in New Bark Town. The story goes on to the first badge. It covers New Bark Town, Cherrygrove City, Violet City, Routes 29 to 31, Sprout Tower, the Gym and the buildings. The ways to Routes 27, 32, 36 and 46 and to Dark Cave stay closed until those maps arrive. People use sprites that the engine already has, because object graphics have the same numbers in every game. Read [#7](https://github.com/Wizard-Gang/pokeinfinity-expansion/issues/7) for the next parts.

Some things differ from HeartGold and SoulSilver for now:

- The Mystery Egg and the Apricorn Box are story text and flags. A new item would change the item numbers of every game.
- Of the seven siblings of the weekdays only Tuscany is here, because the others stand on maps that are not built. On Tuesdays she waits on Route 29, once the player has the first Badge. Her Shock Ribbon needs all seven.
- The game goes by the clock of the machine, as on the DS, and a new game starts the daily events. Nothing in the game sets the time.
- The Elder gives no TM. His was Flash, which is an HM here, so TM70 holds another move.
- In the catching lesson on Route 29, the friend's Marill is at level 5 and the wild Rattata at level 4. The public guides give no levels.
- Professor Oak opens a new game with the picture that the engine already has, and the music of the scene is still Emerald's. Before him the game offers help with the controls and the adventure. That text is our own, because the originals describe the touch screen. Oak's first line follows the clock, and is the one of midday if the clock does not work.
- The title screen shows a scene that was drawn for this build, with Ho-Oh, Lugia and Suicune around a lighthouse, and its banner names both games. The title song is still Emerald's.
- The Vs. Recorder and its scene are missing.
- Mom saves money from the day that Elm has the Egg. A quarter of the winnings from Trainers goes to her while she saves, and she holds up to 999,999. She buys gifts from it, which a delivery man hands over in the Poké Marts while some wait. Five of a Berry are always of one kind. She does not call about them, and mentions them at home.
- The phone works from the day that Mom hands over the Pokégear. Joey and Wade offer their number after their battle and every time the player talks to them, until the player says yes. They call in words of our own, which are in `game/src/data/contacts_johto.h`. Neither asks for a rematch until he has a second team in `gRematchTable`, which comes with the Radio Tower. The Pokégear has no list of numbers yet, so the player cannot call.
- The region map names the towns, the routes, Lake of Rage and Mt. Silver. That takes 36 of the 43 names. About 17 caves, towers and parks are still to come, so they do not all fit and the slice that brings them must settle this first. Until then their squares have no name, and Sprout Tower counts as Violet City.
- The region map has no close-up pictures of the towns, and nobody can fly in Johto yet. Players read it in the Pokégear, once the Guide Gent has given them the Map Card, and on the area page of the Pokédex. A box there shows the weekday and the time in the 24-hour format, unless the clock does not work. The weekday is our addition. The maps on the walls have no such box. The Pokégear has no other screen yet, and the PokéNav is not in this build's menu.
- The rival, Falkner and the Elder use pictures and trainer classes that the engine already has. Their teams are in `game/src/data/trainers_johto_story.party`, which only this build includes.

Its regional Pokédex has the 256 Pokémon of the Johto list in HeartGold and SoulSilver, in their order. The list is `FOREACH_SPECIES_IN_JOHTO_DEX_ORDER` in `game/include/constants/pokedex.h`. Every other Pokémon is in the National Pokédex only. The order was checked against [Pokémon Heart and Soul](https://github.com/Wizard-Gang/pokehns-expansion/blob/167aa6d537b109bb229c231ddce4616974c4da71/CREDITS.md) by its authors, which builds on Modern Emerald, RHH's pokeemerald-expansion and pret's pokeemerald. That game also lists 26 later evolutions, which this build leaves out.

## The Sinnoh build

`make -C game platinum` builds Diamond, Pearl and Platinum as one unreleased game. A new game starts in the player's bedroom in Twinleaf Town. The story goes on to the Parcel that Barry's mother hands over. That part covers Twinleaf Town, Route 201, Verity Lakefront, Lake Verity, Sandgem Town and their buildings. The way to Route 219 stays closed. Where the originals differ, this part follows Platinum.

North of Sandgem Town the region is original. Nothing there is converted from Diamond, Pearl or Platinum. Briar Lane leads to Copperwick, a town of bell makers, where the player can bring back the lost clapper of the town's bell. Its maps use Hoenn's outdoor tiles, and its rooms use layouts from Sandgem Town. Barry takes the Parcel there after a second battle, and Garrick leads the Steel Gym and gives the Chime Badge. Sinnoh's eight Badges have flags of their own, while the Trainer Card still shows the pictures of Hoenn's. With that Badge, two road workers open the way north to Tollgate Road.

Windrow Pass, Windrow Tunnel and Larkspire are the third part of the original region: a mountain path, a cave with the Hush in a side hall, and a town whose bell guides flying Pokémon home. The Gym opens once the bell rings again. Its arrows carry the player from floor to floor, and two switches turn them around. Ansel gives the Updraft Badge there. The way south to Saltmere stays closed until that map arrives. Its maps use tiles of Hoenn, and only the bell tower is drawn for it. Read [#9](https://github.com/Wizard-Gang/pokeinfinity-expansion/issues/9) for the next parts.

The maps, texts and scenes up to Sandgem Town come from [pret's pokeplatinum](https://github.com/pret/pokeplatinum). The Nintendo DS draws its maps as 3D models, so the tiles here are pictures of those models in the 16 colors per palette that this hardware has.

Some things in that part differ from Platinum for now:

- Barry doesn't walk behind the player to the lake. He runs ahead and waits there, and he calls out when the player goes the other way. A partner who follows would change the saves of every game.
- The rival is always called Barry. Platinum's introduction lets the player name him.
- A new game opens with Wren, the keeper of the Crown Belfry, and a Chingling instead of Professor Rowan. She is an original character with the picture of an Expert, and her text belongs to the original story of this build. The music of the scene is still Emerald's.
- The Pokédex has no Sinnoh order. The Journal is story text.
- The region map is original. It shows the whole region of the plan on [#9](https://github.com/Wizard-Gang/pokeinfinity-expansion/issues/9), and a place has a name once its maps are in the build. It has no close-up pictures of the towns, and nobody can fly in Sinnoh yet.
- People use sprites that the engine already has, such as Wally for Barry, Professor Birch for Rowan and Steven for Cyrus. The music comes from Hoenn and Kanto.
- Water doesn't move, doors don't open and wild Pokémon are the same at every time of day.
- The Pokémon Center has one floor.
- The title screen shows an original scene that was drawn for this build: the Crown Belfry, a Chingling and the lights of the eight towns, one of them dark. Its banner reads SINNOH and EIGHT BELLS. The title song is still Emerald's.
- Two items are missing, because the player can't reach them yet: the hidden Odd Keystone at tile 11, 29 in Twinleaf Town and TM38 at tile 25, 54 on the west bank of Lake Verity. The part that brings Surf adds them.
- The encounter rate in the grass is 20 where Platinum has 30. Platinum turns away 60% of the tries first, so its 30 means a battle on about 12% of the steps. This engine has no such rule, and its 20 means about 11%. 30 would mean about 17%.

The trainers' teams are in `game/src/data/trainers_sinnoh.party`, which only this build includes.

### Tollgate Road, Hushwood and Fernhollow

This part is original. Nothing in it is converted from Diamond, Pearl or Platinum. Tollgate Road leads north through Hushwood to Fernhollow, whose Dusk Bell used to call people home through the wood. A group called the Hush has taken its clapper. The player wins it back in Hushwood, Alder rings the bell, and the Gym opens. Its Leader Tamsin uses Bug types and gives the Frond Badge.

- The maps use Hoenn's outdoor tiles, and the rooms use layouts from Sandgem Town and Twinleaf Town.
- Copperwick and Tollgate Road have different second tilesets. Within seven rows of their border, both use tiles of the first one only, because the engine draws a neighbor with the tiles of the current map.
- A woodcutter lets nobody onto the road east of Fernhollow before the Frond Badge, so the Gyms are played in order.
- East of Fernhollow a strip of forest joins it to Windrow Pass. It uses tiles of the first tileset only, for the same reason.
- The state of the story is `VAR_FERNHOLLOW_STATE`. People who come and go with it are hidden by temporary flags that each map sets when the player arrives.
- In the Gym, each Chingling wakes one kind of cocoon and lets the two others fall asleep. The ledge always leads back to the entrance, and the cocoons sleep again when the player returns.

### Gullwater, Mistfen and Stillwater

This part is original too. Gullwater is a sea route east of Saltmere. It leads to Mistfen, a marsh in fog, and on to Stillwater, whose Ghost Gym is the fifth one. The sea west of Gullwater stays closed until Saltmere joins, and the road north of Stillwater until Cinder Road does.

- `VAR_STILLWATER_STATE` keeps the story. At 0 the Fog Bell in Mistfen's Bell House is silent, the marsh is in fog and the Gym is closed. At 1 the bell rings again and the Gym is open. At 2 the player has the Wisp Badge.
- In the fog, notched posts mark the way. A wrong turn leads back to the start of the marsh. The turns stop working once the bell rings.
- Fog on the map starts Misty Terrain in every battle there, because `B_OVERWORLD_FOG` follows the latest games.
- The Gym has three bells. They ring from the lowest voice to the highest and then the middle one, as the stone at the entrance says. Each right bell brings light, and a wrong one silences them all. `VAR_STILLWATER_GYM_BELLS` counts them, and the map draws them and the stones in front of Isolde when it loads.
- The officer in the Bell House also has the clapper of Saltmere. The player keeps it for the bell keeper there.
- Spiritomb waits at the cairn in Mistfen for the Odd Keystone from Gullwater. Rotom waits in the drum of the Bell House once the bell rings. Both come back until they are caught.
- Two people shut the road north of Stillwater until the player has the Wisp Badge, because the Gyms are played in order.
- Gullwater has a margin, because its second tileset differs from Mistfen's. Mistfen and Stillwater use the same one.

## Adding a game

1. Claim the cartridge ID and the identifiers that the region needs.
2. Add the target to the Makefile, its maps to `rom_maps` and its block to the description.
3. Run `node tools/checks/regions.mjs` and `node --test tests/regions.test.mjs`. A missing field, a shared game ID, slot or cartridge ID, or a region that differs from its map set is refused by name.
4. Adding a game must not change Emerald or FireRed, or the pull request explains each intended difference. The [prerelease checks](../releases.md#prerelease-checks) compare both with their pins.

Only Emerald's maps hold the Battle Plaza, so only Emerald writes a catalog.

Registration on the site is a later step with its own review. See [supported games](README.md#supported-games).
