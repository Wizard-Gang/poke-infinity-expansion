#include "global.h"
#include "fieldmap.h"
#include "malloc.h"
#include "overworld.h"
#include "pokedex_area_screen.h"
#include "region_map.h"
#include "constants/characters.h"
#include "constants/map_groups.h"
#include "constants/region_map_sections.h"
#include "test/test.h"

// Run with BUILD=heartgold. The other games have no Johto map.
#if IS_HGSS

// The squares of the region map, without the frame around them.
#define FIRST_X 1
#define FIRST_Y 2
#define WIDTH   28
#define HEIGHT  15

static void StandIn(u32 map, s32 x, s32 y)
{
    gSaveBlock1Ptr->location.mapGroup = MAP_GROUP(map);
    gSaveBlock1Ptr->location.mapNum = MAP_NUM(map);
    gSaveBlock1Ptr->pos.x = x;
    gSaveBlock1Ptr->pos.y = y;
    gMapHeader = *Overworld_GetMapHeaderByGroupAndId(MAP_GROUP(map), MAP_NUM(map));
}

TEST("Johto has its own region map and Kanto keeps the one it had")
{
    u32 map, type;

    PARAMETRIZE { map = MAP_NEW_BARK_TOWN; type = REGION_MAP_JOHTO; }
    PARAMETRIZE { map = MAP_ROUTE30; type = REGION_MAP_JOHTO; }
    PARAMETRIZE { map = MAP_SPROUT_TOWER_3F; type = REGION_MAP_JOHTO; }
    PARAMETRIZE { map = MAP_PALLET_TOWN; type = REGION_MAP_KANTO; }
    PARAMETRIZE { map = MAP_ONE_ISLAND; type = REGION_MAP_SEVII123; }

    EXPECT_EQ((u32)GetRegionMapType(Overworld_GetMapHeaderByGroupAndId(MAP_GROUP(map), MAP_NUM(map))->regionMapSectionId), type);
}

TEST("Every named place of Johto covers exactly its squares of the map")
{
    struct MapHeader backup = gMapHeader;

    gMapHeader.regionMapSectionId = MAPSEC_NEW_BARK_TOWN;
    for (u32 section = MAPSEC_NEW_BARK_TOWN; section < MAPSEC_NONE; section++)
    {
        const struct RegionMapLocation *place = &gRegionMapEntries[section];
        u32 left = WIDTH, top = HEIGHT, right = 0, bottom = 0, squares = 0;

        for (u32 y = 0; y < HEIGHT; y++)
        {
            for (u32 x = 0; x < WIDTH; x++)
            {
                if (GetRegionMapSecIdAt(FIRST_X + x, FIRST_Y + y) != section)
                    continue;
                squares++;
                left = min(left, x);
                top = min(top, y);
                right = max(right, x);
                bottom = max(bottom, y);
            }
        }
        EXPECT_NE(squares, 0);
        EXPECT_EQ((u32)place->x, left);
        EXPECT_EQ((u32)place->y, top);
        EXPECT_EQ((u32)place->width, right - left + 1);
        EXPECT_EQ((u32)place->height, bottom - top + 1);
        EXPECT_EQ(place->width * place->height, squares);
    }
    gMapHeader = backup;
}

TEST("Every square of the Johto map that leads somewhere has a name")
{
    struct MapHeader backup = gMapHeader;
    u32 johto = 0, kanto = 0;

    gMapHeader.regionMapSectionId = MAPSEC_NEW_BARK_TOWN;
    for (u32 y = 0; y < HEIGHT; y++)
    {
        for (u32 x = 0; x < WIDTH; x++)
        {
            u32 section = GetRegionMapSecIdAt(FIRST_X + x, FIRST_Y + y);

            if (section == MAPSEC_NONE)
                continue;
            EXPECT_LT(section, MAPSEC_NONE);
            EXPECT_NE(gRegionMapEntries[section].name[0], EOS);
            if (section >= MAPSEC_NEW_BARK_TOWN)
                johto++;
            else if (section == MAPSEC_INDIGO_PLATEAU || section == MAPSEC_KANTO_VICTORY_ROAD)
                kanto++;
            else
                EXPECT_EQ(section, MAPSEC_NONE); // A place of Hoenn.
        }
    }
    EXPECT_GT(johto, 0);
    EXPECT_EQ(kanto, 3);
    gMapHeader = backup;
}

TEST("Place names leave room for the special met locations of a save")
{
    EXPECT_LT(MAPSEC_NONE, METLOC_SPECIAL_EGG);
}

