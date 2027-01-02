#include "global.h"
#include "battle_setup.h"
#include "bg.h"
#include "clock.h"
#include "dma3.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "field_player_avatar.h"
#include "m4a.h"
#include "load_save.h"
#include "main.h"
#include "malloc.h"
#include "match_call.h"
#include "menu.h"
#include "overworld.h"
#include "rtc.h"
#include "save.h"
#include "script.h"
#include "sprite.h"
#include "string_util.h"
#include "task.h"
#include "text.h"
#include "test/test.h"
#include "constants/characters.h"
#include "constants/event_objects.h"
#include "constants/map_types.h"
#include "constants/trainers.h"

// Two made-up regions. Their contacts, flags and cooldowns differ.
static const struct RematchTrainer sEastTable[REMATCH_TABLE_ENTRIES] =
{
    { .trainerIds = {10, 11, 12}, .mapGroup = 1, .mapNum = 1 },
    { .trainerIds = {20, 21}, .mapGroup = 1, .mapNum = 2 },
    { .trainerIds = {30, 31}, .mapGroup = 1, .mapNum = 1 }, // Can be registered but never calls
};

static const struct RematchTrainer sWestTable[REMATCH_TABLE_ENTRIES] =
{
    { .trainerIds = {40, 41}, .mapGroup = 2, .mapNum = 1 },
    { .trainerIds = {10, 42}, .mapGroup = 2, .mapNum = 2 },
};

static bool32 sChance, sReachable;
static u32 sAsked;

static bool32 Chance(void)
{
    sAsked++;
    return sChance;
}

static bool32 Reachable(u32 contact)
{
    return sReachable;
}

#define TEST_FLAGS 0x20
static const struct ContactProfile sEast = { sEastTable, 3, 2, TEST_FLAGS, 10, Chance, Reachable };
static const struct ContactProfile sWest = { sWestTable, 2, 2, TEST_FLAGS + 8, 25, Chance, Reachable };
static const struct ContactProfile sNoPhone = { .contacts = sEastTable, .flags = TEST_FLAGS, .cooldown = 10, .chance = Chance, .reachable = Reachable };

static void Reset(void)
{
    sChance = sReachable = TRUE;
    sAsked = 0;
    for (u32 i = 0; i < 16; i++)
        FlagClear(TEST_FLAGS + i);
    for (u32 i = 10; i < 50; i++)
        ClearTrainerFlag(i);
    memset(gSaveBlock1Ptr->trainerRematches, 0, sizeof(gSaveBlock1Ptr->trainerRematches));
    memset(&gSaveBlock1Ptr->calls, 0, sizeof(gSaveBlock1Ptr->calls));
}

// Saves, clears the memory and loads the save.
static void Reload(void)
{
    HandleSavingData(SAVE_NORMAL);
    memset(gSaveBlock1Ptr, 0xFF, sizeof(*gSaveBlock1Ptr));
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
}

TEST("Match call contacts are registered once and unknown ones are refused")
{
    Reset();
    EXPECT(!ContactRegistered(&sEast, 1));
    EXPECT(ContactRegister(&sEast, 20));
    EXPECT(ContactRegister(&sEast, 20));
    u32 n = 0;
    for (u32 i = 0; i < 16; i++)
        n += FlagGet(TEST_FLAGS + i);
    EXPECT_EQ(n, 1);
    EXPECT(ContactRegistered(&sEast, 1));
    EXPECT(!ContactRegister(&sEast, 21)); // A later party, not a contact
    EXPECT(!ContactRegister(&sEast, 99));
    EXPECT(!ContactRegister(&sEast, TRAINER_NONE));
    EXPECT(!ContactRegister(&sNoPhone, 10));
    EXPECT_EQ(ContactFind(&sEast, 99), CONTACT_NONE);
    EXPECT(!ContactRegistered(&sEast, 3));
    // One trainer is another contact in the other region
    EXPECT_EQ(ContactFind(&sEast, 10), 0);
    EXPECT_EQ(ContactFind(&sWest, 10), 1);

    u8 text[8] = {1, EOS};
    EXPECT(!SelectMatchCallMessage(TRAINER_NONE, text));
    EXPECT_EQ(text[0], EOS);
}

