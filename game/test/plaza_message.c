#include "global.h"
#include "battle.h"
#include "battle_bg.h"
#include "battle_message.h"
#include "bg.h"
#include "dma3.h"
#include "malloc.h"
#include "text.h"
#include "window.h"
#include "test/test.h"

// A Plaza match is a link battle. The standby text waits in its opening pause until the rival has chosen, and the
// next battle message may arrive inside that pause.

#define MESSAGE_FRAMES 400
#define TILE_ROW (TILE_SIZE_4BPP * gWindows[B_WIN_MSG].window.width)

static const u8 sMoveUsed[] = _("Lopunny used Return!");
static const u8 sSecondLine[] = _("\nA critical hit!");
static const u8 sPrompt[] = _("What will Lopunny do?");

static u32 MessageSize(void)
{
    return TILE_ROW * gWindows[B_WIN_MSG].window.height;
}

static void OpenWindows(void)
{
    gBattleTypeFlags = BATTLE_TYPE_LINK | BATTLE_TYPE_TRAINER;
    SetDefaultFontsPointer();
    BattleInitBgsAndWindows();
}

static void CloseWindows(void)
{
    DeactivateAllTextPrinters();
    FreeAllWindowBuffers();
    ClearDma3Requests();
    gBattleTypeFlags = 0;
}

static void RunFrames(u32 frames)
{
    for (u32 i = 0; i < frames; i++)
    {
        RunTextPrinters();
        ClearDma3Requests(); // the pixels are read from the window, so nothing has to reach VRAM
    }
}

// The finished message window when sMoveUsed is the only text that was ever put there.
static u8 *PrintAlone(void)
{
    u8 *pixels = Alloc(MessageSize());

    BattlePutTextOnWindow(sMoveUsed, B_WIN_MSG);
    RunFrames(MESSAGE_FRAMES);
    EXPECT(!IsTextPrinterActiveOnWindow(B_WIN_MSG));
    memcpy(pixels, gWindows[B_WIN_MSG].tileData, MessageSize());
    return pixels;
}

TEST("Plaza battle message replaces standby text at any point")
{
    u32 frames = 0;
    u8 *alone;

    PARAMETRIZE { frames = 0; }
    PARAMETRIZE { frames = 1; }
    PARAMETRIZE { frames = 15; }
    PARAMETRIZE { frames = 20; }
    PARAMETRIZE { frames = MESSAGE_FRAMES; }

    OpenWindows();
    alone = PrintAlone();
    BattlePutTextOnWindow(gText_LinkStandby, B_WIN_MSG);
    RunFrames(frames);
    BattlePutTextOnWindow(sMoveUsed, B_WIN_MSG);
    RunFrames(MESSAGE_FRAMES);
    EXPECT(memcmp(gWindows[B_WIN_MSG].tileData, alone, MessageSize()) == 0);
    Free(alone);
    CloseWindows();
}

TEST("Plaza battle message replaces every text that waits in its window")
{
    u8 *alone;

    OpenWindows();
    alone = PrintAlone();
    BattlePutTextOnWindow(gText_LinkStandby, B_WIN_MSG);
    BattlePutTextOnWindow(gText_LinkStandby, B_WIN_MSG | B_WIN_COPYTOVRAM);
    BattlePutTextOnWindow(sMoveUsed, B_WIN_MSG);
    RunFrames(MESSAGE_FRAMES);
    EXPECT(memcmp(gWindows[B_WIN_MSG].tileData, alone, MessageSize()) == 0);
    Free(alone);
    CloseWindows();
}

TEST("Plaza battle message keeps printing when another window gets text")
{
    u8 *alone;

    OpenWindows();
    alone = PrintAlone();
    BattlePutTextOnWindow(sMoveUsed, B_WIN_MSG);
    RunFrames(3);
    BattlePutTextOnWindow(sPrompt, B_WIN_ACTION_PROMPT);
    EXPECT(IsTextPrinterActiveOnWindow(B_WIN_MSG));
    RunFrames(MESSAGE_FRAMES);
    EXPECT(memcmp(gWindows[B_WIN_MSG].tileData, alone, MessageSize()) == 0);
    Free(alone);
    CloseWindows();
}

TEST("Plaza battle message keeps printing when text is added without clearing")
{
    u8 *alone;

    OpenWindows();
    alone = PrintAlone();
    BattlePutTextOnWindow(sMoveUsed, B_WIN_MSG);
    RunFrames(3);
    BattlePutTextOnWindow(sSecondLine, B_WIN_MSG | B_WIN_COPYTOVRAM);
    RunFrames(MESSAGE_FRAMES);
    // The first line is complete and the added line stands below it.
    EXPECT(memcmp(gWindows[B_WIN_MSG].tileData, alone, 2 * TILE_ROW) == 0);
    EXPECT(memcmp(gWindows[B_WIN_MSG].tileData, alone, MessageSize()) != 0);
    Free(alone);
    CloseWindows();
}
