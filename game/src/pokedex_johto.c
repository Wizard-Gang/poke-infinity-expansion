#include "global.h"
#include "pokedex.h"
#include "pokemon.h"

// The Johto Pokédex. Other builds leave this file empty, so that their ROMs stay the same.
// The order was compared with Pokémon Heart and Soul, whose authors docs/contracts/regions.md credits.
#if IS_HGSS

static const enum NationalDexOrder sJohtoToNationalOrder[JOHTO_DEX_COUNT - 1] =
{
#define JOHTO_TO_NATIONAL(name) [JOHTO_DEX_##name - 1] = NATIONAL_DEX_##name,
    FOREACH_SPECIES_IN_JOHTO_DEX_ORDER(JOHTO_TO_NATIONAL)
#undef JOHTO_TO_NATIONAL
};

enum NationalDexOrder JohtoToNationalOrder(enum JohtoDexOrder johtoNum)
{
    if (johtoNum == JOHTO_DEX_NONE || johtoNum >= JOHTO_DEX_COUNT)
        return NATIONAL_DEX_NONE;

    return sJohtoToNationalOrder[johtoNum - 1];
}

enum JohtoDexOrder NationalToJohtoOrder(enum NationalDexOrder nationalNum)
{
    if (nationalNum == NATIONAL_DEX_NONE)
        return JOHTO_DEX_NONE;

    for (u32 i = 0; i < ARRAY_COUNT(sJohtoToNationalOrder); i++)
    {
        if (sJohtoToNationalOrder[i] == nationalNum)
            return i + 1;
    }
    return JOHTO_DEX_NONE;
}

enum JohtoDexOrder SpeciesToJohtoPokedexNum(enum Species species)
{
    return NationalToJohtoOrder(SpeciesToNationalPokedexNum(species));
}

bool32 IsSpeciesInJohtoDex(enum Species species)
{
    return SpeciesToJohtoPokedexNum(species) != JOHTO_DEX_NONE;
}

u16 GetJohtoPokedexCount(u8 caseID)
{
    u32 count = 0;

    for (u32 i = 0; i < ARRAY_COUNT(sJohtoToNationalOrder); i++)
    {
        if (GetSetPokedexFlag(sJohtoToNationalOrder[i], caseID))
            count++;
    }
    return count;
}

// Mew and Celebi are not needed.
bool16 HasAllJohtoMons(void)
{
    for (u32 i = 0; i < ARRAY_COUNT(sJohtoToNationalOrder); i++)
    {
        enum NationalDexOrder dexNum = sJohtoToNationalOrder[i];
        const struct SpeciesInfo *info = &gSpeciesInfo[NationalPokedexNumToSpecies(dexNum)];

        if (!(info->isMythical && !info->dexForceRequired) && !GetSetPokedexFlag(dexNum, FLAG_GET_CAUGHT))
            return FALSE;
    }
    return TRUE;
}

#endif // IS_HGSS
