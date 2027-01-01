#include "global.h"
#include "battle.h"
#include "event_data.h"
#include "item.h"
#include "item_menu.h"
#include "malloc.h"
#include "plaza.h"
#include "pokemon.h"
#include "string_util.h"
#include "test/overworld_script.h"
#include "test/test.h"

TEST("TMs and HMs are sorted correctly in the bag")
{
    struct BagPocket *pocket = &gBagPockets[POCKET_TM_HM];

    ASSUME(GetItemPocket(ITEM_HM07) == POCKET_TM_HM);
    ASSUME(GetItemPocket(ITEM_TM25) == POCKET_TM_HM);
    ASSUME(GetItemPocket(ITEM_TM14) == POCKET_TM_HM);
    ASSUME(GetItemPocket(ITEM_TM42) == POCKET_TM_HM);
    ASSUME(GetItemPocket(ITEM_HM05) == POCKET_TM_HM);
    ASSUME(GetItemPocket(ITEM_TM05) == POCKET_TM_HM);
    ASSUME(GetItemPocket(ITEM_TM01) == POCKET_TM_HM);
    ASSUME(GetItemPocket(ITEM_HM02) == POCKET_TM_HM);

    /*
     * Note: I would add a test to make sure that TMs are sorted correctly by move name,
     * but downstream users are likely to rearrange TMs so this would just be a nuisance.
     */

    RUN_OVERWORLD_SCRIPT(
        additem ITEM_HM07;
        additem ITEM_TM25;
        additem ITEM_TM14;
        additem ITEM_TM42;
        additem ITEM_HM05;
        additem ITEM_TM05;
        additem ITEM_TM01;
        additem ITEM_HM02;
    );

    SortItemsInBag(&gBagPockets[POCKET_TM_HM], SORT_BY_INDEX);

    EXPECT_EQ(pocket->itemSlots[0].itemId, ITEM_TM01);
    EXPECT_EQ(pocket->itemSlots[1].itemId, ITEM_TM05);
    EXPECT_EQ(pocket->itemSlots[2].itemId, ITEM_TM14);
    EXPECT_EQ(pocket->itemSlots[3].itemId, ITEM_TM25);
    EXPECT_EQ(pocket->itemSlots[4].itemId, ITEM_TM42);
    EXPECT_EQ(pocket->itemSlots[5].itemId, ITEM_HM02);
    EXPECT_EQ(pocket->itemSlots[6].itemId, ITEM_HM05);
    EXPECT_EQ(pocket->itemSlots[7].itemId, ITEM_HM07);
    EXPECT_EQ(pocket->itemSlots[8].itemId, ITEM_NONE);
}

// The ID registry gives every game these numbers, so the list is written out here.
static const u16 sTmMoves[] =
{
        MOVE_FOCUS_PUNCH, MOVE_DRAGON_CLAW, MOVE_WATER_PULSE, MOVE_CALM_MIND, MOVE_ROAR, MOVE_TOXIC,
        MOVE_HAIL, MOVE_BULK_UP, MOVE_BULLET_SEED, MOVE_HIDDEN_POWER, MOVE_SUNNY_DAY, MOVE_TAUNT,
        MOVE_ICE_BEAM, MOVE_BLIZZARD, MOVE_HYPER_BEAM, MOVE_LIGHT_SCREEN, MOVE_PROTECT,
        MOVE_RAIN_DANCE, MOVE_GIGA_DRAIN, MOVE_SAFEGUARD, MOVE_FRUSTRATION, MOVE_SOLAR_BEAM,
        MOVE_IRON_TAIL, MOVE_THUNDERBOLT, MOVE_THUNDER, MOVE_EARTHQUAKE, MOVE_RETURN, MOVE_DIG,
        MOVE_PSYCHIC, MOVE_SHADOW_BALL, MOVE_BRICK_BREAK, MOVE_DOUBLE_TEAM, MOVE_REFLECT,
        MOVE_SHOCK_WAVE, MOVE_FLAMETHROWER, MOVE_SLUDGE_BOMB, MOVE_SANDSTORM, MOVE_FIRE_BLAST,
        MOVE_ROCK_TOMB, MOVE_AERIAL_ACE, MOVE_TORMENT, MOVE_FACADE, MOVE_SECRET_POWER, MOVE_REST,
        MOVE_ATTRACT, MOVE_THIEF, MOVE_STEEL_WING, MOVE_SKILL_SWAP, MOVE_SNATCH, MOVE_OVERHEAT,
        MOVE_ROOST, MOVE_FOCUS_BLAST, MOVE_ENERGY_BALL, MOVE_FALSE_SWIPE, MOVE_BRINE, MOVE_FLING,
        MOVE_CHARGE_BEAM, MOVE_ENDURE, MOVE_DRAGON_PULSE, MOVE_DRAIN_PUNCH, MOVE_WILL_O_WISP,
        MOVE_SILVER_WIND, MOVE_EMBARGO, MOVE_EXPLOSION, MOVE_SHADOW_CLAW, MOVE_PAYBACK,
        MOVE_RECYCLE, MOVE_GIGA_IMPACT, MOVE_ROCK_POLISH, MOVE_AURORA_VEIL, MOVE_STONE_EDGE,
        MOVE_AVALANCHE, MOVE_THUNDER_WAVE, MOVE_GYRO_BALL, MOVE_SWORDS_DANCE, MOVE_STEALTH_ROCK,
        MOVE_PSYCH_UP, MOVE_CAPTIVATE, MOVE_DARK_PULSE, MOVE_ROCK_SLIDE, MOVE_X_SCISSOR,
        MOVE_SLEEP_TALK, MOVE_NATURAL_GIFT, MOVE_POISON_JAB, MOVE_DREAM_EATER, MOVE_GRASS_KNOT,
        MOVE_SWAGGER, MOVE_PLUCK, MOVE_U_TURN, MOVE_SUBSTITUTE, MOVE_FLASH_CANNON, MOVE_TRICK_ROOM,
        MOVE_ROCK_CLIMB, MOVE_DEFOG, MOVE_WHIRLPOOL,
};

