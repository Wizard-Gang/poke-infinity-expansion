#include "global.h"
#include "battle.h"
#include "battle_controllers.h"
#include "battle_util.h"
#include "battle_util2.h"
#include "event_data.h"
#include "field_move.h"
#include "menu.h"
#include "regions.h"
#include "tv.h"
#include "constants/characters.h"
#include "constants/region_map_sections.h"
#include "constants/tv.h"
#include "test/test.h"

static void SetBadges(const u16 *badgeFlags, u32 count)
{
    for (u32 i = 0; i < NUM_BADGES; i++)
    {
        FlagClear(gBadgeFlags[i]);
        FlagClear(gKantoBadgeFlags[i]);
    }
    for (u32 i = 0; i < count; i++)
        FlagSet(badgeFlags[i]);
}

// The numbers of badges that a count has to get right: none, every step and all.
#define PARAMETRIZE_BADGES(count) for (u32 j = 0; j <= NUM_BADGES; j++) PARAMETRIZE { count = j; }

TEST("Badge table names the eight badges of the running game")
{
#if IS_DPPT
    const u16 own[] = { FLAG_SINNOH_BADGE01_GET, FLAG_SINNOH_BADGE02_GET, FLAG_SINNOH_BADGE03_GET, FLAG_SINNOH_BADGE04_GET,
                        FLAG_SINNOH_BADGE05_GET, FLAG_SINNOH_BADGE06_GET, FLAG_SINNOH_BADGE07_GET, FLAG_SINNOH_BADGE08_GET };
#else
    const u16 own[] = { FLAG_BADGE01_GET, FLAG_BADGE02_GET, FLAG_BADGE03_GET, FLAG_BADGE04_GET,
                        FLAG_BADGE05_GET, FLAG_BADGE06_GET, FLAG_BADGE07_GET, FLAG_BADGE08_GET };
#endif
    EXPECT_EQ(ARRAY_COUNT(own), NUM_BADGES);
    for (u32 i = 0; i < NUM_BADGES; i++)
        EXPECT_EQ(gBadgeFlags[i], own[i]);
}

TEST("Badge count of a region with other flags ignores flags outside its table")
{
    static const u16 region[NUM_BADGES] = { // Gaps and no order, as a new region may have.
        TESTING_FLAG_UNUSED_7, TESTING_FLAG_UNUSED_3, TESTING_FLAG_UNUSED_5, FLAG_TEMP_3,
        FLAG_TEMP_9, FLAG_TEMP_5, FLAG_TEMP_1, FLAG_TEMP_7,
    };
    SetBadges(gBadgeFlags, NUM_BADGES); // Outside the table.
    FlagSet(TESTING_FLAG_UNUSED_4); // In a gap.
    for (u32 i = 0; i < NUM_BADGES; i++)
        FlagClear(region[i]);
    EXPECT_EQ(CountBadges(region), 0);
    for (u32 i = 0; i < NUM_BADGES; i++)
    {
        FlagSet(region[i]);
        EXPECT_EQ(CountBadges(region), i + 1);
    }
    FlagClear(region[3]);
    EXPECT_EQ(CountBadges(region), NUM_BADGES - 1);
    EXPECT_EQ(CountBadges(gBadgeFlags), NUM_BADGES);
}

TEST("Badge count in the save menu and on television follows the badges")
{
    u32 count = 0;
    u8 text[16];
    PARAMETRIZE_BADGES(count);

    SetBadges(gBadgeFlags, count);
    BufferSaveMenuText(SAVE_MENU_BADGES, text, TEXT_COLOR_DARK_GRAY);
    u32 end = 0;
    while (text[end] != EOS)
        end++;
    EXPECT_EQ(text[end - 1], CHAR_0 + count);

    memset(gSaveBlock1Ptr->tvShows, 0, sizeof(gSaveBlock1Ptr->tvShows));
    TryPutTodaysRivalTrainerOnAir();
    u32 shows = 0;
    for (u32 i = 0; i < ARRAY_COUNT(gSaveBlock1Ptr->tvShows); i++)
    {
        if (gSaveBlock1Ptr->tvShows[i].common.kind != TVSHOW_TODAYS_RIVAL_TRAINER)
            continue;
        shows++;
        EXPECT_EQ(gSaveBlock1Ptr->tvShows[i].rivalTrainer.badgeCount, count);
    }
    EXPECT_EQ(shows, 1);
}

