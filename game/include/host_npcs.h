#ifndef GUARD_HOST_NPCS_H
#define GUARD_HOST_NPCS_H

#include "host_interface.h"

// The host's other trainers, people and NPCs alike, as field objects (HOST_CAP_NPCS,
// bit 9; src/host_npcs.c). The host says who they are and where they want to stand.
// The engine draws, walks and collides them, and has the final say on where they are.

#define HOST_NPC_SLOTS 8
#define HOST_NPC_LOCALID 241 // 241-248: free on every map, see constants/event_objects.h
#define HOST_NPC_SPARE_OBJECTS 2 // object slots always left to the map and its scripts
#define HOST_NPC_WALK_TILES 8 // further behind than this, an NPC reappears instead of walking
#define HOST_NPC_PUSH 60 // updates of walking against one until it makes way, and the least it stays away

// FIELD_NPCS 0x0027, len HOST_NPCS_SIZE, replaces the whole list. Send it on change.
// Empty slots are all zero. x and y are map coordinates, as in the session region.
#define HOST_NPCS_GROUP 0 // u8 map group, u8 map number, u8[2] zero
#define HOST_NPCS_ROWS  4 // HOST_NPC_SLOTS rows of 8 bytes:
#define HOST_NPC_ID     0 // u8, unique and nonzero; a new id in a slot is a new NPC
#define HOST_NPC_LOOK   1 // u8 index in the catalog's looks
#define HOST_NPC_X      2 // s16
#define HOST_NPC_Y      4 // s16
#define HOST_NPC_FACING 6 // u8 enum Direction once it stands there; the reply has the current one
#define HOST_NPC_SHOWN  7 // u8 zero; in the reply 1 while its object is on the map
#define HOST_NPC_ROW    8
#define HOST_NPCS_SIZE  (HOST_NPCS_ROWS + HOST_NPC_SLOTS * HOST_NPC_ROW) // the reply too: actual positions

// FIELD_TELEPORT 0x0028, len 8: u8 map group, u8 map number, u8[2] zero, s16 x, s16 y.
// Moves the player beside that tile. On the current map only if the player could walk there
// without meeting a script; between towns, routes and the Plaza lobby to any open tile that
// joins it. HOST_BAD_STATE while the field is not free or the player may not leave this map,
// HOST_INVALID when there is no such tile. The reply is the same with the tile the player will
// stand on.
#define HOST_TELEPORT_SIZE 8

// FIELD_CALL 0x002A, len 4: u8 id of the NPC who calls, or 0 for somebody who is not on the list,
// u8[3] zero. The caller spots the player as a trainer does: "!", the player is held in place, the
// caller walks up and the two face each other. Then the NPC exchange opens with nobody addressed
// (session byte 85 is 0), so the host can put its question. Mid-step the call is taken and waits
// for the tile, where warps and scripts come first; it lapses after HOST_CALL_WAIT frames, so
// repeat it until the exchange opens. HOST_BAD_STATE while a script or menu holds the field or the
// NPC exchange is not offered.
#define HOST_CALL_SIZE 4
#define HOST_CALL_WAIT 60
#define HOST_CALL_STEPS 12 // the most tiles a caller walks

// FIELD_SAVE 0x002B, len 0: brings the save blocks up to date as the START menu's SAVE does, but
// leaves the flash alone, which would stop the game for seconds. The host can then build a save
// file from memory. The reply has s32 offsets from the mailbox and u32 sizes: SaveBlock3, then
// the NUM_SECTORS_PER_SLOT sectors in id order. HOST_BAD_STATE while the field is not free or
// the save file is another game's.
#define HOST_SAVE_REPLY (8 * (1 + 17))

#if HOST_INTERFACE || TESTING
void HostNpcs_Init(void);
u32 HostNpcs_Command(const u8 *payload, u8 *reply, u16 *replyLen);
u32 HostNpcs_Teleport(const u8 *payload, u8 *reply, u16 *replyLen);
u32 HostNpcs_Call(const u8 *payload, u8 *reply, u16 *replyLen);
u32 HostNpcs_Save(const u8 *payload, u8 *reply, u16 *replyLen);
bool32 HostNpcs_StartCall(void);                        // from the field's input: a waiting call took over
void HostNpcs_Update(void);                             // once per game update in the field
bool32 HostNpcs_IsObject(const struct ObjectEvent *object);
const u8 *HostNpcs_Script(const struct ObjectEvent *object); // A on an NPC
void HostNpcs_Approach(void);                           // special: the caller spots the player and walks up
void HostNpcs_Talk(void);                               // special: the NPC exchange
u32 HostNpcs_TalkId(void);                              // the NPC last addressed, or 0
// Shared with the battles on the court (host_battles.h). Coordinates are the object events'.
bool32 HostNpcs_InView(s32 x, s32 y);
bool32 HostNpcs_TileFree(s32 x, s32 y);
u32 HostNpcs_PlayerDistance(s32 x, s32 y);
struct ObjectEvent *HostNpcs_Spawn(u32 localId, u16 graphicsId, s32 x, s32 y, u32 movementType,
                                   enum HostObjectRank rank, u32 distance, u32 need);
bool32 HostNpcs_Origin(s16 *x, s16 *y);                 // map tile (0, 0) on the screen
#endif

#endif // GUARD_HOST_NPCS_H
