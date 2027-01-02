#include "global.h"
#include "data.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "field_move.h"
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
#include "constants/battle.h"
#include "constants/battle_ai.h"
#include "constants/field_move.h"
#include "constants/heal_locations.h"
#include "constants/map_groups.h"
#include "constants/opponents.h"
#include "test/test.h"

TEST("Surf needs the fourth Badge in Sinnoh and the fifth in the other games")
{
    u32 badge = IS_DPPT ? 4 : 5;

    for (u32 i = 0; i < NUM_BADGES; i++)
        FlagClear(gBadgeFlags[i]);
    EXPECT(!IsFieldMoveUnlocked(FIELD_MOVE_SURF));
    for (u32 i = 0; i < NUM_BADGES; i++)
    {
        FlagSet(gBadgeFlags[i]);
        EXPECT_EQ(IsFieldMoveUnlocked(FIELD_MOVE_SURF), i + 1 == badge);
        FlagClear(gBadgeFlags[i]);
    }
}

// Run the rest with BUILD=platinum. The other games have none of these maps.
#if IS_DPPT

static const u16 sMaps[] =
{
    MAP_SALTMERE_PATH,
    MAP_TIDEBELL_CAVE,
    MAP_TIDEBELL_CAVE_BELL_CHAMBER,
    MAP_SALTMERE,
    MAP_SALTMERE_POKEMON_CENTER_1F,
    MAP_SALTMERE_MART,
    MAP_SALTMERE_HOUSE1,
    MAP_SALTMERE_HOUSE2,
    MAP_SALTMERE_BELL_KEEPERS_HOUSE,
    MAP_SALTMERE_GYM,
};

static const struct MapHeader *Map(u32 map)
{
    return Overworld_GetMapHeaderByGroupAndId(MAP_GROUP(map), MAP_NUM(map));
}

static u32 Block(const struct MapHeader *map, s32 x, s32 y)
{
    return map->mapLayout->map[y * map->mapLayout->width + x];
}

static bool32 IsInside(const struct MapHeader *map, s32 x, s32 y)
{
    return x >= 0 && y >= 0 && x < map->mapLayout->width && y < map->mapLayout->height;
}

static bool32 IsOpen(const struct MapHeader *map, s32 x, s32 y)
{
    return IsInside(map, x, y) && UNPACK_COLLISION(Block(map, x, y)) == 0;
}

static bool32 IsDoorOrOpen(const struct MapHeader *map, const struct WarpEvent *warp)
{
    return IsOpen(map, warp->x, warp->y) || IsOpen(map, warp->x, warp->y + 1);
}

// Marks every tile that the player can walk to from x, y.
static void Flood(const struct MapHeader *map, bool8 *reached, s32 x, s32 y)
{
    s32 width = map->mapLayout->width, height = map->mapLayout->height;
    bool32 changed;

    reached[y * width + x] = TRUE;
    do
    {
        changed = FALSE;
        for (s32 i = 0; i < width * height; i++)
        {
            static const s8 sSteps[][2] = {{0, 1}, {0, -1}, {1, 0}, {-1, 0}};

            if (!reached[i])
                continue;
            for (u32 j = 0; j < ARRAY_COUNT(sSteps); j++)
            {
                s32 nx = i % width + sSteps[j][0], ny = i / width + sSteps[j][1];
                u32 from, to;

                if (!IsOpen(map, nx, ny) || reached[ny * width + nx])
                    continue;
                from = UNPACK_ELEVATION(Block(map, i % width, i / width));
                to = UNPACK_ELEVATION(Block(map, nx, ny));
                if (from != to && from != 0 && to != 0)
                    continue;
                reached[ny * width + nx] = changed = TRUE;
            }
        }
    } while (changed);
}

TEST("Every door of Saltmere, its path and its cave leads back")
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
            EXPECT_EQ(back->warpId, j);
            EXPECT(IsDoorOrOpen(map, warp));
        }
    }
}

static const struct MapConnection *OnlyWay(u32 map, u32 direction)
{
    const struct MapConnections *ways = Map(map)->connections;

    return ways != NULL && ways->count == 1 && ways->connections[0].direction == direction ? &ways->connections[0] : NULL;
}

