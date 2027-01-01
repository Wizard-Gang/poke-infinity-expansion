#include "global.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "event_scripts.h"
#include "field_effect.h"
#include "field_player_avatar.h"
#include "fieldmap.h"
#include "heal_location.h"
#include "host_battles.h"
#include "host_npcs.h"
#include "host_platform.h"
#include "load_save.h"
#include "main.h"
#include "new_game.h"
#include "overworld.h"
#include "script.h"
#include "sprite.h"
#include "task.h"
#include "test/test.h"
#include "constants/event_objects.h"
#include "constants/field_effects.h"
#include "constants/heal_locations.h"

// A 40x40 open floor with the player's object at map (10, 10).
static EWRAM_DATA u16 sFloor[40 * 40] = {0};

static void SetUp(u32 caps)
{
    memset(&gHostMailbox, 0, sizeof(gHostMailbox));
    HostInterface_Init();
    gHostMailbox.host.caps = caps;
    ResetSpriteData();
    FreeAllSpritePalettes();
    memset(gObjectEvents, 0, sizeof(gObjectEvents));
    memset(&gPlayerAvatar, 0, sizeof(gPlayerAvatar));
    UnlockPlayerFieldControls();
    ScriptContext_Init();
    for (u32 i = 0; i < ARRAY_COUNT(sFloor); i++)
        sFloor[i] = 3 << MAPGRID_ELEVATION_SHIFT;
    gBackupMapLayout.width = gBackupMapLayout.height = 40;
    gBackupMapLayout.map = sFloor;
    gSaveBlock1Ptr->pos.x = 3;
    gSaveBlock1Ptr->pos.y = 3;
    struct ObjectEvent *player = &gObjectEvents[0];
    player->active = player->isPlayer = TRUE;
    player->localId = LOCALID_PLAYER;
    player->currentElevation = player->previousElevation = 3;
    player->currentCoords.x = player->previousCoords.x = 10;
    player->currentCoords.y = player->previousCoords.y = 10;
    player->spriteId = CreateObjectGraphicsSprite(OBJ_EVENT_GFX_BRENDAN_NORMAL, SpriteCallbackDummy, 0, 0, 0);
}

static void TearDown(void)
{
    gBackupMapLayout.width = gBackupMapLayout.height = 0;
    ResetSpriteData();
    memset(gObjectEvents, 0, sizeof(gObjectEvents));
    memset(&gHostMailbox, 0, sizeof(gHostMailbox));
    HostInterface_Init();
}

static u32 SendNpc(u32 id, u32 x, u32 y) // object coordinates, slot 0
{
    u8 p[HOST_NPCS_SIZE] = {gSaveBlock1Ptr->location.mapGroup, gSaveBlock1Ptr->location.mapNum};
    if (id)
    {
        u8 *row = &p[HOST_NPCS_ROWS];
        row[HOST_NPC_ID] = id;
        row[HOST_NPC_X] = x - MAP_OFFSET;
        row[HOST_NPC_Y] = y - MAP_OFFSET;
        row[HOST_NPC_FACING] = DIR_SOUTH;
    }
    memcpy(gHostMailbox.command.payload, p, sizeof(p));
    gHostMailbox.command.id = HOST_CMD_FIELD_NPCS;
    gHostMailbox.command.len = sizeof(p);
    gHostMailbox.command.seq++;
    HostInterface_Update();
    return gHostMailbox.reply.status;
}

static struct ObjectEvent *Npc(void)
{
    u32 id = GetObjectEventIdByLocalId(HOST_NPC_LOCALID);
    return id < OBJECT_EVENTS_COUNT ? &gObjectEvents[id] : NULL;
}

static void Run(u32 updates)
{
    while (updates--)
    {
        HostNpcs_Update();
        AnimateSprites();
    }
}

