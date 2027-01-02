#include "global.h"
#include "battle.h"
#include "battle_setup.h"
#include "data.h"
#include "event_data.h"
#include "fieldmap.h"
#include "heal_location.h"
#include "item.h"
#include "load_save.h"
#include "main.h"
#include "malloc.h"
#include "new_game.h"
#include "overworld.h"
#include "pokemon.h"
#include "regions.h"
#include "save.h"
#include "script.h"
#include "script_pokemon_util.h"
#include "task.h"
#include "constants/battle_ai.h"
#include "constants/event_objects.h"
#include "constants/heal_locations.h"
#include "constants/map_groups.h"
#include "constants/opponents.h"
#include "test/test.h"

// Run with BUILD=platinum. The other games have no Gym here.
#if IS_DPPT

extern const u8 Copperwick_Gym_EventScript_StartSongAgain[];

static const struct MapHeader *Map(u32 map)
{
    return Overworld_GetMapHeaderByGroupAndId(MAP_GROUP(map), MAP_NUM(map));
}

static bool32 IsLocation(struct WarpData *warp, u32 map, s32 x, s32 y)
{
    return warp->mapGroup == MAP_GROUP(map) && warp->mapNum == MAP_NUM(map) && warp->x == x && warp->y == y;
}

static bool32 IsOpen(const struct MapHeader *map, s32 x, s32 y)
{
    const struct MapLayout *layout = map->mapLayout;

    if (x < 0 || y < 0 || x >= layout->width || y >= layout->height)
        return FALSE;
    return UNPACK_COLLISION(layout->map[y * layout->width + x]) == 0;
}

TEST("The door of the Gym in Copperwick leads in and back out")
{
    const struct WarpEvent *in = &Map(MAP_COPPERWICK)->events->warps[4];
    const struct WarpEvent *out = &Map(MAP_COPPERWICK_GYM)->events->warps[0];

    EXPECT_EQ(Overworld_GetMapHeaderByGroupAndId(in->mapGroup, in->mapNum), Map(MAP_COPPERWICK_GYM));
    EXPECT_EQ(Overworld_GetMapHeaderByGroupAndId(out->mapGroup, out->mapNum), Map(MAP_COPPERWICK));
    EXPECT_EQ(in->warpId, 0);
    EXPECT_EQ(out->warpId, 4);
    EXPECT(IsOpen(Map(MAP_COPPERWICK), in->x, in->y + 1));
    EXPECT(IsOpen(Map(MAP_COPPERWICK_GYM), out->x, out->y) && IsOpen(Map(MAP_COPPERWICK_GYM), out->x, out->y - 1));
}

TEST("Nobody stands in a wall in the Gym in Copperwick")
{
    const struct MapHeader *map = Map(MAP_COPPERWICK_GYM);

    EXPECT_EQ(map->events->objectEventCount, 4);
    for (u32 i = 0; i < map->events->objectEventCount; i++)
        EXPECT(IsOpen(map, map->events->objectEvents[i].x, map->events->objectEvents[i].y));
}

// Loads the Gym as the field does, with its script for the song.
static void LoadGym(u32 song)
{
    gMapHeader = *Map(MAP_COPPERWICK_GYM);
    VarSet(VAR_COPPERWICK_GYM_SONG, song);
    InitMap();
}

// Marks every tile that can be walked to from a place, around the people.
static bool8 *WalkFrom(s32 startX, s32 startY)
{
    const struct MapHeader *map = &gMapHeader;
    s32 width = map->mapLayout->width, height = map->mapLayout->height;
    bool8 *reached = AllocZeroed(width * height);
    bool32 changed;

    reached[startY * width + startX] = TRUE;
    do
    {
        changed = FALSE;
        for (s32 i = 0; i < width * height; i++)
        {
            s32 x = i % width, y = i / width;
            bool32 person = FALSE;

            for (u32 j = 0; j < map->events->objectEventCount; j++)
                person |= map->events->objectEvents[j].x == x && map->events->objectEvents[j].y == y;
            if (reached[i] || person || MapGridGetCollisionAt(x + MAP_OFFSET, y + MAP_OFFSET))
                continue;
            if ((x > 0 && reached[i - 1]) || (x < width - 1 && reached[i + 1])
                || (y > 0 && reached[i - width]) || (y < height - 1 && reached[i + width]))
                reached[i] = changed = TRUE;
        }
    } while (changed);
    return reached;
}

#define REACHED(x, y) reached[(y) * gMapHeader.mapLayout->width + (x)]

TEST("Each note of the bell's song opens one pair of rods and never shuts the player in")
{
    static const u8 sBehindRods[] = {12, 8, 5}; // The first tile behind each pair, from the hall up
    struct MapHeader backup = gMapHeader;
    u32 song = 0;
    bool8 *reached;

    for (u32 i = 0; i <= 3; i++)
        PARAMETRIZE { song = i; }

    LoadGym(song);
    reached = WalkFrom(6, 27);
    EXPECT_EQ(gMapHeader.events->coordEventCount, 3);
    for (u32 i = 0; i < gMapHeader.events->coordEventCount; i++)
        EXPECT(REACHED(gMapHeader.events->coordEvents[i].x, gMapHeader.events->coordEvents[i].y));
    for (u32 i = 0; i < ARRAY_COUNT(sBehindRods); i++)
        EXPECT_EQ(REACHED(6, sBehindRods[i]), song > i);
    EXPECT_EQ(REACHED(7, 3), song == 3); // In front of the Leader
    Free(reached);

    VarSet(VAR_COPPERWICK_GYM_SONG, 0);
    gMapHeader = backup;
}

