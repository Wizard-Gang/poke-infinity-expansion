#include "global.h"
#include "battle.h"
#include "data.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "event_scripts.h"
#include "fieldmap.h"
#include "heal_location.h"
#include "load_save.h"
#include "malloc.h"
#include "metatile_behavior.h"
#include "new_game.h"
#include "overworld.h"
#include "pokemon.h"
#include "regions.h"
#include "save.h"
#include "script_pokemon_util.h"
#include "wild_encounter.h"
#include "constants/battle.h"
#include "constants/battle_ai.h"
#include "constants/event_objects.h"
#include "constants/heal_locations.h"
#include "constants/map_groups.h"
#include "constants/metatile_behaviors.h"
#include "constants/metatile_labels.h"
#include "constants/opponents.h"
#include "test/test.h"

// Run with BUILD=platinum. The other games have none of these maps.
#if IS_DPPT

static const u16 sMaps[] =
{
    MAP_WINDROW_PASS,
    MAP_WINDROW_TUNNEL,
    MAP_LARKSPIRE,
    MAP_LARKSPIRE_POKEMON_CENTER_1F,
    MAP_LARKSPIRE_MART,
    MAP_LARKSPIRE_HOUSE1,
    MAP_LARKSPIRE_HOUSE2,
    MAP_LARKSPIRE_GYM,
};

static const struct MapHeader *Map(u32 map)
{
    return Overworld_GetMapHeaderByGroupAndId(MAP_GROUP(map), MAP_NUM(map));
}

// The tiles of the loaded map, without the border around it.
static u32 Collision(s32 x, s32 y)
{
    if (x < 0 || y < 0 || x >= gMapHeader.mapLayout->width || y >= gMapHeader.mapLayout->height)
        return 1;
    return MapGridGetCollisionAt(x + MAP_OFFSET, y + MAP_OFFSET);
}

static u32 Behavior(s32 x, s32 y)
{
    return MapGridGetMetatileBehaviorAt(x + MAP_OFFSET, y + MAP_OFFSET);
}

static const s8 sSteps[][2] = {{0, 1}, {0, -1}, {1, 0}, {-1, 0}};

// Somebody who stands there from the start, by the flags as they are now.
static bool32 IsTaken(s32 x, s32 y)
{
    for (u32 i = 0; i < gMapHeader.events->objectEventCount; i++)
    {
        const struct ObjectEventTemplate *object = &gMapHeader.events->objectEvents[i];

        if (object->x == x && object->y == y && !FlagGet(object->flagId))
            return TRUE;
    }
    return FALSE;
}

// Where one step leads, by walls, heights, ledges, people and arrows that carry the player. -1 is nowhere.
static s32 Step(s32 from, u32 dir)
{
    s32 width = gMapHeader.mapLayout->width;
    s32 x = from % width, y = from / width;
    u32 behavior = Behavior(x, y), elevation = MapGridGetElevationAt(x + MAP_OFFSET, y + MAP_OFFSET), next;
    static const u8 sArrows[] = {MB_WALK_SOUTH, MB_WALK_NORTH, MB_WALK_EAST, MB_WALK_WEST};
    static const u8 sLedges[] = {MB_JUMP_SOUTH, MB_JUMP_NORTH, MB_JUMP_EAST, MB_JUMP_WEST};

    for (u32 i = 0; i < ARRAY_COUNT(sArrows); i++)
    {
        if (behavior == sArrows[i] && dir != i)
            return -1;
    }
    x += sSteps[dir][0];
    y += sSteps[dir][1];
    if (x < 0 || y < 0 || x >= width || y >= gMapHeader.mapLayout->height)
        return -1;
    behavior = Behavior(x, y);
    for (u32 i = 0; i < ARRAY_COUNT(sLedges); i++)
    {
        if (behavior != sLedges[i])
            continue;
        x += sSteps[dir][0];
        y += sSteps[dir][1];
        return (dir != i || Collision(x, y) || IsTaken(x, y)) ? -1 : y * width + x;
    }
    next = MapGridGetElevationAt(x + MAP_OFFSET, y + MAP_OFFSET);
    if (Collision(x, y) || IsTaken(x, y) || (elevation != 0 && next != 0 && elevation != next))
        return -1;
    return y * width + x;
}