TEST("Host NPCs walk natively, wait for the player and block the player")
{
    SetUp(HOST_CAPS);
    EXPECT_EQ(SendNpc(7, 13, 10), HOST_OK);
    Run(1);
    EXPECT(Npc() != NULL);
    EXPECT_EQ(SendNpc(7, 9, 10), HOST_OK); // straight through the player
    Run(200);
    EXPECT_EQ(Npc()->currentCoords.x, 11);
    EXPECT_EQ(Npc()->currentCoords.y, 10);
    EXPECT_EQ(GetObjectObjectCollidesWith(&gObjectEvents[0], 11, 10, FALSE), Npc() - gObjectEvents);
    gObjectEvents[0].currentCoords.y = gObjectEvents[0].previousCoords.y = 12;
    Run(200);
    EXPECT_EQ(Npc()->currentCoords.x, 9);
    EXPECT(HostNpcs_Script(Npc()) != NULL);
    EXPECT_EQ(HostNpcs_TalkId(), 7);
    TearDown();
}

TEST("Host NPCs wait for a free tile, stay out of saves and leave when removed")
{
    SetUp(HOST_CAPS);
    EXPECT_EQ(SendNpc(7, 10, 10), HOST_OK);
    Run(4);
    EXPECT(Npc() == NULL);
    gObjectEvents[0].currentCoords.x = gObjectEvents[0].previousCoords.x = 12;
    Run(1);
    EXPECT(Npc() != NULL);
    SaveObjectEvents();
    EXPECT(!gSaveBlock1Ptr->objectEvents[Npc() - gObjectEvents].active);
    EXPECT(gSaveBlock1Ptr->objectEvents[0].active);
    EXPECT_EQ(SendNpc(0, 0, 0), HOST_OK);
    Run(1);
    EXPECT(Npc() == NULL);
    TearDown();
}

TEST("Host NPCs make way after the player walks against one for a second")
{
    SetUp(HOST_CAPS);
    gObjectEvents[0].facingDirection = DIR_EAST;
    EXPECT_EQ(SendNpc(7, 11, 10), HOST_OK);
    Run(1);
    gMain.heldKeys = DPAD_RIGHT;
    Run(HOST_NPC_PUSH - 2);
    EXPECT(Npc() != NULL);
    Run(2);
    EXPECT(Npc() == NULL);
    gObjectEvents[0].currentCoords.x = gObjectEvents[0].previousCoords.x = 11;
    Run(HOST_NPC_PUSH * 2);
    EXPECT(Npc() == NULL); // never into the player
    gObjectEvents[0].currentCoords.x = gObjectEvents[0].previousCoords.x = 12;
    Run(1);
    EXPECT(Npc() != NULL);
    gMain.heldKeys = 0;
    TearDown();
}

static u32 SendTeleport(u32 x, u32 y) // object coordinates
{
    u8 p[HOST_TELEPORT_SIZE] = {gSaveBlock1Ptr->location.mapGroup, gSaveBlock1Ptr->location.mapNum, 0, 0, x - MAP_OFFSET, 0, y - MAP_OFFSET, 0};
    memcpy(gHostMailbox.command.payload, p, sizeof(p));
    gHostMailbox.command.id = HOST_CMD_FIELD_TELEPORT;
    gHostMailbox.command.len = sizeof(p);
    gHostMailbox.command.seq++;
    HostInterface_Update();
    return gHostMailbox.reply.status;
}

TEST("Host teleport lands beside a tile the player could walk to, and nowhere else")
{
    static const struct MapEvents sNoEvents = {0};
    // The floor is metatile 0. Without a tileset its behavior would be read from address 0, which holds no fixed value.
    static const u16 sAttributes[1] = {0};
    static const struct Tileset sTileset = {.metatileAttributes = sAttributes};
    static const struct MapLayout sLayout = {.width = 24, .height = 24, .primaryTileset = &sTileset};
    struct MapHeader header = gMapHeader;
    MainCallback callback = gMain.callback2;

    SetUp(HOST_CAPS);
    gMapHeader.events = &sNoEvents;
    gMapHeader.mapLayout = &sLayout;
    EXPECT_EQ(SendTeleport(20, 10), HOST_BAD_STATE); // not in the field
    gMain.callback2 = CB2_Overworld;
    for (u32 y = 0; y < 40; y++) // a wall with one gap
        sFloor[y * 40 + 15] |= y == 20 ? 0 : MAPGRID_COLLISION_MASK;
    EXPECT_EQ(SendTeleport(20, 10), HOST_OK);
    EXPECT_EQ(abs(gHostMailbox.reply.payload[4] + MAP_OFFSET - 20) + abs(gHostMailbox.reply.payload[6] + MAP_OFFSET - 10), 1);
    EXPECT(ArePlayerFieldControlsLocked());
    UnlockPlayerFieldControls();
    sFloor[20 * 40 + 15] |= MAPGRID_COLLISION_MASK;
    EXPECT_EQ(SendTeleport(20, 10), HOST_INVALID);
    EXPECT(!ArePlayerFieldControlsLocked());
    ResetTasks();
    gMain.callback2 = callback;
    gMapHeader = header;
    TearDown();
}

