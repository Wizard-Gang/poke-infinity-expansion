// The Plaza team preview, on the default party screen. src/party_menu.c includes this at its
// end in host and test builds only. The player picks on the same page the Battle Frontier uses;
// L or R turns to the rival's six in the same layout. The rival's page swaps the two parties
// while it is open, so every part of the party screen works on it unchanged.
#include "bxpy.h"
#include "constants/plaza.h"
#include "constants/battle_frontier.h"

static const struct WindowTemplate sPlazaClockWindowTemplate =
{
    .bg = 0,
    .tilemapLeft = 1,
    .tilemapTop = 0,
    .width = 10,
    .height = 2,
    .paletteNum = 3,
    .baseBlock = 0x3D4, // after every other window of the party screen
};

struct PlazaPreview
{
    MainCallback done;
    const u8 *rival;
    u32 start;
    u16 level, count, facility; // the script variables this borrows
    u8 on, timedOut, rivalPage, taskId, clockWindow, secondsShown;
};

static EWRAM_DATA struct PlazaPreview sPlazaPreview = {0};

static u32 PlazaPreviewSeconds(void)
{
    u32 passed = (gMain.vblankCounter2 - sPlazaPreview.start) / 60;
    return passed < PLAZA_PICK_SECONDS ? PLAZA_PICK_SECONDS - passed : 0;
}

bool32 PlazaPreviewExpired(void)
{
    return sPlazaPreview.on && (PlazaPreviewSeconds() == 0 || PlazaRivalGone());
}

bool32 PlazaPreviewTimedOut(void)
{
    return sPlazaPreview.timedOut;
}

static void PlazaPreviewSwapParties(void)
{
    struct Pokemon *own = gParties[B_TRAINER_PLAYER], *rival = gParties[B_TRAINER_OPPONENT_A];

    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon mon = own[i];
        own[i] = rival[i];
        rival[i] = mon;
    }
    sPlazaPreview.rivalPage ^= 1;
}

static void CB2_PlazaPreviewExit(void)
{
    MainCallback done = sPlazaPreview.done;

    if (sPlazaPreview.rivalPage)
        PlazaPreviewSwapParties();
    gSpecialVar_0x8004 = sPlazaPreview.level;
    gSpecialVar_0x8005 = sPlazaPreview.count;
    VarSet(VAR_FRONTIER_FACILITY, sPlazaPreview.facility);
    sPlazaPreview.timedOut = PlazaPreviewExpired();
    sPlazaPreview.on = FALSE;
    done();
}

static void PlazaPreviewOpenPage(void)
{
    gSpecialVar_0x8004 = FRONTIER_LVL_50;
    gSpecialVar_0x8005 = PLAZA_PICKS;
    InitPartyMenu(sPlazaPreview.rivalPage ? PARTY_MENU_TYPE_PLAZA_RIVAL : PARTY_MENU_TYPE_CHOOSE_NUMBER, PARTY_LAYOUT_SINGLE,
        PARTY_ACTION_CHOOSE_MON, FALSE, PARTY_MSG_CHOOSE_MON, Task_HandleChooseMonInput, CB2_PlazaPreviewExit);
    gPartyMenu.task = Task_ValidateChosenParty;
}

static void CB2_PlazaPreviewTurnPage(void)
{
    PlazaPreviewSwapParties();
    PlazaPreviewOpenPage();
}

// `done` runs on a black screen with the picks in gSelectedOrderFromParty (slot + 1, 0 is none).
// An empty first pick with time left means the player gave the match up.
void PlazaPreviewOpen(const u8 *rival, MainCallback done)
{
    memset(&sPlazaPreview, 0, sizeof(sPlazaPreview));
    sPlazaPreview.done = done;
    sPlazaPreview.rival = rival;
    sPlazaPreview.start = gMain.vblankCounter2;
    sPlazaPreview.level = gSpecialVar_0x8004;
    sPlazaPreview.count = gSpecialVar_0x8005;
    sPlazaPreview.facility = VarGet(VAR_FRONTIER_FACILITY);
    sPlazaPreview.on = TRUE;
    VarSet(VAR_FRONTIER_FACILITY, FRONTIER_FACILITY_TOWER);
    ClearSelectedPartyOrder();
    PlazaPreviewOpenPage();
}

static void PlazaPreviewDrawClock(void)
{
    u32 seconds = PlazaPreviewSeconds(), window = sPlazaPreview.clockWindow;
    union TextColor colors = SaveTextColors(); // a message may still be printing
    u8 text[32], *end;

    sPlazaPreview.secondsShown = seconds;
    StringCopy(text, sPlazaPreview.rivalPage ? sPlazaPreview.rival : gSaveBlock2Ptr->playerName);
    FillWindowPixelBuffer(window, PIXEL_FILL(0));
    AddTextPrinterParameterized4(window, FONT_SMALL, 0, 1, 0, 0, sFontColorTable[0], TEXT_SKIP_DRAW, text);
    end = ConvertIntToDecimalStringN(text, seconds / 60, STR_CONV_MODE_LEFT_ALIGN, 1);
    *end++ = CHAR_COLON;
    ConvertIntToDecimalStringN(end, seconds % 60, STR_CONV_MODE_LEADING_ZEROS, 2);
    AddTextPrinterParameterized4(window, FONT_SMALL, 56, 1, 0, 0, sFontColorTable[0], TEXT_SKIP_DRAW, text);
    RestoreTextColors(colors);
    CopyWindowToVram(window, COPYWIN_GFX);
}

