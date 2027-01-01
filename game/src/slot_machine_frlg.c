#include "global.h"

#if IS_FRLG

#include "bg.h"
#include "coins.h"
#include "decompress.h"
#include "dma3.h"
#include "event_data.h"
#include "gpu_regs.h"
#include "main.h"
#include "malloc.h"
#include "menu.h"
#include "overworld.h"
#include "palette.h"
#include "random.h"
#include "scanline_effect.h"
#include "slot_machine.h"
#include "sound.h"
#include "sprite.h"
#include "task.h"
#include "text.h"
#include "text_window.h"
#include "trig.h"
#include "window.h"
#include "constants/game_stat.h"
#include "constants/rgb.h"
#include "constants/songs.h"

// Celadon slots (FireRed v1.1, 0813F87C–08141CA8). Reel positions name
// the hidden symbol above the three visible rows. Each symbol takes three
// frames to advance, and a stop may slip by at most four symbols.
#define REEL_COUNT 3
#define REEL_LENGTH 21
#define NO_STOP REEL_LENGTH
#define LINE_COUNT 5

enum
{
    STEP_LOAD,
    STEP_FADE_OUT,
    STEP_BET,
    STEP_SPIN,
    STEP_WIN,
    STEP_END_WIN,
    STEP_LOSE,
    STEP_IDLE,
    STEP_DIGITS,
    STEP_NO_COINS,
    STEP_QUIT,
    STEP_CLEAR_MESSAGE,
    STEP_PRESS_BUTTON,
    STEP_RELEASE_BUTTONS,
    STEP_SHOW_TABLE,
    STEP_HIDE_TABLE,
};

struct SlotsState
{
    MainCallback exitCallback;
    u16 machineId;
    u16 stoppingReel;
    u16 bias;
    u16 payoutRank;
    u16 biasTime;
    u16 bet;
    u8 mainTask;
    u8 reelTask;
    bool32 spinning[REEL_COUNT];
    s16 position[REEL_COUNT];
    s16 offset[REEL_COUNT];
    s16 stopAt[REEL_COUNT];
    s16 firstReel;
    s16 secondReel;
    bool32 twoReelsMatch;
    bool32 lineWon[LINE_COUNT];
    u16 payout;
};

struct SlotsGraphics
{
    struct
    {
        u16 id;
        u8 state;
        bool8 active;
    } steps[8];
    u8 button;
    s32 tableWidth;
    u16 buttonTiles[REEL_COUNT][4];
    u16 tilemap[4][BG_SCREEN_SIZE / 2];
    struct Sprite *symbols[REEL_COUNT][5];
    struct Sprite *digits[2][4];
    struct Sprite *clefairy[2];
};

static EWRAM_DATA struct SlotsState *sSlots = NULL;
static EWRAM_DATA struct SlotsGraphics *sGraphics = NULL;

static void CB2_InitSlots(void);
static void CB2_RunSlots(void);
static void Task_GameLoop(u8 taskId);
static void Task_NoCoins(u8 taskId);
static void Task_Help(u8 taskId);
static void Task_Quit(u8 taskId);
static void Task_Lose(u8 taskId);
static void Task_Payout(u8 taskId);
static void Task_Exit(u8 taskId);
static void Task_Reels(u8 taskId);
static void Task_Setup(u8 taskId);
static void Task_Flash(u8 taskId);
static void RunStep(u16 step, u8 slot);
static bool8 StepActive(u8 slot);
static bool8 RunGraphicsStep(u16 step, u8 *state);

static const u8 sReels[3][21] =
{
    {0, 3, 4, 1, 2, 6, 2, 5, 0, 6, 3, 1, 4, 2, 6, 0, 5, 2, 1, 6, 2},
    {0, 5, 4, 3, 1, 5, 4, 3, 2, 5, 4, 3, 0, 5, 4, 1, 3, 6, 5, 3, 4},
    {0, 3, 6, 5, 2, 3, 6, 5, 2, 3, 5, 6, 2, 3, 5, 6, 2, 3, 5, 6, 1},
};

static const u16 sOdds[6][7] =
{
    {8097, 11947, 13872, 14835, 15316, 15356, 73},
    {8087, 11938, 13863, 14825, 15306, 15352, 73},
    {8081, 11931, 13856, 14819, 15300, 15348, 73},
    {8071, 11922, 13847, 14809, 15290, 15343, 80},
    {8063, 11913, 13838, 14801, 15282, 15338, 80},
    {8137, 12028, 13974, 14947, 15433, 15499, 115},
};

static const u8 sPairs[15][2] =
{
    {0, 3},
    {0, 6},
    {3, 6},
    {1, 4},
    {1, 7},
    {4, 7},
    {2, 5},
    {2, 8},
    {5, 8},
    {0, 4},
    {0, 8},
    {4, 8},
    {2, 4},
    {2, 6},
    {4, 6},
};

static const u8 sLines[5][3] =
{
    {0, 3, 6},
    {1, 4, 7},
    {2, 5, 8},
    {0, 4, 8},
    {2, 4, 6},
};

static const u8 sBetLines[5][4] =
{
    {0, 4, 8, 3},
    {0, 3, 6, 2},
    {1, 4, 7, 1},
    {2, 5, 8, 2},
    {2, 4, 6, 3},
};

static const u16 sButtonCells[3][4] =
{
    {553, 554, 585, 586},
    {558, 559, 590, 591},
    {563, 564, 595, 596},
};

static const u16 sPayouts[] =
{
    0, 2, 6, 8, 15, 100, 300
};

static const u16 sSymbolPalettes[] =
{
    2, 2, 0, 0, 2, 4, 3
};

static const u16 sReelScale[] =
{
    288, 287, 286, 285, 284, 283, 282, 281, 280, 279, 278, 277, 276, 275, 274, 273, 272, 271, 270, 269, 268, 267, 266, 265, 264, 263, 262, 261, 260, 259, 258, 257, 256, 256, 256, 256, 256, 256, 256, 256, 256, 256, 256, 256, 256, 256, 256, 256, 256, 256, 256, 256, 256, 256, 256, 256, 256, 256, 256, 256, 256, 256, 256, 256, 257, 258, 259, 260, 261, 262, 263, 264, 265, 266, 267, 268, 269, 270, 271, 272, 273, 274, 275, 276
};

