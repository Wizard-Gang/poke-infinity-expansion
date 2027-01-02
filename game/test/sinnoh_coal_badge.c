#include "global.h"
#include "battle.h"
#include "battle_setup.h"
#include "data.h"
#include "event_data.h"
#include "fieldmap.h"
#include "heal_location.h"
#include "load_save.h"
#include "main.h"
#include "malloc.h"
#include "new_game.h"
#include "overworld.h"
#include "pokemon.h"
#include "regions.h"
#include "save.h"
#include "script_pokemon_util.h"
#include "starter_choose.h"
#include "string_util.h"
#include "task.h"
#include "constants/battle.h"
#include "constants/battle_ai.h"
#include "constants/heal_locations.h"
#include "constants/map_groups.h"
#include "constants/opponents.h"
#include "test/test.h"

// Run with BUILD=platinum. The other games have none of these maps.
#if IS_DPPT

static const u16 sMaps[] =
{
    MAP_ROUTE202,
    MAP_JUBILIFE_CITY,
    MAP_ROUTE203,
    MAP_OREBURGH_GATE_1F,
    MAP_OREBURGH_CITY,
    MAP_OREBURGH_MINE_B1F,
    MAP_OREBURGH_MINE_B2F,
    MAP_JUBILIFE_CITY_POKEMON_CENTER_1F,
    MAP_JUBILIFE_CITY_MART,
    MAP_JUBILIFE_CITY_HOUSE1,
    MAP_JUBILIFE_CITY_HOUSE2,
    MAP_JUBILIFE_CITY_HOUSE3,
    MAP_OREBURGH_CITY_POKEMON_CENTER_1F,
    MAP_OREBURGH_CITY_MART,
    MAP_OREBURGH_CITY_HOUSE1,
    MAP_OREBURGH_CITY_HOUSE2,
    MAP_OREBURGH_CITY_GYM,
    MAP_JUBILIFE_CITY_SCHOOL,
    MAP_OREBURGH_CITY_MUSEUM,
};

static const struct MapHeader *Map(u32 map)
{
    return Overworld_GetMapHeaderByGroupAndId(MAP_GROUP(map), MAP_NUM(map));
}

static const struct MapHeader *MapIn(u32 map, u32 direction)
{
    const struct MapHeader *header = Map(map);

    for (u32 i = 0; header->connections != NULL && i < header->connections->count; i++)
    {
        const struct MapConnection *connection = &header->connections->connections[i];

        if (connection->direction == direction)
            return Overworld_GetMapHeaderByGroupAndId(connection->mapGroup, connection->mapNum);
    }
    return NULL;
}

static bool32 IsWall(const struct MapHeader *map, s32 x, s32 y)
{
    const struct MapLayout *layout = map->mapLayout;

    if (x < 0 || y < 0 || x >= layout->width || y >= layout->height)
        return TRUE;
    return UNPACK_COLLISION(layout->map[y * layout->width + x]) != 0;
}

static bool32 IsLocation(struct WarpData *warp, u32 map, s32 x, s32 y)
{
    return warp->mapGroup == MAP_GROUP(map) && warp->mapNum == MAP_NUM(map) && warp->x == x && warp->y == y;
}

TEST("Every door from Route 202 to Oreburgh Mine leads back and can be walked through")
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
            EXPECT(!IsWall(map, warp->x, warp->y));
            EXPECT(!IsWall(map, warp->x, warp->y + 1) || !IsWall(map, warp->x, warp->y - 1)
                || !IsWall(map, warp->x + 1, warp->y) || !IsWall(map, warp->x - 1, warp->y));
        }
    }
}

TEST("The ways from Sandgem Town to Route 203 join in both directions")
{
    EXPECT_EQ(MapIn(MAP_SANDGEM_TOWN, CONNECTION_NORTH), Map(MAP_ROUTE202));
    EXPECT_EQ(MapIn(MAP_ROUTE202, CONNECTION_SOUTH), Map(MAP_SANDGEM_TOWN));
    EXPECT_EQ(MapIn(MAP_ROUTE202, CONNECTION_NORTH), Map(MAP_JUBILIFE_CITY));
    EXPECT_EQ(MapIn(MAP_JUBILIFE_CITY, CONNECTION_SOUTH), Map(MAP_ROUTE202));
    EXPECT_EQ(MapIn(MAP_JUBILIFE_CITY, CONNECTION_EAST), Map(MAP_ROUTE203));
    EXPECT_EQ(MapIn(MAP_ROUTE203, CONNECTION_WEST), Map(MAP_JUBILIFE_CITY));
}

TEST("The ways to Routes 204, 207, 218 and 219 stay closed")
{
    EXPECT_EQ(MapIn(MAP_JUBILIFE_CITY, CONNECTION_NORTH), NULL);
    EXPECT_EQ(MapIn(MAP_JUBILIFE_CITY, CONNECTION_WEST), NULL);
    EXPECT_EQ(MapIn(MAP_OREBURGH_CITY, CONNECTION_NORTH), NULL);
    EXPECT_EQ(MapIn(MAP_SANDGEM_TOWN, CONNECTION_SOUTH), NULL);
}

// Test builds replace gTrainers, so read the generated teams here.
static const struct Trainer sSinnohTrainers[DIFFICULTY_COUNT][TRAINERS_COUNT] =
{
#include "../src/data/trainers_sinnoh.h"
};