TEST("TMs keep their number, name, move and pocket in every game")
{
    ASSUME(ARRAY_COUNT(sTmMoves) == 95);
    EXPECT_EQ(NUM_TECHNICAL_MACHINES, ARRAY_COUNT(sTmMoves));
    for (u32 i = 0; i < ARRAY_COUNT(sTmMoves); i++)
    {
        enum Item item = ITEM_TM01 + i;
        u8 name[ITEM_NAME_LENGTH] = _("TM");
        ConvertIntToDecimalStringN(name + 2, i + 1, STR_CONV_MODE_LEADING_ZEROS, 2);
        EXPECT_EQ(GetItemTMHMIndex(item), i + 1);
        EXPECT_EQ(GetItemTMHMMoveId(item), sTmMoves[i]);
        EXPECT_EQ(GetItemPocket(item), POCKET_TM_HM);
        EXPECT_EQ(StringCompare(GetItemName(item), name), 0);
        for (u32 j = i + 1; j < NUM_ALL_MACHINES; j++)
            EXPECT_NE(GetTMHMMoveId(j + 1), sTmMoves[i]);
    }
}

TEST("TMs end at TM95")
{
    for (enum Item item = ITEM_TM95 + 1; item < ITEM_HM01; item++)
    {
        EXPECT_EQ(GetItemTMHMIndex(item), 0);
        EXPECT_EQ(GetItemTMHMMoveId(item), MOVE_NONE);
    }
}

// Unown learns one TM and none after TM50. Luvdisc learns these, and three HMs.
static const u16 sLuvdiscTms[] =
{
    ITEM_TM_WATER_PULSE, ITEM_TM_TOXIC, ITEM_TM_HAIL, ITEM_TM_HIDDEN_POWER, ITEM_TM_ICE_BEAM,
    ITEM_TM_BLIZZARD, ITEM_TM_PROTECT, ITEM_TM_RAIN_DANCE, ITEM_TM_SAFEGUARD, ITEM_TM_FRUSTRATION,
    ITEM_TM_RETURN, ITEM_TM_DOUBLE_TEAM, ITEM_TM_FACADE, ITEM_TM_SECRET_POWER, ITEM_TM_REST,
    ITEM_TM_ATTRACT, ITEM_TM_BRINE, ITEM_TM_ENDURE, ITEM_TM_PSYCH_UP, ITEM_TM_CAPTIVATE,
    ITEM_TM_SLEEP_TALK, ITEM_TM_NATURAL_GIFT, ITEM_TM_SWAGGER, ITEM_TM_SUBSTITUTE, ITEM_TM_WHIRLPOOL,
};