TEST("Match call comes from a registered caller and keeps each side of the cooldown")
{
    struct ContactCalls east = {0}, west = {0};
    Reset();
    EXPECT_EQ(ContactCall(&sEast, &east, 100, 0, TRUE), CONTACT_NONE); // Nobody is registered
    ContactRegister(&sEast, 30);
    EXPECT_EQ(ContactCall(&sEast, &east, 110, 0, TRUE), CONTACT_NONE); // Never calls
    ContactRegister(&sEast, 20);
    ContactRegister(&sWest, 40);
    EXPECT_EQ(ContactCall(&sEast, &east, 119, 0, TRUE), CONTACT_NONE);
    EXPECT_EQ(ContactCall(&sEast, &east, 120, 0, TRUE), 1);
    EXPECT_EQ(ContactCall(&sEast, &east, 129, 0, TRUE), CONTACT_NONE);
    EXPECT_EQ(ContactCall(&sWest, &west, 120, 0, TRUE), 0);
    EXPECT_EQ(ContactCall(&sWest, &west, 144, 0, TRUE), CONTACT_NONE);
    EXPECT_EQ(ContactCall(&sWest, &west, 145, 0, TRUE), 0);
    sChance = FALSE;
    EXPECT_EQ(ContactCall(&sEast, &east, 130, 0, TRUE), CONTACT_NONE);
    sChance = TRUE;
    EXPECT_EQ(ContactCall(&sEast, &east, 139, 0, TRUE), CONTACT_NONE); // Nobody wanted to call at 130
    EXPECT_EQ(ContactCall(&sEast, &east, 140, 0, TRUE), 1);
}

TEST("Match call at a bad moment arrives once when it is safe, also after a reload")
{
    struct SaveBlock1 *backup;
    struct ContactCalls other;

    ASSUME(gFlashMemoryPresent);
    backup = Alloc(sizeof(*backup));
    *backup = *gSaveBlock1Ptr;
    Save_ResetSaveCounters();
    Reset();
    ContactRegister(&sEast, 20);
    EXPECT_EQ(ContactCall(&sEast, &gSaveBlock1Ptr->calls, 100, 0, FALSE), CONTACT_NONE);
    EXPECT_EQ(gSaveBlock1Ptr->calls.waiting, 2);
    ContactRegister(&sEast, 10);
    sAsked = 0;
    for (u32 minute = 100; minute < 104; minute++)
        EXPECT_EQ(ContactCall(&sEast, &gSaveBlock1Ptr->calls, minute, 0, FALSE), CONTACT_NONE);
    EXPECT_EQ(ContactCall(&sEast, &gSaveBlock1Ptr->calls, 130, 0, FALSE), CONTACT_NONE);
    EXPECT_EQ(sAsked, 0); // Nobody else takes the place of the waiting call
    Reload();
    EXPECT_EQ(gSaveBlock1Ptr->calls.waiting, 2);
    sReachable = FALSE;
    EXPECT_EQ(ContactCall(&sEast, &gSaveBlock1Ptr->calls, 103, 0, TRUE), CONTACT_NONE);
    sReachable = TRUE;
    EXPECT_EQ(ContactCall(&sEast, &gSaveBlock1Ptr->calls, 104, 0, TRUE), 1);

    // Another slot knows nothing of it
    other = gSaveBlock1Ptr->calls;
    memset(&gSaveBlock1Ptr->calls, 0, sizeof(gSaveBlock1Ptr->calls));
    Reload();
    EXPECT_EQ(gSaveBlock1Ptr->calls.next, 0);
    EXPECT_EQ(gSaveBlock1Ptr->calls.waiting, 0);
    gSaveBlock1Ptr->calls = other;
    Reload();
    EXPECT_EQ(gSaveBlock1Ptr->calls.next, 114);
    EXPECT_EQ(gSaveBlock1Ptr->calls.waiting, 0);
    EXPECT_EQ(ContactCall(&sEast, &gSaveBlock1Ptr->calls, 113, 0, TRUE), CONTACT_NONE);
    EXPECT(ContactCall(&sEast, &gSaveBlock1Ptr->calls, 114, 0, TRUE) != CONTACT_NONE);

    // A waiting contact that this game does not know is dropped
    gSaveBlock1Ptr->calls.waiting = 4;
    EXPECT_EQ(ContactCall(&sEast, &gSaveBlock1Ptr->calls, 115, 0, TRUE), CONTACT_NONE);
    EXPECT_EQ(gSaveBlock1Ptr->calls.waiting, 0);
    *gSaveBlock1Ptr = *backup;
    Free(backup);
}