// Marks every tile that the player can walk to, or with `back` every tile from which they can walk there.
static void Walk(bool8 *reached, bool32 back)
{
    s32 size = gMapHeader.mapLayout->width * gMapHeader.mapLayout->height;
    bool32 changed;

    do
    {
        changed = FALSE;
        for (s32 i = 0; i < size; i++)
        {
            if (Collision(i % gMapHeader.mapLayout->width, i / gMapHeader.mapLayout->width) || reached[i] == back)
                continue;
            for (u32 dir = 0; dir < ARRAY_COUNT(sSteps); dir++)
            {
                s32 next = Step(i, dir);

                if (next < 0)
                    continue;
                if (!back && !reached[next])
                    reached[next] = changed = TRUE;
                else if (back && reached[next])
                    reached[i] = changed = TRUE;
            }
        }
    } while (changed);
}

static void LoadMap(u32 map)
{
    SetWarpDestination(MAP_GROUP(map), MAP_NUM(map), WARP_ID_NONE, 0, 0);
    WarpIntoMap();
    gMapHeader = *Map(map);
    InitMap();
}

static u32 MetatileIn(u32 x, u32 y)
{
    return MapGridGetMetatileIdAt(x + MAP_OFFSET, y + MAP_OFFSET);
}

TEST("Every door from Windrow Pass to Larkspire leads back")
{
    for (u32 i = 0; i < ARRAY_COUNT(sMaps); i++)
    {
        const struct MapHeader *map = Map(sMaps[i]);

        EXPECT_EQ(GetRegionForSectionId(map->regionMapSectionId), REGION_SINNOH);
        for (u32 j = 0; j < map->events->warpCount; j++)
        {
            const struct WarpEvent *warp = &map->events->warps[j];
            const struct MapHeader *dest = Overworld_GetMapHeaderByGroupAndId(warp->mapGroup, warp->mapNum);
            const struct WarpEvent *other = &dest->events->warps[warp->warpId];

            EXPECT_LT(warp->warpId, dest->events->warpCount);
            EXPECT_EQ(Overworld_GetMapHeaderByGroupAndId(other->mapGroup, other->mapNum), map);
        }
    }
}

TEST("This build has the sprite of everybody from Windrow Pass to Larkspire")
{
    for (u32 i = 0; i < ARRAY_COUNT(sMaps); i++)
    {
        const struct MapEvents *events = Map(sMaps[i])->events;

        for (u32 j = 0; j < events->objectEventCount; j++)
            EXPECT(GetObjectEventGraphicsInfo(events->objectEvents[j].graphicsId) != NULL);
    }
}

static u32 Tile(const struct MapLayout *layout, s32 x, s32 y)
{
    return layout->map[y * layout->width + x];
}

static const struct MapConnection *Way(u32 map, u32 direction)
{
    const struct MapConnections *ways = Map(map)->connections;

    for (u32 i = 0; ways != NULL && i < ways->count; i++)
    {
        if (ways->connections[i].direction == direction)
            return &ways->connections[i];
    }
    return NULL;
}

TEST("The road joins Fernhollow and Windrow Pass in both directions, on every open tile")
{
    const struct MapConnection *east = Way(MAP_FERNHOLLOW, CONNECTION_EAST), *west = Way(MAP_WINDROW_PASS, CONNECTION_WEST);
    const struct MapLayout *town = Map(MAP_FERNHOLLOW)->mapLayout, *pass = Map(MAP_WINDROW_PASS)->mapLayout;
    u32 open = 0;

    EXPECT(east != NULL && west != NULL);
    EXPECT_EQ(Overworld_GetMapHeaderByGroupAndId(east->mapGroup, east->mapNum), Map(MAP_WINDROW_PASS));
    EXPECT_EQ(Overworld_GetMapHeaderByGroupAndId(west->mapGroup, west->mapNum), Map(MAP_FERNHOLLOW));
    EXPECT_EQ(east->offset, -west->offset);
    for (s32 y = 0; y < pass->height; y++)
    {
        s32 townY = y - west->offset;
        bool32 passOpen = UNPACK_COLLISION(Tile(pass, 0, y)) == 0;
        bool32 townOpen = townY >= 0 && townY < town->height && UNPACK_COLLISION(Tile(town, town->width - 1, townY)) == 0;

        EXPECT_EQ(passOpen, townOpen);
        if (passOpen)
        {
            EXPECT_EQ(UNPACK_ELEVATION(Tile(pass, 0, y)), UNPACK_ELEVATION(Tile(town, town->width - 1, townY)));
            open++;
        }
    }
    EXPECT_EQ(open, 4);
}