TEST("TMs at the Plaza counter are those that a party member can learn")
{
    struct Pokemon *party = gParties[B_TRAINER_PLAYER];
    u16 *stock = Alloc((ITEMS_COUNT + 1) * sizeof(u16));
    ZeroPlayerPartyMons();
    CreateMon(&party[0], SPECIES_UNOWN, 50, 0, OTID_STRUCT_PLAYER_ID);
    EXPECT_EQ(PlazaStock(PLAZA_DESK_TMS, 0, stock), 1);
    EXPECT_EQ(stock[0], ITEM_TM_HIDDEN_POWER);
    EXPECT_EQ(stock[1], ITEM_NONE);

    CreateMon(&party[1], SPECIES_LUVDISC, 50, 0, OTID_STRUCT_PLAYER_ID);
    EXPECT(PlazaItemSuits(&party[1], ITEM_HM_SURF));
    EXPECT_EQ(PlazaStock(PLAZA_DESK_TMS, 0, stock), ARRAY_COUNT(sLuvdiscTms));
    for (u32 i = 0; i < ARRAY_COUNT(sLuvdiscTms); i++)
    {
        bool32 offered = FALSE;
        for (u32 j = 0; stock[j]; j++)
            if (stock[j] == sLuvdiscTms[i])
                offered = TRUE;
        EXPECT(offered);
    }
    Free(stock);
}

TEST("Berries are sorted correctly in the bag")
{
    struct BagPocket *pocket = &gBagPockets[POCKET_BERRIES];

    ASSUME(GetItemPocket(ITEM_POMEG_BERRY) == POCKET_BERRIES);
    ASSUME(GetItemPocket(ITEM_MAGOST_BERRY) == POCKET_BERRIES);
    ASSUME(GetItemPocket(ITEM_KELPSY_BERRY) == POCKET_BERRIES);
    ASSUME(GetItemPocket(ITEM_MICLE_BERRY) == POCKET_BERRIES);
    ASSUME(GetItemPocket(ITEM_CHARTI_BERRY) == POCKET_BERRIES);
    ASSUME(GetItemPocket(ITEM_GANLON_BERRY) == POCKET_BERRIES);
    ASSUME(GetItemPocket(ITEM_ORAN_BERRY) == POCKET_BERRIES);
    ASSUME(GetItemPocket(ITEM_CHERI_BERRY) == POCKET_BERRIES);

    RUN_OVERWORLD_SCRIPT(
        additem ITEM_POMEG_BERRY;
        additem ITEM_MAGOST_BERRY;
        additem ITEM_KELPSY_BERRY;
        additem ITEM_MICLE_BERRY;
        additem ITEM_CHARTI_BERRY;
        additem ITEM_GANLON_BERRY;
        additem ITEM_ORAN_BERRY;
        additem ITEM_CHERI_BERRY;
    );

    SortItemsInBag(&gBagPockets[POCKET_BERRIES], SORT_BY_INDEX);

    EXPECT_EQ(pocket->itemSlots[0].itemId, ITEM_CHERI_BERRY);
    EXPECT_EQ(pocket->itemSlots[1].itemId, ITEM_ORAN_BERRY);
    EXPECT_EQ(pocket->itemSlots[2].itemId, ITEM_POMEG_BERRY);
    EXPECT_EQ(pocket->itemSlots[3].itemId, ITEM_KELPSY_BERRY);
    EXPECT_EQ(pocket->itemSlots[4].itemId, ITEM_MAGOST_BERRY);
    EXPECT_EQ(pocket->itemSlots[5].itemId, ITEM_CHARTI_BERRY);
    EXPECT_EQ(pocket->itemSlots[6].itemId, ITEM_GANLON_BERRY);
    EXPECT_EQ(pocket->itemSlots[7].itemId, ITEM_MICLE_BERRY);
    EXPECT_EQ(pocket->itemSlots[8].itemId, ITEM_NONE);

    SortItemsInBag(&gBagPockets[POCKET_BERRIES], SORT_ALPHABETICALLY);

    EXPECT_EQ(pocket->itemSlots[0].itemId, ITEM_CHARTI_BERRY);
    EXPECT_EQ(pocket->itemSlots[1].itemId, ITEM_CHERI_BERRY);
    EXPECT_EQ(pocket->itemSlots[2].itemId, ITEM_GANLON_BERRY);
    EXPECT_EQ(pocket->itemSlots[3].itemId, ITEM_KELPSY_BERRY);
    EXPECT_EQ(pocket->itemSlots[4].itemId, ITEM_MAGOST_BERRY);
    EXPECT_EQ(pocket->itemSlots[5].itemId, ITEM_MICLE_BERRY);
    EXPECT_EQ(pocket->itemSlots[6].itemId, ITEM_ORAN_BERRY);
    EXPECT_EQ(pocket->itemSlots[7].itemId, ITEM_POMEG_BERRY);
    EXPECT_EQ(pocket->itemSlots[8].itemId, ITEM_NONE);
}

