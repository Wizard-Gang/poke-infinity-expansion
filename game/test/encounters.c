#include "global.h"
#include "overworld.h"
#include "rtc.h"
#include "wild_encounter.h"
#include "constants/map_groups.h"
#include "constants/wild_encounter.h"
#include "test/test.h"

// Run with BUILD=heartgold. The other games have one table per map.
#if IS_HGSS

#define FIRST_HOUR 1 // SetTimeOfDay reads 0 as "no override", so 24 stands for midnight.
#define LAST_HOUR  24

static const u8 sLandSlotChances[NUM_LAND_MONS_ENCOUNTER_SLOTS] = {20, 20, 10, 10, 10, 10, 5, 5, 4, 4, 1, 1};

static const struct WildPokemonInfo *TableOf(u32 headerId, enum TimeOfDay time, enum WildPokemonArea area)
{
    const struct WildEncounterTypes *types = &gWildMonHeaders[headerId].encounterTypes[time];

    switch (area)
    {
    case WILD_AREA_WATER:
        return types->waterMonsInfo;
    case WILD_AREA_ROCKS:
        return types->rockSmashMonsInfo;
    case WILD_AREA_FISHING:
        return types->fishingMonsInfo;
    case WILD_AREA_HIDDEN:
        return types->hiddenMonsInfo;
    default:
        return types->landMonsInfo;
    }
}

static const struct WildPokemonInfo *TableAt(u32 headerId, u32 hour, enum WildPokemonArea area)
{
    SetTimeOfDay(hour);
    return TableOf(headerId, GetTimeOfDayForEncounters(headerId, area), area);
}

static void GoTo(u32 map)
{
    gSaveBlock1Ptr->location.mapGroup = MAP_GROUP(map);
    gSaveBlock1Ptr->location.mapNum = MAP_NUM(map);
}

static u32 ChanceOf(const struct WildPokemonInfo *table, enum Species species)
{
    u32 chance = 0;

    for (u32 i = 0; i < NUM_LAND_MONS_ENCOUNTER_SLOTS; i++)
    {
        if (table->wildPokemon[i].species == species)
            chance += sLandSlotChances[i];
    }
    return chance;
}

TEST("Encounter tables on Route 29 follow the hour, and Hoothoot is common only at night")
{
    u32 headerId;
    const struct WildPokemonInfo *morning, *day, *night;

    GoTo(MAP_ROUTE29);
    headerId = GetCurrentMapWildMonHeaderId();
    ASSUME(headerId != HEADER_NONE);
    morning = TableAt(headerId, MORNING_HOUR_BEGIN, WILD_AREA_LAND);
    day = TableAt(headerId, DAY_HOUR_BEGIN, WILD_AREA_LAND);
    night = TableAt(headerId, NIGHT_HOUR_BEGIN, WILD_AREA_LAND);

    EXPECT_NE(morning, day);
    EXPECT_NE(day, night);
    EXPECT_NE(morning, night);
    EXPECT_EQ(ChanceOf(morning, SPECIES_HOOTHOOT), 0);
    EXPECT_EQ(ChanceOf(day, SPECIES_HOOTHOOT), 0);
    EXPECT_EQ(ChanceOf(night, SPECIES_HOOTHOOT), 85);
    for (u32 hour = FIRST_HOUR; hour <= LAST_HOUR; hour++)
    {
        const struct WildPokemonInfo *expected = night;

        if (hour >= MORNING_HOUR_BEGIN && hour < DAY_HOUR_BEGIN)
            expected = morning;
        else if (hour >= DAY_HOUR_BEGIN && hour < NIGHT_HOUR_BEGIN)
            expected = day; // The evening has no table of its own.
        EXPECT_EQ(TableAt(headerId, hour, WILD_AREA_LAND), expected);
    }
    SetTimeOfDay(0);
}

