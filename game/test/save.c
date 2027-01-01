#include "global.h"
#include "agb_flash.h"
#include "load_save.h"
#include "malloc.h"
#include "pokemon_storage_system.h"
#include "save.h"
#include "gba/flash_internal.h"
#include "constants/save.h"
#include "test/test.h"

// If you would like to ensure save compatibility, update the values below with those for your hack. You can find these through the debug menu.
// Please note that this simple check is not 100% foolproof, but should be able to catch most unintended shifts.
#define T_SAVEBLOCK1_SIZE 18172
#define T_SAVEBLOCK2_SIZE 3884
#define T_SAVEBLOCK3_SIZE 1412
#define T_POKEMONSTORAGE_SIZE 34748

TEST("SaveBlock1 is backwards compatible")
{
    EXPECT_EQ(sizeof(struct SaveBlock1), T_SAVEBLOCK1_SIZE);
}

TEST("SaveBlock2 is backwards compatible")
{
    EXPECT_EQ(sizeof(struct SaveBlock2), T_SAVEBLOCK2_SIZE);
}

TEST("SaveBlock3 is backwards compatible")
{
    EXPECT_EQ(sizeof(struct SaveBlock3), T_SAVEBLOCK3_SIZE);
}

TEST("PokemonStorage is backwards compatible")
{
    EXPECT_EQ(sizeof(struct PokemonStorage), T_POKEMONSTORAGE_SIZE);
}

#undef T_SAVEBLOCK1_SIZE
#undef T_SAVEBLOCK2_SIZE
#undef T_SAVEBLOCK3_SIZE
#undef T_POKEMONSTORAGE_SIZE

// The part of SaveBlock3 in the sectors that a partial save rewrites
#define PARTIAL_SAVE_BLOCK_3_SIZE ((SECTOR_ID_SAVEBLOCK1_END + 1) * SAVE_BLOCK_3_CHUNK_SIZE)
STATIC_ASSERT(PARTIAL_SAVE_BLOCK_3_SIZE < sizeof(struct SaveBlock3), PartialSaveLeavesPartOfSaveBlock3);

static u8 SaveBlock3TestByte(u32 i, u32 seed)
{
    return i * 7 + i / 256 + seed;
}

static void FillSaveBlock3(u32 seed)
{
    for (u32 i = 0; i < sizeof(gSaveblock3); i++)
        ((u8 *)&gSaveblock3)[i] = SaveBlock3TestByte(i, seed);
}

static bool32 SaveBlock3Matches(u32 begin, u32 end, u32 seed)
{
    for (u32 i = begin; i < end; i++)
    {
        if (((u8 *)&gSaveblock3)[i] != SaveBlock3TestByte(i, seed))
            return FALSE;
    }
    return TRUE;
}

// Flips the bits of one byte of a sector in flash. Doing it again restores the sector.
static void FlipFlashBits(u32 sectorId, u32 offset, u8 bits)
{
    ReadFlash(sectorId, 0, (u8 *)&gSaveDataBuffer, SECTOR_SIZE);
    ((u8 *)&gSaveDataBuffer)[offset] ^= bits;
    EXPECT_EQ(ProgramFlashSectorAndVerify(sectorId, (u8 *)&gSaveDataBuffer), 0);
}

enum SaveRoutine
{
    ROUTINE_NORMAL,
    ROUTINE_LINK,
    ROUTINE_SAVE_BLOCKS_2_AND_1, // Record mixing, Berry Blender
    ROUTINE_LINK_FULL,           // Trades, Union Room
};

static void RunSaveRoutine(enum SaveRoutine routine)
{
    switch (routine)
    {
    case ROUTINE_NORMAL:
        HandleSavingData(SAVE_NORMAL);
        break;
    case ROUTINE_LINK:
        HandleSavingData(SAVE_LINK);
        break;
    case ROUTINE_SAVE_BLOCKS_2_AND_1:
        WriteSaveBlock2();
        while (!WriteSaveBlock1Sector())
            ;
        break;
    case ROUTINE_LINK_FULL:
        LinkFullSave_Init();
        while (!LinkFullSave_WriteSector())
            ;
        LinkFullSave_ReplaceLastSector();
        LinkFullSave_SetLastSectorSignature();
        break;
    }
}