// The engine draws a neighbor with the second tileset of the current map.
TEST("Fernhollow and Windrow Pass show each other only tiles that both have")
{
    const struct MapLayout *town = Map(MAP_FERNHOLLOW)->mapLayout, *pass = Map(MAP_WINDROW_PASS)->mapLayout;

    EXPECT_EQ(town->primaryTileset, pass->primaryTileset);
    for (s32 x = 0; x < MAP_OFFSET; x++)
    {
        for (s32 y = 0; y < town->height; y++)
            EXPECT_LT(UNPACK_METATILE(Tile(town, town->width - 1 - x, y)), NUM_METATILES_IN_PRIMARY);
    }
    for (s32 x = 0; x < MAP_OFFSET + 1; x++)
    {
        for (s32 y = 0; y < pass->height; y++)
            EXPECT_LT(UNPACK_METATILE(Tile(pass, x, y)), NUM_METATILES_IN_PRIMARY);
    }
}

// test/sinnoh_saltmere.c checks the road from Larkspire to Saltmere Path.
TEST("From Windrow Pass to Larkspire, only the way south of Larkspire leads on")
{
    for (u32 i = 1; i < ARRAY_COUNT(sMaps); i++)
    {
        const struct MapHeader *map = Map(sMaps[i]);

        if (sMaps[i] == MAP_LARKSPIRE)
        {
            EXPECT_EQ(map->connections->count, 1);
            EXPECT(Way(MAP_LARKSPIRE, CONNECTION_SOUTH) != NULL);
        }
        else
        {
            EXPECT(map->connections == NULL || map->connections->count == 0);
        }
    }
}

TEST("No place from Windrow Pass to Larkspire traps the player, and every door, person and item is in reach")
{
    u32 map = 0, state = 0;
    bool8 *reached, *back;
    s32 width, size, start;

    PARAMETRIZE { map = MAP_WINDROW_PASS; }
    PARAMETRIZE { map = MAP_WINDROW_TUNNEL; }
    PARAMETRIZE { map = MAP_LARKSPIRE; }
    PARAMETRIZE { map = MAP_LARKSPIRE; state = 2; }

    NewGameInitData();
    VarSet(VAR_LARKSPIRE_STATE, state);
    if (state == 2)
    {
        FlagSet(FLAG_HIDE_LARKSPIRE_ANSEL);
        FlagClear(FLAG_HIDE_LARKSPIRE_FLOCK);
    }
    LoadMap(map);
    width = gMapHeader.mapLayout->width;
    size = width * gMapHeader.mapLayout->height;
    start = gMapHeader.events->warps[0].y * width + gMapHeader.events->warps[0].x;
    if (map != MAP_WINDROW_TUNNEL)
        start += width; // In front of the tunnel
    reached = AllocZeroed(size);
    back = AllocZeroed(size);
    reached[start] = back[start] = TRUE;
    Walk(reached, FALSE);
    Walk(back, TRUE);
    for (s32 i = 0; i < size; i++)
        EXPECT(!reached[i] || back[i]);
    if (map == MAP_WINDROW_PASS) // The way to Fernhollow
        EXPECT(reached[26 * width]);
    for (u32 i = 0; i < gMapHeader.events->warpCount; i++)
    {
        const struct WarpEvent *warp = &gMapHeader.events->warps[i];
        bool32 isGym = warp->mapGroup == MAP_GROUP(MAP_LARKSPIRE_GYM) && warp->mapNum == MAP_NUM(MAP_LARKSPIRE_GYM);

        // Doors are entered from below, the ways out of the tunnel are in its last row. The guide stands at the Gym.
        if (map == MAP_WINDROW_TUNNEL)
            EXPECT(reached[warp->y * width + warp->x]);
        else
            EXPECT_EQ(reached[(warp->y + 1) * width + warp->x], !isGym || state == 2);
    }
    for (u32 i = 0; i < gMapHeader.events->objectEventCount; i++)
    {
        const struct ObjectEventTemplate *object = &gMapHeader.events->objectEvents[i];
        u32 sides = 0;

        EXPECT_EQ(Collision(object->x, object->y), 0);
        for (u32 dir = 0; dir < ARRAY_COUNT(sSteps); dir++)
            sides += reached[(object->y + sSteps[dir][1]) * width + object->x + sSteps[dir][0]];
        EXPECT_GT(sides, 0);
    }
    Free(reached);
    Free(back);
}

