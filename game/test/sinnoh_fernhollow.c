#include "global.h"
#include "battle.h"
#include "data.h"
#include "event_data.h"
#include "fieldmap.h"
#include "heal_location.h"
#include "item.h"
#include "load_save.h"
#include "malloc.h"
#include "metatile_behavior.h"
#include "new_game.h"
#include "overworld.h"
#include "pokemon.h"
#include "regions.h"
#include "save.h"
#include "script.h"
#include "script_pokemon_util.h"
#include "constants/battle_ai.h"
#include "constants/event_objects.h"
#include "constants/heal_locations.h"
#include "constants/map_groups.h"
#include "constants/opponents.h"
#include "constants/vars.h"
#include "test/test.h"

// Run with BUILD=platinum. The other games have none of these maps.
#if IS_DPPT

extern const u8 Copperwick_OnTransition[];
extern const u8 Fernhollow_OnTransition[];

static const u16 sMaps[] =
{
    MAP_TOLLGATE_ROAD,
    MAP_HUSHWOOD,
    MAP_FERNHOLLOW,
    MAP_FERNHOLLOW_POKEMON_CENTER_1F,
    MAP_FERNHOLLOW_MART,
    MAP_FERNHOLLOW_GYM,
    MAP_FERNHOLLOW_BELFRY,
    MAP_FERNHOLLOW_HOUSE,
};

static const struct MapHeader *Map(u32 map)
{
    return Overworld_GetMapHeaderByGroupAndId(MAP_GROUP(map), MAP_NUM(map));
}

static const struct MapConnection *Way(u32 map, u32 direction)
{
    const struct MapHeader *header = Map(map);

    for (u32 i = 0; header->connections != NULL && i < header->connections->count; i++)
    {
        if (header->connections->connections[i].direction == direction)
            return &header->connections->connections[i];
    }
    return NULL;
}

static bool32 IsOpen(const struct MapHeader *map, s32 x, s32 y)
{
    const struct MapLayout *layout = map->mapLayout;

    if (x < 0 || y < 0 || x >= layout->width || y >= layout->height)
        return FALSE;
    return UNPACK_COLLISION(layout->map[y * layout->width + x]) == 0;
}

static void ExpectJoined(u32 south, u32 north, u32 tiles)
{
    const struct MapHeader *southMap = Map(south), *northMap = Map(north);
    const struct MapConnection *up = Way(south, CONNECTION_NORTH), *down = Way(north, CONNECTION_SOUTH);
    u32 open = 0;

    EXPECT(up != NULL && down != NULL);
    EXPECT_EQ(Overworld_GetMapHeaderByGroupAndId(up->mapGroup, up->mapNum), northMap);
    EXPECT_EQ(Overworld_GetMapHeaderByGroupAndId(down->mapGroup, down->mapNum), southMap);
    EXPECT_EQ(up->offset, -down->offset);
    for (s32 x = 0; x < southMap->mapLayout->width; x++)
    {
        bool32 southOpen = IsOpen(southMap, x, 0);

        EXPECT_EQ(southOpen, IsOpen(northMap, x - up->offset, northMap->mapLayout->height - 1));
        open += southOpen;
    }
    EXPECT_EQ(open, tiles);
}

// The tiles of every ledge belong to the first tileset.
static bool32 IsLedge(const struct MapHeader *map, s32 x, s32 y)
{
    const struct MapLayout *layout = map->mapLayout;
    const u16 *attributes = (const u16 *)layout->primaryTileset->metatileAttributes;
    u32 metatile = UNPACK_METATILE(layout->map[y * layout->width + x]);

    return metatile < NUM_METATILES_IN_PRIMARY && MetatileBehavior_IsJumpSouth(attributes[metatile] & 0xFF);
}

static const struct ObjectEventTemplate *Person(u32 map, u32 localId)
{
    const struct MapHeader *header = Map(map);

    for (u32 i = 0; i < header->events->objectEventCount; i++)
    {
        if (header->events->objectEvents[i].localId == localId)
            return &header->events->objectEvents[i];
    }
    return NULL;
}

