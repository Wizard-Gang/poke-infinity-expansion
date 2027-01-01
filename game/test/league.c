#include "global.h"
#include "event_data.h"
#include "event_scripts.h"
#include "script.h"
#include "test/test.h"

#if !IS_FRLG
TEST("The League guards let a trainer pass only with all eight badges")
{
    u32 missing = 0;
    for (u32 i = 0; i <= NUM_BADGES; i++)
        PARAMETRIZE { missing = i; }

    for (u32 i = 0; i < NUM_BADGES; i++)
        FlagSet(FLAG_BADGE01_GET + i);
    if (missing < NUM_BADGES)
        FlagClear(FLAG_BADGE01_GET + missing);
    RunScriptImmediately(EverGrandeCity_PokemonLeague_1F_EventScript_CheckBadges);
    EXPECT_EQ(gSpecialVar_Result, missing == NUM_BADGES);
}
#endif
