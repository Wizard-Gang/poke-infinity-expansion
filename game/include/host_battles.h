#ifndef GUARD_HOST_BATTLES_H
#define GUARD_HOST_BATTLES_H

#include "constants/plaza.h"

// Plaza battles acted out on the court (HOST_CAP_SHOW, bit 11; src/host_battles.c).
//
// The game that runs a battle writes what really happens in it, as it happens, to a record in
// its session region: struct HostShow. The host only passes the record on. Every other game
// gets it with FIELD_BATTLES and plays it out: each trainer's Pokemon stands in front of its
// trainer as the engine's own overworld Pokemon, and moves with the engine's movement actions.
// The trainers themselves are FIELD_NPCS rows, placed on the same spot by the host.
//
// Where the battles stand is PLAZA_SPOTS in constants/plaza.h, and nowhere else.

#define HOST_BATTLES 4
#define HOST_BATTLE_LOCALID 228 // 228-235, two per battle: free on every map
#define HOST_SHOW_EVENTS 8

enum HostShowKind
{
    HOST_SHOW_NONE,
    HOST_SHOW_SEND,   // this Pokemon comes out, in place of any other
    HOST_SHOW_CHANGE, // it changes form on the spot
    HOST_SHOW_ATTACK, // it uses an attacking move
    HOST_SHOW_STATUS, // it uses a status move
    HOST_SHOW_HIT,    // it loses HP
    HOST_SHOW_FAINT,
    HOST_SHOW_KINDS,
};

// Seats are absolute sides. Graphics are object event graphics of a Pokemon (OBJ_EVENT_MON).
struct HostShow
{
    u8 count, pad[3];               // events since the battle began, modulo 256
    u16 out[2];                     // who is out after all of them, or 0
    // Event n, from 0, is at n % HOST_SHOW_EVENTS. Only SEND and CHANGE have graphics.
    u16 graphics[HOST_SHOW_EVENTS];
    u8 kinds[HOST_SHOW_EVENTS], seats[HOST_SHOW_EVENTS];
};
#define HOST_SHOW_SIZE (8 + 4 * HOST_SHOW_EVENTS)

// FIELD_BATTLES 0x002C, len HOST_BATTLES_SIZE, replaces the whole list. Send it on change.
// Empty rows are all zero. A game that has fallen more than HOST_SHOW_EVENTS behind, or meets a
// battle that is under way, skips to who is out. Reply: per row a bit for each seat drawn.
#define HOST_BATTLES_GROUP 0 // u8 map group, u8 map number, u8[2] zero
#define HOST_BATTLES_ROWS  4 // HOST_BATTLES rows of:
#define HOST_BATTLE_ID     0 // u8, unique and nonzero; a new id in a row is a new battle
#define HOST_BATTLE_SPOT   1 // u8 index in PLAZA_SPOTS
#define HOST_BATTLE_SHOW   2 // struct HostShow
#define HOST_BATTLE_ROW    (HOST_BATTLE_SHOW + HOST_SHOW_SIZE)
#define HOST_BATTLES_SIZE  (HOST_BATTLES_ROWS + HOST_BATTLES * HOST_BATTLE_ROW)

// When there are too few objects, idle trainers go first, the farthest one first, then the
// Pokemon of the farthest battle (always both), and the battling trainers last.
enum HostObjectRank
{
    HOST_RANK_IDLE,
    HOST_RANK_POKEMON,
    HOST_RANK_BATTLING,
};

extern const u8 gPlazaSpots[PLAZA_SPOT_COUNT][2];

#if HOST_INTERFACE || TESTING
// The battle's side.
extern struct HostShow gHostShow;
void HostShow_Begin(void);
void HostShow_Frame(void);                   // every battle frame
void HostShow_UseMove(void);                 // when "X used Y!" is printed
void HostBattles_TakePlace(u32 spot, u32 seat); // the player's own place, while the screen is black

// The field's side.
void HostBattles_Init(void);
u32 HostBattles_Command(const u8 *payload, u8 *reply, u16 *replyLen);
void HostBattles_Update(bool32 enabled, bool32 held);
bool32 HostBattles_IsObject(const struct ObjectEvent *object);
void HostBattles_Drop(const struct ObjectEvent *object); // one of its Pokemon: takes both away
bool32 HostBattles_TrainerTile(const struct ObjectEvent *object, s16 *x, s16 *y);
bool32 HostBattles_At(s32 x, s32 y, s32 *centerX); // a drawn battle has a trainer on this tile
#endif

#endif // GUARD_HOST_BATTLES_H