TEST("The road joins Larkspire and Saltmere Path in both directions, on every open tile")
{
    const struct MapHeader *town = Map(MAP_LARKSPIRE), *path = Map(MAP_SALTMERE_PATH);
    const struct MapConnection *south = OnlyWay(MAP_LARKSPIRE, CONNECTION_SOUTH), *north = OnlyWay(MAP_SALTMERE_PATH, CONNECTION_NORTH);
    s32 last = town->mapLayout->height - 1;
    u32 open = 0;

    EXPECT(south != NULL && north != NULL);
    EXPECT_EQ(Overworld_GetMapHeaderByGroupAndId(south->mapGroup, south->mapNum), path);
    EXPECT_EQ(Overworld_GetMapHeaderByGroupAndId(north->mapGroup, north->mapNum), town);
    EXPECT_EQ(south->offset, -north->offset);
    for (s32 x = 0; x < town->mapLayout->width; x++)
    {
        bool32 isSea = IsInside(path, x - south->offset, 0) && UNPACK_ELEVATION(Block(path, x - south->offset, 0)) == 1;

        // Larkspire has rocks where the sea meets the border.
        EXPECT_EQ(IsOpen(town, x, last), IsOpen(path, x - south->offset, 0) && !isSea);
        if (!IsOpen(town, x, last))
            continue;
        EXPECT_EQ(UNPACK_ELEVATION(Block(town, x, last)), UNPACK_ELEVATION(Block(path, x - south->offset, 0)));
        open++;
    }
    EXPECT_EQ(open, 8);
}

extern const u8 Larkspire_OnTransition[];

TEST("The stairs from Larkspire to Saltmere Path open with the Updraft Badge")
{
    const struct MapHeader *town = Map(MAP_LARKSPIRE);
    u32 open = 0, guarded = 0;
    bool32 badge;

    PARAMETRIZE { badge = FALSE; }
    PARAMETRIZE { badge = TRUE; }

    FlagClear(FLAG_TEMP_11);
    FlagClear(FLAG_SINNOH_BADGE03_GET);
    if (badge)
        FlagSet(FLAG_SINNOH_BADGE03_GET);
    RunScriptImmediately(Larkspire_OnTransition);
    // The stairs are the only way down, and both people stand on their upper end.
    for (s32 x = 0; x < town->mapLayout->width; x++)
    {
        if (!IsOpen(town, x, 34))
            continue;
        open++;
        for (u32 i = 0; i < town->events->objectEventCount; i++)
        {
            const struct ObjectEventTemplate *person = &town->events->objectEvents[i];

            guarded += person->x == x && person->y == 33 && !FlagGet(person->flagId);
        }
    }
    EXPECT_EQ(open, 2);
    EXPECT_EQ(guarded, badge ? 0 : 2);
    FlagClear(FLAG_TEMP_11);
    FlagClear(FLAG_SINNOH_BADGE03_GET);
}

// The engine draws a neighbor with the second tileset of the current map. Larkspire's has the same trees as Mossdeep's.
TEST("Larkspire and Saltmere Path show each other only tiles that look the same in both")
{
    const struct MapLayout *town = Map(MAP_LARKSPIRE)->mapLayout, *path = Map(MAP_SALTMERE_PATH)->mapLayout;

    EXPECT_EQ(town->primaryTileset, path->primaryTileset);
    EXPECT_EQ(town->secondaryTileset->palettes, path->secondaryTileset->palettes);
    for (s32 y = 0; y < MAP_OFFSET + 1; y++)
    {
        for (s32 x = 0; x < path->width; x++)
            EXPECT_LT(UNPACK_METATILE(path->map[y * path->width + x]), NUM_METATILES_IN_PRIMARY);
        for (s32 x = 0; x < town->width; x++)
        {
            s32 tile = UNPACK_METATILE(town->map[(town->height - 1 - y) * town->width + x]) - NUM_METATILES_IN_PRIMARY;

            for (s32 i = 0; tile >= 0 && i < NUM_TILES_PER_METATILE; i++)
                EXPECT_EQ(town->secondaryTileset->metatiles[tile * NUM_TILES_PER_METATILE + i], path->secondaryTileset->metatiles[tile * NUM_TILES_PER_METATILE + i]);
        }
    }
}

