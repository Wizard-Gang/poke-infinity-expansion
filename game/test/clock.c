#include "global.h"
#include "clock.h"
#include "test/test.h"

static const struct ClockProfile early =
{
    .morning = 301, .day = 550, .evening = 1010, .night = 1199,
    .encounters = TRUE,
    .evolution = { TIME_DAY, TIME_DAY, TIME_NIGHT, TIME_NIGHT },
};

static const struct ClockProfile late =
{
    .morning = 420, .day = 660, .evening = 1140, .night = 1320,
    .encounters = FALSE,
    .evolution = { TIME_MORNING, TIME_DAY, TIME_EVENING, TIME_NIGHT },
};

TEST("Clock profiles change at the exact minute and preserve night across midnight")
{
    const struct ClockProfile *profiles[] = { &early, &late };
    for (u32 i = 0; i < ARRAY_COUNT(profiles); i++)
    {
        const struct ClockProfile *p = profiles[i];
        u32 boundaries[] = { p->morning, p->day, p->evening, p->night };
        for (u32 phase = 0; phase < ARRAY_COUNT(boundaries); phase++)
        {
            EXPECT_EQ(ClockPhase(p, boundaries[phase] - 1), phase ? phase - 1 : TIME_NIGHT);
            EXPECT_EQ(ClockPhase(p, boundaries[phase]), phase);
            EXPECT_EQ(ClockEncounter(p, phase), i ? TIME_OF_DAY_DEFAULT : phase);
            EXPECT_EQ(ClockEvolution(p, phase), i ? phase : (phase < TIME_EVENING ? TIME_DAY : TIME_NIGHT));
        }
        EXPECT_EQ(ClockPhase(p, 1439), TIME_NIGHT);
        EXPECT_EQ(ClockPhase(p, 0), TIME_NIGHT);
    }
}

static u32 dailyCalls, weeklyCalls, days, weeks;

static void Daily(u32 count)
{
    dailyCalls++;
    days = count;
}

static void Weekly(u32 count)
{
    weeklyCalls++;
    weeks = count;
}

TEST("Clock schedules coalesce missed days and Sundays without replay across slots")
{
    struct ClockProfile profile = early;
    profile.daily = Daily;
    profile.weekly = Weekly;
    u16 first = 6, second = 6;
    dailyCalls = weeklyCalls = 0;
    ClockAdvance(&profile, &first, 7, 0);
    EXPECT_EQ(dailyCalls, 1);
    EXPECT_EQ(weeklyCalls, 0);
    ClockAdvance(&profile, &first, 8, 0);
    EXPECT_EQ(dailyCalls, 2);
    EXPECT_EQ(weeklyCalls, 1);
    EXPECT_EQ(first, 8);
    u16 reloaded = first;
    ClockAdvance(&profile, &reloaded, 8, 0);
    ClockAdvance(&profile, &reloaded, 6, 0);
    ClockAdvance(&profile, &reloaded, 8, 0);
    ClockAdvance(&profile, &reloaded, 30, RTC_ERR_POWER_FAILURE);
    ClockAdvance(&profile, &reloaded, 30, RTC_INIT_ERROR);
    ClockAdvance(NULL, &second, 30, 0);
    EXPECT_EQ(reloaded, 8);
    EXPECT_EQ(second, 6);
    EXPECT_EQ(dailyCalls, 2);
    EXPECT_EQ(weeklyCalls, 1);
    ClockAdvance(&profile, &reloaded, 24, 0);
    EXPECT_EQ(dailyCalls, 3);
    EXPECT_EQ(weeklyCalls, 2);
    EXPECT_EQ(days, 16);
    EXPECT_EQ(weeks, 2);
    EXPECT_EQ(reloaded, 24);
    EXPECT_EQ(second, 6);
    EXPECT_EQ(ClockEncounter(&gClockProfile, TIME_NIGHT), GAME_HAS_TIME_ENCOUNTERS ? TIME_NIGHT : TIME_OF_DAY_DEFAULT);
}
