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
#include "save.h"
#include "script_pokemon_util.h"
#include "string_util.h"
#include "task.h"
#include "constants/battle.h"
#include "constants/battle_ai.h"
#include "constants/heal_locations.h"
#include "constants/map_groups.h"
#include "constants/opponents.h"
#include "test/test.h"

// Run with BUILD=heartgold. The other games have none of these maps.
#if IS_HGSS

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

static bool32 IsWall(u32 map, u32 x, u32 y)
{
    const struct MapLayout *layout = Map(map)->mapLayout;

    return UNPACK_COLLISION(layout->map[y * layout->width + x]) != 0;
}

TEST("The ways from Cherrygrove City to Violet City join in both directions")
{
    EXPECT_EQ(MapIn(MAP_CHERRYGROVE_CITY, CONNECTION_NORTH), Map(MAP_ROUTE30));
    EXPECT_EQ(MapIn(MAP_ROUTE30, CONNECTION_SOUTH), Map(MAP_CHERRYGROVE_CITY));
    EXPECT_EQ(MapIn(MAP_ROUTE30, CONNECTION_NORTH), Map(MAP_ROUTE31));
    EXPECT_EQ(MapIn(MAP_ROUTE31, CONNECTION_SOUTH), Map(MAP_ROUTE30));
    EXPECT_EQ(MapIn(MAP_ROUTE31, CONNECTION_WEST), Map(MAP_VIOLET_CITY_SOUTH));
    EXPECT_EQ(MapIn(MAP_VIOLET_CITY_SOUTH, CONNECTION_EAST), Map(MAP_ROUTE31));
    EXPECT_EQ(MapIn(MAP_VIOLET_CITY_SOUTH, CONNECTION_NORTH), Map(MAP_VIOLET_CITY_NORTH));
    EXPECT_EQ(MapIn(MAP_VIOLET_CITY_NORTH, CONNECTION_SOUTH), Map(MAP_VIOLET_CITY_SOUTH));
}

TEST("The ways to Route 32, Route 36 and Dark Cave stay closed")
{
    EXPECT_EQ(MapIn(MAP_VIOLET_CITY_SOUTH, CONNECTION_SOUTH), NULL);
    EXPECT_EQ(MapIn(MAP_VIOLET_CITY_SOUTH, CONNECTION_WEST), NULL);
    EXPECT_EQ(MapIn(MAP_VIOLET_CITY_NORTH, CONNECTION_WEST), NULL);
    EXPECT(IsWall(MAP_ROUTE31, 53, 13));
    EXPECT(IsWall(MAP_VIOLET_CITY_NORTH, 6, 22));
    EXPECT(IsWall(MAP_VIOLET_CITY_NORTH, 6, 23));
}

TEST("Nobody gets past the Gym guide before the Elder is beaten")
{
    const struct MapHeader *gym = Map(MAP_VIOLET_CITY_GYM);
    u32 open = 0;

    // The entrance room has one way out, and every tile of it turns the player back.
    for (u32 x = 8; x <= 22; x++)
    {
        bool32 closed = FALSE;

        if (IsWall(MAP_VIOLET_CITY_GYM, x, 31))
            continue;
        open++;
        for (u32 i = 0; i < gym->events->coordEventCount; i++)
        {
            const struct CoordEvent *event = &gym->events->coordEvents[i];

            if (event->x == x && event->y == 31 && event->trigger == VAR_TEMP_1 && event->index == 1)
                closed = TRUE;
        }
        EXPECT(closed);
    }
    EXPECT_EQ(open, 3);
}

// Test builds replace gTrainers, so read the generated teams here.
static const struct Trainer sStoryTrainers[DIFFICULTY_COUNT][TRAINERS_COUNT] =
{
#include "../src/data/trainers_johto_story.h"
};
#define STORY_TRAINER(id) (&sStoryTrainers[DIFFICULTY_NORMAL][id])