static const u8 sReelShade[] =
{
    16, 16, 16, 16, 15, 14, 13, 13, 12, 11, 10, 10, 9, 8, 7, 7, 6, 5, 4, 4, 3, 2, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 3, 4, 5, 6, 6, 7, 8, 9, 9
};

static const u16 sLineCells0[] = {164, 165, 166, 196, 197, 198, 199, 231, 300, 332, 401, 433, 502, 534, 535, 536, 537, 567, 568, 569};
static const u16 sLineCells1[] = {228, 229, 230, 247, 248, 249, 260, 261, 262, 263, 268, 273, 278, 279, 280, 281, 292, 293, 294, 311, 312, 313};
static const u16 sLineCells2[] = {324, 325, 326, 343, 344, 345, 356, 357, 358, 359, 364, 369, 374, 375, 376, 377, 388, 389, 390, 407, 408, 409};
static const u16 sLineCells3[] = {420, 421, 422, 439, 440, 441, 452, 453, 454, 455, 460, 465, 470, 471, 472, 473, 484, 485, 486, 503, 504, 505};
static const u16 sLineCells4[] = {516, 517, 518, 548, 549, 550, 487, 519, 396, 428, 305, 337, 214, 246, 183, 184, 185, 215, 216, 217};

static const struct
{
    const u16 *cells;
    u32 count;
} sLineCells[] =
{
    {sLineCells0, ARRAY_COUNT(sLineCells0)},
    {sLineCells1, ARRAY_COUNT(sLineCells1)},
    {sLineCells2, ARRAY_COUNT(sLineCells2)},
    {sLineCells3, ARRAY_COUNT(sLineCells3)},
    {sLineCells4, ARRAY_COUNT(sLineCells4)},
};

static const u32 sSymbolTiles[] = INCGFX_U32("graphics/slot_machine_frlg/symbols.png", ".4bpp.smol");
static const u32 sClefairyTiles[] = INCGFX_U32("graphics/slot_machine_frlg/clefairy.png", ".4bpp.smol");
static const u32 sDigitTiles[] = INCGFX_U32("graphics/slot_machine_frlg/digits.png", ".4bpp.smol");
static const u32 sBgTiles[] = INCGFX_U32("graphics/slot_machine_frlg/bg.png", ".4bpp.smol");
static const u32 sButtonTiles[] = INCGFX_U32("graphics/slot_machine_frlg/buttons.png", ".4bpp.smol");
static const u32 sTableTiles[] = INCGFX_U32("graphics/slot_machine_frlg/table.png", ".4bpp.smol");
static const u16 sBgMap[] = INCBIN_U16("graphics/slot_machine_frlg/bg.bin");
static const u16 sTableMap[] = INCBIN_U16("graphics/slot_machine_frlg/table.bin");
static const u16 sBgPal[] = INCGFX_U16("graphics/slot_machine_frlg/bg.pal", ".gbapal");
static const u16 sLinePal[] = INCGFX_U16("graphics/slot_machine_frlg/line.pal", ".gbapal");
static const u16 sTablePal[] = INCGFX_U16("graphics/slot_machine_frlg/table.pal", ".gbapal");
static const u16 sFlashPal[] = INCGFX_U16("graphics/slot_machine_frlg/flash.pal", ".gbapal");
static const u16 sSpritePal0[] = INCGFX_U16("graphics/slot_machine_frlg/sprite0.pal", ".gbapal");
static const u16 sSpritePal1[] = INCGFX_U16("graphics/slot_machine_frlg/sprite1.pal", ".gbapal");
static const u16 sSpritePal2[] = INCGFX_U16("graphics/slot_machine_frlg/sprite2.pal", ".gbapal");
static const u16 sSpritePal3[] = INCGFX_U16("graphics/slot_machine_frlg/sprite3.pal", ".gbapal");
static const u16 sSpritePal4[] = INCGFX_U16("graphics/slot_machine_frlg/sprite4.pal", ".gbapal");
static const u16 sSpritePal5[] = INCGFX_U16("graphics/slot_machine_frlg/sprite5.pal", ".gbapal");
static const u16 sSpritePal6[] = INCGFX_U16("graphics/slot_machine_frlg/sprite6.pal", ".gbapal");

static const struct CompressedSpriteSheet sSheets[] =
{
    {sSymbolTiles, 0xE00, 0},
    {sClefairyTiles, 0xC00, 1},
    {sDigitTiles, 0x280, 2},
};
static const struct SpritePalette sSpritePalettes[] =
{
    {sSpritePal0, 0}, {sSpritePal1, 1}, {sSpritePal2, 2},
    {sSpritePal3, 3}, {sSpritePal4, 4}, {sSpritePal5, 5},
    {sSpritePal6, 6}, {NULL},
};