TEST("Host NPCs nearest the player are drawn when the map leaves one object")
{
    SetUp(HOST_CAPS);
    u8 p[HOST_NPCS_SIZE] = {gSaveBlock1Ptr->location.mapGroup, gSaveBlock1Ptr->location.mapNum};
    for (u32 i = 0; i < 3; i++) // 7, 6 and 2 tiles away
    {
        static const u8 sX[] = {17, 16, 12};
        u8 *row = &p[HOST_NPCS_ROWS + i * HOST_NPC_ROW];
        row[HOST_NPC_ID] = i + 1;
        row[HOST_NPC_X] = sX[i] - MAP_OFFSET;
        row[HOST_NPC_Y] = 10 - MAP_OFFSET;
        row[HOST_NPC_FACING] = DIR_SOUTH;
    }
    for (u32 i = 1; i < OBJECT_EVENTS_COUNT - HOST_NPC_SPARE_OBJECTS - 1; i++) // the map's own people
    {
        gObjectEvents[i].active = TRUE;
        gObjectEvents[i].localId = i;
        gObjectEvents[i].spriteId = MAX_SPRITES;
        gObjectEvents[i].currentCoords.x = gObjectEvents[i].previousCoords.x = 30;
        gObjectEvents[i].currentCoords.y = gObjectEvents[i].previousCoords.y = i + 10;
    }
    memcpy(gHostMailbox.command.payload, p, sizeof(p));
    gHostMailbox.command.id = HOST_CMD_FIELD_NPCS;
    gHostMailbox.command.len = sizeof(p);
    gHostMailbox.command.seq++;
    HostInterface_Update();
    EXPECT_EQ(gHostMailbox.reply.status, HOST_OK);
    for (u32 i = 0; i < 10; i++) // and it stays that one
    {
        Run(1);
        EXPECT_EQ(GetObjectEventIdByLocalId(HOST_NPC_LOCALID), OBJECT_EVENTS_COUNT);
        EXPECT_EQ(GetObjectEventIdByLocalId(HOST_NPC_LOCALID + 1), OBJECT_EVENTS_COUNT);
        EXPECT_LT(GetObjectEventIdByLocalId(HOST_NPC_LOCALID + 2), OBJECT_EVENTS_COUNT);
    }
    TearDown();
}

static u32 SendBattle(u32 id, const struct HostShow *show)
{
    u8 *p = gHostMailbox.command.payload;
    memset(p, 0, HOST_BATTLES_SIZE);
    p[0] = gSaveBlock1Ptr->location.mapGroup;
    p[1] = gSaveBlock1Ptr->location.mapNum;
    if (id)
    {
        p[HOST_BATTLES_ROWS + HOST_BATTLE_ID] = id;
        memcpy(&p[HOST_BATTLES_ROWS + HOST_BATTLE_SHOW], show, sizeof(*show));
    }
    gHostMailbox.command.id = HOST_CMD_FIELD_BATTLES;
    gHostMailbox.command.len = HOST_BATTLES_SIZE;
    gHostMailbox.command.seq++;
    HostInterface_Update();
    return gHostMailbox.reply.status;
}