TEST("The way from Saltmere Path to Saltmere can be walked, and the way east stays closed")
{
    static const struct { u16 map; u8 warp; } sStarts[] = {{MAP_SALTMERE_PATH, 0}, {MAP_TIDEBELL_CAVE, 0}, {MAP_SALTMERE, 0}};

    for (u32 i = 0; i < ARRAY_COUNT(sStarts); i++)
    {
        const struct MapHeader *map = Map(sStarts[i].map);
        const struct WarpEvent *start = &map->events->warps[sStarts[i].warp];
        s32 width = map->mapLayout->width;
        bool8 *reached = AllocZeroed(width * map->mapLayout->height);

        if (sStarts[i].map != MAP_SALTMERE_PATH)
            EXPECT(map->connections == NULL || map->connections->count == 0);
        Flood(map, reached, start->x, start->y);
        for (u32 j = 0; j < map->events->warpCount; j++)
        {
            const struct WarpEvent *warp = &map->events->warps[j];

            EXPECT(reached[warp->y * width + warp->x] || reached[(warp->y + 1) * width + warp->x]);
        }
        for (u32 j = 0; j < map->events->objectEventCount; j++)
        {
            const struct ObjectEventTemplate *object = &map->events->objectEvents[j];

            EXPECT(reached[object->y * width + object->x]);
        }
        if (sStarts[i].map == MAP_SALTMERE_PATH)
            EXPECT(reached[15]); // The road north to Larkspire
        Free(reached);
    }
}

extern const u8 Saltmere_Gym_EventScript_TideStone[];

TEST("The tide stones open the way through Saltmere's Gym and never trap the player")
{
    const struct MapHeader *gym = Map(MAP_SALTMERE_GYM);
    const struct WarpEvent *start = &gym->events->warps[0];
    s32 width = gym->mapLayout->width, size = width * gym->mapLayout->height;
    s32 leader = 4 * width + 11; // In front of Halvard
    bool8 *open[2], *reached[2];
    bool32 changed;

    NewGameInitData();
    for (u32 tide = 0; tide < 2; tide++)
    {
        open[tide] = AllocZeroed(size);
        reached[tide] = AllocZeroed(size);
        VarSet(VAR_SALTMERE_GYM_TIDE, tide);
        SetWarpDestination(MAP_GROUP(MAP_SALTMERE_GYM), MAP_NUM(MAP_SALTMERE_GYM), 0, -1, -1);
        WarpIntoMap();
        InitMap(); // Runs the script that fills and drains the basins
        for (s32 i = 0; i < size; i++)
            open[tide][i] = MapGridGetCollisionAt(i % width + MAP_OFFSET, i / width + MAP_OFFSET) == 0;
        for (u32 i = 0; i < gym->events->objectEventCount; i++)
            open[tide][gym->events->objectEvents[i].y * width + gym->events->objectEvents[i].x] = FALSE;
    }

    // Walking and turning a stone can both be undone, so a tile that can be reached also leads back.
    reached[0][start->y * width + start->x] = TRUE;
    do
    {
        changed = FALSE;
        for (s32 i = width; i < size - width; i++)
        {
            for (u32 tide = 0; tide < 2; tide++)
            {
                const s32 sides[] = {i - 1, i + 1, i - width, i + width};

                if (!reached[tide][i])
                    continue;
                for (u32 j = 0; j < ARRAY_COUNT(sides); j++)
                {
                    if (open[tide][sides[j]] && !reached[tide][sides[j]])
                        reached[tide][sides[j]] = changed = TRUE;
                    for (u32 k = 0; k < gym->events->bgEventCount; k++)
                    {
                        const struct BgEvent *stone = &gym->events->bgEvents[k];

                        if (stone->bgUnion.script == Saltmere_Gym_EventScript_TideStone
                         && stone->y * width + stone->x == sides[j] && !reached[!tide][i])
                            reached[!tide][i] = changed = TRUE;
                    }
                }
            }
        }
    } while (changed);

    EXPECT(reached[0][leader]);
    // A stone stands on the shore, so nobody is stuck there after blacking out with the other tide.
    EXPECT(reached[1][start->y * width + start->x]);

    for (u32 tide = 0; tide < 2; tide++)
    {
        Free(open[tide]);
        Free(reached[tide]);
    }
}