static const struct OamData sSymbolOam =
{
    .affineMode = ST_OAM_AFFINE_NORMAL, .size = 2, .priority = 3,
};
static const struct OamData sDigitOam = {.shape = ST_OAM_V_RECTANGLE, .priority = 1};
static const struct OamData sClefairyOam = {.size = 2, .priority = 1};
#define STILL_ANIM(tile) {ANIMCMD_FRAME(tile, 4), ANIMCMD_END}
static const union AnimCmd sSymbolAnims[][2] =
{
    STILL_ANIM(0), STILL_ANIM(16), STILL_ANIM(32), STILL_ANIM(48),
    STILL_ANIM(64), STILL_ANIM(80), STILL_ANIM(96),
};
static const union AnimCmd *const sSymbolAnimTable[] =
{
    sSymbolAnims[0], sSymbolAnims[1], sSymbolAnims[2], sSymbolAnims[3],
    sSymbolAnims[4], sSymbolAnims[5], sSymbolAnims[6],
};
static const union AnimCmd sDigitAnims[][2] =
{
    STILL_ANIM(0), STILL_ANIM(2), STILL_ANIM(4), STILL_ANIM(6), STILL_ANIM(8),
    STILL_ANIM(10), STILL_ANIM(12), STILL_ANIM(14), STILL_ANIM(16), STILL_ANIM(18),
};
static const union AnimCmd *const sDigitAnimTable[] =
{
    sDigitAnims[0], sDigitAnims[1], sDigitAnims[2], sDigitAnims[3], sDigitAnims[4],
    sDigitAnims[5], sDigitAnims[6], sDigitAnims[7], sDigitAnims[8], sDigitAnims[9],
};
#undef STILL_ANIM
static const union AnimCmd sClefairyIdle[] = {ANIMCMD_FRAME(0, 4), ANIMCMD_END};
static const union AnimCmd sClefairySpin[] = {ANIMCMD_FRAME(0, 24), ANIMCMD_FRAME(16, 24), ANIMCMD_JUMP(0)};
static const union AnimCmd sClefairyWin[] = {ANIMCMD_FRAME(32, 28), ANIMCMD_FRAME(48, 28), ANIMCMD_JUMP(0)};
static const union AnimCmd sClefairyLose[] = {ANIMCMD_FRAME(64, 12), ANIMCMD_FRAME(80, 12), ANIMCMD_JUMP(0)};
static const union AnimCmd *const sClefairyAnims[] = {sClefairyIdle, sClefairySpin, sClefairyWin, sClefairyLose};
static const struct SpriteTemplate sSymbolTemplate =
{
    .tileTag = 0, .paletteTag = 0, .oam = &sSymbolOam, .anims = sSymbolAnimTable,
    .affineAnims = gDummySpriteAffineAnimTable, .callback = SpriteCallbackDummy,
};
static const struct SpriteTemplate sDigitTemplate =
{
    .tileTag = 2, .paletteTag = 6, .oam = &sDigitOam, .anims = sDigitAnimTable,
    .affineAnims = gDummySpriteAffineAnimTable, .callback = SpriteCallbackDummy,
};
static const struct SpriteTemplate sClefairyTemplate =
{
    .tileTag = 1, .paletteTag = 5, .oam = &sClefairyOam, .anims = sClefairyAnims,
    .affineAnims = gDummySpriteAffineAnimTable, .callback = SpriteCallbackDummy,
};

static const struct BgTemplate sBgs[] =
{
    {.bg = 0, .charBaseIndex = 0, .mapBaseIndex = 29, .priority = 0},
    {.bg = 3, .charBaseIndex = 3, .mapBaseIndex = 31, .priority = 3},
    {.bg = 2, .charBaseIndex = 2, .mapBaseIndex = 30, .priority = 2},
    {.bg = 1, .charBaseIndex = 1, .mapBaseIndex = 28, .priority = 0},
};
static const struct WindowTemplate sWindows[] =
{
    {.bg = 0, .tilemapLeft = 5, .tilemapTop = 15, .width = 20, .height = 4, .paletteNum = 15, .baseBlock = 79},
    {.bg = 0, .tilemapLeft = 0, .tilemapTop = 0, .width = 30, .height = 2, .paletteNum = 14, .baseBlock = 19},
    DUMMY_WIN_TEMPLATE,
};
static const struct WindowTemplate sYesNoWindow =
{
    .bg = 0, .tilemapLeft = 19, .tilemapTop = 9, .width = 6, .height = 4, .paletteNum = 15, .baseBlock = 159,
};
static const u8 sTextNoCoins[] = _("You've run out of COINS.\nGame over!");
static const u8 sTextQuit[] = _("Quit playing?");
static const u8 sTextKeys[] = _("{DPAD_RIGHT}COMBOS {DPAD_UPDOWN}WAGER {A_BUTTON}STOP {B_BUTTON}EXIT");

static s16 WrapPosition(s16 position)
{
    if (position < 0)
        position += REEL_LENGTH;
    if (position >= REEL_LENGTH)
        position -= REEL_LENGTH;
    return position;
}

static bool32 MatchesBias(u16 bias, u8 symbol)
{
    switch (bias)
    {
    case 0: return symbol != 4;
    case 1:
    case 2: return symbol == 4;
    case 3: return symbol == 5 || symbol == 6;
    case 4: return symbol == 2 || symbol == 3;
    case 5: return symbol == 1;
    case 6: return symbol == 0;
    }
    return FALSE;
}

static void CalcBias(void)
{
    u16 roll = Random() >> 2;
    const u16 *odds = sOdds[sSlots->machineId];
    u16 bias;
    for (bias = 0; bias < 6 && roll >= odds[bias]; bias++);
    // Jackpot and Rocket biases persist until a win. The original also keeps
    // this countdown, including its random calls, between losing spins.
    if (sSlots->bias > 4)
        return;
    if (sSlots->biasTime == 0)
    {
        if ((Random() & 0x3FFF) < odds[6])
            sSlots->biasTime = (Random() & 1) ? 5 : 60;
        if (sSlots->biasTime == 0)
        {
            sSlots->bias = bias;
            return;
        }
    }
    if (bias == 0 && (Random() & 0x3FFF) <= 0x2CCB)
        sSlots->biasTime = (Random() & 1) ? 5 : 60;
    sSlots->biasTime--;
    sSlots->bias = bias;
}

static void FillReel(u8 *symbols, u16 reel, s16 top)
{
    u32 row;
    for (row = 0; row < 3; row++)
        symbols[reel * 3 + row] = sReels[reel][WrapPosition(top + row)];
}

static bool32 TwoReelsMatch(u16 first, s16 firstTop, u16 second, s16 secondTop, u16 bias)
{
    u8 symbols[9];
    u32 i;
    memset(symbols, 7, sizeof(symbols));
    FillReel(symbols, first, firstTop);
    FillReel(symbols, second, secondTop);
    switch (bias)
    {
    case 0:
        for (i = 0; i < 3; i++)
            if (MatchesBias(1, symbols[i]))
                return FALSE;
        for (i = 0; i < ARRAY_COUNT(sPairs); i++)
            if (symbols[sPairs[i][0]] == symbols[sPairs[i][1]])
                return TRUE;
        return FALSE;
    case 1:
        if (first != 0 && second != 0)
            return TRUE;
        if (first == 1 || second == 1)
            for (i = 0; i < ARRAY_COUNT(sPairs); i += 3)
                if (symbols[sPairs[i][0]] == symbols[sPairs[i][1]])
                    return FALSE;
        for (i = 0; i < 3; i++)
            if (MatchesBias(bias, symbols[i]))
                return TRUE;
        return FALSE;
    case 2:
        if (first == 2 || second == 2)
        {
            for (i = 0; i < 9; i++)
                if (MatchesBias(bias, symbols[i]))
                    return TRUE;
            return FALSE;
        }
        break;
    }
    for (i = 0; i < ARRAY_COUNT(sPairs); i++)
        if (symbols[sPairs[i][0]] == symbols[sPairs[i][1]] && MatchesBias(bias, symbols[sPairs[i][0]]))
            return TRUE;
    return FALSE;
}

