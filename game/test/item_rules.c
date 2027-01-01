#include "global.h"
#include "bg.h"
#include "item_menu.h"
#include "fieldmap.h"
#include "item.h"
#include "item_use.h"
#include "menu.h"
#include "palette.h"
#include "sprite.h"
#include "task.h"
#include "text.h"
#include "constants/items.h"
#include "test/test.h"

// The item rules are the original games', and the same in every ROM.

#define tUsingRegisteredKeyItem data[3] // See usage in item_use.c

static void Task_Dummy(u8 taskId) {}

TEST("Items cost what they did in the original games")
{
    EXPECT_EQ(GetItemPrice(ITEM_POTION), 300);
    EXPECT_EQ(GetItemPrice(ITEM_POKE_BALL), 200);
    EXPECT_EQ(GetItemPrice(ITEM_ULTRA_BALL), 1200);
    EXPECT_EQ(GetItemPrice(ITEM_ESCAPE_ROPE), 550);
    EXPECT_EQ(GetItemPrice(ITEM_REPEL), 350);
}

TEST("Items sell for half their price")
{
    EXPECT_EQ(GetItemSellPrice(ITEM_POTION), 150);
    EXPECT_EQ(GetItemSellPrice(ITEM_ESCAPE_ROPE), 275);
    EXPECT_EQ(GetItemSellPrice(ITEM_NUGGET), 5000);
}

TEST("Fossils are key items that can't be sold")
{
    static const enum Item sFossils[] = {ITEM_HELIX_FOSSIL, ITEM_DOME_FOSSIL, ITEM_OLD_AMBER, ITEM_ROOT_FOSSIL, ITEM_CLAW_FOSSIL};

    for (u32 i = 0; i < ARRAY_COUNT(sFossils); i++)
    {
        EXPECT_EQ(GetItemPocket(sFossils[i]), POCKET_KEY_ITEMS);
        EXPECT_EQ(GetItemPrice(sFossils[i]), 0);
        EXPECT(GetItemImportance(sFossils[i]));
    }
}

TEST("An Escape Rope is used up")
{
    static const struct BgTemplate bg = {.bg = 0, .charBaseIndex = 2, .mapBaseIndex = 31};
    bool32 allowEscaping = gMapHeader.allowEscaping;
    u32 taskId;

    EXPECT_EQ(GetItemPocket(ITEM_ESCAPE_ROPE), POCKET_ITEMS);
    EXPECT(!GetItemImportance(ITEM_ESCAPE_ROPE));

    ResetPaletteFade();
    ResetTasks();
    ResetSpriteData();
    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(0, &bg, 1);
    InitStandardTextBoxWindows();
    InitTextBoxGfxAndPrinters();

    AddBagItem(ITEM_ESCAPE_ROPE, 2);
    gSpecialVar_ItemId = ITEM_ESCAPE_ROPE;
    gMapHeader.allowEscaping = TRUE;
    taskId = CreateTask(Task_Dummy, 0);
    gTasks[taskId].tUsingRegisteredKeyItem = TRUE; // Used straight from the field, without the bag's fade
    ItemUseOutOfBattle_EscapeRope(taskId);

    EXPECT(CheckBagHasItem(ITEM_ESCAPE_ROPE, 1));
    EXPECT(!CheckBagHasItem(ITEM_ESCAPE_ROPE, 2));

    DeactivateAllTextPrinters();
    ResetTasks();
    FreeAllWindowBuffers();
    gMapHeader.allowEscaping = allowEscaping;
}
