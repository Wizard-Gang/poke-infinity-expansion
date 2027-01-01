#include "global.h"
#include "event_data.h"
#include "starter_choose.h"
#include "test/overworld_script.h"
#include "test/test.h"

TEST("The chosen starter's special names the partner that the story recorded")
{
    static const u16 sChosen[] =
    {
#if IS_FRLG
        SPECIES_BULBASAUR, SPECIES_SQUIRTLE, SPECIES_CHARMANDER,
#else
        SPECIES_TREECKO, SPECIES_TORCHIC, SPECIES_MUDKIP,
#endif
    };
    u32 choice = 0;
    for (u32 i = 0; i < ARRAY_COUNT(sChosen); i++)
        PARAMETRIZE { choice = i; }

    VarSet(VAR_STARTER_MON, choice);
    RUN_OVERWORLD_SCRIPT(
        specialvar VAR_RESULT, GetChosenStarter;
    );
    EXPECT_EQ(gSpecialVar_Result, sChosen[choice]);
    EXPECT_EQ(GetStarterPokemon(ARRAY_COUNT(sChosen)), sChosen[0]);
}
