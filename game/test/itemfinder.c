#include "global.h"
#include "event_data.h"
#include "event_scripts.h"
#include "fieldmap.h"
#include "field_player_avatar.h"
#include "item.h"
#include "item_use.h"
#include "script.h"
#include "task.h"
#include "constants/event_bg.h"
#include "constants/flags.h"
#include "constants/items.h"
#include "test/test.h"

#define TEST_HIDDEN_ITEM_ID 1

static void Task_Dummy(u8 taskId) {}

static bool32 FindsItem(s32 distanceX, s32 distanceY, bool32 underfoot, bool32 taken)
{
    s16 x, y;
    u32 taskId = CreateTask(Task_Dummy, 0);
    struct BgEvent bgEvent = {0};
    struct MapEvents events = {0};
    bool32 found;

    PlayerGetDestCoords(&x, &y);
    bgEvent.x = x - MAP_OFFSET + distanceX;
    bgEvent.y = y - MAP_OFFSET + distanceY;
    bgEvent.kind = BG_EVENT_HIDDEN_ITEM;
    bgEvent.bgUnion.hiddenItem.item = ITEM_LEFTOVERS;
    bgEvent.bgUnion.hiddenItem.hiddenItemId = TEST_HIDDEN_ITEM_ID;
    bgEvent.bgUnion.hiddenItem.quantity = 1;
    bgEvent.bgUnion.hiddenItem.underfoot = underfoot;
    events.bgEventCount = 1;
    events.bgEvents = &bgEvent;

    if (taken)
        FlagSet(FLAG_HIDDEN_ITEMS_START + TEST_HIDDEN_ITEM_ID);
    else
        FlagClear(FLAG_HIDDEN_ITEMS_START + TEST_HIDDEN_ITEM_ID);
    gSpecialVar_0x8005 = ITEM_NONE;
    found = ItemfinderCheckForHiddenItems(&events, taskId);
    DestroyTask(taskId);
    FlagClear(FLAG_HIDDEN_ITEMS_START + TEST_HIDDEN_ITEM_ID);
    return found;
}

TEST("Itemfinder finds a buried item only where the player stands")
{
    EXPECT(FindsItem(0, 0, TRUE, FALSE));
    EXPECT_EQ(gSpecialVar_0x8004, FLAG_HIDDEN_ITEMS_START + TEST_HIDDEN_ITEM_ID);
    EXPECT_EQ(gSpecialVar_0x8005, ITEM_LEFTOVERS);
    EXPECT_EQ(gSpecialVar_0x8009, 1);
    EXPECT(!FindsItem(1, 0, TRUE, FALSE));
    EXPECT(!FindsItem(0, -1, TRUE, FALSE));
}

TEST("Itemfinder ignores a buried item that was dug up")
{
    EXPECT(!FindsItem(0, 0, TRUE, TRUE));
}

TEST("Itemfinder still finds ordinary hidden items from a distance")
{
    EXPECT(FindsItem(3, 2, FALSE, FALSE));
    EXPECT_EQ(gSpecialVar_0x8005, ITEM_NONE); // Picked up by hand, not by the Itemfinder
    EXPECT(FindsItem(0, 0, FALSE, FALSE));
    EXPECT(!FindsItem(8, 0, FALSE, FALSE));
}