static void AddEvent(struct HostShow *show, enum HostShowKind kind, u32 seat, u32 graphics)
{
    u32 n = show->count++ % HOST_SHOW_EVENTS;
    show->kinds[n] = kind;
    show->seats[n] = seat;
    show->graphics[n] = graphics;
    if (graphics || kind == HOST_SHOW_FAINT)
        show->out[seat] = graphics;
}

static struct ObjectEvent *Battler(u32 seat)
{
    u32 id = GetObjectEventIdByLocalId(HOST_BATTLE_LOCALID + seat);
    return id < OBJECT_EVENTS_COUNT ? &gObjectEvents[id] : NULL;
}

TEST("Host battles act out each event between the trainers and clear the court at the end")
{
    struct HostShow show = {0};
    s32 x = gPlazaSpots[0][0] + MAP_OFFSET, y = gPlazaSpots[0][1] + MAP_OFFSET, reached = 0;

    SetUp(HOST_CAPS);
    gSaveBlock1Ptr->pos.x = x - MAP_OFFSET;
    gSaveBlock1Ptr->pos.y = y - MAP_OFFSET - 2;
    gObjectEvents[0].currentCoords.x = gObjectEvents[0].previousCoords.x = x;
    gObjectEvents[0].currentCoords.y = gObjectEvents[0].previousCoords.y = y - 2;

    AddEvent(&show, HOST_SHOW_SEND, 0, OBJ_EVENT_GFX_SPECIES(TREECKO));
    AddEvent(&show, HOST_SHOW_SEND, 1, OBJ_EVENT_GFX_SPECIES(TORCHIC));
    EXPECT_EQ(SendBattle(1, &show), HOST_OK);
    Run(200);
    EXPECT(Battler(0) != NULL && Battler(1) != NULL);
    EXPECT_EQ(Battler(0)->currentCoords.x, x + 1);
    EXPECT_EQ(Battler(1)->currentCoords.x, x + PLAZA_SPOT_LENGTH - 1);
    EXPECT(Battler(0)->facingDirection == DIR_EAST);
    EXPECT(Battler(1)->facingDirection == DIR_WEST);

    AddEvent(&show, HOST_SHOW_ATTACK, 0, 0);
    AddEvent(&show, HOST_SHOW_HIT, 1, 0);
    AddEvent(&show, HOST_SHOW_FAINT, 1, 0);
    EXPECT_EQ(SendBattle(1, &show), HOST_OK);
    for (u32 i = 0; i < 300; i++)
    {
        Run(1);
        reached = max(reached, Battler(0)->currentCoords.x);
    }
    EXPECT_EQ(reached, x + 2);
    EXPECT_EQ(Battler(0)->currentCoords.x, x + 1);
    EXPECT(Battler(0)->facingDirection == DIR_EAST);
    EXPECT(Battler(1) == NULL);

    show.kinds[0] = HOST_SHOW_KINDS;
    EXPECT_EQ(SendBattle(1, &show), HOST_INVALID);
    EXPECT_EQ(SendBattle(0, NULL), HOST_OK);
    Run(200);
    EXPECT(Battler(0) == NULL);
    TearDown();
}

static u32 SendTeleportTo(u32 map, u32 x, u32 y) // map coordinates
{
    u8 p[HOST_TELEPORT_SIZE] = {map >> 8, map & 0xFF, 0, 0, x, 0, y, 0};
    memcpy(gHostMailbox.command.payload, p, sizeof(p));
    gHostMailbox.command.id = HOST_CMD_FIELD_TELEPORT;
    gHostMailbox.command.len = sizeof(p);
    gHostMailbox.command.seq++;
    HostInterface_Update();
    return gHostMailbox.reply.status;
}

static void LeaveTown(void) // the map the fade would have replaced
{
    UnlockPlayerFieldControls();
    ResetTasks();
}

