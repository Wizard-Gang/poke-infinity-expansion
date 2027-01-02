#ifndef GUARD_POKEDEX_AREA_SCREEN_H
#define GUARD_POKEDEX_AREA_SCREEN_H

#include "rtc.h"

extern u8 gAreaTimeOfDay;

enum PokedexAreaScreenState
{
    DEX_SHOW_AREA_SCREEN,
    DEX_UPDATE_AREA_SCREEN
};

void DisplayPokedexAreaScreen(enum Species species, u8 *screenSwitchState, enum TimeOfDay timeOfDay, enum PokedexAreaScreenState areaState);

#if TESTING
struct TestPokedexAreas
{
    u32 numRoutes;
    u32 numMarkers;
    mapsec_u16_t route;
    mapsec_u16_t marker;
};

void TestFindMapsWithMon(enum Species species, struct TestPokedexAreas *areas);
#endif

#endif // GUARD_POKEDEX_AREA_SCREEN_H