static bool32 ThreeReelsMatch(u16 reel, s16 position, u16 bias)
{
    u8 symbols[9];
    u32 i;
    FillReel(symbols, sSlots->firstReel, WrapPosition(sSlots->position[sSlots->firstReel] + 1));
    FillReel(symbols, sSlots->secondReel, WrapPosition(sSlots->position[sSlots->secondReel] + 1));
    FillReel(symbols, reel, WrapPosition(position + 1));
    switch (bias)
    {
    case 0:
        for (i = 0; i < 3; i++)
            if (MatchesBias(1, symbols[i]))
                return FALSE;
        for (i = 0; i < LINE_COUNT; i++)
            if (symbols[sLines[i][0]] == symbols[sLines[i][1]] && symbols[sLines[i][0]] == symbols[sLines[i][2]])
                return FALSE;
        return TRUE;
    case 1:
        for (i = 0; i < LINE_COUNT; i++)
            if (symbols[sLines[i][0]] == symbols[sLines[i][1]] && MatchesBias(bias, symbols[sLines[i][0]]))
                return FALSE;
        for (i = 0; i < 3; i++)
            if (MatchesBias(bias, symbols[i]))
                return TRUE;
        return FALSE;
    case 2:
        for (i = 0; i < LINE_COUNT; i++)
            if (symbols[sLines[i][0]] == symbols[sLines[i][1]] && MatchesBias(bias, symbols[sLines[i][0]]))
                return TRUE;
        return FALSE;
    }
    for (i = 0; i < LINE_COUNT; i++)
        if (symbols[sLines[i][0]] == symbols[sLines[i][1]]
         && symbols[sLines[i][0]] == symbols[sLines[i][2]]
         && MatchesBias(bias, symbols[sLines[i][0]]))
            return TRUE;
    return FALSE;
}

static s16 NextPosition(u16 reel)
{
    return WrapPosition(sSlots->position[reel] - (sSlots->offset[reel] != 0));
}

static void StopFirstReel(u16 reel)
{
    s16 next = NextPosition(reel);
    u8 slips[5];
    u32 count = 0;
    s32 slip, row;
    if (sSlots->bias == 0 && reel == 0)
    {
        for (slip = 0; slip <= 4; slip++)
        {
            for (row = 0; row < 3; row++)
                if (MatchesBias(1, sReels[reel][WrapPosition(next - slip + 1 + row)]))
                    break;
            if (row == 3)
                slips[count++] = slip;
        }
    }
    else if (sSlots->bias != 1 || reel == 0)
    {
        for (row = 0; row < 3; row++)
            if (MatchesBias(sSlots->bias, sReels[reel][WrapPosition(next + 1 + row)]))
            {
                slips[count++] = 0;
                break;
            }
        for (slip = 0; slip < 4; slip++)
            if (MatchesBias(sSlots->bias, sReels[reel][WrapPosition(next - slip)]))
                slips[count++] = slip + 1;
    }
    slip = count ? slips[Random() % count] : Random() % 5;
    sSlots->firstReel = reel;
    sSlots->stopAt[reel] = WrapPosition(next - slip);
}

static void StopSecondReel(u16 reel)
{
    s16 next = NextPosition(reel);
    s16 firstTop = WrapPosition(sSlots->position[sSlots->firstReel] + 1);
    s32 slip;
    for (slip = 0; slip <= 4; slip++)
        if (TwoReelsMatch(sSlots->firstReel, firstTop, reel, WrapPosition(next + 1 - slip), sSlots->bias))
            break;
    sSlots->twoReelsMatch = slip <= 4;
    if (slip > 4)
        slip = sSlots->bias == 5 || sSlots->bias == 6 ? 4 : 0;
    sSlots->secondReel = reel;
    sSlots->stopAt[reel] = WrapPosition(next - slip);
}

static void StopThirdReel(u16 reel)
{
    s16 next = NextPosition(reel);
    s32 slip;
    for (slip = 0; slip <= 4; slip++)
        if (ThreeReelsMatch(reel, WrapPosition(next - slip), sSlots->bias))
            break;
    if (slip > 4)
        slip = sSlots->bias == 5 || sSlots->bias == 6 ? 4 : 0;
    sSlots->stopAt[reel] = WrapPosition(next - slip);
}

static u16 CalcPayout(void)
{
    static const u8 ranks[] = {6, 5, 4, 4, 1, 3, 3};
    u8 symbols[9];
    u32 i;
    u16 best = 0;
    sSlots->payout = 0;
    for (i = 0; i < REEL_COUNT; i++)
        FillReel(symbols, i, WrapPosition(sSlots->position[i] + 1));
    for (i = 0; i < LINE_COUNT; i++)
    {
        u8 rank = 0;
        u8 a = symbols[sBetLines[i][0]];
        u8 b = symbols[sBetLines[i][1]];
        u8 c = symbols[sBetLines[i][2]];
        sSlots->lineWon[i] = FALSE;
        if (sSlots->bet < sBetLines[i][3])
            continue;
        // One or two cherries pay independently of the third reel.
        if (a == 4)
            rank = b == 4 ? 2 : 1;
        else if (a == b && a == c)
            rank = ranks[a];
        if (rank != 0)
        {
            sSlots->lineWon[i] = TRUE;
            sSlots->payout += sPayouts[rank];
            if (rank > best)
                best = rank;
        }
    }
    return best;
}

static void UpdateSymbols(void)
{
    u32 reel, row;
    for (reel = 0; reel < REEL_COUNT; reel++)
        for (row = 0; row < 5; row++)
        {
            struct Sprite *sprite = sGraphics->symbols[reel][row];
            u8 symbol = sReels[reel][WrapPosition(sSlots->position[reel] + row)];
            sprite->y2 = sSlots->offset[reel] * 8;
            StartSpriteAnim(sprite, symbol);
            sprite->oam.paletteNum = IndexOfSpritePaletteTag(sSymbolPalettes[symbol]);
        }
}

