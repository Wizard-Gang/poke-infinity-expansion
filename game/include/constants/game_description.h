#ifndef GUARD_CONSTANTS_GAME_DESCRIPTION_H
#define GUARD_CONSTANTS_GAME_DESCRIPTION_H

// What each game is: one block per build target, and every block has the same fields. Code that
// depends on the game reads a field from here instead of testing for a game by name.
// docs/contracts/regions.md explains the fields, and tools/checks/regions.mjs checks the blocks.
// A combined build such as HeartGold / SoulSilver is one target, so it has one block.

#if defined(FIRERED)
    #define GAME_REGION              REGION_KANTO
    #define GAME_START_MAP           MAP_PALLET_TOWN_PLAYERS_HOUSE_2F
    #define GAME_START_X             6
    #define GAME_START_Y             6
    #define GAME_START_IN_TRUCK      FALSE
    #define GAME_START_HEAL          HEAL_LOCATION_NONE // A script in this map sets it.
    #define GAME_USES_MACHINE_CLOCK  FALSE
    #define GAME_DEX_ENDS_AT_DEOXYS  TRUE
    #define GAME_HAS_CRIES           TRUE
    #define GAME_HAS_TIME_ENCOUNTERS FALSE
    #define GAME_HAS_FOLLOWERS       FALSE
    #define GAME_SURF_BADGE          5
#elif defined(HEARTGOLD)
    #define GAME_REGION              REGION_JOHTO
    #define GAME_START_MAP           MAP_NEW_BARK_TOWN_HOUSE1_2F
    #define GAME_START_X             5
    #define GAME_START_Y             7
    #define GAME_START_IN_TRUCK      FALSE
    #define GAME_START_HEAL          HEAL_LOCATION_NEW_BARK_TOWN
    #define GAME_USES_MACHINE_CLOCK  TRUE // Nobody sets a clock in Johto, as on the DS.
    #define GAME_DEX_ENDS_AT_DEOXYS  FALSE
    #define GAME_HAS_CRIES           FALSE // The cries take 9 MB, which Johto needs. #246 brings them back.
    #define GAME_HAS_TIME_ENCOUNTERS TRUE
    #define GAME_HAS_FOLLOWERS       TRUE
    #define GAME_SURF_BADGE          5
#elif defined(PLATINUM)
    #define GAME_REGION              REGION_SINNOH
    #define GAME_START_MAP           MAP_TWINLEAF_TOWN_PLAYERS_HOUSE_2F
    #define GAME_START_X             3
    #define GAME_START_Y             6
    #define GAME_START_IN_TRUCK      FALSE
    #define GAME_START_HEAL          HEAL_LOCATION_TWINLEAF_TOWN
    #define GAME_USES_MACHINE_CLOCK  FALSE
    #define GAME_DEX_ENDS_AT_DEOXYS  FALSE
    #define GAME_HAS_CRIES           FALSE // Like HeartGold, to leave room for the maps. See #246.
    #define GAME_HAS_TIME_ENCOUNTERS FALSE
    #define GAME_HAS_FOLLOWERS       FALSE
    #define GAME_SURF_BADGE          4 // Saltmere's. The sea is the only way on from there.
#elif defined(EMERALD)
    #define GAME_REGION              REGION_HOENN
    #define GAME_START_MAP           MAP_INSIDE_OF_TRUCK
    #define GAME_START_X             -1
    #define GAME_START_Y             -1
    #define GAME_START_IN_TRUCK      TRUE
    #define GAME_START_HEAL          HEAL_LOCATION_NONE // A script in this map sets it.
    #define GAME_USES_MACHINE_CLOCK  FALSE
    #define GAME_DEX_ENDS_AT_DEOXYS  TRUE
    #define GAME_HAS_CRIES           TRUE
    #define GAME_HAS_TIME_ENCOUNTERS FALSE
    #define GAME_HAS_FOLLOWERS       FALSE
    #define GAME_SURF_BADGE          5
#else
    #error "This build has no game description"
#endif

#endif // GUARD_CONSTANTS_GAME_DESCRIPTION_H