TEST("Save with a changed byte in the SaveBlock3 part of any sector is refused")
{
    u32 first, sectorId;
    PARAMETRIZE { first = 0; }
    PARAMETRIZE { first = 6; }
    PARAMETRIZE { first = 12; }

    ASSUME(gFlashMemoryPresent);
    Save_ResetSaveCounters();
    HandleSavingData(SAVE_NORMAL);
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);

    for (sectorId = first; sectorId < min(first + 6, NUM_SECTORS_PER_SLOT); sectorId++)
    {
        // A different byte each time, the first and the last of the part included
        u32 offset = SECTOR_DATA_SIZE + sectorId * (SAVE_BLOCK_3_CHUNK_SIZE - 1) / (NUM_SECTORS_PER_SLOT - 1);
        FlipFlashBits(sectorId, offset, 0x10);
        EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_CORRUPT);
        FlipFlashBits(sectorId, offset, 0x10);
    }
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
}

TEST("Save with sectors of two saves is refused")
{
    ASSUME(gFlashMemoryPresent);
    Save_ResetSaveCounters();
    HandleSavingData(SAVE_NORMAL);
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);

    // The next save stops after sectors 0 to 8
    LinkFullSave_Init();
    for (u32 i = 0; i <= 8; i++)
        EXPECT(!LinkFullSave_WriteSector());
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_CORRUPT);
}

TEST("Save of another cartridge or schema is refused")
{
    u32 schema = SAVE_SCHEMA, cartridgeId = CARTRIDGE_ID, status = SAVE_STATUS_CORRUPT;
    PARAMETRIZE { status = SAVE_STATUS_OK; }
    PARAMETRIZE { cartridgeId = CARTRIDGE_NONE; }
    PARAMETRIZE { cartridgeId = CARTRIDGE_ID == CARTRIDGE_FRLG ? CARTRIDGE_EMERALD : CARTRIDGE_FRLG; }
    PARAMETRIZE { cartridgeId = CARTRIDGE_ID == CARTRIDGE_HGSS ? CARTRIDGE_EMERALD : CARTRIDGE_HGSS; }
    PARAMETRIZE { cartridgeId = CARTRIDGE_ID == CARTRIDGE_PLATINUM ? CARTRIDGE_EMERALD : CARTRIDGE_PLATINUM; }
    PARAMETRIZE { schema = 4; }
    PARAMETRIZE { schema = SAVE_SCHEMA - 1; }

    ASSUME(gFlashMemoryPresent);
    Save_ResetSaveCounters();
    gSaveBlock2Ptr->saveSchema = schema;
    gSaveBlock2Ptr->cartridgeId = cartridgeId;
    HandleSavingData(SAVE_NORMAL);
    // The header has to come from flash
    gSaveBlock2Ptr->saveSchema = SAVE_SCHEMA;
    gSaveBlock2Ptr->cartridgeId = CARTRIDGE_ID;
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), status);
    EXPECT_EQ(gSaveFileStatus, status);
    EXPECT_EQ(gSaveBlock2Ptr->saveSchema, schema);
    EXPECT_EQ(gSaveBlock2Ptr->cartridgeId, cartridgeId);
    gSaveBlock2Ptr->saveSchema = SAVE_SCHEMA;
    gSaveBlock2Ptr->cartridgeId = CARTRIDGE_ID;
}

TEST("Save with a sector ID outside the slot is refused")
{
    ASSUME(gFlashMemoryPresent);
    Save_ResetSaveCounters();
    HandleSavingData(SAVE_NORMAL);
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);

    // The checksum does not cover the ID, so the sector is fine otherwise
    FlipFlashBits(3, offsetof(struct SaveSector, id), 3 ^ NUM_SECTORS_PER_SLOT);
    EXPECT_EQ(gSaveDataBuffer.id, NUM_SECTORS_PER_SLOT);
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_CORRUPT);
}

