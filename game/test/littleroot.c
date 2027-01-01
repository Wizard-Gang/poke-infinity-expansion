#include "global.h"
#include "event_data.h"
#include "item.h"
#include "test/overworld_script.h"
#include "constants/maps.h"

#if !IS_FRLG
TEST("A new game leaves the truck for Mom's welcome, with no travel gear")
{
    u8 gender;
    PARAMETRIZE { gender = MALE; }
    PARAMETRIZE { gender = FEMALE; }

    // Each character starts a separate new game.
    InitEventData();
    ClearBag();
    gSaveBlock1Ptr->registeredItem = ITEM_NONE;
    gSaveBlock2Ptr->playerGender = gender;
    // These follow the lockall in InsideOfTruck_EventScript_SetIntroFlags, which needs a loaded map.
    if (gender == MALE)
        RUN_OVERWORLD_SCRIPT(goto InsideOfTruck_EventScript_SetIntroFlagsMale;);
    else
        RUN_OVERWORLD_SCRIPT(goto InsideOfTruck_EventScript_SetIntroFlagsFemale;);

    EXPECT_EQ(gSaveBlock1Ptr->dynamicWarp.mapGroup, MAP_GROUP(MAP_LITTLEROOT_TOWN));
    EXPECT_EQ(gSaveBlock1Ptr->dynamicWarp.mapNum, MAP_NUM(MAP_LITTLEROOT_TOWN));
    EXPECT_EQ(gSaveBlock1Ptr->dynamicWarp.x, gender == MALE ? 3 : 12);
    EXPECT_EQ(gSaveBlock1Ptr->dynamicWarp.y, 10);

    // Mom waits outside, and the clock, the rival and the twin are still to come.
    EXPECT_EQ(VarGet(VAR_LITTLEROOT_INTRO_STATE), gender == MALE ? 1 : 2);
    EXPECT_EQ(VarGet(VAR_LITTLEROOT_HOUSES_STATE_BRENDAN), gender == MALE ? 1 : 0);
    EXPECT_EQ(VarGet(VAR_LITTLEROOT_HOUSES_STATE_MAY), gender == MALE ? 0 : 1);
    EXPECT_EQ(VarGet(VAR_LITTLEROOT_TOWN_STATE), 0);
    EXPECT_EQ(VarGet(VAR_LITTLEROOT_RIVAL_STATE), 0);
    EXPECT(!FlagGet(FLAG_SET_WALL_CLOCK));
    EXPECT(!FlagGet(FLAG_MET_RIVAL_MOM));

    EXPECT(!FlagGet(FLAG_SYS_B_DASH));
    EXPECT(!FlagGet(FLAG_RECEIVED_RUNNING_SHOES));
    EXPECT(!FlagGet(FLAG_RECEIVED_BIKE));
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_MACH_BIKE), 0);
    EXPECT_EQ(gSaveBlock1Ptr->registeredItem, ITEM_NONE);
}
#endif