TEST("Copperwick, Tollgate Road, Hushwood and Fernhollow join on every open tile, and only the ways to their neighbors are open")
{
    ExpectJoined(MAP_COPPERWICK, MAP_TOLLGATE_ROAD, 2);
    ExpectJoined(MAP_TOLLGATE_ROAD, MAP_HUSHWOOD, 4);
    ExpectJoined(MAP_HUSHWOOD, MAP_FERNHOLLOW, 4);
    for (u32 i = 0; i < 3; i++)
    {
        const struct MapHeader *map = Map(sMaps[i]);
        s32 width = map->mapLayout->width, height = map->mapLayout->height;

        for (s32 y = 0; y < height; y++)
        {
            EXPECT(!IsOpen(map, 0, y));
            EXPECT(!IsOpen(map, width - 1, y) || Way(sMaps[i], CONNECTION_EAST) != NULL);
        }
        for (s32 x = 0; x < width; x++)
        {
            EXPECT(!IsOpen(map, x, 0) || Way(sMaps[i], CONNECTION_NORTH) != NULL);
            EXPECT(!IsOpen(map, x, height - 1) || Way(sMaps[i], CONNECTION_SOUTH) != NULL);
        }
    }
}

// The engine draws a neighbor with the second tileset of the current map.
TEST("Copperwick and Tollgate Road show each other only tiles that both have")
{
    const struct MapLayout *town = Map(MAP_COPPERWICK)->mapLayout, *road = Map(MAP_TOLLGATE_ROAD)->mapLayout;
    s32 offset = Way(MAP_COPPERWICK, CONNECTION_NORTH)->offset;

    EXPECT_EQ(town->primaryTileset, road->primaryTileset);
    for (s32 x = 0; x < town->width; x++)
    {
        if (!IsOpen(Map(MAP_COPPERWICK), x, 0))
            continue;
        for (s32 y = 0; y < MAP_OFFSET; y++)
        {
            for (s32 i = x - MAP_OFFSET; i <= x + MAP_OFFSET + 1; i++)
            {
                if (i < town->width)
                    EXPECT_LT(UNPACK_METATILE(town->map[y * town->width + i]), NUM_METATILES_IN_PRIMARY);
                if (i - offset >= 0 && i - offset < road->width)
                    EXPECT_LT(UNPACK_METATILE(road->map[(road->height - 1 - y) * road->width + i - offset]), NUM_METATILES_IN_PRIMARY);
            }
        }
    }
}

TEST("The way from Copperwick to Tollgate Road opens with the Chime Badge")
{
    const struct MapHeader *town = Map(MAP_COPPERWICK);
    u32 open = 0, guarded = 0;
    bool32 badge;

    PARAMETRIZE { badge = FALSE; }
    PARAMETRIZE { badge = TRUE; }

    FlagClear(FLAG_TEMP_11);
    FlagClear(FLAG_SINNOH_BADGE01_GET);
    if (badge)
        FlagSet(FLAG_SINNOH_BADGE01_GET);
    RunScriptImmediately(Copperwick_OnTransition);
    for (s32 x = 0; x < town->mapLayout->width; x++)
    {
        if (!IsOpen(town, x, 2))
            continue;
        open++;
        for (u32 i = 0; i < town->events->objectEventCount; i++)
        {
            const struct ObjectEventTemplate *person = &town->events->objectEvents[i];

            guarded += person->x == x && person->y == 2 && !FlagGet(person->flagId);
        }
    }
    EXPECT_EQ(open, 2);
    EXPECT_EQ(guarded, badge ? 0 : 2);
    FlagClear(FLAG_TEMP_11);
    FlagClear(FLAG_SINNOH_BADGE01_GET);
}