TEST("Encounter tables on Routes 30 and 31 have Spinarak at night and Ledyba in the morning")
{
    static const u16 maps[] = {MAP_ROUTE30, MAP_ROUTE31};

    for (u32 i = 0; i < ARRAY_COUNT(maps); i++)
    {
        u32 headerId;
        const struct WildPokemonInfo *morning, *night;

        GoTo(maps[i]);
        headerId = GetCurrentMapWildMonHeaderId();
        ASSUME(headerId != HEADER_NONE);
        morning = TableAt(headerId, MORNING_HOUR_BEGIN, WILD_AREA_LAND);
        night = TableAt(headerId, NIGHT_HOUR_BEGIN, WILD_AREA_LAND);

        EXPECT_NE(morning, night);
        EXPECT_EQ(ChanceOf(morning, SPECIES_SPINARAK), 0);
        EXPECT_GT(ChanceOf(morning, SPECIES_LEDYBA), 0);
        EXPECT_EQ(ChanceOf(night, SPECIES_SPINARAK), 15);
        EXPECT_EQ(ChanceOf(night, SPECIES_LEDYBA), 0);
        EXPECT_EQ(TableAt(headerId, DAY_HOUR_BEGIN, WILD_AREA_LAND), morning);
        // Water and fishing have no night table, so they keep the other one.
        EXPECT_NE(TableAt(headerId, NIGHT_HOUR_BEGIN, WILD_AREA_WATER), NULL);
        EXPECT_NE(TableAt(headerId, NIGHT_HOUR_BEGIN, WILD_AREA_FISHING), NULL);
    }
    SetTimeOfDay(0);
}

static bool32 HasNightTable(u32 headerId)
{
    static const u16 maps[] = {MAP_ROUTE29, MAP_ROUTE30, MAP_ROUTE31};

    for (u32 i = 0; i < ARRAY_COUNT(maps); i++)
    {
        if (gWildMonHeaders[headerId].mapGroup == MAP_GROUP(maps[i]) && gWildMonHeaders[headerId].mapNum == MAP_NUM(maps[i]))
            return TRUE;
    }
    return FALSE;
}

TEST("Encounter tables of every other map are the same at each hour and none goes missing")
{
    static const u8 areas[] = {WILD_AREA_LAND, WILD_AREA_WATER, WILD_AREA_ROCKS, WILD_AREA_FISHING, WILD_AREA_HIDDEN};
    static const u8 hours[] = {MORNING_HOUR_BEGIN, DAY_HOUR_BEGIN, EVENING_HOUR_BEGIN, NIGHT_HOUR_BEGIN};
    u32 maps = 0, tables = 0, missing = 0, changed = 0;

    for (u32 i = 0; gWildMonHeaders[i].mapGroup != MAP_GROUP(MAP_UNDEFINED); i++)
    {
        u32 found = 0;

        if (HasNightTable(i))
            continue;
        maps++;
        for (u32 j = 0; j < ARRAY_COUNT(areas); j++)
        {
            const struct WildPokemonInfo *only = TableOf(i, OW_TIME_OF_DAY_FALLBACK, areas[j]);

            found += only != NULL;
            for (u32 k = 0; k < ARRAY_COUNT(hours); k++)
            {
                changed += TableAt(i, hours[k], areas[j]) != only;
                changed += TableOf(i, k, areas[j]) != only; // The Pokédex reads the header directly.
            }
        }
        tables += found;
        missing += found == 0;
    }
    SetTimeOfDay(0);
    EXPECT_GT(maps, 1);
    EXPECT_GT(tables, maps);
    EXPECT_EQ(missing, 0);
    EXPECT_EQ(changed, 0);
}

TEST("Encounter lookups on a map without wild Pokémon find nothing at any hour")
{
    GoTo(MAP_NEW_BARK_TOWN_HOUSE1_2F);
    ASSUME(GetCurrentMapWildMonHeaderId() == HEADER_NONE);
    for (u32 hour = FIRST_HOUR; hour <= LAST_HOUR; hour++)
    {
        SetTimeOfDay(hour);
        EXPECT_EQ(GetTimeOfDayForEncounters(HEADER_NONE, WILD_AREA_LAND), OW_TIME_OF_DAY_FALLBACK);
        EXPECT(!DoesCurrentMapHaveFishingMons());
    }
    SetTimeOfDay(0);
}

#endif