TEST("Match call cooldown survives a clock that goes back or fails")
{
    u32 deadline = 114, now = 95, next = 105;
    struct SaveBlock1 *backup;
    PARAMETRIZE { deadline = 114; now = 95; next = 105; }
    PARAMETRIZE { deadline = 432010; now = 0; next = 10; }

    ASSUME(gFlashMemoryPresent);
    backup = Alloc(sizeof(*backup));
    *backup = *gSaveBlock1Ptr;
    Save_ResetSaveCounters();
    Reset();
    ContactRegister(&sEast, 10);
    gSaveBlock1Ptr->calls.next = deadline;
    gSaveBlock1Ptr->calls.waiting = 1;
    EXPECT_EQ(ContactCall(&sEast, &gSaveBlock1Ptr->calls, now, RTC_ERR_POWER_FAILURE, TRUE), CONTACT_NONE);
    EXPECT_EQ(ContactCall(&sEast, &gSaveBlock1Ptr->calls, now, RTC_INIT_ERROR, TRUE), CONTACT_NONE);
    EXPECT_EQ(ContactCall(&sEast, &gSaveBlock1Ptr->calls, -1, 0, TRUE), CONTACT_NONE);
    EXPECT_EQ(gSaveBlock1Ptr->calls.next, deadline);
    EXPECT_EQ(gSaveBlock1Ptr->calls.waiting, 1);
    gSaveBlock1Ptr->calls.waiting = 0;
    // The game does this when it continues a save
    RtcCalcLocalTimeOffset(now / 1440, now / 60, now % 60, 0);
    InitMatchCallCounters();
    Reload();
    EXPECT_EQ(gSaveBlock1Ptr->calls.next, next);
    EXPECT_EQ(ContactCall(&sEast, &gSaveBlock1Ptr->calls, next - 1, 0, TRUE), CONTACT_NONE);
    EXPECT_EQ(ContactCall(&sEast, &gSaveBlock1Ptr->calls, next, 0, TRUE), 0);
    *gSaveBlock1Ptr = *backup;
    Free(backup);
}

TEST("Match call rematches choose the next party and stay in their save")
{
    struct SaveBlock1 *backup;

    ASSUME(gFlashMemoryPresent);
    backup = Alloc(sizeof(*backup));
    *backup = *gSaveBlock1Ptr;
    Save_ResetSaveCounters();
    Reset();
    SetTrainerFlag(10);
    for (u32 party = 11; party <= 12; party++)
    {
        EXPECT(!IsFirstTrainerIdReadyForRematch(sEastTable, 10));
        SetRematchIdForTrainer(sEastTable, 0);
        Reload();
        EXPECT(IsFirstTrainerIdReadyForRematch(sEastTable, 10));
        EXPECT(!IsFirstTrainerIdReadyForRematch(sEastTable, 20));
        EXPECT(!IsFirstTrainerIdReadyForRematch(sEastTable, 99));
        EXPECT_EQ(GetRematchTrainerIdFromTable(sEastTable, 10), party);
        EXPECT_EQ(GetRematchTrainerIdFromTable(sWestTable, 10), 42);
        SetTrainerFlag(party);
        ClearTrainerWantRematchState(sEastTable, party);
    }
    Reload(); // Each save takes a while, so the cleared state is only reloaded once
    EXPECT(!IsFirstTrainerIdReadyForRematch(sEastTable, 10));
    EXPECT_EQ(GetRematchTrainerIdFromTable(sEastTable, 10), 12); // The last party stays
    *gSaveBlock1Ptr = *backup;
    Free(backup);
}

TEST("Match call does nothing in a region without a phone")
{
    struct ContactCalls calls = { .next = 5000, .waiting = 1 };
    Reset();
    FlagSet(TEST_FLAGS);
    EXPECT_EQ(ContactCall(&sNoPhone, &calls, 100, 0, TRUE), CONTACT_NONE);
    EXPECT_EQ(calls.next, 5000);
    EXPECT_EQ(calls.waiting, 1);
    EXPECT_EQ(sAsked, 0);
    for (u32 i = 0; i < 50; i++)
        EXPECT(!UpdateRandomTrainerRematches(&sNoPhone, 1, 1));
    EXPECT_EQ(gContactProfile.callers == 0, IS_FRLG);
    EXPECT_EQ(gContactProfile.count == 0, IS_FRLG);
}

// Runs the phone for some frames. The keys are new in the first one.
static void Phone(u32 frames, u32 keys)
{
    for (; frames != 0; frames--, keys = 0)
    {
        gMain.newKeys = gMain.heldKeys = keys;
        RunTasks();
        gMain.newKeys = gMain.heldKeys = 0;
        ClearDma3Requests();
        m4aMPlayAllStop(); // No sound runs here, and the phone waits for its own to end
    }
}

#define PHONE_CONTACT (IS_HGSS ? TRAINER_JOHTO_YOUNGSTER_JOEY : TRAINER_AMY_AND_LIV_1)

static bool32 WalkUntilCall(void)
{
    for (u32 step = 0; step < 20; step++)
    {
        if (TryStartMatchCall())
            return TRUE;
    }
    return FALSE;
}