TEST("The clapper hangs in Larkspire's bell only after the player brought it back")
{
    NewGameInitData();
    EXPECT(FlagGet(FLAG_HIDE_LARKSPIRE_FLOCK));
    LoadMap(MAP_LARKSPIRE);
    EXPECT_NE(MetatileIn(22, 6), METATILE_SinnohLarkspire_ClapperLeft);
    VarSet(VAR_LARKSPIRE_STATE, 1);
    LoadMap(MAP_LARKSPIRE);
    EXPECT_NE(MetatileIn(22, 6), METATILE_SinnohLarkspire_ClapperLeft);
    VarSet(VAR_LARKSPIRE_STATE, 2);
    LoadMap(MAP_LARKSPIRE);
    EXPECT_EQ(MetatileIn(22, 6), METATILE_SinnohLarkspire_ClapperLeft);
    EXPECT_EQ(MetatileIn(23, 6), METATILE_SinnohLarkspire_ClapperRight);
}

// The four states of the wind are bits: 1 is the red wind turned, 2 the blue one.
TEST("The wind in Larkspire's Gym leads to Ansel only when it is turned the right way, and always back to the door")
{
    const s32 red = 14 * 21 + 2, blue = 14 * 21 + 18, door = 25 * 21 + 10, ansel = 5 * 21 + 16;
    s32 size;
    bool8 *reached[4], *back[4];
    bool32 changed;
    u32 before;

    NewGameInitData();
    LoadMap(MAP_LARKSPIRE_GYM);
    size = gMapHeader.mapLayout->width * gMapHeader.mapLayout->height;
    EXPECT_EQ(gMapHeader.mapLayout->width, 21);
    for (u32 i = 0; i < 4; i++)
    {
        reached[i] = AllocZeroed(size);
        back[i] = AllocZeroed(size);
        back[i][door] = TRUE;
    }
    reached[0][door] = TRUE;

    do
    {
        changed = FALSE;
        for (u32 i = 0; i < 4; i++)
        {
            VarSet(VAR_TEMP_1, i & 1);
            VarSet(VAR_TEMP_2, i >> 1);
            InitMap();
            before = 0;
            for (s32 j = 0; j < size; j++)
                before += reached[i][j] + back[i][j];
            Walk(reached[i], FALSE);
            Walk(back[i], TRUE);
            for (s32 j = 0; j < size; j++)
                before -= reached[i][j] + back[i][j];
            changed |= before != 0;
            // A step on a switch turns the wind. Who leaves it and comes back turns it again.
            if (reached[i][red] && !reached[i ^ 1][red])
                reached[i ^ 1][red] = changed = TRUE;
            if (reached[i][blue] && !reached[i ^ 2][blue])
                reached[i ^ 2][blue] = changed = TRUE;
        }
    } while (changed);

    EXPECT(!reached[0][ansel]);
    EXPECT(!reached[1][ansel]);
    EXPECT(reached[2][ansel]);
    EXPECT(!reached[3][ansel]);
    for (u32 i = 0; i < 4; i++)
    {
        for (s32 j = 0; j < size; j++)
            EXPECT(!reached[i][j] || back[i][j]);
        Free(reached[i]);
        Free(back[i]);
    }
}