TEST("The way from Fernhollow to Windrow Pass opens with the Frond Badge")
{
    const struct MapHeader *town = Map(MAP_FERNHOLLOW);
    u32 open = 0, guarded = 0;
    bool32 badge;

    PARAMETRIZE { badge = FALSE; }
    PARAMETRIZE { badge = TRUE; }

    VarSet(VAR_TEMP_1, 0);
    FlagClear(FLAG_SINNOH_BADGE02_GET);
    if (badge)
        FlagSet(FLAG_SINNOH_BADGE02_GET);
    RunScriptImmediately(Fernhollow_OnTransition);
    // Every way east crosses this column, and the woodcutter stops the player there.
    for (s32 y = 0; y < town->mapLayout->height; y++)
    {
        if (!IsOpen(town, 33, y))
            continue;
        open++;
        for (u32 i = 0; i < town->events->coordEventCount; i++)
        {
            const struct CoordEvent *stop = &town->events->coordEvents[i];

            guarded += stop->x == 33 && stop->y == y && VarGet(stop->trigger) == stop->index;
        }
        EXPECT(IsOpen(town, 32, y)); // The player steps back onto open ground.
    }
    EXPECT_EQ(open, 4);
    EXPECT_EQ(guarded, badge ? 0 : 4);
    VarSet(VAR_TEMP_1, 0);
    FlagClear(FLAG_SINNOH_BADGE02_GET);
}

TEST("Every door in Fernhollow leads back and has room in front of it")
{
    for (u32 i = 0; i < ARRAY_COUNT(sMaps); i++)
    {
        const struct MapHeader *map = Map(sMaps[i]);

        EXPECT_EQ(GetRegionForSectionId(map->regionMapSectionId), REGION_SINNOH);
        for (u32 j = 0; j < map->events->warpCount; j++)
        {
            const struct WarpEvent *warp = &map->events->warps[j];
            const struct MapHeader *dest = Overworld_GetMapHeaderByGroupAndId(warp->mapGroup, warp->mapNum);

            EXPECT_LT(warp->warpId, dest->events->warpCount);
            EXPECT_EQ(Overworld_GetMapHeaderByGroupAndId(dest->events->warps[warp->warpId].mapGroup, dest->events->warps[warp->warpId].mapNum), map);
            EXPECT(IsOpen(map, warp->x, warp->y + 1) || IsOpen(map, warp->x, warp->y - 1));
        }
    }
}

// Marks every tile that can be walked to. A person or a tile in `closed` is in the way.
static u8 *Walk(u32 map, s32 x, s32 y, const s16 (*closed)[2], u32 closedCount)
{
    const struct MapHeader *header = Map(map);
    s32 width = header->mapLayout->width, height = header->mapLayout->height;
    u8 *reached = AllocZeroed(width * height);
    bool32 changed;

    for (u32 i = 0; i < closedCount; i++)
        reached[closed[i][1] * width + closed[i][0]] = 2;
    reached[y * width + x] = 1;
    do
    {
        changed = FALSE;
        for (s32 i = 0; i < width * height; i++)
        {
            s32 tx = i % width, ty = i / width;

            if (reached[i] || !IsOpen(header, tx, ty))
                continue;
            if ((tx > 0 && reached[i - 1] == 1) || (tx < width - 1 && reached[i + 1] == 1)
                || (ty > 0 && reached[i - width] == 1) || (ty < height - 1 && reached[i + width] == 1))
                reached[i] = changed = TRUE;
        }
    } while (changed);
    return reached;
}

TEST("Everybody and everything on the new maps can be reached")
{
    static const s16 sStarts[][2] = {{13, 40}, {21, 45}, {17, 31}, {7, 12}, {2, 10}, {10, 25}, {3, 7}, {3, 7}};

    for (u32 i = 0; i < ARRAY_COUNT(sMaps); i++)
    {
        const struct MapHeader *map = Map(sMaps[i]);
        s32 width = map->mapLayout->width;
        u8 *reached;

        if (sMaps[i] == MAP_FERNHOLLOW_GYM) // Its ledge and cocoons have their own test.
            continue;
        reached = Walk(sMaps[i], sStarts[i][0], sStarts[i][1], NULL, 0);
        for (u32 j = 0; j < map->events->objectEventCount; j++)
        {
            const struct ObjectEventTemplate *person = &map->events->objectEvents[j];

            // A nurse and a clerk stand behind their counters.
            if (person->graphicsId != OBJ_EVENT_GFX_NURSE && person->graphicsId != OBJ_EVENT_GFX_MART_EMPLOYEE)
                EXPECT(reached[person->y * width + person->x]);
        }
        for (u32 j = 0; j < map->events->warpCount; j++)
        {
            const struct WarpEvent *warp = &map->events->warps[j];

            // A door that opens counts as a wall, so the player stands in front of it.
            EXPECT(reached[warp->y * width + warp->x] || reached[(warp->y + 1) * width + warp->x]);
        }
        for (u32 j = 0; j < map->events->coordEventCount; j++)
            EXPECT(reached[map->events->coordEvents[j].y * width + map->events->coordEvents[j].x]);
        for (u32 j = 0; j < map->events->bgEventCount; j++)
            EXPECT(reached[(map->events->bgEvents[j].y + 1) * width + map->events->bgEvents[j].x]);
        Free(reached);
    }
}

