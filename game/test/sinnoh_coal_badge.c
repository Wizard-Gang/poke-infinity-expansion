#include "global.h"
#include "fieldmap.h"
#include "heal_location.h"
#include "overworld.h"
#include "regions.h"
#include "wild_encounter.h"
#include "constants/heal_locations.h"
#include "constants/map_groups.h"
#include "test/test.h"

// Run with BUILD=platinum. The other games have none of these maps.
#if IS_DPPT

static const u16 sMaps[] =
{
    MAP_ROUTE202,
    MAP_JUBILIFE_CITY,
    MAP_ROUTE203,
    MAP_OREBURGH_GATE_1F,
    MAP_OREBURGH_CITY,
    MAP_OREBURGH_MINE_B1F,
    MAP_OREBURGH_MINE_B2F,
    MAP_JUBILIFE_CITY_POKEMON_CENTER_1F,
    MAP_JUBILIFE_CITY_MART,
    MAP_JUBILIFE_CITY_HOUSE1,
    MAP_JUBILIFE_CITY_HOUSE2,
    MAP_JUBILIFE_CITY_HOUSE3,
    MAP_OREBURGH_CITY_POKEMON_CENTER_1F,
    MAP_OREBURGH_CITY_MART,
    MAP_OREBURGH_CITY_HOUSE1,
    MAP_OREBURGH_CITY_HOUSE2,
};

static const struct MapHeader *Map(u32 map)
{
    return Overworld_GetMapHeaderByGroupAndId(MAP_GROUP(map), MAP_NUM(map));
}

static const struct MapHeader *MapIn(u32 map, u32 direction)
{
    const struct MapHeader *header = Map(map);

    for (u32 i = 0; header->connections != NULL && i < header->connections->count; i++)
    {
        const struct MapConnection *connection = &header->connections->connections[i];

        if (connection->direction == direction)
            return Overworld_GetMapHeaderByGroupAndId(connection->mapGroup, connection->mapNum);
    }
    return NULL;
}

static bool32 IsWall(const struct MapHeader *map, s32 x, s32 y)
{
    const struct MapLayout *layout = map->mapLayout;

    if (x < 0 || y < 0 || x >= layout->width || y >= layout->height)
        return TRUE;
    return UNPACK_COLLISION(layout->map[y * layout->width + x]) != 0;
}

TEST("Every door from Route 202 to Oreburgh Mine leads back and can be walked through")
{
    for (u32 i = 0; i < ARRAY_COUNT(sMaps); i++)
    {
        const struct MapHeader *map = Map(sMaps[i]);

        EXPECT_EQ(GetRegionForSectionId(map->regionMapSectionId), REGION_SINNOH);
        for (u32 j = 0; j < map->events->warpCount; j++)
        {
            const struct WarpEvent *warp = &map->events->warps[j];
            const struct MapHeader *dest = Overworld_GetMapHeaderByGroupAndId(warp->mapGroup, warp->mapNum);

            EXPECT_LT(warp->warpId, dest->events->warpCount);
            EXPECT_EQ(Overworld_GetMapHeaderByGroupAndId(dest->events->warps[warp->warpId].mapGroup, dest->events->warps[warp->warpId].mapNum), map);
            EXPECT(!IsWall(map, warp->x, warp->y));
            EXPECT(!IsWall(map, warp->x, warp->y + 1) || !IsWall(map, warp->x, warp->y - 1)
                || !IsWall(map, warp->x + 1, warp->y) || !IsWall(map, warp->x - 1, warp->y));
        }
    }
}

TEST("The ways from Sandgem Town to Route 203 join in both directions")
{
    EXPECT_EQ(MapIn(MAP_SANDGEM_TOWN, CONNECTION_NORTH), Map(MAP_ROUTE202));
    EXPECT_EQ(MapIn(MAP_ROUTE202, CONNECTION_SOUTH), Map(MAP_SANDGEM_TOWN));
    EXPECT_EQ(MapIn(MAP_ROUTE202, CONNECTION_NORTH), Map(MAP_JUBILIFE_CITY));
    EXPECT_EQ(MapIn(MAP_JUBILIFE_CITY, CONNECTION_SOUTH), Map(MAP_ROUTE202));
    EXPECT_EQ(MapIn(MAP_JUBILIFE_CITY, CONNECTION_EAST), Map(MAP_ROUTE203));
    EXPECT_EQ(MapIn(MAP_ROUTE203, CONNECTION_WEST), Map(MAP_JUBILIFE_CITY));
}

TEST("The ways to Routes 204, 207, 218 and 219 stay closed")
{
    EXPECT_EQ(MapIn(MAP_JUBILIFE_CITY, CONNECTION_NORTH), NULL);
    EXPECT_EQ(MapIn(MAP_JUBILIFE_CITY, CONNECTION_WEST), NULL);
    EXPECT_EQ(MapIn(MAP_OREBURGH_CITY, CONNECTION_NORTH), NULL);
    EXPECT_EQ(MapIn(MAP_SANDGEM_TOWN, CONNECTION_SOUTH), NULL);
}

#endif // IS_DPPT
