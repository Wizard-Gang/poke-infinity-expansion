# Diamond, Pearl and Platinum exclusives in one ROM

`make platinum` builds one unreleased ROM for the three games. Every Pokémon that only one of them had must be found in a single save, and so should the rest of Platinum's regional Pokédex. Together that is 235 Pokémon. After Sandgem Town the region is original, so they need new places, and most of those do not exist yet.

To see what is missing today, run this from the top of the repository:

```sh
node tools/checks/sinnoh-exclusives.mjs
```

It names each Pokémon without a source, where it is planned and the item or field move that it still waits for. Gaps do not fail. With `--strict` they do, which is the test for the finished region.

## Where each family is planned

The places come from the region plan on [issue 9](https://github.com/Wizard-Gang/pokeinfinity-expansion/issues/9), in order of travel. Each family has its first stage in one row, in the wild, as a gift or in a scene. The later stages evolve from it, with the items of the last column. The game in brackets is the only one of the three that had the Pokémon.

| Places | Pokémon | Evolution items |
| --- | --- | --- |
| Route 201, Lake Verity | Starly, Bidoof, Kricketot | None |
| Briar Lane, Copperwick | Shinx, Budew, Buneary, Pachirisu, Burmy, Abra, Chingling, Bronzor | None |
| Tollgate Road, Hushwood, Fernhollow | Wurmple, Combee, Cherubi, Hoothoot, Pichu, Poochyena (Diamond), Aipom, Heracross, Scyther (Diamond), Pinsir (Pearl), Stantler (Pearl), Ralts, Bonsly | Leaf Stone |
| Windrow Pass, Windrow Tunnel, Larkspire | Zubat, Geodude, Onix, Machop, Meditite, Nosepass, Aron (Diamond), Cleffa, Drifloon, Swablu, Gligar, Togepi, Eevee | Moon Stone, Thunder Stone, Razor Fang |
| Saltmere Path, Tidebell Cave, Saltmere | Turtwig, Chimchar, Piplup, Magikarp, Wingull, Buizel, Shellos, Chatot, Glameow (Pearl), Stunky (Diamond), Slowpoke (Pearl), Seel (Diamond), Spheal (Pearl), Azurill, Tentacool, Finneon, Remoraid, Mantyke | Water Stone, King’s Rock |
| Gullwater, Mistfen, Stillwater | Psyduck, Goldeen, Feebas, Wooper, Barboach, Skorupi, Croagunk, Carnivine, Yanma, Tangela (Platinum), Tropius (Platinum), Kecleon (Diamond), Gastly, Misdreavus (Pearl), Murkrow (Diamond), Duskull, Rotom, Spiritomb | Prism Scale, Dusk Stone, Reaper Cloth |
| Cinder Road, Cinder Works, Emberdown | Ponyta, Houndour (Pearl), Hippopotas, Rhyhorn, Magby, Elekid, Magnemite, Porygon, Cranidos (Diamond), Shieldon (Pearl) | Fire Stone, Metal Coat, Protector, Magmarizer, Electirizer, Up-Grade, Dubious Disc, Linking Cord |
| Frostbarrow Trail, Frostbarrow Cave, Frostbarrow | Snover, Sneasel, Swinub, Snorunt, Absol | Ice Stone, Razor Claw, Dawn Stone |
| Highmoor, Starfall Crater, Starfall | Gible, Larvitar (Diamond), Bagon (Pearl), Girafarig, Lickitung, Riolu, Mime Jr., Happiny, Munchlax | Shiny Stone, Oval Stone |
| Summit Road, Silent Hall, Crown Belfry | Unown, Uxie, Mesprit, Azelf, Dialga (Diamond), Palkia (Pearl), Giratina, Articuno (Platinum), Zapdos (Platinum), Moltres (Platinum), Manaphy | None |

- A Pokémon or an item can move to another row. Move it in `plan` in `tools/checks/sinnoh-exclusives.mjs` and here, in the same pull request.
- Turtwig, Chimchar and Piplup need a second source, because a save gets only one of them from Professor Rowan.
- Cranidos and Shieldon must both be possible in one save, whichever Fossil comes first.
- Manaphy needed an event in the three games. Here it gets a scene.

## When a place is built

1. Give its maps a wild table with a label that starts with `gSinnoh_` in `src/data/wild_encounters.json`.
2. Put the Pokémon and items of its row into the maps of that row. Any of its maps will do.
3. Set the last argument of its row in `plan` to `true`. From then on the check fails and names any of them that is missing there.

If a script gives only one Pokémon or item out of several, end each such line with the comment `@ One of several`. Those lines then count for nothing, because the save misses the others.

A gift, a scene, a trade and an item that is found or given count once per script or place. One Slowpoke becomes Slowbro or Slowking, and one Metal Coat serves Scizor or Steelix, so the check names the other as a gap. To fill it, add another copy in another map. Wild Pokémon and items on sale have no limit, and a day care in the region lifts it for every Pokémon.

## What the check cannot see

It reads the data and plays nothing. It does not know whether a path is open, whether a story flag hides a scene, whether a wild Pokémon holds an item, or what a C function gives, such as the first partner or a roaming Pokémon. The playthrough of each slice covers that. The change that brings a source of a new kind also teaches the check about it.

## Only in Diamond

| Pokémon | Planned |
| --- | --- |
| Seel | Saltmere Path, Tidebell Cave, Saltmere |
| Dewgong | Evolves from Seel |
| Scyther | Tollgate Road, Hushwood, Fernhollow |
| Scizor | Evolves from Scyther |
| Murkrow | Gullwater, Mistfen, Stillwater |
| Honchkrow | Evolves from Murkrow |
| Larvitar | Highmoor, Starfall Crater, Starfall |
| Pupitar | Evolves from Larvitar |
| Tyranitar | Evolves from Pupitar |
| Poochyena | Tollgate Road, Hushwood, Fernhollow |
| Mightyena | Evolves from Poochyena |
| Aron | Windrow Pass, Windrow Tunnel, Larkspire |
| Lairon | Evolves from Aron |
| Aggron | Evolves from Lairon |
| Kecleon | Gullwater, Mistfen, Stillwater |
| Cranidos | Cinder Road, Cinder Works, Emberdown |
| Rampardos | Evolves from Cranidos |
| Stunky | Saltmere Path, Tidebell Cave, Saltmere |
| Skuntank | Evolves from Stunky |
| Dialga | Summit Road, Silent Hall, Crown Belfry |

## Only in Pearl

| Pokémon | Planned |
| --- | --- |
| Slowpoke | Saltmere Path, Tidebell Cave, Saltmere |
| Slowbro | Evolves from Slowpoke |
| Slowking | Evolves from Slowpoke |
| Pinsir | Tollgate Road, Hushwood, Fernhollow |
| Misdreavus | Gullwater, Mistfen, Stillwater |
| Mismagius | Evolves from Misdreavus |
| Houndour | Cinder Road, Cinder Works, Emberdown |
| Houndoom | Evolves from Houndour |
| Stantler | Tollgate Road, Hushwood, Fernhollow |
| Spheal | Saltmere Path, Tidebell Cave, Saltmere |
| Sealeo | Evolves from Spheal |
| Walrein | Evolves from Sealeo |
| Bagon | Highmoor, Starfall Crater, Starfall |
| Shelgon | Evolves from Bagon |
| Salamence | Evolves from Shelgon |
| Shieldon | Cinder Road, Cinder Works, Emberdown |
| Bastiodon | Evolves from Shieldon |
| Glameow | Saltmere Path, Tidebell Cave, Saltmere |
| Purugly | Evolves from Glameow |
| Palkia | Summit Road, Silent Hall, Crown Belfry |

## Only in Platinum

Regirock, Regice, Registeel, Shaymin and Darkrai are left out, because they needed an event.

| Pokémon | Planned |
| --- | --- |
| Tangela | Gullwater, Mistfen, Stillwater |
| Tangrowth | Evolves from Tangela |
| Articuno | Summit Road, Silent Hall, Crown Belfry |
| Zapdos | Summit Road, Silent Hall, Crown Belfry |
| Moltres | Summit Road, Silent Hall, Crown Belfry |
| Tropius | Gullwater, Mistfen, Stillwater |

## Check

`node --test tests/sinnoh-exclusives.test.mjs` tests the check and compares this page with it.