static void Task_Reels(u8 taskId)
{
    u32 reel;
    for (reel = 0; reel < REEL_COUNT; reel++)
    {
        if (!sSlots->spinning[reel] && sSlots->offset[reel] == 0)
            continue;
        if (sSlots->offset[reel] != 0 || sSlots->position[reel] != sSlots->stopAt[reel])
        {
            if (++sSlots->offset[reel] > 2)
            {
                sSlots->offset[reel] = 0;
                sSlots->position[reel] = WrapPosition(sSlots->position[reel] - 1);
            }
        }
        if (sSlots->position[reel] == sSlots->stopAt[reel])
        {
            sSlots->stopAt[reel] = NO_STOP;
            sSlots->spinning[reel] = FALSE;
        }
    }
    UpdateSymbols();
}

static void SetGameTask(TaskFunc func)
{
    gTasks[sSlots->mainTask].func = func;
    gTasks[sSlots->mainTask].data[0] = 0;
}

static void Task_GameLoop(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    u32 i;
    switch (data[0])
    {
    case 0:
        if (GetCoins() == 0)
        {
            SetGameTask(Task_NoCoins);
            break;
        }
        if (JOY_NEW(DPAD_DOWN | R_BUTTON))
        {
            u16 wager = JOY_NEW(DPAD_DOWN) ? 1 : 3 - sSlots->bet;
            if (wager > GetCoins())
                wager = GetCoins();
            sSlots->bet += wager;
            RemoveCoins(wager);
            PlaySE(SE_THUNDER2);
            RunStep(STEP_DIGITS, 0);
            RunStep(STEP_BET, 1);
            data[0] = 1;
        }
        else if (JOY_NEW(A_BUTTON) && sSlots->bet != 0)
            data[0] = 2;
        else if (JOY_NEW(B_BUTTON))
            SetGameTask(Task_Quit);
        else if (JOY_NEW(DPAD_RIGHT))
            SetGameTask(Task_Help);
        break;
    case 1:
        if (!StepActive(0) && !StepActive(1))
            data[0] = sSlots->bet == 3 || GetCoins() == 0 ? 2 : 0;
        break;
    case 2:
        CalcBias();
        for (i = 0; i < REEL_COUNT; i++)
            sSlots->spinning[i] = TRUE;
        sSlots->stoppingReel = 0;
        RunStep(STEP_SPIN, 0);
        data[0] = 3;
        break;
    case 3:
        if (!StepActive(0) && JOY_NEW(A_BUTTON))
        {
            PlaySE(SE_CONTEST_PLACE);
            switch (sSlots->stoppingReel)
            {
            case 0: StopFirstReel(0); break;
            case 1: StopSecondReel(1); break;
            case 2: StopThirdReel(2); break;
            }
            sGraphics->button = sSlots->stoppingReel;
            RunStep(STEP_PRESS_BUTTON, 0);
            data[0] = 4;
        }
        break;
    case 4:
        if (!sSlots->spinning[sSlots->stoppingReel] && !StepActive(0))
        {
            if (++sSlots->stoppingReel < REEL_COUNT)
            {
                data[0] = 3;
                break;
            }
            sSlots->payoutRank = CalcPayout();
            sSlots->bet = 0;
            sSlots->stoppingReel = 0;
            if (sSlots->payoutRank == 0)
                SetGameTask(Task_Lose);
            else
            {
                if (sSlots->payoutRank == 6)
                    IncrementGameStat(GAME_STAT_SLOT_JACKPOTS);
                sSlots->bias = 0;
                SetGameTask(Task_Payout);
            }
        }
        break;
    }
}

static void Task_NoCoins(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    switch (data[0])
    {
    case 0:
        RunStep(STEP_NO_COINS, 0);
        data[0]++;
        break;
    case 1:
        if (!StepActive(0))
            data[0]++;
        break;
    case 2:
        if (JOY_NEW(A_BUTTON | B_BUTTON | DPAD_ANY))
            SetGameTask(Task_Exit);
        break;
    }
}

static void Task_Help(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    switch (data[0])
    {
    case 0:
        RunStep(STEP_SHOW_TABLE, 0);
        data[0]++;
        break;
    case 1:
        if (!StepActive(0))
            data[0]++;
        break;
    case 2:
        if (JOY_NEW(DPAD_LEFT))
        {
            RunStep(STEP_HIDE_TABLE, 0);
            data[0]++;
        }
        break;
    case 3:
        if (!StepActive(0))
            SetGameTask(Task_GameLoop);
        break;
    }
}

static void Task_Quit(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    s8 input;
    switch (data[0])
    {
    case 0:
        RunStep(STEP_QUIT, 0);
        data[0]++;
        break;
    case 1:
        if (!StepActive(0))
            data[0]++;
        break;
    case 2:
        input = Menu_ProcessInputNoWrapClearOnChoose();
        if (input == 0)
        {
            AddCoins(sSlots->bet);
            RunStep(STEP_DIGITS, 0);
            data[0] = 3;
        }
        else if (input == 1 || input == MENU_B_PRESSED)
        {
            RunStep(STEP_CLEAR_MESSAGE, 0);
            data[0] = 4;
        }
        break;
    case 3:
        if (!StepActive(0))
            SetGameTask(Task_Exit);
        break;
    case 4:
        if (!StepActive(0))
            SetGameTask(Task_GameLoop);
        break;
    }
}

static void Task_Lose(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    switch (data[0])
    {
    case 0:
        RunStep(STEP_LOSE, 0);
        data[1] = 0;
        data[0]++;
        break;
    case 1:
        if (++data[1] > 60)
        {
            RunStep(STEP_IDLE, 0);
            RunStep(STEP_BET, 1);
            RunStep(STEP_RELEASE_BUTTONS, 2);
            data[0]++;
        }
        break;
    case 2:
        if (!StepActive(0) && !StepActive(1) && !StepActive(2))
            SetGameTask(Task_GameLoop);
        break;
    }
}