TEST("Johto's story trainers have their teams")
{
    u32 trainer, size, species, level;

    // The rival's Pokémon has the advantage over the player's first one.
    PARAMETRIZE { trainer = TRAINER_JOHTO_RIVAL_CYNDAQUIL; size = 1; species = SPECIES_CYNDAQUIL; level = 5; }
    PARAMETRIZE { trainer = TRAINER_JOHTO_RIVAL_TOTODILE; size = 1; species = SPECIES_TOTODILE; level = 5; }
    PARAMETRIZE { trainer = TRAINER_JOHTO_RIVAL_CHIKORITA; size = 1; species = SPECIES_CHIKORITA; level = 5; }
    PARAMETRIZE { trainer = TRAINER_JOHTO_ELDER_LI; size = 3; species = SPECIES_HOOTHOOT; level = 10; }
    PARAMETRIZE { trainer = TRAINER_JOHTO_LEADER_FALKNER; size = 2; species = SPECIES_PIDGEOTTO; level = 13; }

    EXPECT_EQ((u32)STORY_TRAINER(trainer)->partySize, size);
    EXPECT_EQ((u32)STORY_TRAINER(trainer)->party[size - 1].species, species);
    EXPECT_EQ((u32)STORY_TRAINER(trainer)->party[size - 1].lvl, level);
}

TEST("A lost battle against the rival heals the party and goes on with the scene")
{
    struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][0];
    u32 outcome, hp = 0;
    TrainerBattleParameter backup = gTrainerBattleParameter;
    u32 battleTypeFlags = gBattleTypeFlags;
    MainCallback savedCallback = gMain.savedCallback, callback2 = gMain.callback2;

    PARAMETRIZE { outcome = B_OUTCOME_LOST; }
    PARAMETRIZE { outcome = B_OUTCOME_WON; }

    ZeroPlayerPartyMons();
    ScriptGiveMon(SPECIES_CYNDAQUIL, 5, ITEM_NONE);
    memset(&gTrainerBattleParameter, 0, sizeof(gTrainerBattleParameter));
    TRAINER_BATTLE_PARAM.opponentA = TRAINER_JOHTO_RIVAL_TOTODILE;
    TRAINER_BATTLE_PARAM.earlyRival = TRUE;
    TRAINER_BATTLE_PARAM.rivalBattleFlags = RIVAL_BATTLE_HEAL_AFTER;

    BattleSetup_StartTrainerBattle();
    ResetTasks();
    EXPECT(!(gBattleTypeFlags & BATTLE_TYPE_FIRST_BATTLE)); // Nobody interrupts with a lesson.

    if (outcome == B_OUTCOME_LOST)
        SetMonData(mon, MON_DATA_HP, &hp);
    gBattleOutcome = outcome;
    gMain.savedCallback();
    EXPECT_EQ(gMain.callback2, CB2_ReturnToFieldContinueScriptPlayMapMusic);
    EXPECT_EQ(gSpecialVar_Result, outcome == B_OUTCOME_LOST);
    EXPECT_EQ(GetMonData(mon, MON_DATA_HP), GetMonData(mon, MON_DATA_MAX_HP));

    ClearTrainerFlag(TRAINER_JOHTO_RIVAL_TOTODILE);
    ZeroPlayerPartyMons();
    gTrainerBattleParameter = backup;
    gBattleTypeFlags = battleTypeFlags;
    gBattleOutcome = 0;
    gMain.savedCallback = savedCallback;
    SetMainCallback2(callback2);
}

TEST("The rival has the name that the player told the officer")
{
    static const u8 sName[] = _("Kamon");
    static const u8 sText[] = _("{RIVAL}");
    u8 buffer[PLAYER_NAME_LENGTH + 1], backup[PLAYER_NAME_LENGTH + 1];

    // An empty save has no end mark here.
    memcpy(backup, gSaveBlock1Ptr->rivalName, sizeof(backup));
    StringCopy(gSaveBlock1Ptr->rivalName, sName);
    StringExpandPlaceholders(buffer, sText);
    EXPECT_EQ(StringCompare(buffer, sName), 0);
    memcpy(gSaveBlock1Ptr->rivalName, backup, sizeof(backup));
}

