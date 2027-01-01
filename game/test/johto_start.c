#include "global.h"
#include "event_data.h"
#include "fieldmap.h"
#include "heal_location.h"
#include "load_save.h"
#include "malloc.h"
#include "new_game.h"
#include "overworld.h"
#include "pokemon.h"
#include "regions.h"
#include "save.h"
#include "script_pokemon_util.h"
#include "constants/heal_locations.h"
#include "constants/map_groups.h"
#include "test/test.h"

// Run with BUILD=heartgold. The other games have none of these maps.

static const struct MapHeader *MapIn(const struct MapHeader *map, u32 direction)
{
    for (u32 i = 0; map->connections != NULL && i < map->connections->count; i++)
    {
        const struct MapConnection *connection = &map->connections->connections[i];

        if (connection->direction == direction)
            return Overworld_GetMapHeaderByGroupAndId(connection->mapGroup, connection->mapNum);
    }
    return NULL;
}

static bool32 IsLocation(struct WarpData *warp, u32 map, s32 x, s32 y)
{
    return warp->mapGroup == MAP_GROUP(map) && warp->mapNum == MAP_NUM(map) && warp->x == x && warp->y == y;
}

TEST("A new Johto game starts in the bedroom in New Bark Town with no story behind it")
{
    ASSUME(IS_HGSS);
    NewGameInitData();

    EXPECT(IsLocation(&gSaveBlock1Ptr->location, MAP_NEW_BARK_TOWN_HOUSE1_2F, 5, 7));
    EXPECT_EQ(GetHealLocationIndexByWarpData(&gSaveBlock1Ptr->lastHealLocation), HEAL_LOCATION_NEW_BARK_TOWN);
    EXPECT(IsLastHealLocationPlayerHouse());
    EXPECT_EQ(VarGet(VAR_NEW_BARK_TOWN_STATE), 0);
    EXPECT_EQ(VarGet(VAR_NEW_BARK_TOWN_EXIT_STATE), 0);
    EXPECT_EQ(VarGet(VAR_ELMS_LAB_STATE), 0);
    EXPECT_EQ(VarGet(VAR_CHERRYGROVE_CITY_STATE), 0);
    EXPECT(!FlagGet(FLAG_SYS_POKEMON_GET));
    EXPECT(!FlagGet(FLAG_RECEIVED_POKEGEAR));
    EXPECT_EQ(CalculatePlayerPartyCount(), 0);
}

TEST("New Bark Town, Route 29 and Cherrygrove City join, and the later routes stay closed")
{
    const struct MapHeader *town, *route, *city;

    ASSUME(IS_HGSS);
    town = Overworld_GetMapHeaderByGroupAndId(MAP_GROUP(MAP_NEW_BARK_TOWN), MAP_NUM(MAP_NEW_BARK_TOWN));
    route = Overworld_GetMapHeaderByGroupAndId(MAP_GROUP(MAP_ROUTE29), MAP_NUM(MAP_ROUTE29));
    city = Overworld_GetMapHeaderByGroupAndId(MAP_GROUP(MAP_CHERRYGROVE_CITY), MAP_NUM(MAP_CHERRYGROVE_CITY));

    EXPECT_EQ(MapIn(town, CONNECTION_WEST), route);
    EXPECT_EQ(MapIn(route, CONNECTION_EAST), town);
    EXPECT_EQ(MapIn(route, CONNECTION_WEST), city);
    EXPECT_EQ(MapIn(city, CONNECTION_EAST), route);
    EXPECT_EQ(MapIn(town, CONNECTION_EAST), NULL);
    EXPECT_EQ(MapIn(city, CONNECTION_WEST), NULL);
    EXPECT_EQ(MapIn(city, CONNECTION_SOUTH), NULL);
    EXPECT_EQ(GetRegionForSectionId(town->regionMapSectionId), REGION_JOHTO);
    EXPECT_EQ(GetRegionForSectionId(route->regionMapSectionId), REGION_JOHTO);
    EXPECT_EQ(GetRegionForSectionId(city->regionMapSectionId), REGION_JOHTO);
}

TEST("A save in Cherrygrove City loads with the same place, party and progress")
{
    struct SaveBlock1 *backup;
    struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][0];
    u32 personality;

    ASSUME(IS_HGSS);
    ASSUME(gFlashMemoryPresent);
    backup = Alloc(sizeof(*backup));
    *backup = *gSaveBlock1Ptr;
    Save_ResetSaveCounters();
    NewGameInitData();

    ScriptGiveMon(SPECIES_CYNDAQUIL, 5, ITEM_NONE);
    personality = GetMonData(mon, MON_DATA_PERSONALITY);
    FlagSet(FLAG_SYS_POKEMON_GET);
    FlagSet(FLAG_RECEIVED_POKEGEAR);
    FlagSet(FLAG_RECEIVED_RUNNING_SHOES);
    VarSet(VAR_NEW_BARK_TOWN_STATE, 4);
    VarSet(VAR_NEW_BARK_TOWN_EXIT_STATE, 1);
    VarSet(VAR_ELMS_LAB_STATE, 3);
    VarSet(VAR_CHERRYGROVE_CITY_STATE, 1);
    SetWarpDestination(MAP_GROUP(MAP_CHERRYGROVE_CITY), MAP_NUM(MAP_CHERRYGROVE_CITY), WARP_ID_NONE, 52, 8);
    WarpIntoMap();
    SetLastHealLocationWarp(HEAL_LOCATION_CHERRYGROVE_CITY);

    for (u32 i = 0; i < 2; i++)
    {
        SavePlayerParty();
        HandleSavingData(SAVE_NORMAL);
        memset(gSaveBlock1Ptr, 0, sizeof(*gSaveBlock1Ptr));
        ZeroPlayerPartyMons();
        EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
        LoadPlayerParty();

        EXPECT(IsLocation(&gSaveBlock1Ptr->location, MAP_CHERRYGROVE_CITY, 52, 8));
        EXPECT_EQ(GetHealLocationIndexByWarpData(&gSaveBlock1Ptr->lastHealLocation), HEAL_LOCATION_CHERRYGROVE_CITY);
        EXPECT_EQ(CalculatePlayerPartyCount(), 1);
        EXPECT_EQ(GetMonData(mon, MON_DATA_SPECIES), SPECIES_CYNDAQUIL);
        EXPECT_EQ(GetMonData(mon, MON_DATA_LEVEL), 5);
        EXPECT_EQ(GetMonData(mon, MON_DATA_PERSONALITY), personality);
        EXPECT(FlagGet(FLAG_SYS_POKEMON_GET));
        EXPECT(FlagGet(FLAG_RECEIVED_POKEGEAR));
        EXPECT(FlagGet(FLAG_RECEIVED_RUNNING_SHOES));
        EXPECT_EQ(VarGet(VAR_NEW_BARK_TOWN_STATE), 4);
        EXPECT_EQ(VarGet(VAR_NEW_BARK_TOWN_EXIT_STATE), 1);
        EXPECT_EQ(VarGet(VAR_ELMS_LAB_STATE), 3);
        EXPECT_EQ(VarGet(VAR_CHERRYGROVE_CITY_STATE), 1);
    }

    ZeroPlayerPartyMons();
    *gSaveBlock1Ptr = *backup;
    Free(backup);
}
