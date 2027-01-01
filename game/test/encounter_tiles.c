#include "global.h"
#include "fieldmap.h"
#include "constants/metatile_behaviors.h"
#include "test/test.h"

#define FRLG_TILE(behavior, encounterType) ((behavior) | (encounterType) << 24)

static const u32 sFrlgAttributes[] =
{
    FRLG_TILE(MB_NORMAL, TILE_ENCOUNTER_LAND), // cave floor beside a wall
    FRLG_TILE(MB_ROCK_STAIRS, TILE_ENCOUNTER_LAND),
    FRLG_TILE(MB_WATERFALL, TILE_ENCOUNTER_WATER),
    FRLG_TILE(MB_FAST_WATER, TILE_ENCOUNTER_WATER),
    FRLG_TILE(MB_TALL_GRASS, TILE_ENCOUNTER_LAND),
    FRLG_TILE(MB_NORMAL, TILE_ENCOUNTER_NONE),
    FRLG_TILE(MB_CAVE, TILE_ENCOUNTER_NONE), // a cave tile without wild Pokémon
};

static const u16 sHoennAttributes[] =
{
    MB_NORMAL,
    MB_WATERFALL,
    MB_CAVE,
    MB_TALL_GRASS,
    MB_OCEAN_WATER,
};

static u32 GetEncounterTypeOfMetatile(const struct Tileset *tileset, bool32 isFrlg, u32 metatileId)
{
    u16 block = metatileId;
    struct MapLayout layout = {.width = 1, .height = 1, .primaryTileset = tileset, .isFrlg = isFrlg};
    const struct MapLayout *mapLayout = gMapHeader.mapLayout;
    struct BackupMapLayout backupMapLayout = gBackupMapLayout;
    u32 encounterType;

    gMapHeader.mapLayout = &layout;
    gBackupMapLayout = (struct BackupMapLayout) {.width = 1, .height = 1, .map = &block};
    encounterType = MapGridGetEncounterTypeAt(0, 0);
    gMapHeader.mapLayout = mapLayout;
    gBackupMapLayout = backupMapLayout;
    return encounterType;
}

TEST("Encounter tiles in FRLG layouts go by the type stored with the metatile")
{
    static const struct Tileset tileset = {.metatileAttributes = (const void *)sFrlgAttributes};

    for (u32 i = 0; i < ARRAY_COUNT(sFrlgAttributes); i++)
        EXPECT_EQ(GetEncounterTypeOfMetatile(&tileset, TRUE, i), sFrlgAttributes[i] >> 24);
}

TEST("Encounter tiles in Hoenn layouts go by the behavior")
{
    static const struct Tileset tileset = {.metatileAttributes = (const void *)sHoennAttributes};
    static const u8 expected[] = {TILE_ENCOUNTER_NONE, TILE_ENCOUNTER_NONE, TILE_ENCOUNTER_LAND, TILE_ENCOUNTER_LAND, TILE_ENCOUNTER_WATER};

    for (u32 i = 0; i < ARRAY_COUNT(sHoennAttributes); i++)
        EXPECT_EQ(GetEncounterTypeOfMetatile(&tileset, FALSE, i), expected[i]);
}