TEST("The icon stands on the player's square of the Johto map")
{
    struct MapHeader backup = gMapHeader;
    struct SaveBlock1 *save = Alloc(sizeof(*save));
    struct RegionMap *regionMap = AllocZeroed(sizeof(*regionMap));
    u32 map, outside, x, y, squareX, squareY, section;

    *save = *gSaveBlock1Ptr;
    outside = MAP_UNDEFINED;
    PARAMETRIZE { map = MAP_NEW_BARK_TOWN; x = 23; y = 13; squareX = 19; squareY = 10; section = MAPSEC_NEW_BARK_TOWN; }
    PARAMETRIZE { map = MAP_ROUTE29; x = 0; y = 10; squareX = 15; squareY = 10; section = MAPSEC_ROUTE_29; }
    PARAMETRIZE { map = MAP_ROUTE29; x = 999; y = 10; squareX = 18; squareY = 10; section = MAPSEC_ROUTE_29; }
    PARAMETRIZE { map = MAP_ROUTE30; x = 10; y = 0; squareX = 14; squareY = 5; section = MAPSEC_ROUTE_30; }
    PARAMETRIZE { map = MAP_ROUTE30; x = 10; y = 999; squareX = 14; squareY = 9; section = MAPSEC_ROUTE_30; }
    PARAMETRIZE { map = MAP_VIOLET_CITY_NORTH; x = 20; y = 20; squareX = 12; squareY = 4; section = MAPSEC_VIOLET_CITY; }
    PARAMETRIZE { map = MAP_CHERRYGROVE_CITY_MART; outside = MAP_CHERRYGROVE_CITY; x = 5; y = 5; squareX = 14; squareY = 10; section = MAPSEC_CHERRYGROVE_CITY; }
    PARAMETRIZE { map = MAP_SPROUT_TOWER_2F; outside = MAP_VIOLET_CITY_NORTH; x = 5; y = 5; squareX = 12; squareY = 4; section = MAPSEC_VIOLET_CITY; }

    StandIn(map, x, y);
    if (x == 999)
        gSaveBlock1Ptr->pos.x = gMapHeader.mapLayout->width - 1;
    if (y == 999)
        gSaveBlock1Ptr->pos.y = gMapHeader.mapLayout->height - 1;
    if (outside != MAP_UNDEFINED)
    {
        gSaveBlock1Ptr->escapeWarp.mapGroup = MAP_GROUP(outside);
        gSaveBlock1Ptr->escapeWarp.mapNum = MAP_NUM(outside);
        gSaveBlock1Ptr->escapeWarp.x = 30;
        gSaveBlock1Ptr->escapeWarp.y = 10;
    }
    ShowRegionMapForPokedexAreaScreen(regionMap);

    EXPECT_EQ(regionMap->playerIconSpritePosX, FIRST_X + squareX);
    EXPECT_EQ(regionMap->playerIconSpritePosY, FIRST_Y + squareY);
    EXPECT_EQ((u32)GetRegionMapSecIdAt(regionMap->playerIconSpritePosX, regionMap->playerIconSpritePosY), section);

    *gSaveBlock1Ptr = *save;
    gMapHeader = backup;
    Free(regionMap);
    Free(save);
}

TEST("The Pokédex shows where Johto's Pokémon live")
{
    struct MapHeader backup = gMapHeader;
    struct TestPokedexAreas areas;
    u32 time = gAreaTimeOfDay;
    u32 species, routes, markers, route, marker, when;

    route = marker = MAPSEC_NONE;
    PARAMETRIZE { species = SPECIES_SENTRET; when = TIME_DAY; routes = 1; markers = 0; route = MAPSEC_ROUTE_29; }
    PARAMETRIZE { species = SPECIES_SENTRET; when = TIME_NIGHT; routes = 0; markers = 0; }
    PARAMETRIZE { species = SPECIES_BELLSPROUT; when = TIME_DAY; routes = 1; markers = 0; route = MAPSEC_ROUTE_31; }
    PARAMETRIZE { species = SPECIES_GASTLY; when = TIME_NIGHT; routes = 0; markers = 1; marker = MAPSEC_VIOLET_CITY; }
    PARAMETRIZE { species = SPECIES_TREECKO; when = TIME_DAY; routes = 0; markers = 0; }

    gMapHeader.regionMapSectionId = MAPSEC_NEW_BARK_TOWN;
    gAreaTimeOfDay = when;
    TestFindMapsWithMon(species, &areas);
    EXPECT_EQ(areas.numRoutes, routes);
    EXPECT_EQ(areas.numMarkers, markers);
    EXPECT_EQ((u32)areas.route, route);
    EXPECT_EQ((u32)areas.marker, marker);

    gAreaTimeOfDay = time;
    gMapHeader = backup;
}

#endif // IS_HGSS