static void Task_Payout(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    switch (data[0])
    {
    case 0:
        PlayFanfare(sSlots->payoutRank >= 5 ? MUS_SLOTS_JACKPOT : MUS_SLOTS_WIN);
        RunStep(STEP_DIGITS, 0);
        RunStep(STEP_WIN, 1);
        data[1] = 8;
        data[0]++;
        break;
    case 1:
        if (++data[1] > 120)
        {
            data[1] = JOY_HELD(A_BUTTON) ? 2 : 8;
            data[0]++;
        }
        break;
    case 2:
        if (StepActive(0))
            break;
        if (IsFanfareTaskInactive() && JOY_NEW(START_BUTTON))
        {
            AddCoins(sSlots->payout);
            sSlots->payout = 0;
        }
        else if (--data[1] == 0)
        {
            if (IsFanfareTaskInactive())
                PlaySE(SE_PIN);
            if (sSlots->payout != 0)
            {
                AddCoins(1);
                sSlots->payout--;
            }
            data[1] = JOY_HELD(A_BUTTON) ? 2 : 8;
        }
        RunStep(STEP_DIGITS, 0);
        if (sSlots->payout == 0)
            data[0]++;
        break;
    case 3:
        if (IsFanfareTaskInactive() && !StepActive(0))
        {
            RunStep(STEP_END_WIN, 0);
            data[0]++;
        }
        break;
    case 4:
        if (!StepActive(0))
        {
            RunStep(STEP_BET, 0);
            RunStep(STEP_RELEASE_BUTTONS, 1);
            data[0]++;
        }
        break;
    case 5:
        if (!StepActive(0) && !StepActive(1))
            SetGameTask(Task_GameLoop);
        break;
    }
}

static void Cleanup(void)
{
    // Interrupts must stop referring to the reel data before it is freed.
    SetHBlankCallback(NULL);
    SetVBlankCallback(NULL);
    ResetTasks();
    ResetSpriteData();
    FreeAllSpritePalettes();
    FreeAllWindowBuffers();
    for (u32 bg = 0; bg < 4; bg++)
        UnsetBgTilemapBuffer(bg);
    FREE_AND_SET_NULL(sGraphics);
    FREE_AND_SET_NULL(sSlots);
}

static void Task_Exit(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    if (data[0] == 0)
    {
        RunStep(STEP_FADE_OUT, 0);
        data[0]++;
    }
    else if (!StepActive(0))
    {
        MainCallback callback = sSlots->exitCallback;
        Cleanup();
        SetMainCallback2(callback);
    }
}

static void UpdateDigits(void)
{
    u32 i;
    u16 coins = GetCoins();
    u16 payout = sSlots->payout;
    u16 divisor = 1000;
    for (i = 0; i < 4; i++, divisor /= 10)
    {
        StartSpriteAnim(sGraphics->digits[0][i], coins / divisor);
        StartSpriteAnim(sGraphics->digits[1][i], payout / divisor);
        coins %= divisor;
        payout %= divisor;
    }
}

static void SetClefairyAnim(u8 anim)
{
    u32 i;
    for (i = 0; i < 2; i++)
        StartSpriteAnim(sGraphics->clefairy[i], anim);
}

static void CreateSprites(void)
{
    u32 reel, row;
    u8 id;
    for (reel = 0; reel < ARRAY_COUNT(sSheets); reel++)
        LoadCompressedSpriteSheet(&sSheets[reel]);
    LoadSpritePalettes(sSpritePalettes);
    for (reel = 0; reel < REEL_COUNT; reel++)
        for (row = 0; row < 5; row++)
        {
            id = CreateSprite(&sSymbolTemplate, 80 + reel * 40, 44 + row * 24, 2);
            sGraphics->symbols[reel][row] = &gSprites[id];
            // All reel sprites use matrix 0; HBlank changes only its X scale.
            gSprites[id].oam.matrixNum = 0;
        }
    UpdateSymbols();
    for (row = 0; row < 4; row++)
    {
        id = CreateSprite(&sDigitTemplate, 85 + row * 7, 30, 0);
        sGraphics->digits[0][row] = &gSprites[id];
        id = CreateSprite(&sDigitTemplate, 133 + row * 7, 30, 0);
        sGraphics->digits[1][row] = &gSprites[id];
    }
    id = CreateSprite(&sClefairyTemplate, 16, 136, 1);
    sGraphics->clefairy[0] = &gSprites[id];
    id = CreateSprite(&sClefairyTemplate, 224, 136, 1);
    sGraphics->clefairy[1] = &gSprites[id];
    gSprites[id].hFlip = TRUE;
    UpdateDigits();
}

static void HBlankCB(void)
{
    u16 line = REG_VCOUNT - 43;
    if (line < ARRAY_COUNT(sReelScale))
    {
        ((volatile struct OamData *)OAM)[0].affineParam = sReelScale[line];
        REG_BLDY = sReelShade[line];
    }
    else
    {
        ((volatile struct OamData *)OAM)[0].affineParam = 0x100;
        REG_BLDY = 0;
    }
}

static void VBlankCB(void)
{
    TransferPlttBuffer();
    LoadOam();
    ProcessSpriteCopyRequests();
}

static void SetLinePalette(u32 line, u16 palette)
{
    u32 i;
    for (i = 0; i < sLineCells[line].count; i++)
    {
        u16 *cell = &sGraphics->tilemap[2][sLineCells[line].cells[i]];
        *cell = (*cell & 0xFFF) | (palette << 12);
    }
}

static void LightBet(void)
{
    u32 i;
    for (i = 0; i < LINE_COUNT; i++)
        SetLinePalette(i, sSlots->bet >= sBetLines[i][3] ? 5 : 4);
}

static void SetButtons(bool32 pressed)
{
    u32 reel, cell;
    for (reel = 0; reel < REEL_COUNT; reel++)
        if (!pressed || sGraphics->button == reel)
            for (cell = 0; cell < 4; cell++)
                sGraphics->tilemap[2][sButtonCells[reel][cell]] = pressed ? 192 + cell : sGraphics->buttonTiles[reel][cell];
}

static void PrintMessage(const u8 *text)
{
    FillWindowPixelBuffer(0, PIXEL_FILL(1));
    PutWindowTilemap(0);
    DrawTextBorderOuter(0, 1, 15);
    AddTextPrinterParameterized5(0, FONT_NORMAL, text, 1, 2, TEXT_SKIP_DRAW, NULL, 1, 2);
}

