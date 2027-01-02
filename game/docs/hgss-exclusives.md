# HeartGold and SoulSilver exclusives in one ROM

`make heartgold` builds one unreleased ROM for both games. Every Pokémon that only one of them had must be found in a single save. The maps arrive in parts, so most are not there yet.

"In the two games" names the places with the Pokémon in HeartGold or SoulSilver. "Here" names those that this build already has. Pokémon of events and the Pokéwalker are left out.

## Only in HeartGold

| Pokémon | In the two games | Here |
| --- | --- | --- |
| Mankey | Route 9, Route 42 | Not yet |
| Primeape | Evolves from Mankey | Not yet |
| Growlithe | Route 7, Route 8, Route 36, Route 37, Route 48 | Not yet |
| Arcanine | Evolves from Growlithe | Not yet |
| Omanyte | Helix Fossil from the Ruins of Alph | Not yet |
| Omastar | Evolves from Omanyte | Not yet |
| Spinarak | Route 2, Route 30, Route 31, Route 37 | Route 30, Route 31 |
| Ariados | Evolves from Spinarak | Evolves from Spinarak |
| Gligar | Route 45 | Not yet |
| Gliscor | Evolves from Gligar | Not yet |
| Mantine | Route 41 | Not yet |
| Mantyke | Egg of Mantine | Not yet |
| Phanpy | Route 45, Mt. Silver | Not yet |
| Donphan | Evolves from Phanpy | Not yet |
| Sableye | Swarm on Route 9 | Not yet |
| Baltoy | Swarm on Route 3 | Not yet |
| Claydol | Evolves from Baltoy | Not yet |
| Anorith | Claw Fossil from Cliff Cave | Not yet |
| Armaldo | Evolves from Anorith | Not yet |
| Latias | Roams Kanto | Not yet |
| Kyogre | Embedded Tower | Not yet |

## Only in SoulSilver

| Pokémon | In the two games | Here |
| --- | --- | --- |
| Vulpix | Route 7, Route 8, Route 36, Route 37, Route 48 | Not yet |
| Ninetales | Evolves from Vulpix | Not yet |
| Meowth | Route 5, Route 6, Route 7, Route 8, Route 38, Route 39 | Not yet |
| Persian | Evolves from Meowth | Not yet |
| Kabuto | Dome Fossil from the Ruins of Alph | Not yet |
| Kabutops | Evolves from Kabuto | Not yet |
| Ledyba | Route 2, Route 30, Route 31, Route 37 | Route 30, Route 31 |
| Ledian | Evolves from Ledyba | Evolves from Ledyba |
| Teddiursa | Route 45, Mt. Silver | Not yet |
| Ursaring | Evolves from Teddiursa | Not yet |
| Delibird | Ice Path | Not yet |
| Skarmory | Route 45 | Not yet |
| Mawile | Swarm on Route 9 | Not yet |
| Gulpin | Swarm on Route 3 | Not yet |
| Swalot | Evolves from Gulpin | Not yet |
| Lileep | Root Fossil from Cliff Cave | Not yet |
| Cradily | Evolves from Lileep | Not yet |
| Latios | Roams Kanto | Not yet |
| Groudon | Embedded Tower | Not yet |

## When a new place arrives

Give its wild table a label that starts with `gJohto_` in `src/data/wild_encounters.json`. From then on the table must hold the exclusives of both games for that place, and the check names any that is missing. In a place with several maps, one of them is enough. Then correct the rows here. The Kanto maps still have the tables of FireRed, so they don't count.

Fossils, swarms, roaming Pokémon and the Embedded Tower have no wild table. The check can't see them. The change that brings one of them also teaches the check about it.

## Check

Run `node --test tests/johto-exclusives.test.mjs` from the top of the repository. It compares this page with the game data. The check reads the data and plays nothing.
