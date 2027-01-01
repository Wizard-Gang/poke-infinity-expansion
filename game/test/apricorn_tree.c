#include "global.h"
#include "apricorn_tree.h"
#include "clock.h"
#include "event_data.h"
#include "item.h"
#include "load_save.h"
#include "malloc.h"
#include "new_game.h"
#include "save.h"
#include "test/test.h"

// Run with BUILD=heartgold. The other games have no Apricorn trees.
#if APRICORN_TREE_COUNT > 0

// The script picks the tree that the player faces.
static void Pick(u32 id)
{
    gSelectedObjectEvent = 0;
    gObjectEvents[0].trainerRange_berryTreeId = id;
    ObjectEventInteractionGetApricornTreeData();
    ObjectEventInteractionPickApricornTree();
}

TEST("Apricorn trees give one Apricorn of their color a day")
{
    static const enum Item apricorns[APRICORN_TREE_COUNT] = {
        [APRICORN_TREE_ROUTE29] = ITEM_GREEN_APRICORN,
        [APRICORN_TREE_ROUTE30_SOUTH] = ITEM_GREEN_APRICORN,
        [APRICORN_TREE_ROUTE30_NORTH] = ITEM_PINK_APRICORN,
        [APRICORN_TREE_ROUTE31] = ITEM_BLACK_APRICORN,
        [APRICORN_TREE_VIOLET_CITY] = ITEM_YELLOW_APRICORN,
    };

    for (u32 id = 1; id < APRICORN_TREE_COUNT; id++)
    {
        ClearBag();
        EXPECT(!IsApricornTreePicked(id));
        Pick(id);
        EXPECT_EQ(gSpecialVar_0x8004, apricorns[id]);
        EXPECT_EQ(gSpecialVar_0x8005, 1);
        EXPECT_EQ(gSpecialVar_0x8006, TRUE);
        EXPECT_EQ(CountTotalItemQuantityInBag(apricorns[id]), 1);
        EXPECT(IsApricornTreePicked(id));

        Pick(id);
        EXPECT_EQ(gSpecialVar_0x8005, 0);
        EXPECT_EQ(gSpecialVar_0x8006, FALSE);
        EXPECT_EQ(CountTotalItemQuantityInBag(apricorns[id]), 1);
        for (u32 other = id + 1; other < APRICORN_TREE_COUNT; other++)
            EXPECT(!IsApricornTreePicked(other));
    }
}

TEST("Apricorn trees stay empty after loading and are full again on the next day")
{
    struct SaveBlock1 *backup;
    u16 savedDay = 10;

    ASSUME(gFlashMemoryPresent);
    backup = Alloc(sizeof(*backup));
    *backup = *gSaveBlock1Ptr;
    Save_ResetSaveCounters();
    NewGameInitData();
    VarSet(APRICORN_TREE_VARS_START - 1, 0xFFFF);
    VarSet(APRICORN_TREE_VARS_START + NUM_APRICORN_TREE_VARS, 0xFFFF);
    for (u32 id = 1; id < APRICORN_TREE_COUNT; id++)
        SetApricornTreePicked(id);

    HandleSavingData(SAVE_NORMAL);
    memset(gSaveBlock1Ptr, 0, sizeof(*gSaveBlock1Ptr));
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
    for (u32 id = 1; id < APRICORN_TREE_COUNT; id++)
        EXPECT(IsApricornTreePicked(id));

    ClockAdvance(&gClockProfile, &savedDay, 10, 0);
    EXPECT(IsApricornTreePicked(APRICORN_TREE_ROUTE29));
    ClockAdvance(&gClockProfile, &savedDay, 11, 0);
    for (u32 id = 1; id < APRICORN_TREE_COUNT; id++)
        EXPECT(!IsApricornTreePicked(id));
    EXPECT_EQ(VarGet(APRICORN_TREE_VARS_START - 1), 0xFFFF);
    EXPECT_EQ(VarGet(APRICORN_TREE_VARS_START + NUM_APRICORN_TREE_VARS), 0xFFFF);

    *gSaveBlock1Ptr = *backup;
    Free(backup);
}

TEST("Apricorn trees keep their Apricorn while the Bag is full")
{
    struct BagPocket *pocket = &gBagPockets[GetItemPocket(ITEM_GREEN_APRICORN)];

    ClearBag();
    for (u32 i = 0; i < pocket->capacity; i++)
        pocket->itemSlots[i] = (struct ItemSlot) {ITEM_POTION, 1};
    Pick(APRICORN_TREE_ROUTE29);
    EXPECT_EQ(gSpecialVar_0x8006, FALSE);
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_GREEN_APRICORN), 0);
    EXPECT(!IsApricornTreePicked(APRICORN_TREE_ROUTE29));
    ClearBag();
    Pick(APRICORN_TREE_ROUTE29);
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_GREEN_APRICORN), 1);
}

TEST("Apricorn tree numbers outside the list give nothing and mark nothing")
{
    static const u8 numbers[] = {APRICORN_TREE_NONE, APRICORN_TREE_COUNT, APRICORN_TREE_COUNT + 1, 255};

    ClearBag();
    for (u32 i = 0; i < ARRAY_COUNT(numbers); i++)
    {
        EXPECT(IsApricornTreePicked(numbers[i]));
        SetApricornTreePicked(numbers[i]);
        Pick(numbers[i]);
        EXPECT_EQ(gSpecialVar_0x8006, FALSE);
    }
    for (u32 i = 0; i < NUM_APRICORN_TREE_VARS; i++)
        EXPECT_EQ(VarGet(APRICORN_TREE_VARS_START + i), 0);
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_RED_APRICORN), 0);
}

#endif // APRICORN_TREE_COUNT > 0