TEST("Items are correctly sorted and compacted in the bag")
{
    struct BagPocket *pocket = &gBagPockets[POCKET_ITEMS];
    memset(pocket->itemSlots, 0, sizeof(gSaveBlock1Ptr->bag.items));

    ASSUME(GetItemPocket(ITEM_NUGGET) == POCKET_ITEMS);
    ASSUME(GetItemPocket(ITEM_BIG_NUGGET) == POCKET_ITEMS);
    ASSUME(GetItemPocket(ITEM_TINY_MUSHROOM) == POCKET_ITEMS);
    ASSUME(GetItemPocket(ITEM_BIG_MUSHROOM) == POCKET_ITEMS);
    ASSUME(GetItemPocket(ITEM_PEARL) == POCKET_ITEMS);
    ASSUME(GetItemPocket(ITEM_BIG_PEARL) == POCKET_ITEMS);

    RUN_OVERWORLD_SCRIPT(
        additem ITEM_NUGGET;
        additem ITEM_BIG_NUGGET;
        additem ITEM_TINY_MUSHROOM;
        additem ITEM_BIG_MUSHROOM;
        additem ITEM_PEARL;
        additem ITEM_BIG_PEARL;
    );

    EXPECT_EQ(pocket->itemSlots[0].itemId, ITEM_NUGGET);
    EXPECT_EQ(pocket->itemSlots[0].quantity, 1);
    EXPECT_EQ(pocket->itemSlots[1].itemId, ITEM_BIG_NUGGET);
    EXPECT_EQ(pocket->itemSlots[1].quantity, 1);
    EXPECT_EQ(pocket->itemSlots[2].itemId, ITEM_TINY_MUSHROOM);
    EXPECT_EQ(pocket->itemSlots[2].quantity, 1);
    EXPECT_EQ(pocket->itemSlots[3].itemId, ITEM_BIG_MUSHROOM);
    EXPECT_EQ(pocket->itemSlots[3].quantity, 1);
    EXPECT_EQ(pocket->itemSlots[4].itemId, ITEM_PEARL);
    EXPECT_EQ(pocket->itemSlots[4].quantity, 1);
    EXPECT_EQ(pocket->itemSlots[5].itemId, ITEM_BIG_PEARL);
    EXPECT_EQ(pocket->itemSlots[5].quantity, 1);
    EXPECT_EQ(pocket->itemSlots[6].itemId, ITEM_NONE);

    SortItemsInBag(&gBagPockets[POCKET_ITEMS], SORT_ALPHABETICALLY);

    EXPECT_EQ(pocket->itemSlots[0].itemId, ITEM_BIG_MUSHROOM);
    EXPECT_EQ(pocket->itemSlots[1].itemId, ITEM_BIG_NUGGET);
    EXPECT_EQ(pocket->itemSlots[2].itemId, ITEM_BIG_PEARL);
    EXPECT_EQ(pocket->itemSlots[3].itemId, ITEM_NUGGET);
    EXPECT_EQ(pocket->itemSlots[4].itemId, ITEM_PEARL);
    EXPECT_EQ(pocket->itemSlots[5].itemId, ITEM_TINY_MUSHROOM);
    EXPECT_EQ(pocket->itemSlots[6].itemId, ITEM_NONE);

    // Try removing the big items, check that everything is compacted correctly

    RUN_OVERWORLD_SCRIPT(
        removeitem ITEM_BIG_NUGGET;
        removeitem ITEM_BIG_MUSHROOM;
        removeitem ITEM_BIG_PEARL;
    );

    CompactItemsInBagPocket(POCKET_ITEMS);

    EXPECT_EQ(pocket->itemSlots[0].itemId, ITEM_NUGGET);
    EXPECT_EQ(pocket->itemSlots[0].quantity, 1);
    EXPECT_EQ(pocket->itemSlots[1].itemId, ITEM_PEARL);
    EXPECT_EQ(pocket->itemSlots[1].quantity, 1);
    EXPECT_EQ(pocket->itemSlots[2].itemId, ITEM_TINY_MUSHROOM);
    EXPECT_EQ(pocket->itemSlots[2].quantity, 1);
    EXPECT_EQ(pocket->itemSlots[3].itemId, ITEM_NONE);
    EXPECT_EQ(pocket->itemSlots[4].itemId, ITEM_NONE);
    EXPECT_EQ(pocket->itemSlots[5].itemId, ITEM_NONE);
    EXPECT_EQ(pocket->itemSlots[6].itemId, ITEM_NONE);
}