TEST("Every person in Saltmere, its path and its cave has a sprite in this build")
{
    for (u32 i = 0; i < ARRAY_COUNT(sMaps); i++)
    {
        const struct MapHeader *map = Map(sMaps[i]);

        for (u32 j = 0; j < map->events->objectEventCount; j++)
            EXPECT(GetObjectEventGraphicsInfo(map->events->objectEvents[j].graphicsId) != NULL);
    }
}

TEST("Blacking out after healing in Saltmere leads to its Pokémon Center")
{
    const struct HealLocation *heal = GetHealLocation(HEAL_LOCATION_SALTMERE);

    EXPECT_EQ(heal->mapGroup, MAP_GROUP(MAP_SALTMERE));
    EXPECT_EQ(heal->mapNum, MAP_NUM(MAP_SALTMERE));
    EXPECT(IsOpen(Map(MAP_SALTMERE), heal->x, heal->y));
}

// Test builds replace gTrainers, so read the generated teams here.
static const struct Trainer sSinnohTrainers[DIFFICULTY_COUNT][TRAINERS_COUNT] =
{
#include "../src/data/trainers_sinnoh.h"
};

TEST("Halvard has the highest level in Saltmere, and every Trainer there has a team")
{
    for (u32 trainer = TRAINER_SINNOH_LASS_JUNIE; trainer <= TRAINER_SINNOH_LEADER_HALVARD; trainer++)
    {
        const struct Trainer *data = &sSinnohTrainers[DIFFICULTY_NORMAL][trainer];
        u32 top = 0;

        EXPECT_GT((u32)data->partySize, 0);
        for (u32 i = 0; i < data->partySize; i++)
            top = max(top, data->party[i].lvl);
        if (trainer == TRAINER_SINNOH_LEADER_HALVARD)
            EXPECT_EQ(top, 30);
        else
            EXPECT_LT(top, 30);
    }
}

TEST("A save in Saltmere keeps the place, the tide and the story")
{
    struct SaveBlock1 *backup;

    ASSUME(gFlashMemoryPresent);
    backup = Alloc(sizeof(*backup));
    *backup = *gSaveBlock1Ptr;
    Save_ResetSaveCounters();
    NewGameInitData();
    EXPECT(FlagGet(FLAG_HIDE_TIDEBELL_CAVE_HALVARD));
    EXPECT_EQ(VarGet(VAR_SALTMERE_STATE), 0);

    ScriptGiveMon(SPECIES_PIPLUP, 30, ITEM_NONE);
    VarSet(VAR_SALTMERE_STATE, 2);
    VarSet(VAR_SALTMERE_GYM_TIDE, 1);
    FlagSet(FLAG_SINNOH_BADGE04_GET);
    FlagSet(FLAG_HIDE_TIDEBELL_CAVE_HUSH);
    SetWarpDestination(MAP_GROUP(MAP_SALTMERE_GYM), MAP_NUM(MAP_SALTMERE_GYM), WARP_ID_NONE, 11, 4);
    WarpIntoMap();
    SetLastHealLocationWarp(HEAL_LOCATION_SALTMERE);

    SavePlayerParty();
    HandleSavingData(SAVE_NORMAL);
    memset(gSaveBlock1Ptr, 0, sizeof(*gSaveBlock1Ptr));
    ZeroPlayerPartyMons();
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
    LoadPlayerParty();

    EXPECT_EQ(gSaveBlock1Ptr->location.mapGroup, MAP_GROUP(MAP_SALTMERE_GYM));
    EXPECT_EQ(gSaveBlock1Ptr->location.mapNum, MAP_NUM(MAP_SALTMERE_GYM));
    EXPECT_EQ(GetHealLocationIndexByWarpData(&gSaveBlock1Ptr->lastHealLocation), HEAL_LOCATION_SALTMERE);
    EXPECT_EQ(CalculatePlayerPartyCount(), 1);
    EXPECT_EQ(VarGet(VAR_SALTMERE_STATE), 2);
    EXPECT_EQ(VarGet(VAR_SALTMERE_GYM_TIDE), 1);
    EXPECT(FlagGet(FLAG_SINNOH_BADGE04_GET));
    EXPECT(FlagGet(FLAG_HIDE_TIDEBELL_CAVE_HUSH));

    ZeroPlayerPartyMons();
    *gSaveBlock1Ptr = *backup;
    Free(backup);
}

#endif // IS_DPPT