// The summary opened from here keeps the tasks but not the clock's window.
static bool32 PlazaClockLeft(u8 taskId)
{
    if (gMain.callback2 == CB2_UpdatePartyMenu || gMain.callback2 == CB2_InitPartyMenu)
        return FALSE;
    DestroyTask(taskId);
    return TRUE;
}

// The turn clock on a party screen opened from the battle.
static void Task_PlazaBattleClock(u8 taskId)
{
    union TextColor colors;
    u8 text[32];

    if (PlazaClockLeft(taskId))
        return;
    if (gPaletteFade.active || gMain.vblankCounter2 / 30 == (u16)gTasks[taskId].data[0])
        return;
    gTasks[taskId].data[0] = gMain.vblankCounter2 / 30;
    PlazaClockText(text);
    colors = SaveTextColors();
    FillWindowPixelBuffer(sPlazaPreview.clockWindow, PIXEL_FILL(0));
    AddTextPrinterParameterized4(sPlazaPreview.clockWindow, GetFontIdToFit(text, FONT_SMALL, 0, 80), 0, 1, 0, 0,
        sFontColorTable[0], TEXT_SKIP_DRAW, text);
    RestoreTextColors(colors);
    CopyWindowToVram(sPlazaPreview.clockWindow, COPYWIN_GFX);
}

static void Task_PlazaPreviewClock(u8 taskId)
{
    struct Task *menu = &gTasks[sPlazaPreview.taskId];

    if (PlazaClockLeft(taskId))
        return;
    if (gPaletteFade.active || !menu->isActive || menu->func == Task_ClosePartyMenuAndSetCB2)
        return;
    if (PlazaPreviewSeconds() != sPlazaPreview.secondsShown)
        PlazaPreviewDrawClock();
    if (PlazaPreviewExpired())
    {
        PlaySE(SE_SELECT);
        Task_ClosePartyMenu(sPlazaPreview.taskId);
    }
}

// Called when the party screen has made its input task.
static void PlazaPreviewStartPage(u8 taskId)
{
    if (!sPlazaPreview.on && gMain.inBattle && PlazaBattleActive() && !PlazaFieldBattle())
    {
        sPlazaPreview.clockWindow = AddWindow(&sPlazaClockWindowTemplate);
        FillWindowPixelBuffer(sPlazaPreview.clockWindow, PIXEL_FILL(0));
        PutWindowTilemap(sPlazaPreview.clockWindow);
        CopyWindowToVram(sPlazaPreview.clockWindow, COPYWIN_GFX);
        ScheduleBgCopyTilemapToVram(0);
        CreateTask(Task_PlazaBattleClock, 1);
    }
    if (!sPlazaPreview.on)
        return;
    sPlazaPreview.taskId = taskId;
    sPlazaPreview.clockWindow = AddWindow(&sPlazaClockWindowTemplate);
    PlazaPreviewDrawClock();
    PutWindowTilemap(sPlazaPreview.clockWindow);
    ScheduleBgCopyTilemapToVram(0);
    CreateTask(Task_PlazaPreviewClock, 1);
}

// Runs before the party screen's own input. TRUE when it used the buttons.
static bool32 PlazaPreviewInput(u8 taskId)
{
    if (!sPlazaPreview.on)
        return FALSE;
    if (JOY_NEW(L_BUTTON | R_BUTTON) || (sPlazaPreview.rivalPage
     && (JOY_NEW(B_BUTTON) || (JOY_NEW(A_BUTTON) && gPartyMenu.slotId == PARTY_SIZE + 1))))
    {
        PlaySE(SE_SELECT);
        sPartyMenuInternal->exitCallback = CB2_PlazaPreviewTurnPage;
        Task_ClosePartyMenu(taskId);
        return TRUE;
    }
    return FALSE;
}

static const u8 *PlazaPreviewMessage(u32 stringId, const u8 *text)
{
    if (!sPlazaPreview.on)
        return text;
    if (sPlazaPreview.rivalPage)
        return stringId == PARTY_MSG_DO_WHAT_WITH_MON ? text : COMPOUND_STRING("{R_BUTTON} Your team");
    if (stringId != PARTY_MSG_CHOOSE_MON_AND_CONFIRM)
        return text;
    ConvertIntToDecimalStringN(gStringVar1, PLAZA_PICKS, STR_CONV_MODE_LEFT_ALIGN, 1);
    return COMPOUND_STRING("Choose {STR_VAR_1}.  {R_BUTTON} Rival's team");
}