TEST("A save in Violet City keeps the first badge, the Egg and the story")
{
    struct SaveBlock1 *backup;
    struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][0];
    static const u8 sName[] = _("Kamon");
    u32 personality;

    ASSUME(gFlashMemoryPresent);
    backup = Alloc(sizeof(*backup));
    *backup = *gSaveBlock1Ptr;
    Save_ResetSaveCounters();
    NewGameInitData();
    EXPECT_EQ(CountBadges(gBadgeFlags), 0);

    ScriptGiveMon(SPECIES_QUILAVA, 14, ITEM_NONE);
    personality = GetMonData(mon, MON_DATA_PERSONALITY);
    ScriptGiveEgg(SPECIES_TOGEPI);
    FlagSet(FLAG_SYS_POKEMON_GET);
    FlagSet(FLAG_SYS_POKEDEX_GET);
    FlagSet(FLAG_BADGE01_GET);
    FlagSet(FLAG_RECEIVED_APRICORN_BOX);
    FlagSet(FLAG_VIOLET_CITY_EARL_AT_SCHOOL);
    FlagSet(FLAG_RECEIVED_TM51_VIOLET_CITY);
    SetTrainerFlag(TRAINER_JOHTO_ELDER_LI);
    SetTrainerFlag(TRAINER_JOHTO_LEADER_FALKNER);
    VarSet(VAR_ELMS_LAB_STATE, 7);
    VarSet(VAR_CHERRYGROVE_CITY_STATE, 4);
    VarSet(VAR_ROUTE29_STATE, 2);
    VarSet(VAR_ROUTE30_STATE, 3);
    VarSet(VAR_SPROUT_TOWER_STATE, 1);
    VarSet(VAR_VIOLET_CITY_STATE, 4);
    StringCopy(gSaveBlock1Ptr->rivalName, sName);
    SetWarpDestination(MAP_GROUP(MAP_VIOLET_CITY_SOUTH), MAP_NUM(MAP_VIOLET_CITY_SOUTH), WARP_ID_NONE, 49, 16);
    WarpIntoMap();
    SetLastHealLocationWarp(HEAL_LOCATION_VIOLET_CITY);

    for (u32 i = 0; i < 2; i++)
    {
        SavePlayerParty();
        HandleSavingData(SAVE_NORMAL);
        memset(gSaveBlock1Ptr, 0, sizeof(*gSaveBlock1Ptr));
        ZeroPlayerPartyMons();
        EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
        LoadPlayerParty();

        EXPECT_EQ(gSaveBlock1Ptr->location.mapGroup, MAP_GROUP(MAP_VIOLET_CITY_SOUTH));
        EXPECT_EQ(gSaveBlock1Ptr->location.mapNum, MAP_NUM(MAP_VIOLET_CITY_SOUTH));
        EXPECT_EQ(gSaveBlock1Ptr->location.x, 49);
        EXPECT_EQ(gSaveBlock1Ptr->location.y, 16);
        EXPECT_EQ(GetHealLocationIndexByWarpData(&gSaveBlock1Ptr->lastHealLocation), HEAL_LOCATION_VIOLET_CITY);
        EXPECT_EQ(CalculatePlayerPartyCount(), 2);
        EXPECT_EQ(GetMonData(mon, MON_DATA_SPECIES), SPECIES_QUILAVA);
        EXPECT_EQ(GetMonData(mon, MON_DATA_PERSONALITY), personality);
        EXPECT(GetMonData(&gParties[B_TRAINER_PLAYER][1], MON_DATA_IS_EGG));
        EXPECT_EQ(CountBadges(gBadgeFlags), 1);
        EXPECT(FlagGet(FLAG_BADGE01_GET));
        EXPECT(FlagGet(FLAG_RECEIVED_APRICORN_BOX));
        EXPECT(FlagGet(FLAG_VIOLET_CITY_EARL_AT_SCHOOL));
        EXPECT(FlagGet(FLAG_RECEIVED_TM51_VIOLET_CITY));
        EXPECT(HasTrainerBeenFought(TRAINER_JOHTO_ELDER_LI));
        EXPECT(HasTrainerBeenFought(TRAINER_JOHTO_LEADER_FALKNER));
        EXPECT_EQ(VarGet(VAR_ELMS_LAB_STATE), 7);
        EXPECT_EQ(VarGet(VAR_CHERRYGROVE_CITY_STATE), 4);
        EXPECT_EQ(VarGet(VAR_ROUTE29_STATE), 2);
        EXPECT_EQ(VarGet(VAR_ROUTE30_STATE), 3);
        EXPECT_EQ(VarGet(VAR_SPROUT_TOWER_STATE), 1);
        EXPECT_EQ(VarGet(VAR_VIOLET_CITY_STATE), 4);
        EXPECT_EQ(StringCompare(gSaveBlock1Ptr->rivalName, sName), 0);
    }

    ZeroPlayerPartyMons();
    *gSaveBlock1Ptr = *backup;
    Free(backup);
}

#endif // IS_HGSS