TEST("Nobody gets past the Hush in Hushwood without meeting them")
{
    const struct MapHeader *map = Map(MAP_HUSHWOOD);
    const struct ObjectEventTemplate *guard = Person(MAP_HUSHWOOD, LOCALID_HUSHWOOD_HUSH_GUARD);
    const struct ObjectEventTemplate *sorrel = Person(MAP_HUSHWOOD, LOCALID_HUSHWOOD_SORREL);
    s32 width = map->mapLayout->width;
    s16 north[2][2], hollow[2][2], stranger[1][2] = {{guard->x, guard->y}};
    u32 northCount = 0, hollowCount = 0;
    u8 *reached;

    for (u32 i = 0; i < map->events->coordEventCount; i++)
    {
        const struct CoordEvent *event = &map->events->coordEvents[i];
        s16 *tile = event->trigger == VAR_HUSHWOOD_STATE ? north[northCount++] : hollow[hollowCount++];

        EXPECT_EQ(event->index, event->trigger == VAR_HUSHWOOD_STATE ? 0 : 1);
        tile[0] = event->x;
        tile[1] = event->y;
    }
    EXPECT_EQ(northCount, 2);
    EXPECT_EQ(hollowCount, 2);

    reached = Walk(MAP_HUSHWOOD, 21, 45, north, 2);
    EXPECT_NE(reached[21], 1); // The way to Fernhollow
    EXPECT_EQ(reached[guard->y * width + guard->x - 1], 1);
    Free(reached);
    reached = Walk(MAP_HUSHWOOD, 21, 45, stranger, 1);
    EXPECT_NE(reached[hollow[0][1] * width + hollow[0][0]], 1);
    Free(reached);
    reached = Walk(MAP_HUSHWOOD, 21, 45, hollow, 2);
    EXPECT_NE(reached[sorrel->y * width + sorrel->x], 1);
    Free(reached);
}

// 0: every cocoon sleeps, 1-3: the cocoons of this bell's note are awake.
static const u16 sBells[][2] =
{
    {LOCALID_FERNHOLLOW_GYM_HIGH_BELL, 1},
    {LOCALID_FERNHOLLOW_GYM_HIGH_BELL_NORTH, 1},
    {LOCALID_FERNHOLLOW_GYM_MIDDLE_BELL, 2},
    {LOCALID_FERNHOLLOW_GYM_LOW_BELL, 3},
};

static bool32 GymBlocked(const struct MapHeader *gym, s32 x, s32 y, u32 awake)
{
    if (!IsOpen(gym, x, y))
        return TRUE;
    for (u32 i = 0; i < gym->events->objectEventCount; i++)
    {
        const struct ObjectEventTemplate *object = &gym->events->objectEvents[i];

        if (object->x == x && object->y == y)
            return awake == 0 || object->flagId != FLAG_TEMP_11 + awake - 1;
    }
    return FALSE;
}