TEST("Norman is ready once the first four badges and Wally's tutorial are done, in any order")
{
    u32 early = 0;
    for (u32 j = 0; j <= 4; j++)
        PARAMETRIZE { early = j; }

    VarSet(VAR_PETALBURG_GYM_STATE, 0);
    FlagSet(FLAG_HIDE_PETALBURG_GYM_GREETER);
    for (u32 i = 0; i < 4; i++)
        FlagClear(FLAG_BADGE01_GET + i);
    for (u32 i = 0; i < early; i++)
    {
        FlagSet(FLAG_BADGE01_GET + i);
        RunScriptImmediately(Common_EventScript_CountBadgeForNorman);
    }
    EXPECT_EQ(VarGet(VAR_PETALBURG_GYM_STATE), 0); // the tutorial still waits
    VarSet(VAR_PETALBURG_GYM_STATE, 1);
    RunScriptImmediately(PetalburgCity_Gym_EventScript_EndWallyTutorial);
    EXPECT_EQ(VarGet(VAR_PETALBURG_GYM_STATE), 2 + early);
    for (u32 i = early; i < 4; i++)
    {
        EXPECT(FlagGet(FLAG_HIDE_PETALBURG_GYM_GREETER));
        FlagSet(FLAG_BADGE01_GET + i);
        RunScriptImmediately(Common_EventScript_CountBadgeForNorman);
    }
    EXPECT_EQ(VarGet(VAR_PETALBURG_GYM_STATE), 6);
    EXPECT(!FlagGet(FLAG_HIDE_PETALBURG_GYM_GREETER));
}

#if !HAS_KANTO && !IS_DPPT // Hoenn's towns, which the other games do not have
TEST("Host teleport between maps lands only where a walk leads to a place the trainer has been to")
{
    struct MapHeader header = gMapHeader;
    struct WarpData location = gSaveBlock1Ptr->location;
    MainCallback callback = gMain.callback2;

    SetUp(HOST_CAPS);
    gMain.callback2 = CB2_Overworld;
    gSaveBlock1Ptr->location.mapGroup = MAP_GROUP(MAP_LITTLEROOT_TOWN);
    gSaveBlock1Ptr->location.mapNum = MAP_NUM(MAP_LITTLEROOT_TOWN);
    gMapHeader = *Overworld_GetMapHeaderByGroupAndId(MAP_GROUP(MAP_LITTLEROOT_TOWN), MAP_NUM(MAP_LITTLEROOT_TOWN));
    FlagSet(FLAG_VISITED_LITTLEROOT_TOWN);
    // Towns this trainer has never walked into, and the routes past them.
    EXPECT_EQ(SendTeleportTo(MAP_RUSTBORO_CITY, 27, 20), HOST_INVALID);
    EXPECT_EQ(SendTeleportTo(MAP_PACIFIDLOG_TOWN, 8, 16), HOST_INVALID);
    EXPECT_EQ(SendTeleportTo(MAP_ROUTE116, 10, 10), HOST_INVALID);
    EXPECT(!ArePlayerFieldControlsLocked());
    // The route beside a town they know.
    EXPECT_EQ(SendTeleportTo(MAP_ROUTE101, 10, 17), HOST_OK);
    LeaveTown();
    FlagSet(FLAG_VISITED_RUSTBORO_CITY);
    EXPECT_EQ(SendTeleportTo(MAP_RUSTBORO_CITY, 27, 20), HOST_OK);
    LeaveTown();
    FlagSet(FLAG_VISITED_PACIFIDLOG_TOWN);
    EXPECT_EQ(SendTeleportTo(MAP_PACIFIDLOG_TOWN, 8, 16), HOST_OK);
    LeaveTown();
    // Victory Road lies between the two halves of Ever Grande City.
    FlagSet(FLAG_VISITED_EVER_GRANDE_CITY);
    EXPECT_EQ(SendTeleportTo(MAP_EVER_GRANDE_CITY, 27, 50), HOST_OK);
    LeaveTown();
    EXPECT_EQ(SendTeleportTo(MAP_EVER_GRANDE_CITY, 18, 7), HOST_INVALID);
    FlagSet(FLAG_LANDMARK_POKEMON_LEAGUE);
    EXPECT_EQ(SendTeleportTo(MAP_EVER_GRANDE_CITY, 18, 7), HOST_OK);
    LeaveTown();
    gMain.callback2 = callback;
    gMapHeader = header;
    gSaveBlock1Ptr->location = location;
    TearDown();
}