TEST("With the Updraft Badge the wind in Larkspire's Gym blows toward Ansel from the start")
{
    NewGameInitData();
    LoadMap(MAP_LARKSPIRE_GYM);
    EXPECT_EQ(Behavior(3, 11), MB_WALK_SOUTH);
    FlagSet(FLAG_SINNOH_BADGE03_GET);
    LoadMap(MAP_LARKSPIRE_GYM);
    EXPECT_EQ(Behavior(3, 11), MB_WALK_NORTH);
    EXPECT_EQ(Behavior(10, 7), MB_WALK_EAST);
}

// Test builds replace gTrainers, so read the generated teams here.
static const struct Trainer sSinnohTrainers[DIFFICULTY_COUNT][TRAINERS_COUNT] =
{
#include "../src/data/trainers_sinnoh.h"
};

TEST("The trainers up to Larkspire have teams, and Ansel leads Flying types up to level 25")
{
    const struct Trainer *ansel = &sSinnohTrainers[DIFFICULTY_NORMAL][TRAINER_SINNOH_LEADER_ANSEL];
    u32 highest = 0;

    for (u32 i = TRAINER_SINNOH_HUSH_WINDROW_M; i < TRAINER_SINNOH_LEADER_ANSEL; i++)
    {
        const struct Trainer *trainer = &sSinnohTrainers[DIFFICULTY_NORMAL][i];

        EXPECT_GT((u32)trainer->partySize, 0);
        for (u32 j = 0; j < trainer->partySize; j++)
        {
            EXPECT_GE((u32)trainer->party[j].lvl, 17);
            EXPECT_LE((u32)trainer->party[j].lvl, 22);
        }
    }
    EXPECT_EQ((u32)ansel->partySize, 3);
    for (u32 i = 0; i < ansel->partySize; i++)
    {
        EXPECT(GetSpeciesType(ansel->party[i].species, 0) == TYPE_FLYING || GetSpeciesType(ansel->party[i].species, 1) == TYPE_FLYING);
        highest = max(highest, ansel->party[i].lvl);
    }
    EXPECT_EQ(highest, 25);
}

TEST("A save in Larkspire loads with the same place, respawn point and progress")
{
    struct SaveBlock1 *backup;

    ASSUME(gFlashMemoryPresent);
    backup = Alloc(sizeof(*backup));
    *backup = *gSaveBlock1Ptr;
    Save_ResetSaveCounters();
    NewGameInitData();
    ScriptGiveMon(SPECIES_STARAVIA, 20, ITEM_NONE);
    VarSet(VAR_LARKSPIRE_STATE, 1);
    FlagSet(FLAG_RECEIVED_LARKSPIRE_CLAPPER);
    FlagSet(FLAG_HIDE_WINDROW_TUNNEL_HUSH);
    SetWarpDestination(MAP_GROUP(MAP_LARKSPIRE), MAP_NUM(MAP_LARKSPIRE), WARP_ID_NONE, 18, 17);
    WarpIntoMap();
    SetLastHealLocationWarp(HEAL_LOCATION_LARKSPIRE);

    SavePlayerParty();
    HandleSavingData(SAVE_NORMAL);
    memset(gSaveBlock1Ptr, 0, sizeof(*gSaveBlock1Ptr));
    ZeroPlayerPartyMons();
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
    LoadPlayerParty();

    EXPECT_EQ(gSaveBlock1Ptr->location.mapGroup, MAP_GROUP(MAP_LARKSPIRE));
    EXPECT_EQ(gSaveBlock1Ptr->location.mapNum, MAP_NUM(MAP_LARKSPIRE));
    EXPECT_EQ(GetHealLocationIndexByWarpData(&gSaveBlock1Ptr->lastHealLocation), HEAL_LOCATION_LARKSPIRE);
    EXPECT_EQ(CalculatePlayerPartyCount(), 1);
    EXPECT_EQ(VarGet(VAR_LARKSPIRE_STATE), 1);
    EXPECT(FlagGet(FLAG_RECEIVED_LARKSPIRE_CLAPPER));
    EXPECT(FlagGet(FLAG_HIDE_WINDROW_TUNNEL_HUSH));
    EXPECT(FlagGet(FLAG_HIDE_LARKSPIRE_FLOCK));
    EXPECT(!FlagGet(FLAG_SINNOH_BADGE03_GET));

    ZeroPlayerPartyMons();
    *gSaveBlock1Ptr = *backup;
    Free(backup);
}

#endif // IS_DPPT
