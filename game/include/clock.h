#ifndef GUARD_CLOCK_H
#define GUARD_CLOCK_H

#include "rtc.h"

struct ClockProfile
{
    u16 morning, day, evening, night; // Minutes since midnight, in ascending order.
    bool8 encounters;
    enum TimeOfDay evolution[TIMES_OF_DAY_COUNT];
    void (*daily)(u32 elapsedDays);
    void (*weekly)(u32 elapsedWeeks);
};

extern const struct ClockProfile gClockProfile;
enum TimeOfDay ClockPhase(const struct ClockProfile *profile, u32 minute);
enum TimeOfDay ClockEncounter(const struct ClockProfile *profile, enum TimeOfDay phase);
enum TimeOfDay ClockEvolution(const struct ClockProfile *profile, enum TimeOfDay phase);
void ClockAdvance(const struct ClockProfile *profile, u16 *savedDay, s32 today, u16 errors);
bool32 ClockWorks(s32 minute, u16 errors);
bool32 ClockWaitOver(u32 *until, u32 length, s32 minute, u16 errors);

void InitTimeBasedEvents(void);
void DoTimeBasedEvents(void);
void FormChangeTimeUpdate();
void UpdateDailySeed(void);
void DoDailyEvents(u32 daysSince); //Should only be called outside of clock.c for debug purposes

#endif // GUARD_CLOCK_H
