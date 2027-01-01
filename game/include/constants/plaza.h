#ifndef GUARD_CONSTANTS_PLAZA_H
#define GUARD_CONSTANTS_PLAZA_H

// Battle Plaza rules shared by the engine, the event scripts and the host
// catalog (tools/host/host_catalog.py). Plain values only: assembly includes this.

// Match format: level 50 singles, six rentals registered, three brought in pick order with
// the first one leading. The clocks are the VGC handbook's.
#define PLAZA_SINGLES      1
#define PLAZA_LEVEL        50
#define PLAZA_RENTALS      6
#define PLAZA_BANS         0
#define PLAZA_PICKS        3
#define PLAZA_PICK_SECONDS 90
#define PLAZA_TURN_SECONDS 45
#define PLAZA_PLAYER_SECONDS (7 * 60)
#define PLAZA_GAME_SECONDS (20 * 60)
#define PLAZA_Z_MOVES      TRUE // FALSE: Mega Evolution only

// LittlerootTown_TestArea is split by row. The court, rows 0 to
// PLAZA_LOBBY_Y - 1, holds checked-in rentals across the full map width; the
// lobby from PLAZA_LOBBY_Y down holds the player's own party. The one opening in the
// rail on row PLAZA_LOBBY_Y runs the gate script. The court's north
// door leads to LittlerootTown_PlazaVendors, which keeps rentals checked in.
#define PLAZA_LOBBY_Y       17
#define PLAZA_COURT_ENTRY_X 15
#define PLAZA_COURT_ENTRY_Y 16
#define PLAZA_LOBBY_ENTRY_X 15
#define PLAZA_LOBBY_ENTRY_Y 19

// Where Plaza battles stand on the court: the map tile of side 0's trainer. Side 1's trainer
// stands PLAZA_SPOT_LENGTH tiles to the east, facing side 0, with a Pokemon in front of each and
// a free tile in the middle to attack across. All of those tiles must be open floor on one row.
// This is the only list: the host gets it with the catalog. See include/host_battles.h.
#define PLAZA_SPOTS       {4, 5}, {22, 5}, {4, 12}, {22, 12}
#define PLAZA_SPOT_COUNT  4
#define PLAZA_SPOT_LENGTH 4

// The item counters, as Counter() in src/plaza.c numbers them, and the two desks
// that sell from the same list.
#define PLAZA_DESK_GEAR     2
#define PLAZA_DESK_STONES   3
#define PLAZA_DESK_CRYSTALS 4
#define PLAZA_DESK_BERRIES  5
#define PLAZA_DESK_SUPPLIES 6
#define PLAZA_DESK_TMS      7
#define PLAZA_DESK_NATURES  8

#endif // GUARD_CONSTANTS_PLAZA_H
