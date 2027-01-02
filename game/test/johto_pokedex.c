#include "global.h"
#include "event_data.h"
#include "pokedex.h"
#include "pokemon.h"
#include "test/test.h"

// Run with BUILD=heartgold. The other games have other regional lists.
#if IS_HGSS

static void CatchJohtoListExcept(enum NationalDexOrder missing)
{
    ResetPokedex();
    for (u32 i = 1; i < JOHTO_DEX_COUNT; i++)
    {
        enum NationalDexOrder dexNum = JohtoToNationalOrder(i);

        if (dexNum != NATIONAL_DEX_MEW && dexNum != NATIONAL_DEX_CELEBI && dexNum != missing)
        {
            GetSetPokedexFlag(dexNum, FLAG_SET_SEEN);
            GetSetPokedexFlag(dexNum, FLAG_SET_CAUGHT);
        }
    }
}

TEST("The Johto Pokédex lists 256 different Pokémon")
{
    EXPECT_EQ(JOHTO_DEX_COUNT - 1, 256);
    EXPECT_EQ(REGIONAL_DEX_COUNT, JOHTO_DEX_COUNT);
    for (u32 i = 1; i < JOHTO_DEX_COUNT; i++)
    {
        enum NationalDexOrder dexNum = RegionalToNationalOrder(i);

        EXPECT_NE(dexNum, NATIONAL_DEX_NONE);
        // A Pokémon that is listed twice would come back with its first number.
        EXPECT_EQ(NationalToRegionalOrder(dexNum), i);
        EXPECT_EQ(SpeciesToRegionalPokedexNum(NationalPokedexNumToSpecies(dexNum)), i);
        EXPECT(IsSpeciesInRegionalDex(NationalPokedexNumToSpecies(dexNum)));
    }
    EXPECT_EQ(RegionalToNationalOrder(0), NATIONAL_DEX_NONE);
    EXPECT_EQ(RegionalToNationalOrder(JOHTO_DEX_COUNT), NATIONAL_DEX_NONE);
}

TEST("The Johto Pokédex has the numbers of HeartGold and SoulSilver")
{
    enum Species species;
    u32 number;

    PARAMETRIZE { species = SPECIES_CHIKORITA; number = 1; }
    PARAMETRIZE { species = SPECIES_PIDGEY; number = 10; }
    PARAMETRIZE { species = SPECIES_PIKACHU; number = 22; }
    PARAMETRIZE { species = SPECIES_UNOWN; number = 61; }
    PARAMETRIZE { species = SPECIES_NIDOKING; number = 100; }
    // The five that HeartGold and SoulSilver added to the older list
    PARAMETRIZE { species = SPECIES_YANMEGA; number = 102; }
    PARAMETRIZE { species = SPECIES_AMBIPOM; number = 124; }
    PARAMETRIZE { species = SPECIES_LICKILICKY; number = 181; }
    PARAMETRIZE { species = SPECIES_TANGROWTH; number = 183; }
    PARAMETRIZE { species = SPECIES_MAMOSWINE; number = 197; }
    PARAMETRIZE { species = SPECIES_BULBASAUR; number = 231; }
    PARAMETRIZE { species = SPECIES_TYRANITAR; number = 251; }
    PARAMETRIZE { species = SPECIES_CELEBI; number = 256; }

    FlagClear(FLAG_SYS_NATIONAL_DEX);
    EXPECT_EQ(SpeciesToRegionalPokedexNum(species), number);
    EXPECT_EQ(SpeciesToPokedexNum(species), number);
}

TEST("A Pokémon outside the Johto Pokédex has no number in it")
{
    enum Species species;

    PARAMETRIZE { species = SPECIES_TREECKO; }
    PARAMETRIZE { species = SPECIES_MAGNEZONE; }
    PARAMETRIZE { species = SPECIES_SYLVEON; }

    FlagClear(FLAG_SYS_NATIONAL_DEX);
    EXPECT_EQ(SpeciesToRegionalPokedexNum(species), 0);
    EXPECT(!IsSpeciesInRegionalDex(species));
    EXPECT_EQ(SpeciesToPokedexNum(species), 0xFFFF);
}

TEST("The Johto Pokédex is complete without Mew and Celebi only")
{
    CatchJohtoListExcept(NATIONAL_DEX_NONE);
    EXPECT_EQ(GetRegionalPokedexCount(FLAG_GET_SEEN), 254);
    EXPECT_EQ(GetRegionalPokedexCount(FLAG_GET_CAUGHT), 254);
    EXPECT(HasAllRegionalMons());

    CatchJohtoListExcept(NATIONAL_DEX_LUGIA);
    EXPECT_EQ(GetRegionalPokedexCount(FLAG_GET_CAUGHT), 253);
    EXPECT(!HasAllRegionalMons());

    // One that is not listed does not count.
    GetSetPokedexFlag(NATIONAL_DEX_TREECKO, FLAG_SET_CAUGHT);
    EXPECT_EQ(GetRegionalPokedexCount(FLAG_GET_CAUGHT), 253);
    EXPECT(!HasAllRegionalMons());
    ResetPokedex();
}

#endif // IS_HGSS