// Every place Fly lands, once visited: a teleport that refuses all of a town would be useless there.
TEST("Host teleport reaches every town the trainer has been to")
{
    struct MapHeader header = gMapHeader;
    struct WarpData location = gSaveBlock1Ptr->location;
    MainCallback callback = gMain.callback2;
    static const struct { u16 location, flag; } sTowns[] =
    {
        {HEAL_LOCATION_OLDALE_TOWN, FLAG_VISITED_OLDALE_TOWN},
        {HEAL_LOCATION_DEWFORD_TOWN, FLAG_VISITED_DEWFORD_TOWN},
        {HEAL_LOCATION_LAVARIDGE_TOWN, FLAG_VISITED_LAVARIDGE_TOWN},
        {HEAL_LOCATION_FALLARBOR_TOWN, FLAG_VISITED_FALLARBOR_TOWN},
        {HEAL_LOCATION_VERDANTURF_TOWN, FLAG_VISITED_VERDANTURF_TOWN},
        {HEAL_LOCATION_PETALBURG_CITY, FLAG_VISITED_PETALBURG_CITY},
        {HEAL_LOCATION_SLATEPORT_CITY, FLAG_VISITED_SLATEPORT_CITY},
        {HEAL_LOCATION_MAUVILLE_CITY, FLAG_VISITED_MAUVILLE_CITY},
        {HEAL_LOCATION_FORTREE_CITY, FLAG_VISITED_FORTREE_CITY},
        {HEAL_LOCATION_LILYCOVE_CITY, FLAG_VISITED_LILYCOVE_CITY},
        {HEAL_LOCATION_MOSSDEEP_CITY, FLAG_VISITED_MOSSDEEP_CITY},
        {HEAL_LOCATION_SOOTOPOLIS_CITY, FLAG_VISITED_SOOTOPOLIS_CITY},
    };
    u32 i = 0;
    for (u32 j = 0; j < ARRAY_COUNT(sTowns); j++)
        PARAMETRIZE { i = j; }

    const struct HealLocation *place = GetHealLocation(sTowns[i].location);
    u32 map = (place->mapGroup << 8) | place->mapNum;
    SetUp(HOST_CAPS);
    gMain.callback2 = CB2_Overworld;
    gSaveBlock1Ptr->location.mapGroup = MAP_GROUP(MAP_LITTLEROOT_TOWN);
    gSaveBlock1Ptr->location.mapNum = MAP_NUM(MAP_LITTLEROOT_TOWN);
    gMapHeader = *Overworld_GetMapHeaderByGroupAndId(MAP_GROUP(MAP_LITTLEROOT_TOWN), MAP_NUM(MAP_LITTLEROOT_TOWN));
    EXPECT_EQ(SendTeleportTo(map, place->x, place->y), HOST_INVALID);
    FlagSet(sTowns[i].flag);
    EXPECT_EQ(SendTeleportTo(map, place->x, place->y), HOST_OK);
    LeaveTown();
    gMain.callback2 = callback;
    gMapHeader = header;
    gSaveBlock1Ptr->location = location;
    TearDown();
}

