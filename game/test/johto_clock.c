#include "global.h"
#include "apricorn_tree.h"
#include "clock.h"
#include "datetime.h"
#include "event_data.h"
#include "field_specials.h"
#include "load_save.h"
#include "new_game.h"
#include "overworld.h"
#include "rtc.h"
#include "constants/siirtc.h"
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

// Zeller's congruence, which starts the week on Saturday. The engine has its own calendar.
static enum Weekday RealWeekday(u32 year, u32 month, u32 day)
{
    if (month < 3)
    {
        month += 12;
        year--;
    }
    return ((day + 13 * (month + 1) / 5 + year + year / 4 - year / 100 + year / 400) + WEEKDAY_SAT) % WEEKDAY_COUNT;
}

TEST("The test knows the weekday of a date")
{
    EXPECT_EQ(RealWeekday(2000, 1, 1), WEEKDAY_SAT);
    EXPECT_EQ(RealWeekday(2024, 2, 29), WEEKDAY_THU);
    EXPECT_EQ(RealWeekday(2027, 1, 3), WEEKDAY_SUN);
}

TEST("A new Johto game goes by the clock of the machine and starts the daily events")
{
    struct SiiRtcInfo machine;
    struct DateTime date;
    u32 year, month, day;

    StartNewGame();
    EXPECT(FlagGet(FLAG_SYS_CLOCK_SET));

    RtcCalcLocalTime();
    EXPECT_EQ(VarGet(VAR_DAYS), gLocalTime.days);
    ConvertTimeToDateTime(&date, &gLocalTime);
    RtcGetInfo(&machine);
    year = 2000 + ConvertBcdToBinary(machine.year);
    month = ConvertBcdToBinary(machine.month);
    day = ConvertBcdToBinary(machine.day);
    EXPECT_EQ(date.year, year);
    EXPECT_EQ(date.month, month);
    EXPECT_EQ(date.day, day);
    EXPECT_EQ(date.hour, ConvertBcdToBinary(machine.hour));
    EXPECT_EQ(GetDayOfWeek(), RealWeekday(year, month, day));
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