static void Task_Flash(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    u32 i;
    switch (data[0])
    {
    case 0:
        LoadPalette(sLinePal, BG_PLTT_ID(6), sizeof(sLinePal));
        for (i = 0; i < LINE_COUNT; i++)
            if (sSlots->lineWon[i])
                SetLinePalette(i, 6);
        CopyBgTilemapBufferToVram(2);
        data[0]++;
        break;
    case 1:
        if (data[1] == 0)
        {
            LoadPalette(&sFlashPal[(gSineTable[data[2]] >> 7) * 16], BG_PLTT_ID(1), PLTT_SIZE_4BPP);
            data[2] = (data[2] + 32) & 127;
            data[1] = 8;
        }
        else
            data[1]--;
        data[4] = (data[4] + 8) & 127;
        data[5] = gSineTable[data[4]] >> 5;
        BlendPalettes(1 << 6, data[5], RGB_BLACK);
        gPlttBufferFaded[BG_PLTT_ID(6) + 2] = gPlttBufferUnfaded[BG_PLTT_ID(6) + 2];
        gPlttBufferFaded[BG_PLTT_ID(6) + 4] = gPlttBufferUnfaded[BG_PLTT_ID(6) + 4];
        break;
    case 2:
        for (i = 0; i < LINE_COUNT; i++)
            if (sSlots->lineWon[i])
                SetLinePalette(i, 4);
        LoadPalette(&sBgPal[16], BG_PLTT_ID(1), PLTT_SIZE_4BPP);
        CopyBgTilemapBufferToVram(2);
        data[0]++;
        break;
    case 3:
        if (!IsDma3ManagerBusyWithBgCopy())
            DestroyTask(taskId);
        break;
    }
}

static bool8 LoadScreen(u8 *state)
{
    u32 i, j;
    static const u16 backdrop = RGB(30, 30, 31);
    // The original's text palette has darker blues than ours.
    static const u16 keyLineBlues[] = {RGB(2, 21, 27), RGB(0, 10, 14), RGB(0, 14, 17), RGB(0, 15, 24)};
    static const u8 colors[] = {15, 1, 2};
    switch (*state)
    {
    case 0:
        BlendPalettes(PALETTES_ALL, 16, RGB_BLACK);
        (*state)++;
        break;
    case 1:
        SetVBlankCallback(NULL);
        SetHBlankCallback(NULL);
        SetGpuReg(REG_OFFSET_DISPCNT, 0);
        ScanlineEffect_Stop();
        ResetSpriteData();
        FreeAllSpritePalettes();
        gReservedSpritePaletteCount = 0;
        ResetPaletteFade();
        DmaClear32(3, OAM, OAM_SIZE);
        DmaClear16(3, (void *)VRAM, 32);
        DmaClear16(3, (void *)(VRAM + 0xC000), 32);
        ResetBgPositions();
        ResetBgsAndClearDma3BusyFlags(0);
        InitBgsFromTemplates(0, sBgs, ARRAY_COUNT(sBgs));
        InitWindows(sWindows);
        DeactivateAllTextPrinters();
        for (i = 0; i < 4; i++)
            SetBgTilemapBuffer(i, sGraphics->tilemap[i]);
        CopyBgTilemapBufferToVram(3);
        ResetTempTileDataBuffers();
        DecompressAndCopyTileDataToVram(2, sBgTiles, 0, 0, 0);
        DecompressAndCopyTileDataToVram(2, sButtonTiles, 0, 192, 0);
        CpuCopy16(sBgMap, sGraphics->tilemap[2], sizeof(sBgMap));
        CopyBgTilemapBufferToVram(2);
        LoadPalette(sBgPal, 0, sizeof(sBgPal));
        LoadPalette(sLinePal, BG_PLTT_ID(5), sizeof(sLinePal));
        LoadPalette(sTablePal, BG_PLTT_ID(7), sizeof(sTablePal));
        LoadPalette(&backdrop, 0, sizeof(backdrop));
        LoadUserWindowBorderGfx(0, 10, BG_PLTT_ID(13));
        LoadStdWindowGfx(0, 1, BG_PLTT_ID(15));
        DecompressAndCopyTileDataToVram(1, sTableTiles, 0, 0, 0);
        CpuCopy16(sTableMap, sGraphics->tilemap[1], sizeof(sTableMap));
        CopyBgTilemapBufferToVram(1);
        LoadPalette(GetTextWindowPalette(2), BG_PLTT_ID(14), PLTT_SIZE_4BPP);
        LoadPalette(keyLineBlues, BG_PLTT_ID(14) + 12, sizeof(keyLineBlues));
        FillWindowPixelBuffer(1, PIXEL_FILL(15));
        PutWindowTilemap(1);
        AddTextPrinterParameterized3(1, FONT_SMALL, 236 - GetStringWidth(FONT_SMALL, sTextKeys, 0), 0, colors, 0, sTextKeys);
        CopyBgTilemapBufferToVram(0);
        SetGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
        SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT1_BG3 | BLDCNT_TGT1_OBJ | BLDCNT_TGT1_BD | BLDCNT_EFFECT_DARKEN);
        CreateSprites();
        BlendPalettes(PALETTES_ALL, 16, RGB_BLACK);
        SetVBlankCallback(VBlankCB);
        SetHBlankCallback(HBlankCB);
        (*state)++;
        break;
    case 2:
        if (FreeTempTileDataBuffersIfPossible())
            break;
        ShowBg(0);
        ShowBg(3);
        ShowBg(2);
        HideBg(1);
        for (i = 0; i < REEL_COUNT; i++)
            for (j = 0; j < 4; j++)
                sGraphics->buttonTiles[i][j] = sGraphics->tilemap[2][sButtonCells[i][j]];
        BlendPalettes(PALETTES_ALL, 16, RGB_BLACK);
        BeginNormalPaletteFade(PALETTES_ALL, -1, 16, 0, RGB_BLACK);
        EnableInterrupts(INTR_FLAG_VBLANK | INTR_FLAG_HBLANK);
        (*state)++;
        break;
    case 3:
        UpdatePaletteFade();
        return gPaletteFade.active;
    }
    return TRUE;
}