TEST("Host teleport reaches other towns and the Plaza lobby, never a court, a building or a wall")
{
    struct MapHeader header = gMapHeader;
    struct WarpData location = gSaveBlock1Ptr->location;
    MainCallback callback = gMain.callback2;

    SetUp(HOST_CAPS);
    FlagSet(FLAG_VISITED_OLDALE_TOWN);
    gMain.callback2 = CB2_Overworld;
    gSaveBlock1Ptr->location.mapGroup = MAP_GROUP(MAP_LITTLEROOT_TOWN);
    gSaveBlock1Ptr->location.mapNum = MAP_NUM(MAP_LITTLEROOT_TOWN);
    gMapHeader = *Overworld_GetMapHeaderByGroupAndId(MAP_GROUP(MAP_LITTLEROOT_TOWN), MAP_NUM(MAP_LITTLEROOT_TOWN));
    EXPECT_EQ(SendTeleportTo(MAP_LITTLEROOT_TOWN_TEST_AREA, 14, 10), HOST_INVALID);
    EXPECT_EQ(SendTeleportTo(MAP_OLDALE_TOWN_POKEMON_CENTER_1F, 7, 6), HOST_INVALID);
    EXPECT_EQ(SendTeleportTo(MAP_OLDALE_TOWN, 0, 0), HOST_INVALID);
    EXPECT_EQ(SendTeleportTo(0xFF00, 5, 5), HOST_INVALID);
    LockPlayerFieldControls(); // a menu or script
    EXPECT_EQ(SendTeleportTo(MAP_OLDALE_TOWN, 10, 10), HOST_BAD_STATE);
    UnlockPlayerFieldControls();
    EXPECT_EQ(SendTeleportTo(MAP_LITTLEROOT_TOWN_TEST_AREA, 15, 20), HOST_OK);
    UnlockPlayerFieldControls();
    ResetTasks();
    EXPECT_EQ(SendTeleportTo(MAP_OLDALE_TOWN, 10, 10), HOST_OK);
    EXPECT_EQ(abs(gHostMailbox.reply.payload[4] - 10) + abs(gHostMailbox.reply.payload[6] - 10), 1);
    EXPECT(ArePlayerFieldControlsLocked());
    UnlockPlayerFieldControls();
    ResetTasks();
    gMapHeader = *Overworld_GetMapHeaderByGroupAndId(MAP_GROUP(MAP_OLDALE_TOWN_POKEMON_CENTER_1F), MAP_NUM(MAP_OLDALE_TOWN_POKEMON_CENTER_1F));
    EXPECT_EQ(SendTeleportTo(MAP_OLDALE_TOWN, 10, 10), HOST_BAD_STATE); // from inside a building
    gMain.callback2 = callback;
    gMapHeader = header;
    gSaveBlock1Ptr->location = location;
    TearDown();
}
#endif // !HAS_KANTO && !IS_DPPT

static u32 SendCommand(u32 id, const u8 *payload, u32 len)
{
    if (len)
        memcpy(gHostMailbox.command.payload, payload, len);
    gHostMailbox.command.id = id;
    gHostMailbox.command.len = len;
    gHostMailbox.command.seq++;
    HostInterface_Update();
    return gHostMailbox.reply.status;
}

TEST("Host call opens the NPC exchange only while the field is free and the host offers it")
{
    static const u8 offer[HOST_OFFER_SIZE] = {1, 0, 0, 0, HOST_OFFER_NPC};
    static const u8 call[HOST_CALL_SIZE] = {0};
    MainCallback callback = gMain.callback2;

    SetUp(HOST_CAPS);
    gMain.callback2 = CB2_Overworld;
    EXPECT_EQ(SendCommand(HOST_CMD_FIELD_CALL, call, sizeof(call)), HOST_BAD_STATE);
    EXPECT_EQ(SendCommand(HOST_CMD_OFFER, offer, sizeof(offer)), HOST_OK);
    LockPlayerFieldControls();
    EXPECT_EQ(SendCommand(HOST_CMD_FIELD_CALL, call, sizeof(call)), HOST_BAD_STATE);
    UnlockPlayerFieldControls();
    EXPECT(!HostNpcs_StartCall());
    gPlayerAvatar.tileTransitionState = T_TILE_TRANSITION; // mid-step it waits for the tile
    EXPECT_EQ(SendCommand(HOST_CMD_FIELD_CALL, call, sizeof(call)), HOST_OK);
    EXPECT(!HostNpcs_StartCall());
    EXPECT(!ArePlayerFieldControlsLocked());
    gPlayerAvatar.tileTransitionState = T_TILE_CENTER;
    EXPECT(HostNpcs_StartCall());
    EXPECT(ScriptContext_IsEnabled());
    EXPECT(ArePlayerFieldControlsLocked());
    EXPECT_EQ(HostNpcs_TalkId(), 0);
    EXPECT(!HostNpcs_StartCall());
    EXPECT_EQ(SendCommand(HOST_CMD_FIELD_CALL, call, sizeof(call)), HOST_BAD_STATE);
    ScriptContext_Init();
    UnlockPlayerFieldControls();
    gMain.callback2 = callback;
    TearDown();
}

