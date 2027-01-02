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
    MAP_FERNWAY,
    MAP_LARKMOOR,
    MAP_DROVER_ROAD,
    MAP_LANTERN_PASS_1F,
    MAP_SLATEHAVEN,
    MAP_SLATE_QUARRY_B1F,
    MAP_SLATE_QUARRY_B2F,
    MAP_LARKMOOR_POKEMON_CENTER_1F,
    MAP_LARKMOOR_MART,
    MAP_LARKMOOR_HOUSE1,
    MAP_LARKMOOR_HOUSE2,
    MAP_LARKMOOR_HOUSE3,
    MAP_SLATEHAVEN_POKEMON_CENTER_1F,
    MAP_SLATEHAVEN_MART,
    MAP_SLATEHAVEN_HOUSE1,
    MAP_SLATEHAVEN_HOUSE2,
    MAP_SLATEHAVEN_GYM,
    MAP_LARKMOOR_SCHOOL,
    MAP_SLATEHAVEN_MUSEUM,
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

TEST("Every door from Fernway to Slate Quarry leads back and can be walked through")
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

TEST("The ways from Copperwick to Drover Road join in both directions")
{
    EXPECT_EQ(MapIn(MAP_COPPERWICK, CONNECTION_NORTH), Map(MAP_FERNWAY));
    EXPECT_EQ(MapIn(MAP_FERNWAY, CONNECTION_SOUTH), Map(MAP_COPPERWICK));
    EXPECT_EQ(MapIn(MAP_FERNWAY, CONNECTION_NORTH), Map(MAP_LARKMOOR));
    EXPECT_EQ(MapIn(MAP_LARKMOOR, CONNECTION_SOUTH), Map(MAP_FERNWAY));
    EXPECT_EQ(MapIn(MAP_LARKMOOR, CONNECTION_EAST), Map(MAP_DROVER_ROAD));
    EXPECT_EQ(MapIn(MAP_DROVER_ROAD, CONNECTION_WEST), Map(MAP_LARKMOOR));
}

TEST("The edges with nothing behind them stay closed")
{
    EXPECT_EQ(MapIn(MAP_LARKMOOR, CONNECTION_NORTH), NULL);
    EXPECT_EQ(MapIn(MAP_LARKMOOR, CONNECTION_WEST), NULL);
    EXPECT_EQ(MapIn(MAP_SLATEHAVEN, CONNECTION_NORTH), NULL);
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

TEST("A lost battle on Drover Road or in the Slatehaven Gym wakes the player at the last Center and can be tried again")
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

TEST("A save in Slatehaven keeps the place, the party, the Slate Badge and the story")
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
    EXPECT_EQ(VarGet(VAR_DROVER_ROAD_STATE), 0);

    ScriptGiveMon(SPECIES_PIPLUP, 14, ITEM_NONE);
    personality = GetMonData(mon, MON_DATA_PERSONALITY);
    FlagSet(FLAG_BADGE01_GET);
    FlagSet(FLAG_HIDE_DROVER_ROAD_RIVAL);
    FlagSet(FLAG_RECEIVED_HM_ROCK_SMASH_SINNOH);
    FlagSet(FLAG_RECEIVED_SLATEHAVEN_GYM_TM);
    SetTrainerFlag(TRAINER_SINNOH_GYM_LEADER_MARL);
    VarSet(VAR_DROVER_ROAD_STATE, 1);
    SetWarpDestination(MAP_GROUP(MAP_SLATEHAVEN), MAP_NUM(MAP_SLATEHAVEN), WARP_ID_NONE, 9, 13);
    WarpIntoMap();
    SetLastHealLocationWarp(HEAL_LOCATION_SLATEHAVEN);

    SavePlayerParty();
    HandleSavingData(SAVE_NORMAL);
    memset(gSaveBlock1Ptr, 0, sizeof(*gSaveBlock1Ptr));
    ZeroPlayerPartyMons();
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
    LoadPlayerParty();

    EXPECT(IsLocation(&gSaveBlock1Ptr->location, MAP_SLATEHAVEN, 9, 13));
    EXPECT_EQ(GetHealLocationIndexByWarpData(&gSaveBlock1Ptr->lastHealLocation), HEAL_LOCATION_SLATEHAVEN);
    EXPECT_EQ(GetMonData(mon, MON_DATA_PERSONALITY), personality);
    EXPECT(FlagGet(FLAG_BADGE01_GET));
    EXPECT(FlagGet(FLAG_HIDE_DROVER_ROAD_RIVAL));
    EXPECT(FlagGet(FLAG_RECEIVED_HM_ROCK_SMASH_SINNOH));
    EXPECT(FlagGet(FLAG_RECEIVED_SLATEHAVEN_GYM_TM));
    EXPECT(HasTrainerBeenFought(TRAINER_SINNOH_GYM_LEADER_MARL));
    EXPECT_EQ(VarGet(VAR_DROVER_ROAD_STATE), 1);

    ZeroPlayerPartyMons();
    *gSaveBlock1Ptr = *backup;
    Free(backup);
}

#endif // IS_DPPT
