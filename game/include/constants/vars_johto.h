#ifndef GUARD_CONSTANTS_VARS_JOHTO_H
#define GUARD_CONSTANTS_VARS_JOHTO_H

// Johto's variables are the first 160 of the reserved ones. See docs/contracts/id-registry.md.
#define JOHTO_VARS_START RESERVED_VARS_START

// 0: new game, 1: Mom gave the Bag, 2: the friend's Marill was found, 3: got the first Pokémon, 4: the friend saw it
#define VAR_NEW_BARK_TOWN_STATE       (JOHTO_VARS_START + 3)
// 0: the Guide Gent waits, 1: he gave the Running Shoes, 3: the rival waits at the way to Route 29, 4: he was met
#define VAR_CHERRYGROVE_CITY_STATE    (JOHTO_VARS_START + 4)
// 1: Falkner is beaten, 2: Elm called about the Egg, 3: the player has the Egg, 4: the Kimono Girl saw it
#define VAR_VIOLET_CITY_STATE         (JOHTO_VARS_START + 5)
// 0: the way to Route 29 is closed, 1: Elm gave his number
#define VAR_NEW_BARK_TOWN_EXIT_STATE  (JOHTO_VARS_START + 13)
// 1: the friend waits with the catching lesson, 2: it is over
#define VAR_ROUTE29_STATE             (JOHTO_VARS_START + 18)
// 0: the Apricorn man waits, 1: he gave the Apricorn Box, 2: Elm calls for help, 3: he called
#define VAR_ROUTE30_STATE             (JOHTO_VARS_START + 19)
// 0: the rival is with the Elder, 1: he left
#define VAR_SPROUT_TOWER_STATE        (JOHTO_VARS_START + 40)
// 0: Elm waits, 1: the player chooses a Pokémon, 2: the assistant has Potions, 3: on the way to Mr. Pokémon,
// 4: on the way back with the Egg, 5: Elm has the Egg, 6: his assistant brings it to Violet City, 7: the player has it,
// 8: Elm saw what hatched and gave the Everstone
#define VAR_ELMS_LAB_STATE            (JOHTO_VARS_START + 112)
// One bit for each Apricorn tree that was picked today. Both are cleared every day.
#define VAR_JOHTO_APRICORN_TREES_1    (JOHTO_VARS_START + 143)
#define VAR_JOHTO_APRICORN_TREES_2    (JOHTO_VARS_START + 144)
// What Mom saves for the player, in two halves. See mom_savings.h for the states.
#define VAR_MOM_SAVINGS_LOW           (JOHTO_VARS_START + 145)
#define VAR_MOM_SAVINGS_HIGH          (JOHTO_VARS_START + 146)
#define VAR_MOM_SAVINGS_STATE         (JOHTO_VARS_START + 147)
// How many of the gifts that come once Mom has bought, and the up to five that wait at the Poké Marts.
#define VAR_MOM_GIFTS_BOUGHT          (JOHTO_VARS_START + 148)
#define VAR_MOM_GIFTS_WAITING_1       (JOHTO_VARS_START + 149)
#define VAR_MOM_GIFTS_WAITING_2       (JOHTO_VARS_START + 150)

#endif // GUARD_CONSTANTS_VARS_JOHTO_H