TEST("Badge for each field move stays the same, and no other badge unlocks it")
{
    static const struct { enum FieldMove move; u8 hoenn, kanto; } moves[] = {
        { FIELD_MOVE_CUT, 1, 2 }, { FIELD_MOVE_FLASH, 2, 1 }, { FIELD_MOVE_ROCK_SMASH, 3, 6 },
        { FIELD_MOVE_STRENGTH, 4, 4 }, { FIELD_MOVE_SURF, GAME_SURF_BADGE, 5 }, { FIELD_MOVE_FLY, 6, 3 },
        { FIELD_MOVE_DIVE, 7, 7 }, { FIELD_MOVE_WATERFALL, 8, 7 },
    };
    u32 place = gMapHeader.regionMapSectionId;
    for (u32 i = 0; i < ARRAY_COUNT(moves); i++)
    {
        u32 own = IS_FRLG ? moves[i].kanto : moves[i].hoenn;
        for (u32 badge = 1; badge <= NUM_BADGES; badge++)
        {
            SetBadges(gBadgeFlags, 0);
            FlagSet(gBadgeFlags[badge - 1]);
            gMapHeader.regionMapSectionId = IS_FRLG ? MAPSEC_PALLET_TOWN : MAPSEC_LITTLEROOT_TOWN;
            EXPECT_EQ(IsFieldMoveUnlocked(moves[i].move), badge == own);
            // In Kanto, Kanto's badge will do as well.
            SetBadges(gBadgeFlags, 0);
            FlagSet(gKantoBadgeFlags[badge - 1]);
            gMapHeader.regionMapSectionId = MAPSEC_PALLET_TOWN;
            EXPECT_EQ(IsFieldMoveUnlocked(moves[i].move), badge == moves[i].kanto);
        }
    }
    gMapHeader.regionMapSectionId = place;
}

TEST("Badge of this game or of Kanto raises the level that obeys")
{
    u32 count = 0;
    bool32 kanto = FALSE;
    for (u32 j = 0; j <= NUM_BADGES; j++)
    {
        PARAMETRIZE { count = j; kanto = FALSE; }
        PARAMETRIZE { count = j; kanto = TRUE; }
    }

    SetBadges(kanto ? gKantoBadgeFlags : gBadgeFlags, count);
    AllocateBattleResources();
    gBattleTypeFlags = 0;
    gBattlersCount = 2;
    gBattlerAttacker = B_BATTLER_0;
    gBattlerBattleController[B_BATTLER_0] = BATTLE_CONTROLLER_PLAYER;
    memset(&gBattleMons[B_BATTLER_0], 0, sizeof(gBattleMons[B_BATTLER_0]));
    gBattleMons[B_BATTLER_0].species = SPECIES_WOBBUFFET;
    gBattleMons[B_BATTLER_0].moves[0] = MOVE_SCRATCH;
    gBattleMons[B_BATTLER_0].pp[0] = 35;
    gCurrentMove = MOVE_SCRATCH;
    gCurrMovePos = 0;

    u32 level = count == NUM_BADGES ? MAX_LEVEL : 10 + 10 * count, refused = 0;
    for (u32 over = 0; over <= (count < NUM_BADGES); over++)
    {
        gBattleMons[B_BATTLER_0].level = gBattleMons[B_BATTLER_0].metLevel = level + over;
        refused = 0;
        for (u32 i = 0; i < 64; i++)
        {
            if (GetAttackerObedienceForAction() != OBEYS)
                refused++;
        }
        if (over)
            EXPECT_GT(refused, 0);
        else
            EXPECT_EQ(refused, 0);
    }
    FreeBattleResources();
}
