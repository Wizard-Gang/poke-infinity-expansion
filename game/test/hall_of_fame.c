#include "global.h"
#include "event_data.h"
#include "hall_of_fame.h"
#include "hall_of_fame_frlg.h"
#include "load_save.h"
#include "main.h"
#include "malloc.h"
#include "overworld.h"
#include "save.h"
#include "gba/flash_internal.h"
#include "constants/game_stat.h"
#include "constants/species.h"
#include "test/test.h"

u32 VerifyFlashSector(u16 sectorNum, u8 *src);

#define LAST_TEAM 29 // Its record is in the second sector
#define ALWAYS_FAIL 0xFFFF
#define ATTEMPTS_PER_WRITE 3 // ProgramFlashSectorAndVerify tries three times before it reports an error

static EWRAM_DATA u16 (*sProgramFlashSector)(u16, u8 *) = NULL;
static EWRAM_DATA u16 sFailSector = 0;
static EWRAM_DATA u16 sFailuresLeft = 0;

static u16 ProgramFlashSectorWithFault(u16 sectorNum, u8 *src)
{
    if (sectorNum == sFailSector && sFailuresLeft != 0)
    {
        if (sFailuresLeft != ALWAYS_FAIL)
            sFailuresLeft--;
        return 1;
    }
    if (VerifyFlashSector(sectorNum, src) == 0)
        return 0; // Rewriting the same data takes too long for a test
    return sProgramFlashSector(sectorNum, src);
}

// Wiping a sector byte by byte takes longer than a test may run.
static u16 WipeWholeSector(u16 sectorNum, u32 offset, u8 data)
{
    if (offset == 0)
    {
        u8 *zeros = AllocZeroed(SECTOR_SIZE);
        sProgramFlashSector(sectorNum, zeros);
        Free(zeros);
    }
    return 0;
}

static void CB2_AfterRecovery(void) {}

// Runs a screen until it hands over to another callback, pressing one key all the time.
static bool32 RunScreenUntil(MainCallback end, u16 keys)
{
    for (u32 i = 0; i < 2000; i++)
    {
        if (gMain.callback2 == end)
            return TRUE;
        gMain.newKeys = keys;
        gMain.callback2();
        if (gMain.vblankCallback != NULL)
            gMain.vblankCallback();
    }
    return FALSE;
}

static bool32 SaveVictoryWithFault(u32 sector, u32 failures)
{
    MainCallback callback2 = gMain.callback2;
    IntrCallback vblankCallback = gMain.vblankCallback;
    u16 (*programFlashByte)(u16, u32, u8) = ProgramFlashByte;
    bool32 recovered;

    gHoFSaveBuffer = AllocZeroed(SECTOR_SIZE * NUM_HOF_SECTORS);
    gHoFSaveBuffer[0].mon[0].species = SPECIES_WOBBUFFET;
    gHoFSaveBuffer[LAST_TEAM].mon[5].species = SPECIES_WYNAUT;
    SetGameStat(GAME_STAT_ENTERED_HOF, 0);
    Save_ResetSaveCounters();

    sProgramFlashSector = ProgramFlashSector;
    ProgramFlashSector = ProgramFlashSectorWithFault;
    ProgramFlashByte = WipeWholeSector;
    sFailSector = sector;
    sFailuresLeft = failures;
    gGameContinueCallback = CB2_AfterRecovery;
    EXPECT_EQ(TrySavingData(SAVE_HALL_OF_FAME), SAVE_STATUS_ERROR);
    recovered = RunScreenUntil(CB2_AfterRecovery, A_BUTTON);

    ProgramFlashSector = sProgramFlashSector;
    ProgramFlashByte = programFlashByte;
    SetVBlankCallback(vblankCallback);
    SetMainCallback2(callback2);
    return recovered;
}

TEST("Hall of Fame record survives one failed sector write and counts one victory")
{
    u32 sector;
    PARAMETRIZE { sector = SECTOR_ID_HOF_1; }
    PARAMETRIZE { sector = SECTOR_ID_HOF_2; }
    PARAMETRIZE { sector = SECTOR_ID_SAVEBLOCK1_START; }

    ASSUME(gFlashMemoryPresent);
    EXPECT(SaveVictoryWithFault(sector, ATTEMPTS_PER_WRITE));
    EXPECT_EQ(gDamagedSaveSectors, 0);
    EXPECT_EQ(GetGameStat(GAME_STAT_ENTERED_HOF), 1);
    EXPECT(gHoFSaveBuffer == NULL);

    gHoFSaveBuffer = AllocZeroed(SECTOR_SIZE * NUM_HOF_SECTORS);
    EXPECT_EQ(LoadGameSave(SAVE_HALL_OF_FAME), SAVE_STATUS_OK);
    EXPECT(gHoFSaveBuffer[0].mon[0].species == SPECIES_WOBBUFFET);
    EXPECT(gHoFSaveBuffer[LAST_TEAM].mon[5].species == SPECIES_WYNAUT);
    TRY_FREE_AND_SET_NULL(gHoFSaveBuffer);
}

TEST("Hall of Fame record is freed when the sector never recovers")
{
    ASSUME(gFlashMemoryPresent);
    EXPECT(SaveVictoryWithFault(SECTOR_ID_HOF_1, ALWAYS_FAIL));
    EXPECT_EQ(gDamagedSaveSectors, 1 << SECTOR_ID_HOF_1);
    EXPECT_EQ(GetGameStat(GAME_STAT_ENTERED_HOF), 1);
    EXPECT(gHoFSaveBuffer == NULL);
    Save_ResetSaveCounters();
}

// The test runner reports any memory that the viewer leaves allocated.
TEST("Hall of Fame PC frees all its memory")
{
    MainCallback viewer, callback2 = gMain.callback2;
    IntrCallback vblankCallback = gMain.vblankCallback;
    bool32 hasRecord, closed;
    PARAMETRIZE { viewer = CB2_DoHallOfFamePC; hasRecord = TRUE; }
    PARAMETRIZE { viewer = CB2_DoHallOfFamePC; hasRecord = FALSE; }
    PARAMETRIZE { viewer = CB2_InitHofPC; hasRecord = TRUE; }
    PARAMETRIZE { viewer = CB2_InitHofPC; hasRecord = FALSE; }

    ASSUME(gFlashMemoryPresent);
    Save_ResetSaveCounters();
    if (hasRecord)
    {
        gHoFSaveBuffer = AllocZeroed(SECTOR_SIZE * NUM_HOF_SECTORS);
        gHoFSaveBuffer[0].mon[0].species = SPECIES_WOBBUFFET;
        gHoFSaveBuffer[1].mon[0].species = SPECIES_WYNAUT;
        EXPECT_EQ(TrySavingData(SAVE_HALL_OF_FAME), SAVE_STATUS_OK);
        TRY_FREE_AND_SET_NULL(gHoFSaveBuffer);
    }
    else
    {
        EraseFlashSector(SECTOR_ID_HOF_1);
        EraseFlashSector(SECTOR_ID_HOF_2);
    }

    SetMainCallback2(viewer);
    closed = RunScreenUntil(CB2_ReturnToField, A_BUTTON);
    gFieldCallback = NULL;
    SetVBlankCallback(vblankCallback);
    SetMainCallback2(callback2);
    EXPECT(closed);
    EXPECT(gHoFSaveBuffer == NULL);
}