// The places that one step or one bell leads to. Returns how many.
static u32 GymMoves(const struct MapHeader *gym, u32 node, u16 *next)
{
    static const s8 sSteps[][2] = {{0, 1}, {0, -1}, {-1, 0}, {1, 0}};
    s32 width = gym->mapLayout->width, size = width * gym->mapLayout->height;
    u32 awake = node / size, count = 0;
    s32 x = node % size % width, y = node % size / width;

    for (u32 i = 0; i < ARRAY_COUNT(sSteps); i++)
    {
        s32 nx = x + sSteps[i][0], ny = y + sSteps[i][1];

        if (i == 0 && IsLedge(gym, nx, ny))
            ny++;
        if (!GymBlocked(gym, nx, ny, awake))
            next[count++] = awake * size + ny * width + nx;
        for (u32 j = 0; j < ARRAY_COUNT(sBells); j++)
        {
            const struct ObjectEventTemplate *bell = Person(MAP_FERNHOLLOW_GYM, sBells[j][0]);

            if (bell->x == nx && bell->y == ny)
                next[count++] = sBells[j][1] * size + y * width + x;
        }
    }
    return count;
}

TEST("The bells in Fernhollow's Gym open the way to Tamsin and never trap the player")
{
    const struct MapHeader *gym = Map(MAP_FERNHOLLOW_GYM);
    const struct ObjectEventTemplate *tamsin = Person(MAP_FERNHOLLOW_GYM, LOCALID_FERNHOLLOW_GYM_TAMSIN);
    s32 width = gym->mapLayout->width, size = width * gym->mapLayout->height;
    u32 exit = gym->events->warps[0].y * width + gym->events->warps[0].x;
    u32 goal = (tamsin->y + 1) * width + tamsin->x;
    u8 *reached = AllocZeroed(size * 4), *returns = AllocZeroed(size * 4);
    u16 next[8];
    bool32 changed;
    u32 trapped = 0, met = 0;

    reached[exit] = TRUE;
    for (u32 awake = 0; awake < 4; awake++)
        returns[awake * size + exit] = TRUE;
    do
    {
        changed = FALSE;
        for (u32 node = 0; node < size * 4; node++)
        {
            u32 count;

            if (!reached[node])
                continue;
            count = GymMoves(gym, node, next);
            for (u32 i = 0; i < count; i++)
            {
                if (!reached[next[i]])
                    reached[next[i]] = changed = TRUE;
                if (returns[next[i]] && !returns[node])
                    returns[node] = changed = TRUE;
            }
        }
    } while (changed);

    EXPECT(!reached[goal]); // Nobody gets there without a bell.
    for (u32 node = 0; node < size * 4; node++)
    {
        trapped += reached[node] && !returns[node];
        met += reached[node] && node % size == goal;
    }
    EXPECT_EQ(trapped, 0);
    EXPECT_EQ(met, 1);
    Free(reached);
    Free(returns);
}

// Test builds replace gTrainers, so read the generated teams here.
static const struct Trainer sSinnohTrainers[DIFFICULTY_COUNT][TRAINERS_COUNT] =
{
#include "../src/data/trainers_sinnoh.h"
};

TEST("The trainers of this part get stronger up to Tamsin's Heracross")
{
    u32 trainer, size, level;

    PARAMETRIZE { trainer = TRAINER_SINNOH_CAMPER_NIALL; size = 2; level = 14; }
    PARAMETRIZE { trainer = TRAINER_SINNOH_PICNICKER_PETRA; size = 2; level = 14; }
    PARAMETRIZE { trainer = TRAINER_SINNOH_BIRD_KEEPER_OSRIC; size = 2; level = 14; }
    PARAMETRIZE { trainer = TRAINER_SINNOH_BUG_CATCHER_MILO; size = 3; level = 15; }
    PARAMETRIZE { trainer = TRAINER_SINNOH_BUG_MANIAC_ALDOUS; size = 1; level = 15; }
    PARAMETRIZE { trainer = TRAINER_SINNOH_LASS_CLOVER; size = 2; level = 15; }
    PARAMETRIZE { trainer = TRAINER_SINNOH_HUSH_HUSHWOOD; size = 2; level = 15; }
    PARAMETRIZE { trainer = TRAINER_SINNOH_HUSH_HOLLOW; size = 2; level = 17; }
    PARAMETRIZE { trainer = TRAINER_SINNOH_HUSH_SORREL; size = 2; level = 17; }
    PARAMETRIZE { trainer = TRAINER_SINNOH_BUG_CATCHER_TEDDY; size = 2; level = 17; }
    PARAMETRIZE { trainer = TRAINER_SINNOH_LASS_MEADOW; size = 2; level = 17; }
    PARAMETRIZE { trainer = TRAINER_SINNOH_BUG_MANIAC_QUILL; size = 1; level = 17; }
    PARAMETRIZE { trainer = TRAINER_SINNOH_LEADER_TAMSIN; size = 3; level = 20; }

    EXPECT_EQ((u32)sSinnohTrainers[DIFFICULTY_NORMAL][trainer].partySize, size);
    for (u32 i = 0; i < size; i++)
    {
        EXPECT_NE((u32)sSinnohTrainers[DIFFICULTY_NORMAL][trainer].party[i].species, SPECIES_NONE);
        EXPECT_GE((u32)sSinnohTrainers[DIFFICULTY_NORMAL][trainer].party[i].lvl, 12);
        EXPECT_LE((u32)sSinnohTrainers[DIFFICULTY_NORMAL][trainer].party[i].lvl, level);
    }
}

