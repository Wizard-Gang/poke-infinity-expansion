#ifndef GUARD_CONSTANTS_SAVE_H
#define GUARD_CONSTANTS_SAVE_H

#include "constants/global.h"

// The save header, at the same place in SaveBlock2 in every cartridge. The game refuses to
// continue a save with another schema or cartridge ID instead of misreading it.

// Schema of everything a save holds, for every cartridge. Bump it whenever a persisted meaning
// or layout changes, even at equal size (a reused rental ID, a moved field, a value with a new
// meaning), and record the change below for a fresh save namespace decision. Appending a rental
// or preset keeps the schema.
//   0  Baseline: the Plaza save layout of E01 (rentals 0-21, presets 0-5).
//      Rentals 22-47 and presets 6-7 were appended for the eight fixed teams.
//   1  One copy of the save, with room for more regions.
//   2  Plaza win streaks, room for every TM, and the schema itself in SaveBlock2.
//   3  240 more variables for new regions.
//   4  The variable object graphics are 389-404, not 481-496.
//   5  Sector checksums cover SaveBlock3, and SaveBlock2 holds the cartridge ID and an avatar ID.
//   6  Every cartridge lays out its save blocks the same way.
//   7  SaveBlock1 holds the waiting call and the time of the next one.
#define SAVE_SCHEMA 7

// Room for flags and variables, the same in every cartridge. A cartridge may define fewer.
#define SAVE_FLAGS_COUNT 10240
#define SAVE_VARS_COUNT  976

// Which cartridge wrote the save. Claimed in docs/contracts/id-registry.md; never reused.
#define CARTRIDGE_NONE         0 // Never valid.
#define CARTRIDGE_FRLG         1
#define CARTRIDGE_HGSS         2
#define CARTRIDGE_EMERALD      3
#define CARTRIDGE_PLATINUM     4 // Diamond, Pearl and Platinum.
#define CARTRIDGE_BLACK_WHITE  5 // Held.
#define CARTRIDGE_PLAZA        6 // Held.

#if IS_FRLG
#define CARTRIDGE_ID CARTRIDGE_FRLG
#elif IS_HGSS
#define CARTRIDGE_ID CARTRIDGE_HGSS
#elif IS_DPPT
#define CARTRIDGE_ID CARTRIDGE_PLATINUM
#else
#define CARTRIDGE_ID CARTRIDGE_EMERALD
#endif

#endif // GUARD_CONSTANTS_SAVE_H