TEST("Match call is declined with B and answered with A, and a scripted one is always answered")
{
    static const struct BgTemplate bg = {.bg = 0, .mapBaseIndex = 31};
    static const u8 message[] = _("Hello.");
    struct SaveBlock1 *backup;
    struct MapHeader map = gMapHeader;
    u32 key = B_BUTTON, next, contact;
    bool32 scripted = FALSE, answered;
#if !IS_FRLG // Nobody calls in Kanto, which has no phone
    PARAMETRIZE { key = B_BUTTON; scripted = FALSE; }
    PARAMETRIZE { key = A_BUTTON; scripted = FALSE; }
#endif
    PARAMETRIZE { key = B_BUTTON; scripted = TRUE; }

    ASSUME(gFlashMemoryPresent);
    answered = scripted || key == A_BUTTON;
    backup = Alloc(sizeof(*backup));
    *backup = *gSaveBlock1Ptr;
    Save_ResetSaveCounters();
    Reset();
    ResetTasks();
    ResetBgsAndClearDma3BusyFlags(FALSE);
    InitBgsFromTemplates(0, &bg, 1);
    SetDefaultFontsPointer();
    InitStandardTextBoxWindows();
    DeactivateAllTextPrinters();
    ResetSpriteData();
    memset(gObjectEvents, 0, sizeof(gObjectEvents));
    gObjectEvents[0].active = TRUE;
    gObjectEvents[0].localId = LOCALID_PLAYER;
    gPlayerAvatar.objectEventId = 0;
    gMapHeader.mapType = MAP_TYPE_ROUTE;
    ScriptContext_Init();
    RtcCalcLocalTimeOffset(1, 0, 0, 0);

    if (scripted)
    {
        StringCopy(gStringVar4, message);
        StartMatchCallFromScript(gStringVar4);
    }
    else
    {
        FlagSet(FLAG_HAS_MATCH_CALL);
        // They want a rematch on the player's route. The test build has no party or name for other trainers.
        EXPECT(ContactRegister(&gContactProfile, PHONE_CONTACT));
        contact = ContactFind(&gContactProfile, PHONE_CONTACT);
        gMapHeader.regionMapSectionId = Overworld_GetMapHeaderByGroupAndId(gContactProfile.contacts[contact].mapGroup, gContactProfile.contacts[contact].mapNum)->regionMapSectionId;
        gSaveBlock1Ptr->trainerRematches[contact] = 1;
        gSaveBlock1Ptr->calls.waiting = contact + 1;
        LockPlayerFieldControls();
        EXPECT(!WalkUntilCall()); // A script has the controls
        UnlockPlayerFieldControls();
        EXPECT(WalkUntilCall());
        EXPECT(ArePlayerFieldControlsLocked());
        StringCopy(gSaveBlock2Ptr->playerName, COMPOUND_STRING("JAKE")); // The messages name the player
        gStringVar4[0] = EOS;
    }

    Phone(300, 0);
    EXPECT(IsMatchCallTaskActive()); // It rings until a button is pressed
    Phone(300, key);
    EXPECT_EQ(IsMatchCallTaskActive(), answered); // A message waits for a button, a declined call is over
    EXPECT_EQ(gStringVar4[0] != EOS, answered);
    for (u32 i = 0; i < 100 && IsMatchCallTaskActive(); i++)
        Phone(30, A_BUTTON);
    EXPECT(!IsMatchCallTaskActive());
    EXPECT(!ArePlayerFieldControlsLocked());

    if (!scripted)
    {
        // Both ways the call is over, and the next one waits for the cooldown, also after a reload
        EXPECT_EQ(gSaveBlock1Ptr->calls.waiting, 0);
        EXPECT(!WalkUntilCall());
        next = gSaveBlock1Ptr->calls.next;
        ContactRegister(&sEast, 20);
        Reload();
        EXPECT_EQ(gSaveBlock1Ptr->calls.next, next);
        EXPECT_EQ(gSaveBlock1Ptr->calls.waiting, 0);
        EXPECT_EQ(ContactCall(&sEast, &gSaveBlock1Ptr->calls, next - 1, 0, TRUE), CONTACT_NONE);
        EXPECT_EQ(ContactCall(&sEast, &gSaveBlock1Ptr->calls, next, 0, TRUE), 1);
    }
    memset(gObjectEvents, 0, sizeof(gObjectEvents));
    ResetTasks();
    FreeAllOverworldWindowBuffers();
    gMapHeader = map;
    *gSaveBlock1Ptr = *backup;
    Free(backup);
}