static bool8 RunGraphicsStep(u16 step, u8 *state)
{
    switch (step)
    {
    case STEP_LOAD:
        return LoadScreen(state);
    case STEP_FADE_OUT:
        if (*state == 0)
        {
            BeginNormalPaletteFade(PALETTES_ALL, -1, 0, 16, RGB_BLACK);
            (*state)++;
            return TRUE;
        }
        return gPaletteFade.active;
    case STEP_BET:
        if (*state != 0)
            return IsDma3ManagerBusyWithBgCopy();
        LightBet();
        CopyBgTilemapBufferToVram(2);
        break;
    case STEP_SPIN:
        SetClefairyAnim(1);
        return FALSE;
    case STEP_WIN:
        SetClefairyAnim(2);
        CreateTask(Task_Flash, 3);
        return FALSE;
    case STEP_END_WIN:
        if (*state == 0)
            gTasks[FindTaskIdByFunc(Task_Flash)].data[0] = 2;
        else if (!FuncIsActiveTask(Task_Flash))
        {
            SetClefairyAnim(0);
            return FALSE;
        }
        break;
    case STEP_LOSE:
        SetClefairyAnim(3);
        return FALSE;
    case STEP_IDLE:
        SetClefairyAnim(0);
        return FALSE;
    case STEP_DIGITS:
        UpdateDigits();
        return FALSE;
    case STEP_NO_COINS:
    case STEP_QUIT:
    case STEP_CLEAR_MESSAGE:
        if (*state != 0)
            return IsDma3ManagerBusyWithBgCopy();
        if (step == STEP_CLEAR_MESSAGE)
            ClearStdWindowAndFrameToTransparent(0, FALSE);
        else
        {
            PrintMessage(step == STEP_QUIT ? sTextQuit : sTextNoCoins);
            if (step == STEP_QUIT)
                CreateYesNoMenuAtPos(&sYesNoWindow, FONT_NORMAL, 0, 2, 10, 13, 0);
        }
        CopyWindowToVram(0, COPYWIN_FULL);
        break;
    case STEP_PRESS_BUTTON:
    case STEP_RELEASE_BUTTONS:
        if (*state != 0)
            return IsDma3ManagerBusyWithBgCopy();
        SetButtons(step == STEP_PRESS_BUTTON);
        CopyBgTilemapBufferToVram(2);
        break;
    case STEP_SHOW_TABLE:
        switch (*state)
        {
        case 0:
            SetGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_WIN0_ON);
            SetGpuReg(REG_OFFSET_WININ, 0x3F);
            SetGpuReg(REG_OFFSET_WINOUT, 0x3D);
            SetGpuReg(REG_OFFSET_WIN0H, 0);
            SetGpuReg(REG_OFFSET_WIN0V, 160);
            ShowBg(1);
            PlaySE(SE_WIN_OPEN);
            sGraphics->tableWidth = 0;
            break;
        case 1:
            sGraphics->tableWidth += 16;
            if (sGraphics->tableWidth >= 256)
            {
                sGraphics->tableWidth = 256;
                (*state)++;
            }
            ChangeBgX(1, (256 - sGraphics->tableWidth) << 8, BG_COORD_SET);
            SetGpuReg(REG_OFFSET_WIN0H, sGraphics->tableWidth);
            return TRUE;
        case 2:
            return FALSE;
        }
        break;
    case STEP_HIDE_TABLE:
        switch (*state)
        {
        case 0:
            PlaySE(SE_WIN_OPEN);
            (*state)++;
            [[fallthrough]];
        case 1:
            sGraphics->tableWidth -= 16;
            if (sGraphics->tableWidth <= 0)
            {
                sGraphics->tableWidth = 0;
                (*state)++;
            }
            ChangeBgX(1, (256 - sGraphics->tableWidth) << 8, BG_COORD_SET);
            SetGpuReg(REG_OFFSET_WIN0H, sGraphics->tableWidth);
            return TRUE;
        case 2:
            HideBg(1);
            ClearGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_WIN0_ON);
            break;
        case 3:
            return FALSE;
        }
        break;
    }
    (*state)++;
    return TRUE;
}

static void RunStep(u16 step, u8 slot)
{
    sGraphics->steps[slot].id = step;
    sGraphics->steps[slot].state = 0;
    sGraphics->steps[slot].active = RunGraphicsStep(step, &sGraphics->steps[slot].state);
}

static bool8 StepActive(u8 slot)
{
    return sGraphics->steps[slot].active;
}

static void Task_Setup(u8 taskId)
{
    u32 i;
    for (i = 0; i < ARRAY_COUNT(sGraphics->steps); i++)
        if (sGraphics->steps[i].active)
            sGraphics->steps[i].active = RunGraphicsStep(sGraphics->steps[i].id, &sGraphics->steps[i].state);
}

static void CB2_InitSlots(void)
{
    RunTasks();
    AnimateSprites();
    BuildOamBuffer();
    switch (gMain.state)
    {
    case 0:
        CreateTask(Task_Setup, 2);
        RunStep(STEP_LOAD, 0);
        gMain.state++;
        break;
    case 1:
        if (!StepActive(0))
        {
            sSlots->mainTask = CreateTask(Task_GameLoop, 0);
            sSlots->reelTask = CreateTask(Task_Reels, 1);
            SetMainCallback2(CB2_RunSlots);
        }
        break;
    }
}

static void CB2_RunSlots(void)
{
    RunTasks();
    AnimateSprites();
    BuildOamBuffer();
    UpdatePaletteFade();
}

void PlaySlotMachineFrlg(u16 machineId, MainCallback exitCallback)
{
    u32 i;
    ResetTasks();
    sSlots = AllocZeroed(sizeof(*sSlots));
    sGraphics = AllocZeroed(sizeof(*sGraphics));
    if (sSlots == NULL || sGraphics == NULL)
    {
        FREE_AND_SET_NULL(sSlots);
        FREE_AND_SET_NULL(sGraphics);
        SetMainCallback2(exitCallback);
        return;
    }
    sSlots->exitCallback = exitCallback;
    sSlots->machineId = machineId < ARRAY_COUNT(sOdds) ? machineId : 0;
    for (i = 0; i < REEL_COUNT; i++)
        sSlots->stopAt[i] = NO_STOP;
    SetMainCallback2(CB2_InitSlots);
}

#endif // IS_FRLG