TEST("A save in Fernhollow with the clapper in hand loads with the same place and progress")
{
    struct SaveBlock1 *backup;
    struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][0];
    u32 personality;

    ASSUME(gFlashMemoryPresent);
    backup = Alloc(sizeof(*backup));
    *backup = *gSaveBlock1Ptr;
    Save_ResetSaveCounters();
    NewGameInitData();
    EXPECT_EQ(VarGet(VAR_FERNHOLLOW_STATE), 0);
    EXPECT(!FlagGet(FLAG_ITEM_HUSHWOOD_LEAF_STONE));

    ScriptGiveMon(SPECIES_TURTWIG, 15, ITEM_NONE);
    personality = GetMonData(mon, MON_DATA_PERSONALITY);
    VarSet(VAR_FERNHOLLOW_STATE, 2);
    FlagSet(FLAG_ITEM_HUSHWOOD_LEAF_STONE);
    FlagSet(FLAG_SINNOH_BADGE02_GET);
    SetWarpDestination(MAP_GROUP(MAP_FERNHOLLOW), MAP_NUM(MAP_FERNHOLLOW), WARP_ID_NONE, 6, 11);
    WarpIntoMap();
    SetLastHealLocationWarp(HEAL_LOCATION_FERNHOLLOW);

    for (u32 i = 0; i < 2; i++)
    {
        SavePlayerParty();
        HandleSavingData(SAVE_NORMAL);
        memset(gSaveBlock1Ptr, 0, sizeof(*gSaveBlock1Ptr));
        ZeroPlayerPartyMons();
        EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
        LoadPlayerParty();

        EXPECT_EQ(gSaveBlock1Ptr->location.mapGroup, MAP_GROUP(MAP_FERNHOLLOW));
        EXPECT_EQ(gSaveBlock1Ptr->location.mapNum, MAP_NUM(MAP_FERNHOLLOW));
        EXPECT_EQ(gSaveBlock1Ptr->location.x, 6);
        EXPECT_EQ(gSaveBlock1Ptr->location.y, 11);
        EXPECT_EQ(GetHealLocationIndexByWarpData(&gSaveBlock1Ptr->lastHealLocation), HEAL_LOCATION_FERNHOLLOW);
        EXPECT_EQ(GetMonData(mon, MON_DATA_SPECIES), SPECIES_TURTWIG);
        EXPECT_EQ(GetMonData(mon, MON_DATA_PERSONALITY), personality);
        EXPECT_EQ(VarGet(VAR_FERNHOLLOW_STATE), 2);
        EXPECT(FlagGet(FLAG_ITEM_HUSHWOOD_LEAF_STONE));
        EXPECT(FlagGet(FLAG_SINNOH_BADGE02_GET));
        EXPECT(!FlagGet(FLAG_RECEIVED_TM62_FERNHOLLOW));
    }

    ZeroPlayerPartyMons();
    *gSaveBlock1Ptr = *backup;
    Free(backup);
}

#endif // IS_DPPT