TEST("Host call marks the caller, who walks up and faces the player")
{
    static const u8 offer[HOST_OFFER_SIZE] = {1, 0, 0, 0, HOST_OFFER_NPC};
    static const u8 call[HOST_CALL_SIZE] = {7};
    MainCallback callback = gMain.callback2;

    SetUp(HOST_CAPS);
    ResetTasks();
    FieldEffectActiveListClear();
    EXPECT_EQ(SendNpc(7, 14, 12), HOST_OK);
    Run(1);
    EXPECT(Npc() != NULL);
    gMain.callback2 = CB2_Overworld;
    EXPECT_EQ(SendCommand(HOST_CMD_OFFER, offer, sizeof(offer)), HOST_OK);
    EXPECT_EQ(SendCommand(HOST_CMD_FIELD_CALL, call, sizeof(call)), HOST_OK);
    EXPECT(HostNpcs_StartCall());
    HostNpcs_Approach();
    RunTasks();
    EXPECT(FieldEffectActiveListContains(FLDEFF_EXCLAMATION_MARK_ICON));
    EXPECT_EQ(Npc()->currentCoords.x, 14);
    for (u32 i = 0; i < 400 && gTasks[0].isActive; i++)
    {
        RunTasks();
        Run(1);
        gObjectEvents[0].heldMovementFinished = TRUE; // nothing moves this player's sprite
    }
    EXPECT(!gTasks[0].isActive);
    EXPECT(!FieldEffectActiveListContains(FLDEFF_EXCLAMATION_MARK_ICON));
    EXPECT_EQ(HostNpcs_PlayerDistance(Npc()->currentCoords.x, Npc()->currentCoords.y), 1);
    EXPECT(Npc()->facingDirection == GetDirectionToFace(Npc()->currentCoords.x, Npc()->currentCoords.y, 10, 10));
    ScriptContext_Init();
    UnlockPlayerFieldControls();
    gMain.callback2 = callback;
    TearDown();
}

TEST("Host save points at the save blocks, and is refused while the field is busy")
{
    MainCallback callback = gMain.callback2;

    SetUp(HOST_CAPS);
    gMain.callback2 = CB2_Overworld;
    gDifferentSaveFile = FALSE;
    LockPlayerFieldControls();
    EXPECT_EQ(SendCommand(HOST_CMD_FIELD_SAVE, NULL, 0), HOST_BAD_STATE);
    UnlockPlayerFieldControls();
    gDifferentSaveFile = TRUE;
    EXPECT_EQ(SendCommand(HOST_CMD_FIELD_SAVE, NULL, 0), HOST_BAD_STATE);
    gDifferentSaveFile = FALSE;
    EXPECT_EQ(SendCommand(HOST_CMD_FIELD_SAVE, NULL, 0), HOST_OK);
    EXPECT_EQ(gHostMailbox.reply.len, HOST_SAVE_REPLY);
    u32 part[4];
    memcpy(part, (const u8 *)gHostMailbox.reply.payload, sizeof(part));
    EXPECT_EQ((uintptr_t)&gHostMailbox + part[0], (uintptr_t)gSaveBlock3Ptr);
    EXPECT_EQ(part[1], sizeof(*gSaveBlock3Ptr));
    EXPECT_EQ((uintptr_t)&gHostMailbox + part[2], (uintptr_t)gSaveBlock2Ptr);
    gMain.callback2 = callback;
    TearDown();
}

TEST("Host NPCs need their capability")
{
    SetUp(255);
    EXPECT_EQ(SendNpc(7, 13, 10), HOST_BAD_STATE);
    Run(1);
    EXPECT(Npc() == NULL);
    EXPECT_EQ(gHostMailbox.session.originValid, 0);
    TearDown();
}
