#include "global.h"
#include "data.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "fieldmap.h"
#include "heal_location.h"
#include "load_save.h"
#include "malloc.h"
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
#include "constants/metatile_labels.h"
#include "constants/opponents.h"
#include "test/test.h"

// Run with BUILD=platinum. The other games have none of these maps.
#if IS_DPPT

extern const u8 Stillwater_OnTransition[];

static const u16 sMaps[] =
{
    MAP_GULLWATER,
    MAP_MISTFEN,
    MAP_MISTFEN_BELL_HOUSE_1F,
    MAP_MISTFEN_BELL_HOUSE_2F,
    MAP_STILLWATER,
    MAP_STILLWATER_POKEMON_CENTER_1F,
    MAP_STILLWATER_MART,
    MAP_STILLWATER_HOUSE1,
    MAP_STILLWATER_HOUSE2,
    MAP_STILLWATER_GYM,
};

static const struct MapHeader *Map(u32 map)
{
    return Overworld_GetMapHeaderByGroupAndId(MAP_GROUP(map), MAP_NUM(map));
}

static u32 Block(const struct MapHeader *map, s32 x, s32 y)
{
    return map->mapLayout->map[y * map->mapLayout->width + x];
}

static bool32 IsOpen(const struct MapHeader *map, s32 x, s32 y)
{
    return x >= 0 && y >= 0 && x < map->mapLayout->width && y < map->mapLayout->height && UNPACK_COLLISION(Block(map, x, y)) == 0;
}

static const struct MapConnection *Way(u32 map, u32 direction)
{
    const struct MapHeader *header = Map(map);

    for (s32 i = 0; header->connections != NULL && i < header->connections->count; i++)
    {
        if (header->connections->connections[i].direction == direction)
            return &header->connections->connections[i];
    }
    return NULL;
}

// Marks every tile that the player can walk or surf to from x, y. Tiles that are marked as shut stay closed.
static void Flood(const struct MapHeader *map, bool8 *reached, const bool8 *shut, s32 x, s32 y)
{
    static const s8 sSteps[][2] = {{0, 1}, {0, -1}, {1, 0}, {-1, 0}};
    s32 width = map->mapLayout->width, height = map->mapLayout->height;
    bool32 changed;

    reached[y * width + x] = TRUE;
    do
    {
        changed = FALSE;
        for (s32 i = 0; i < width * height; i++)
        {
            if (!reached[i])
                continue;
            for (u32 j = 0; j < ARRAY_COUNT(sSteps); j++)
            {
                s32 nx = i % width + sSteps[j][0], ny = i / width + sSteps[j][1];

                if (IsOpen(map, nx, ny) && !reached[ny * width + nx] && !(shut != NULL && shut[ny * width + nx]))
                    reached[ny * width + nx] = changed = TRUE;
            }
        }
    } while (changed);
}

static bool32 IsBeside(const bool8 *reached, s32 width, s32 height, s32 x, s32 y)
{
    return (x > 0 && reached[y * width + x - 1]) || (x < width - 1 && reached[y * width + x + 1])
        || (y > 0 && reached[(y - 1) * width + x]) || (y < height - 1 && reached[(y + 1) * width + x]);
}

TEST("Every door of Mistfen and Stillwater leads back")
{
    for (u32 i = 0; i < ARRAY_COUNT(sMaps); i++)
    {
        const struct MapHeader *map = Map(sMaps[i]);

        EXPECT_EQ(GetRegionForSectionId(map->regionMapSectionId), REGION_SINNOH);
        for (u32 j = 0; j < map->events->warpCount; j++)
        {
            const struct WarpEvent *warp = &map->events->warps[j];
            const struct MapHeader *dest = Overworld_GetMapHeaderByGroupAndId(warp->mapGroup, warp->mapNum);
            const struct WarpEvent *back;

            ASSUME(warp->warpId < dest->events->warpCount);
            back = &dest->events->warps[warp->warpId];
            EXPECT_EQ(Overworld_GetMapHeaderByGroupAndId(back->mapGroup, back->mapNum), map);
            EXPECT(IsOpen(map, warp->x, warp->y + 1) || IsOpen(map, warp->x, warp->y - 1));
        }
    }
}

TEST("Everyone from Gullwater to Stillwater has a sprite in this build and stands on open ground")
{
    for (u32 i = 0; i < ARRAY_COUNT(sMaps); i++)
    {
        const struct MapHeader *map = Map(sMaps[i]);

        for (u32 j = 0; j < map->events->objectEventCount; j++)
        {
            const struct ObjectEventTemplate *person = &map->events->objectEvents[j];

            EXPECT(GetObjectEventGraphicsInfo(person->graphicsId) != NULL);
            // A nurse and a clerk stand behind their counters.
            if (person->graphicsId != OBJ_EVENT_GFX_NURSE && person->graphicsId != OBJ_EVENT_GFX_MART_EMPLOYEE)
                EXPECT(IsOpen(map, person->x, person->y));
        }
    }
}

