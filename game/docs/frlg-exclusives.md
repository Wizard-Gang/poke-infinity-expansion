# FireRed and LeafGreen exclusives in one ROM

`make firered` builds one ROM for both games. Every Pokémon that only one of them had can be found in a single save, without a trade.

The source below is the first that applies: a wild Pokémon, an evolution by level or item, then a day care egg. The items can be found in the same ROM. The wild tables are the ones labelled `FireRed` in `src/data/wild_encounters.json`. They hold the Pokémon of both games. A table with a `LeafGreen` label would not be part of this ROM.

## Only in FireRed

| Pokémon | Source here |
| --- | --- |
| Ekans | Wild |
| Arbok | Wild |
| Oddish | Wild |
| Gloom | Wild |
| Vileplume | Evolves from Gloom |
| Bellossom | Evolves from Gloom |
| Psyduck | Wild |
| Golduck | Wild |
| Growlithe | Wild |
| Arcanine | Evolves from Growlithe |
| Shellder | Wild |
| Cloyster | Evolves from Shellder |
| Scyther | Wild |
| Scizor | Evolves from Scyther |
| Elekid | Egg of Electabuzz |
| Electabuzz | Wild |
| Wooper | Wild |
| Quagsire | Evolves from Wooper |
| Murkrow | Wild |
| Qwilfish | Wild |
| Delibird | Wild |
| Skarmory | Wild |

## Only in LeafGreen

| Pokémon | Source here |
| --- | --- |
| Sandshrew | Wild |
| Sandslash | Wild |
| Vulpix | Wild |
| Ninetales | Evolves from Vulpix |
| Bellsprout | Wild |
| Weepinbell | Wild |
| Victreebel | Evolves from Weepinbell |
| Slowpoke | Wild |
| Slowbro | Wild |
| Slowking | Evolves from Slowpoke |
| Staryu | Wild |
| Starmie | Evolves from Staryu |
| Magby | Egg of Magmar |
| Magmar | Wild |
| Pinsir | Wild |
| Azurill | Egg of Marill |
| Marill | Wild |
| Azumarill | Evolves from Marill |
| Misdreavus | Wild |
| Sneasel | Wild |
| Remoraid | Wild |
| Octillery | Evolves from Remoraid |
| Mantine | Wild |

## Other differences

- **Deoxys** had its Attack Forme in FireRed and its Defense Forme in LeafGreen. Here it appears on Birth Island in its Normal Forme, and the Meteorite changes it to each Forme in turn. Celio gives the ticket for the island after the Pokémon League. Lostelle's father returns the Meteorite after the meeting with Deoxys.
- **Game Corner:** the prizes in Celadon City include both Scyther and Pinsir.

## Check

Run `node --test tests/exclusives.test.mjs` from the top of the repository. It compares this page with the game data and fails when a Pokémon loses its source. If a source changes on purpose, correct its row here. The check reads the data and plays nothing.