TEST("Barry's second team keeps the starter that his battle is named after")
{
    u32 trainer, species;

    PARAMETRIZE { trainer = TRAINER_SINNOH_RIVAL_2_TURTWIG; species = SPECIES_TURTWIG; }
    PARAMETRIZE { trainer = TRAINER_SINNOH_RIVAL_2_CHIMCHAR; species = SPECIES_CHIMCHAR; }
    PARAMETRIZE { trainer = TRAINER_SINNOH_RIVAL_2_PIPLUP; species = SPECIES_PIPLUP; }

    EXPECT_EQ((u32)sSinnohTrainers[DIFFICULTY_NORMAL][trainer].partySize, 2);
    EXPECT_EQ((u32)sSinnohTrainers[DIFFICULTY_NORMAL][trainer].party[1].species, species);
}

TEST("A lost battle on Route 203 or in the Oreburgh Gym wakes the player at the last Center and can be tried again")
{
    struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][0];
    u32 trainer, hp = 0;
    TrainerBattleParameter backup = gTrainerBattleParameter;
    u32 battleTypeFlags = gBattleTypeFlags;
    MainCallback savedCallback = gMain.savedCallback, callback2 = gMain.callback2;

    PARAMETRIZE { trainer = TRAINER_SINNOH_RIVAL_2_CHIMCHAR; }
    PARAMETRIZE { trainer = TRAINER_SINNOH_GYM_LEADER_MARL; }

    ZeroPlayerPartyMons();
    ScriptGiveMon(SPECIES_TURTWIG, 9, ITEM_NONE);
    ClearTrainerFlag(trainer);
    memset(&gTrainerBattleParameter, 0, sizeof(gTrainerBattleParameter));
    TRAINER_BATTLE_PARAM.opponentA = trainer;

    BattleSetup_StartTrainerBattle();
    ResetTasks();
    SetMonData(mon, MON_DATA_HP, &hp);
    gBattleOutcome = B_OUTCOME_LOST;
    gMain.savedCallback();
    EXPECT_EQ(gMain.callback2, CB2_WhiteOut);
    EXPECT(!HasTrainerBeenFought(trainer));

    ZeroPlayerPartyMons();
    gTrainerBattleParameter = backup;
    gBattleTypeFlags = battleTypeFlags;
    gBattleOutcome = 0;
    gMain.savedCallback = savedCallback;
    SetMainCallback2(callback2);
}

TEST("A save in Oreburgh City keeps the place, the party, the Coal Badge and the story")
{
    struct SaveBlock1 *backup;
    struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][0];
    u32 personality;

    ASSUME(gFlashMemoryPresent);
    backup = Alloc(sizeof(*backup));
    *backup = *gSaveBlock1Ptr;
    Save_ResetSaveCounters();
    NewGameInitData();
    EXPECT(!FlagGet(FLAG_BADGE01_GET));
    EXPECT_EQ(VarGet(VAR_ROUTE203_STATE), 0);

    ScriptGiveMon(SPECIES_PIPLUP, 14, ITEM_NONE);
    personality = GetMonData(mon, MON_DATA_PERSONALITY);
    FlagSet(FLAG_BADGE01_GET);
    FlagSet(FLAG_HIDE_ROUTE_203_RIVAL);
    FlagSet(FLAG_RECEIVED_HM_ROCK_SMASH_SINNOH);
    FlagSet(FLAG_RECEIVED_OREBURGH_GYM_TM);
    SetTrainerFlag(TRAINER_SINNOH_GYM_LEADER_MARL);
    VarSet(VAR_ROUTE203_STATE, 1);
    SetWarpDestination(MAP_GROUP(MAP_OREBURGH_CITY), MAP_NUM(MAP_OREBURGH_CITY), WARP_ID_NONE, 9, 13);
    WarpIntoMap();
    SetLastHealLocationWarp(HEAL_LOCATION_OREBURGH_CITY);

    SavePlayerParty();
    HandleSavingData(SAVE_NORMAL);
    memset(gSaveBlock1Ptr, 0, sizeof(*gSaveBlock1Ptr));
    ZeroPlayerPartyMons();
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
    LoadPlayerParty();

    EXPECT(IsLocation(&gSaveBlock1Ptr->location, MAP_OREBURGH_CITY, 9, 13));
    EXPECT_EQ(GetHealLocationIndexByWarpData(&gSaveBlock1Ptr->lastHealLocation), HEAL_LOCATION_OREBURGH_CITY);
    EXPECT_EQ(GetMonData(mon, MON_DATA_PERSONALITY), personality);
    EXPECT(FlagGet(FLAG_BADGE01_GET));
    EXPECT(FlagGet(FLAG_HIDE_ROUTE_203_RIVAL));
    EXPECT(FlagGet(FLAG_RECEIVED_HM_ROCK_SMASH_SINNOH));
    EXPECT(FlagGet(FLAG_RECEIVED_OREBURGH_GYM_TM));
    EXPECT(HasTrainerBeenFought(TRAINER_SINNOH_GYM_LEADER_MARL));
    EXPECT_EQ(VarGet(VAR_ROUTE203_STATE), 1);

    ZeroPlayerPartyMons();
    *gSaveBlock1Ptr = *backup;
    Free(backup);
}

#endif // IS_DPPT
