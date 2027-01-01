#include "global.h"
#include "event_data.h"
#include "pokedex.h"
#include "test/test.h"

static void CatchUpTo(enum NationalDexOrder last)
{
    for (enum NationalDexOrder i = 1; i <= last; i++)
    {
        if (i != NATIONAL_DEX_MEW && i != NATIONAL_DEX_LUGIA && i != NATIONAL_DEX_HO_OH
         && i != NATIONAL_DEX_CELEBI && i != NATIONAL_DEX_JIRACHI && i != NATIONAL_DEX_DEOXYS)
            GetSetPokedexFlag(i, FLAG_SET_CAUGHT);
    }
}

TEST("The Hoenn and Kanto Pokédex list 202 and 151 Pokémon")
{
    ASSUME(!IS_HGSS);
    EXPECT_EQ(HOENN_DEX_COUNT - 1, 202);
    EXPECT_EQ(KANTO_DEX_COUNT - 1, 151);
}

TEST("The National Pokédex is complete with the 380 Pokémon that need no event")
{
    ASSUME(!IS_HGSS);
    ResetPokedex();
    CatchUpTo(NATIONAL_DEX_GROUDON);
    EXPECT(!HasAllMons());
    EXPECT(!HasAllHoennMons());
    CatchUpTo(NATIONAL_DEX_DEOXYS);
    EXPECT(HasAllMons());
    EXPECT(HasAllHoennMons());
    EXPECT(HasAllKantoMons());
}
