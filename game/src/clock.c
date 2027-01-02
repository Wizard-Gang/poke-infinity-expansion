#include "global.h"
#include "berry.h"
#include "clock.h"
#include "dewford_trend.h"
#include "event_data.h"
#include "field_specials.h"
#include "field_weather.h"
#include "lottery_corner.h"
#include "main.h"
#include "mass_outbreak.h"
#include "overworld.h"
#include "pokerus.h"
#include "random.h"
#include "rtc.h"
#include "time_events.h"
#include "tv.h"
#include "wallclock.h"
#include "constants/form_change_types.h"
#include "apricorn_tree.h"

const struct ClockProfile gClockProfile =
{
    .morning = MORNING_HOUR_BEGIN * 60,
    .day = DAY_HOUR_BEGIN * 60,
    .evening = EVENING_HOUR_BEGIN * 60,
    .night = NIGHT_HOUR_BEGIN * 60,
    .encounters = OW_TIME_OF_DAY_ENCOUNTERS,
    .evolution = { TIME_MORNING, TIME_DAY, TIME_EVENING, TIME_NIGHT },
    .daily = DoDailyEvents,
};

enum TimeOfDay ClockPhase(const struct ClockProfile *profile, u32 minute)
{
    if (minute < profile->morning || minute >= profile->night)
        return TIME_NIGHT;
    if (minute < profile->day)
        return TIME_MORNING;
    return minute < profile->evening ? TIME_DAY : TIME_EVENING;
}

enum TimeOfDay ClockEncounter(const struct ClockProfile *profile, enum TimeOfDay phase)
{
    return profile->encounters ? phase : TIME_OF_DAY_DEFAULT;
}

enum TimeOfDay ClockEvolution(const struct ClockProfile *profile, enum TimeOfDay phase)
{
    return profile->evolution[phase];
}

static void UpdatePerMinute(struct Time *localTime);

void InitTimeBasedEvents(void)
{
    FlagSet(FLAG_SYS_CLOCK_SET);
    RtcCalcLocalTime();
    gSaveBlock2Ptr->lastBerryTreeUpdate = gLocalTime;
    VarSet(VAR_DAYS, gLocalTime.days);
}

void DoTimeBasedEvents(void)
{
    if (FlagGet(FLAG_SYS_CLOCK_SET) && !InPokemonCenter()
     && !(RtcGetErrorStatus() & (RTC_INIT_ERROR | RTC_ERR_FLAG_MASK)))
    {
        RtcCalcLocalTime();
        ClockAdvance(&gClockProfile, GetVarPointer(VAR_DAYS), gLocalTime.days, RtcGetErrorStatus());
        UpdatePerMinute(&gLocalTime);
    }
}

void UpdateDailySeed(void)
{
    gSaveBlock1Ptr->dailySeed = Random32();
}

void DoDailyEvents(u32 daysSince)
{
    ClearDailyFlags();
    UpdateDailySeed();
    UpdateMassOutbreakDaysLeft(daysSince);
    UpdateDewfordTrendPerDay(daysSince);
    UpdateTVShowsPerDay(daysSince);
    UpdateWeatherPerDay(daysSince);
    UpdatePartyPokerusTime(daysSince);
    UpdateBirchState(daysSince);
    UpdateFrontierManiac(daysSince);
    UpdateFrontierGambler(daysSince);
    SetShoalItemFlag(daysSince);
    if (!OW_USE_DAILY_SEED_FOR_VANILLA_VARIABLES)
    {
        UpdateMirageRnd(daysSince);
        SetRandomLotteryNumber(daysSince);
    }
    UpdateDaysPassedSinceFormChange(daysSince);
    DailyResetApricornTrees();
}

// The local epoch starts on Saturday. Sunday starts a new week.
// Coalesce missed periods into one callback per cadence. Never rewind a slot.
void ClockAdvance(const struct ClockProfile *profile, u16 *savedDay, s32 today, u16 errors)
{
    if (profile == NULL || (errors & (RTC_INIT_ERROR | RTC_ERR_FLAG_MASK))
     || today <= *savedDay || today > 32767)
        return;

    u32 previous = *savedDay;
    u32 weeks = (today + WEEKDAY_SAT) / WEEKDAY_COUNT - (previous + WEEKDAY_SAT) / WEEKDAY_COUNT;
    *savedDay = today;
    if (profile->daily != NULL)
        profile->daily(today - previous);
    if (weeks && profile->weekly != NULL)
        profile->weekly(weeks);
}

bool32 ClockWorks(s32 minute, u16 errors)
{
    return minute >= 0 && !(errors & (RTC_INIT_ERROR | RTC_ERR_FLAG_MASK));
}

// Whether a wait of `length` minutes is over. After the clock went back, a wait starts again
// instead of lasting longer than its full length. Without a clock nothing changes.
bool32 ClockWaitOver(u32 *until, u32 length, s32 minute, u16 errors)
{
    if (!ClockWorks(minute, errors))
        return FALSE;
    if (*until > minute + length)
        *until = minute + length;
    return minute >= *until;
}

static void UpdatePerMinute(struct Time *localTime)
{
    struct Time difference;
    int minutes;

    CalcTimeDifference(&difference, &gSaveBlock2Ptr->lastBerryTreeUpdate, localTime);
    minutes = 24 * 60 * difference.days + 60 * difference.hours + difference.minutes;
    if (minutes != 0)
    {
        if (minutes >= 0)
        {
            BerryTreeTimeUpdate(minutes);
            gSaveBlock2Ptr->lastBerryTreeUpdate = *localTime;
        }
    }
}

void FormChangeTimeUpdate()
{
    s32 i;
    for (i = 0; i < PARTY_SIZE; i++)
    {
        TryFormChange(&gParties[B_TRAINER_PLAYER][i], FORM_CHANGE_TIME_OF_DAY, B_TRAINER_PLAYER);
    }
}

static void ReturnFromStartWallClock(void)
{
    InitTimeBasedEvents();
    SetMainCallback2(CB2_ReturnToFieldContinueScriptPlayMapMusic);
}

void StartWallClock(void)
{
    SetMainCallback2(CB2_StartWallClock);
    gMain.savedCallback = ReturnFromStartWallClock;
}
