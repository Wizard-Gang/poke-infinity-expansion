#include "global.h"
#include "apricorn_tree.h"
#include "clock.h"
#include "event_data.h"
#include "field_specials.h"
#include "load_save.h"
#include "new_game.h"
#include "overworld.h"
#include "rtc.h"
#include "test/test.h"

// Run with BUILD=heartgold. In Emerald the clock on the bedroom wall starts the daily events.
#if IS_HGSS

// As if the last player had set another time and had played for a while.
static void StartNewGame(void)
{
    FlagClear(FLAG_SYS_CLOCK_SET);
    VarSet(VAR_DAYS, 0);
    RtcCalcLocalTimeOffset(3, 5, 30, 0);
    NewGameInitData();
}

TEST("A new Johto game goes by the clock of the machine and starts the daily events")
{
    static const struct Time none = {0};
    struct SiiRtcInfo machine;

    StartNewGame();
    EXPECT(FlagGet(FLAG_SYS_CLOCK_SET));
    EXPECT_EQ(memcmp(&gSaveBlock2Ptr->localTimeOffset, &none, sizeof(none)), 0);

    RtcCalcLocalTime();
    RtcGetInfo(&machine);
    EXPECT_EQ(gLocalTime.days, RtcGetDayCount(&machine));
    EXPECT_EQ(gLocalTime.hours, ConvertBcdToBinary(machine.hour));
    EXPECT_EQ(VarGet(VAR_DAYS), gLocalTime.days);
}

TEST("An Apricorn tree in a new Johto game is full again on the next day")
{
    s32 today;

    StartNewGame();
    ASSUME(!InPokemonCenter());
    SetApricornTreePicked(APRICORN_TREE_ROUTE29);
    RtcCalcLocalTime();
    today = gLocalTime.days;

    RtcCalcLocalTimeOffset(today, 23, 59, 0);
    DoTimeBasedEvents();
    EXPECT(IsApricornTreePicked(APRICORN_TREE_ROUTE29));

    RtcCalcLocalTimeOffset(today + 1, 0, 1, 0);
    DoTimeBasedEvents();
    EXPECT(!IsApricornTreePicked(APRICORN_TREE_ROUTE29));
    EXPECT_EQ(VarGet(VAR_DAYS), today + 1);
}

TEST("A new Johto game resets only a clock that does not work")
{
    EXPECT(!NewGameResetsClock(0));
    EXPECT(!NewGameResetsClock(RTC_INIT_WARNING));
    EXPECT(NewGameResetsClock(RTC_INIT_ERROR));
    EXPECT(NewGameResetsClock(RTC_ERR_POWER_FAILURE));
    EXPECT(NewGameResetsClock(RTC_ERR_INVALID_DAY));
}

#endif // IS_HGSS