TEST("Save loads again after every way of saving, with its SaveBlock3 bytes")
{
    enum SaveRoutine routine;
    bool32 partial;
    u32 counter;
    struct SaveBlock3 *backup;
    PARAMETRIZE { routine = ROUTINE_NORMAL; partial = FALSE; }
    PARAMETRIZE { routine = ROUTINE_LINK; partial = TRUE; }
    PARAMETRIZE { routine = ROUTINE_SAVE_BLOCKS_2_AND_1; partial = TRUE; }
    PARAMETRIZE { routine = ROUTINE_LINK_FULL; partial = FALSE; }

    ASSUME(gFlashMemoryPresent);
    backup = Alloc(sizeof(*backup));
    *backup = gSaveblock3;
    Save_ResetSaveCounters();
    FillSaveBlock3(1);
    HandleSavingData(SAVE_NORMAL);
    counter = gSaveCounter;

    FillSaveBlock3(2);
    RunSaveRoutine(routine);
    EXPECT_EQ(gDamagedSaveSectors, 0);
    EXPECT_EQ(gSaveCounter, partial ? counter : counter + 1);

    FillSaveBlock3(3);
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
    EXPECT(SaveBlock3Matches(0, PARTIAL_SAVE_BLOCK_3_SIZE, 2));
    // A partial save leaves the rest as the last full save had it
    EXPECT(SaveBlock3Matches(PARTIAL_SAVE_BLOCK_3_SIZE, sizeof(gSaveblock3), partial ? 1 : 2));

    gSaveblock3 = *backup;
    Free(backup);
}

TEST("Save keeps the fields at the ends of its blocks over two reloads")
{
    struct SaveBlock1 *backup1;
    struct SaveBlock3 *backup3;

    ASSUME(gFlashMemoryPresent);
    backup1 = Alloc(sizeof(*backup1));
    backup3 = Alloc(sizeof(*backup3));
    *backup1 = *gSaveBlock1Ptr;
    *backup3 = gSaveblock3;
    Save_ResetSaveCounters();
    gSaveBlock1Ptr->flags[NUM_FLAG_BYTES - 1] = 0xA5;
    gSaveBlock1Ptr->vars[SAVE_VARS_COUNT - 1] = 0xBEEF;
    gSaveBlock1Ptr->towerChallengeId = 0x12345678;
    gSaveBlock1Ptr->trainerTower[ARRAY_COUNT(gSaveBlock1Ptr->trainerTower) - 1].bestTime = 0x9ABCDEF0;
    memset(gSaveBlock1Ptr->rivalName, 0x5A, sizeof(gSaveBlock1Ptr->rivalName));
    gSaveBlock3Ptr->route5DayCareMon.steps = 0x0BADF00D;

    for (u32 i = 0; i < 2; i++)
    {
        HandleSavingData(SAVE_NORMAL);
        memset(gSaveBlock1Ptr, 0, sizeof(*gSaveBlock1Ptr));
        memset(&gSaveblock3, 0, sizeof(gSaveblock3));
        EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
        EXPECT_EQ(gSaveBlock1Ptr->flags[NUM_FLAG_BYTES - 1], 0xA5);
        EXPECT_EQ(gSaveBlock1Ptr->vars[SAVE_VARS_COUNT - 1], 0xBEEF);
        EXPECT_EQ(gSaveBlock1Ptr->towerChallengeId, 0x12345678);
        EXPECT_EQ(gSaveBlock1Ptr->trainerTower[ARRAY_COUNT(gSaveBlock1Ptr->trainerTower) - 1].bestTime, 0x9ABCDEF0);
        for (u32 j = 0; j < sizeof(gSaveBlock1Ptr->rivalName); j++)
            EXPECT_EQ(gSaveBlock1Ptr->rivalName[j], 0x5A);
        EXPECT_EQ(gSaveBlock3Ptr->route5DayCareMon.steps, 0x0BADF00D);
    }

    *gSaveBlock1Ptr = *backup1;
    gSaveblock3 = *backup3;
    Free(backup3);
    Free(backup1);
}