TEST("Entering the Gym forgets an unfinished song and keeps a finished one")
{
    struct MapHeader backup = gMapHeader;
    u32 song = 0, kept = 0;

    PARAMETRIZE { song = 1; kept = 0; }
    PARAMETRIZE { song = 2; kept = 0; }
    PARAMETRIZE { song = 3; kept = 3; }

    gMapHeader = *Map(MAP_COPPERWICK_GYM);
    VarSet(VAR_COPPERWICK_GYM_SONG, song);
    RunOnTransitionMapScript();
    EXPECT_EQ(VarGet(VAR_COPPERWICK_GYM_SONG), kept);

    VarSet(VAR_COPPERWICK_GYM_SONG, 0);
    gMapHeader = backup;
}

TEST("A wrong note starts the bell's song again and brings the rods back")
{
    struct MapHeader backup = gMapHeader;
    u32 song = 0;
    bool8 *reached;

    PARAMETRIZE { song = 0; }
    PARAMETRIZE { song = 1; }

    LoadGym(song);
    RunScriptImmediately(Copperwick_Gym_EventScript_StartSongAgain);
    EXPECT_EQ(VarGet(VAR_COPPERWICK_GYM_SONG), 0);
    reached = WalkFrom(6, 27);
    EXPECT(!REACHED(6, 12));
    EXPECT(REACHED(12, 17) && REACHED(1, 20) && REACHED(12, 22));
    Free(reached);
    gMapHeader = backup;
}

TEST("The Chime Badge is the first Badge of Sinnoh and no Badge of Hoenn")
{
    EXPECT_EQ(gBadgeFlags[0], FLAG_SINNOH_BADGE01_GET);
    EXPECT_EQ(gBadgeFlags[7], FLAG_SINNOH_BADGE08_GET);
    EXPECT_EQ(CountBadges(gBadgeFlags), 0);
    FlagSet(FLAG_BADGE01_GET);
    EXPECT_EQ(CountBadges(gBadgeFlags), 0);
    FlagClear(FLAG_BADGE01_GET);
    FlagSet(FLAG_SINNOH_BADGE01_GET);
    EXPECT_EQ(CountBadges(gBadgeFlags), 1);
    FlagClear(FLAG_SINNOH_BADGE01_GET);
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

TEST("A lost battle against Barry or Garrick wakes the player at the last Center and can be tried again")
{
    struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][0];
    u32 trainer, hp = 0;
    TrainerBattleParameter backup = gTrainerBattleParameter;
    u32 battleTypeFlags = gBattleTypeFlags;
    MainCallback savedCallback = gMain.savedCallback, callback2 = gMain.callback2;

    PARAMETRIZE { trainer = TRAINER_SINNOH_RIVAL_2_CHIMCHAR; }
    PARAMETRIZE { trainer = TRAINER_SINNOH_LEADER_GARRICK; }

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

TEST("A save in the Gym in Copperwick keeps the place, the party, the Chime Badge and the story")
{
    struct SaveBlock1 *backup;
    struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][0];
    u32 personality;

    ASSUME(gFlashMemoryPresent);
    backup = Alloc(sizeof(*backup));
    *backup = *gSaveBlock1Ptr;
    Save_ResetSaveCounters();
    NewGameInitData();
    EXPECT(!FlagGet(FLAG_SINNOH_BADGE01_GET));

    ScriptGiveMon(SPECIES_PIPLUP, 14, ITEM_NONE);
    personality = GetMonData(mon, MON_DATA_PERSONALITY);
    FlagSet(FLAG_SINNOH_BADGE01_GET);
    FlagSet(FLAG_HIDE_COPPERWICK_RIVAL);
    FlagSet(FLAG_RECEIVED_COPPERWICK_GYM_TM);
    SetTrainerFlag(TRAINER_SINNOH_LEADER_GARRICK);
    VarSet(VAR_COPPERWICK_GYM_SONG, 3);
    SetWarpDestination(MAP_GROUP(MAP_COPPERWICK_GYM), MAP_NUM(MAP_COPPERWICK_GYM), WARP_ID_NONE, 7, 4);
    WarpIntoMap();
    SetLastHealLocationWarp(HEAL_LOCATION_COPPERWICK);

    SavePlayerParty();
    HandleSavingData(SAVE_NORMAL);
    memset(gSaveBlock1Ptr, 0, sizeof(*gSaveBlock1Ptr));
    ZeroPlayerPartyMons();
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
    LoadPlayerParty();

    EXPECT(IsLocation(&gSaveBlock1Ptr->location, MAP_COPPERWICK_GYM, 7, 4));
    EXPECT_EQ(VarGet(VAR_COPPERWICK_GYM_SONG), 3);
    EXPECT_EQ(GetHealLocationIndexByWarpData(&gSaveBlock1Ptr->lastHealLocation), HEAL_LOCATION_COPPERWICK);
    EXPECT_EQ(GetMonData(mon, MON_DATA_PERSONALITY), personality);
    EXPECT(FlagGet(FLAG_SINNOH_BADGE01_GET));
    EXPECT(FlagGet(FLAG_HIDE_COPPERWICK_RIVAL));
    EXPECT(FlagGet(FLAG_RECEIVED_COPPERWICK_GYM_TM));
    EXPECT(HasTrainerBeenFought(TRAINER_SINNOH_LEADER_GARRICK));

    ZeroPlayerPartyMons();
    *gSaveBlock1Ptr = *backup;
    Free(backup);
}

#endif // IS_DPPT