static void ExpectJoined(u32 west, u32 east)
{
    const struct MapHeader *westMap = Map(west), *eastMap = Map(east);
    const struct MapConnection *right = Way(west, CONNECTION_EAST), *left = Way(east, CONNECTION_WEST);
    s32 height = max(westMap->mapLayout->height, eastMap->mapLayout->height);
    u32 open = 0;

    ASSUME(right != NULL && left != NULL);
    EXPECT_EQ(Overworld_GetMapHeaderByGroupAndId(right->mapGroup, right->mapNum), eastMap);
    EXPECT_EQ(Overworld_GetMapHeaderByGroupAndId(left->mapGroup, left->mapNum), westMap);
    EXPECT_EQ(right->offset, 0);
    EXPECT_EQ(left->offset, 0);
    for (s32 y = 0; y < height; y++)
    {
        bool32 isOpen = IsOpen(westMap, westMap->mapLayout->width - 1, y);

        EXPECT_EQ(isOpen, IsOpen(eastMap, 0, y));
        open += isOpen;
    }
    EXPECT_GT(open, 0);
}

TEST("Gullwater, Mistfen and Stillwater join on every open tile, and the ways west and north stay closed")
{
    const struct MapLayout *sea = Map(MAP_GULLWATER)->mapLayout;
    const u16 *margin = sea->map + sea->width * sea->height + (sea->width + MAP_OFFSET_W) * MAP_OFFSET;

    EXPECT_EQ(Way(MAP_GULLWATER, CONNECTION_WEST), NULL);
    ExpectJoined(MAP_GULLWATER, MAP_MISTFEN);
    ExpectJoined(MAP_MISTFEN, MAP_STILLWATER);
    EXPECT_EQ(Way(MAP_STILLWATER, CONNECTION_NORTH), NULL);

    // The player crosses the edge on the margin, so its first tile has to be as open as the neighbor's.
    ASSUME(sea->hasMargin);
    for (s32 y = 0; y < sea->height; y++)
        EXPECT_EQ(UNPACK_COLLISION(margin[MAP_OFFSET_W * y + MAP_OFFSET]) == 0, IsOpen(Map(MAP_MISTFEN), 0, y));
}

TEST("In the fog the notched path leads through Mistfen, and a wrong turn leads back to its start")
{
    const struct MapHeader *map = Map(MAP_MISTFEN);
    s32 width = map->mapLayout->width, height = map->mapLayout->height;
    const struct WarpEvent *bellHouse = &map->events->warps[0];
    bool8 *fog = AllocZeroed(width * height), *reached = AllocZeroed(width * height), *clear = AllocZeroed(width * height);
    u32 hidden = 0;

    EXPECT_EQ(map->events->coordEventCount, 8);
    for (u32 i = 0; i < map->events->coordEventCount; i++)
    {
        const struct CoordEvent *turn = &map->events->coordEvents[i];

        // They work only until the bell rings.
        EXPECT_EQ(turn->trigger, VAR_STILLWATER_STATE);
        EXPECT_EQ(turn->index, 0);
        fog[turn->y * width + turn->x] = TRUE;
    }
    Flood(map, reached, fog, 0, 20);
    Flood(map, clear, NULL, 0, 20);
    EXPECT(reached[20 * width + 7]); // Where a wrong turn ends
    EXPECT(reached[20 * width + width - 1]); // The way to Stillwater
    EXPECT(reached[(bellHouse->y + 1) * width + bellHouse->x]);
    for (u32 i = 0; i < map->events->coordEventCount; i++)
    {
        const struct CoordEvent *turn = &map->events->coordEvents[i];

        EXPECT(clear[turn->y * width + turn->x]);
        EXPECT(IsBeside(reached, width, height, turn->x, turn->y) || fog[turn->y * width + turn->x + 1] || fog[turn->y * width + turn->x - 1]);
    }
    // Everyone can be met once the fog is gone, and some of them only then.
    for (u32 i = 0; i < map->events->objectEventCount; i++)
    {
        const struct ObjectEventTemplate *object = &map->events->objectEvents[i];

        EXPECT(clear[object->y * width + object->x]);
        hidden += !reached[object->y * width + object->x];
    }
    EXPECT_GT(hidden, 0);
    EXPECT_LT(hidden, map->events->objectEventCount);
    Free(fog);
    Free(reached);
    Free(clear);
}

