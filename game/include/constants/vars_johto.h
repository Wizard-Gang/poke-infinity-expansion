#ifndef GUARD_CONSTANTS_VARS_JOHTO_H
#define GUARD_CONSTANTS_VARS_JOHTO_H

// Johto's variables are the first 160 of the reserved ones. See docs/contracts/id-registry.md.
#define JOHTO_VARS_START RESERVED_VARS_START

// 0: new game, 1: Mom gave the Bag, 2: the friend's Marill was found, 3: got the first Pokémon, 4: the friend saw it
#define VAR_NEW_BARK_TOWN_STATE       (JOHTO_VARS_START + 3)
// 0: the Guide Gent waits, 1: he gave the Running Shoes
#define VAR_CHERRYGROVE_CITY_STATE    (JOHTO_VARS_START + 4)
// 0: the way to Route 29 is closed, 1: Elm gave his number
#define VAR_NEW_BARK_TOWN_EXIT_STATE  (JOHTO_VARS_START + 13)
// 0: Elm waits, 1: the player chooses a Pokémon, 2: the assistant has Potions, 3: on the way to Mr. Pokémon
#define VAR_ELMS_LAB_STATE            (JOHTO_VARS_START + 112)

#endif // GUARD_CONSTANTS_VARS_JOHTO_H