TEST("The road north of Stillwater opens with the Wisp Badge")
{
    const struct MapHeader *town = Map(MAP_STILLWATER);
    s32 width = town->mapLayout->width, height = town->mapLayout->height;
    bool8 *reached, *shut;
    u32 open = 0;
    bool32 badge;

    PARAMETRIZE { badge = FALSE; }
    PARAMETRIZE { badge = TRUE; }

    reached = AllocZeroed(width * height);
    shut = AllocZeroed(width * height);
    NewGameInitData();
    VarSet(VAR_STILLWATER_STATE, badge ? 2 : 1);
    if (badge)
        FlagSet(FLAG_SINNOH_BADGE05_GET);
    SetWarpDestination(MAP_GROUP(MAP_STILLWATER), MAP_NUM(MAP_STILLWATER), 0, -1, -1);
    WarpIntoMap();
    LoadObjEventTemplatesFromHeader(); // The script moves the man in front of the Gym
    RunScriptImmediately(Stillwater_OnTransition);
    for (u32 i = 0; i < town->events->objectEventCount; i++)
    {
        const struct ObjectEventTemplate *person = &town->events->objectEvents[i];

        if (person->flagId == 0 || !FlagGet(person->flagId))
            shut[person->y * width + person->x] = TRUE;
    }
    Flood(town, reached, shut, 0, 20);
    for (s32 x = 0; x < width; x++)
        open += reached[x];
    EXPECT_EQ(open > 0, badge);
    EXPECT(reached[(town->events->warps[0].y + 1) * width + town->events->warps[0].x]);
    FlagClear(FLAG_TEMP_11);
    FlagClear(FLAG_SINNOH_BADGE05_GET);
    Free(reached);
    Free(shut);
}

static void EnterMap(u32 map)
{
    SetWarpDestination(MAP_GROUP(map), MAP_NUM(map), 0, -1, -1);
    WarpIntoMap();
    InitMap(); // Runs the script that changes the map
}

TEST("The stones in Stillwater's Gym open the way to Isolde only when all three bells ring")
{
    const struct MapHeader *gym = Map(MAP_STILLWATER_GYM);
    s32 width = gym->mapLayout->width, height = gym->mapLayout->height;
    bool8 *reached = AllocZeroed(width * height);

    NewGameInitData();
    EXPECT_EQ(VarGet(VAR_STILLWATER_GYM_BELLS), 0);
    for (u32 bells = 0; bells <= 3; bells++)
    {
        VarSet(VAR_STILLWATER_GYM_BELLS, bells);
        EnterMap(MAP_STILLWATER_GYM);
        for (s32 x = 10; x <= 12; x++)
            EXPECT_EQ(MapGridGetCollisionAt(x + MAP_OFFSET, 7 + MAP_OFFSET) == 0, bells == 3);
        EXPECT_EQ(MapGridGetMetatileIdAt(2 + MAP_OFFSET, 15 + MAP_OFFSET) == METATILE_SinnohStillwaterGym_BellRings, bells >= 1);
        EXPECT_EQ(MapGridGetMetatileIdAt(20 + MAP_OFFSET, 10 + MAP_OFFSET) == METATILE_SinnohStillwaterGym_BellRings, bells >= 2);
        EXPECT_EQ(MapGridGetMetatileIdAt(11 + MAP_OFFSET, 13 + MAP_OFFSET) == METATILE_SinnohStillwaterGym_BellRings, bells == 3);
    }

    // Every bell, stone and Trainer can be reached before the way is open.
    Flood(gym, reached, NULL, gym->events->warps[0].x, gym->events->warps[0].y);
    EXPECT(!reached[5 * width + 11]);
    for (u32 i = 0; i < gym->events->bgEventCount; i++)
        EXPECT(IsBeside(reached, width, height, gym->events->bgEvents[i].x, gym->events->bgEvents[i].y));
    Free(reached);
}

TEST("The Fog Bell has its clapper back once it rings")
{
    NewGameInitData();
    EXPECT(FlagGet(FLAG_HIDE_MISTFEN_BELL_HOUSE_ISOLDE));
    for (u32 state = 0; state <= 2; state++)
    {
        VarSet(VAR_STILLWATER_STATE, state);
        EnterMap(MAP_MISTFEN_BELL_HOUSE_2F);
        EXPECT_EQ(MapGridGetMetatileIdAt(6 + MAP_OFFSET, 3 + MAP_OFFSET) == METATILE_SinnohMistfenBellHouse_ClapperLeft, state > 0);
        EXPECT_EQ(MapGridGetMetatileIdAt(7 + MAP_OFFSET, 3 + MAP_OFFSET) == METATILE_SinnohMistfenBellHouse_ClapperRight, state > 0);
        EXPECT(MapGridGetCollisionAt(6 + MAP_OFFSET, 3 + MAP_OFFSET) != 0);
    }
}

TEST("Blacking out after healing in Stillwater leads to its Pokémon Center")
{
    const struct HealLocation *heal = GetHealLocation(HEAL_LOCATION_STILLWATER);

    EXPECT_EQ(heal->mapGroup, MAP_GROUP(MAP_STILLWATER));
    EXPECT_EQ(heal->mapNum, MAP_NUM(MAP_STILLWATER));
    EXPECT(IsOpen(Map(MAP_STILLWATER), heal->x, heal->y));
}

// Test builds replace gTrainers, so read the generated teams here.
static const struct Trainer sSinnohTrainers[DIFFICULTY_COUNT][TRAINERS_COUNT] =
{
#include "../src/data/trainers_sinnoh.h"
};

TEST("Isolde has the highest level from Gullwater to Stillwater, and every Trainer there has a team")
{
    for (u32 trainer = TRAINER_SINNOH_SWIMMER_NILS; trainer <= TRAINER_SINNOH_LEADER_ISOLDE; trainer++)
    {
        const struct Trainer *data = &sSinnohTrainers[DIFFICULTY_NORMAL][trainer];
        u32 top = 0;

        EXPECT_GT((u32)data->partySize, 0);
        for (u32 i = 0; i < data->partySize; i++)
            top = max(top, data->party[i].lvl);
        if (trainer == TRAINER_SINNOH_LEADER_ISOLDE)
            EXPECT_EQ(top, 36);
        else
            EXPECT_LT(top, 36);
    }
}

TEST("A save in Stillwater's Gym in the middle of the puzzle keeps the place, the bells and the story")
{
    struct SaveBlock1 *backup;

    ASSUME(gFlashMemoryPresent);
    backup = Alloc(sizeof(*backup));
    *backup = *gSaveBlock1Ptr;
    Save_ResetSaveCounters();
    NewGameInitData();
    EXPECT_EQ(VarGet(VAR_STILLWATER_STATE), 0);

    ScriptGiveMon(SPECIES_PIPLUP, 34, ITEM_NONE);
    VarSet(VAR_STILLWATER_STATE, 1);
    VarSet(VAR_STILLWATER_GYM_BELLS, 2);
    FlagSet(FLAG_HIDE_MISTFEN_BELL_HOUSE_HUSH);
    FlagSet(FLAG_RECEIVED_SALTMERE_CLAPPER);
    SetWarpDestination(MAP_GROUP(MAP_STILLWATER_GYM), MAP_NUM(MAP_STILLWATER_GYM), WARP_ID_NONE, 11, 15);
    WarpIntoMap();
    SetLastHealLocationWarp(HEAL_LOCATION_STILLWATER);

    SavePlayerParty();
    HandleSavingData(SAVE_NORMAL);
    memset(gSaveBlock1Ptr, 0, sizeof(*gSaveBlock1Ptr));
    ZeroPlayerPartyMons();
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
    LoadPlayerParty();

    EXPECT_EQ(gSaveBlock1Ptr->location.mapGroup, MAP_GROUP(MAP_STILLWATER_GYM));
    EXPECT_EQ(gSaveBlock1Ptr->location.mapNum, MAP_NUM(MAP_STILLWATER_GYM));
    EXPECT_EQ(GetHealLocationIndexByWarpData(&gSaveBlock1Ptr->lastHealLocation), HEAL_LOCATION_STILLWATER);
    EXPECT_EQ(CalculatePlayerPartyCount(), 1);
    EXPECT_EQ(VarGet(VAR_STILLWATER_STATE), 1);
    EXPECT_EQ(VarGet(VAR_STILLWATER_GYM_BELLS), 2);
    EXPECT(FlagGet(FLAG_HIDE_MISTFEN_BELL_HOUSE_HUSH));
    EXPECT(FlagGet(FLAG_RECEIVED_SALTMERE_CLAPPER));
    EXPECT(!FlagGet(FLAG_RETURNED_SALTMERE_CLAPPER));
    EXPECT(!FlagGet(FLAG_SINNOH_BADGE05_GET));

    ZeroPlayerPartyMons();
    *gSaveBlock1Ptr = *backup;
    Free(backup);
}

#endif // IS_DPPT
