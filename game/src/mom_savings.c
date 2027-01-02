#include "global.h"
#include "battle.h"
#include "event_data.h"
#include "international_string_util.h"
#include "main.h"
#include "menu.h"
#include "mom_savings.h"
#include "money.h"
#include "random.h"
#include "script.h"
#include "sound.h"
#include "string_util.h"
#include "task.h"
#include "text.h"
#include "window.h"
#include "constants/items.h"
#include "constants/songs.h"

// Mom's savings in Johto. They stay in reserved variables, so the save format is the same as before.
#if IS_HGSS

#define WINDOW_WIDTH 14
#define DIGIT_WIDTH 7
#define DIGITS_LEFT (WINDOW_WIDTH * 8 - 4 - MAX_MONEY_DIGITS * DIGIT_WIDTH)

#define tWindowId data[0]
#define tPlace    data[1] // 0 is the last digit
#define tWithdraw data[2]

static EWRAM_DATA u32 sAmount = 0;
static EWRAM_DATA u32 sMaxAmount = 0;
static EWRAM_DATA bool8 sSentWinnings = FALSE;

u32 GetMomSavings(void)
{
    return VarGet(VAR_MOM_SAVINGS_LOW) | (VarGet(VAR_MOM_SAVINGS_HIGH) << 16);
}

void SetMomSavings(u32 amount)
{
    VarSet(VAR_MOM_SAVINGS_LOW, amount);
    VarSet(VAR_MOM_SAVINGS_HIGH, amount >> 16);
}

// What she buys once each, in this order, as soon as the savings reach the amount.
static const struct
{
    u16 savings;
    u16 price;
    enum Item item;
} sGifts[MOM_GIFTS_COUNT] =
{
    {  900,  600, ITEM_SUPER_POTION},
    { 4000,  270, ITEM_REPEL},
    { 7000,  600, ITEM_SUPER_POTION},
    {10000,  100, ITEM_SILK_SCARF},
    {15000, 3000, ITEM_MOON_STONE},
    {19000,  900, ITEM_HYPER_POTION},
    {30000,  200, ITEM_CHOICE_SCARF},
    {40000,  200, ITEM_MUSCLE_BAND},
    {50000,  200, ITEM_FOCUS_SASH},
};

// Each weakens one type of attack.
static const enum Item sBerries[] =
{
    ITEM_OCCA_BERRY, ITEM_PASSHO_BERRY, ITEM_WACAN_BERRY, ITEM_RINDO_BERRY, ITEM_YACHE_BERRY, ITEM_CHOPLE_BERRY,
    ITEM_KEBIA_BERRY, ITEM_SHUCA_BERRY, ITEM_COBA_BERRY, ITEM_PAYAPA_BERRY, ITEM_TANGA_BERRY, ITEM_CHARTI_BERRY,
    ITEM_KASIB_BERRY, ITEM_HABAN_BERRY, ITEM_COLBUR_BERRY, ITEM_BABIRI_BERRY, ITEM_CHILAN_BERRY,
};

#define BERRY_SAVINGS 3000
#define BERRY_PRICE 100
#define BERRY_COUNT 5

// The waiting gifts take 5 bits each, the oldest first. 0 is none, then the gifts and then the Berries.
#define WAITING_BITS 5
STATIC_ASSERT(MOM_GIFTS_COUNT + ARRAY_COUNT(sBerries) < (1 << WAITING_BITS), MomGiftFitsItsBits)

static u32 GetWaitingGift(u32 slot)
{
    return (VarGet(VAR_MOM_GIFTS_WAITING_1 + slot / 3) >> (slot % 3 * WAITING_BITS)) & ((1 << WAITING_BITS) - 1);
}

static void SetWaitingGift(u32 slot, u32 gift)
{
    u32 var = VAR_MOM_GIFTS_WAITING_1 + slot / 3;
    u32 shift = slot % 3 * WAITING_BITS;

    VarSet(var, (VarGet(var) & ~(((1 << WAITING_BITS) - 1) << shift)) | (gift << shift));
}

static u32 CountWaitingGifts(void)
{
    u32 count = 0;

    while (count < MOM_GIFTS_WAITING_MAX && GetWaitingGift(count) != 0)
        count++;
    return count;
}

// Buys at most one gift after the savings grew from `before`.
static void BuyGift(u32 before, bool32 wonInBattle)
{
    u32 savings = GetMomSavings();
    u32 bought = VarGet(VAR_MOM_GIFTS_BOUGHT);
    u32 waiting = CountWaitingGifts();

    if (waiting == MOM_GIFTS_WAITING_MAX || savings <= before)
        return;

    if (bought < MOM_GIFTS_COUNT && savings >= sGifts[bought].savings)
    {
        SetMomSavings(savings - sGifts[bought].price);
        VarSet(VAR_MOM_GIFTS_BOUGHT, bought + 1);
        SetWaitingGift(waiting, 1 + bought);
    }
    else if (wonInBattle && savings / BERRY_SAVINGS > before / BERRY_SAVINGS)
    {
        SetMomSavings(savings - BERRY_PRICE);
        SetWaitingGift(waiting, 1 + MOM_GIFTS_COUNT + Random() % ARRAY_COUNT(sBerries));
    }
}

// VAR_RESULT is how many gifts wait. VAR_0x8004 and VAR_0x8005 are the oldest one and how many of it.
void CheckMomGifts(struct ScriptContext *ctx)
{
    u32 gift = GetWaitingGift(0);

    Script_RequestEffects(SCREFF_V1);
    gSpecialVar_Result = CountWaitingGifts();
    if (gift > MOM_GIFTS_COUNT)
    {
        gSpecialVar_0x8004 = sBerries[gift - MOM_GIFTS_COUNT - 1];
        gSpecialVar_0x8005 = BERRY_COUNT;
    }
    else if (gift != 0)
    {
        gSpecialVar_0x8004 = sGifts[gift - 1].item;
        gSpecialVar_0x8005 = 1;
    }
}

// The oldest gift was handed over.
void RemoveMomGift(struct ScriptContext *ctx)
{
    Script_RequestEffects(SCREFF_V1);
    for (u32 i = 0; i < MOM_GIFTS_WAITING_MAX; i++)
        SetWaitingGift(i, i + 1 < MOM_GIFTS_WAITING_MAX ? GetWaitingGift(i + 1) : 0);
}

// Returns the part of the winnings that goes to Mom instead of the player.
u32 SendWinningsToMom(u32 winnings)
{
    u32 share = 0;

    if (VarGet(VAR_MOM_SAVINGS_STATE) == MOM_SAVES_MONEY && GetMoney(&gSaveBlock1Ptr->money) < MAX_MONEY)
        share = min(winnings / 4, MAX_MONEY - GetMomSavings());
    SetMomSavings(GetMomSavings() + share);
    BuyGift(GetMomSavings() - share, TRUE);
    sSentWinnings = share != 0;
    return share;
}

void BS_JumpIfNothingSentToMom(void)
{
    const u8 *args = gBattlescriptCurrInstr + 5; // after the opcode and this function

    if (sSentWinnings)
    {
        gBattleStruct->trainerSlideMsg = COMPOUND_STRING("Sent some to Mom!\p");
        gBattlescriptCurrInstr = args + 4;
    }
    else
    {
        gBattlescriptCurrInstr = T1_READ_PTR(args);
    }
}

void CheckMomTransfer(struct ScriptContext *ctx)
{
    u32 from = GetMoney(&gSaveBlock1Ptr->money);
    u32 to = GetMomSavings();

    Script_RequestEffects(SCREFF_V1);
    if (gSpecialVar_0x8004 == MOM_WITHDRAW)
    {
        u32 temp;

        SWAP(from, to, temp);
    }

    sMaxAmount = min(from, MAX_MONEY - to);
    if (from == 0)
        gSpecialVar_Result = MOM_TRANSFER_NOTHING;
    else if (sMaxAmount == 0)
        gSpecialVar_Result = MOM_TRANSFER_NO_ROOM;
    else
        gSpecialVar_Result = MOM_TRANSFER_OK;
}

static void PrintAmountRow(u32 windowId, u32 y, const u8 *label, u32 amount)
{
    u8 text[MAX_MONEY_DIGITS + 2];

    text[0] = CHAR_CURRENCY;
    ConvertIntToDecimalStringN(&text[1], amount, STR_CONV_MODE_LEFT_ALIGN, MAX_MONEY_DIGITS);
    AddTextPrinterParameterized(windowId, FONT_NORMAL, label, 0, y, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(windowId, FONT_NORMAL, text, GetStringRightAlignXOffset(FONT_NORMAL, text, WINDOW_WIDTH * 8 - 4), y, TEXT_SKIP_DRAW, NULL);
}

static void PrintTransfer(struct Task *task)
{
    static const u8 sColors[] = {TEXT_COLOR_WHITE, TEXT_COLOR_DARK_GRAY, TEXT_COLOR_LIGHT_GRAY};
    static const u8 sChosenColors[] = {TEXT_COLOR_WHITE, TEXT_COLOR_RED, TEXT_COLOR_LIGHT_RED};
    u8 digits[MAX_MONEY_DIGITS + 1];
    u32 windowId = task->tWindowId;

    FillWindowPixelBuffer(windowId, PIXEL_FILL(1));
    PrintAmountRow(windowId, 0, COMPOUND_STRING("You"), GetMoney(&gSaveBlock1Ptr->money));
    PrintAmountRow(windowId, 16, COMPOUND_STRING("Mom"), GetMomSavings());
    AddTextPrinterParameterized(windowId, FONT_NORMAL, task->tWithdraw ? COMPOUND_STRING("Withdraw") : COMPOUND_STRING("Deposit"), 0, 32, TEXT_SKIP_DRAW, NULL);

    ConvertIntToDecimalStringN(digits, sAmount, STR_CONV_MODE_LEADING_ZEROS, MAX_MONEY_DIGITS);
    for (u32 i = 0; i < MAX_MONEY_DIGITS; i++)
    {
        u8 digit[] = {digits[i], EOS};
        bool32 chosen = i == MAX_MONEY_DIGITS - 1 - task->tPlace;

        AddTextPrinterParameterized3(windowId, FONT_NORMAL, DIGITS_LEFT + i * DIGIT_WIDTH, 32, chosen ? sChosenColors : sColors, TEXT_SKIP_DRAW, digit);
    }
    CopyWindowToVram(windowId, COPYWIN_GFX);
}

static void Task_MomTransfer(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    u32 unit = 1;

    for (s32 i = 0; i < task->tPlace; i++)
        unit *= 10;

    if (JOY_NEW(A_BUTTON | B_BUTTON))
    {
        u32 savings = GetMomSavings();

        PlaySE(SE_SELECT);
        if (JOY_NEW(B_BUTTON))
            sAmount = 0;
        if (task->tWithdraw)
        {
            SetMomSavings(savings - sAmount);
            AddMoney(&gSaveBlock1Ptr->money, sAmount);
        }
        else
        {
            RemoveMoney(&gSaveBlock1Ptr->money, sAmount);
            SetMomSavings(savings + sAmount);
            BuyGift(savings, FALSE);
        }
        gSpecialVar_Result = sAmount != 0;
        ClearStdWindowAndFrame(task->tWindowId, TRUE);
        RemoveWindow(task->tWindowId);
        DestroyTask(taskId);
        ScriptContext_Enable();
        return;
    }

    if (JOY_REPEAT(DPAD_LEFT) && task->tPlace < MAX_MONEY_DIGITS - 1)
        task->tPlace++;
    else if (JOY_REPEAT(DPAD_RIGHT) && task->tPlace > 0)
        task->tPlace--;
    else if (JOY_REPEAT(DPAD_UP))
        sAmount += sAmount / unit % 10 == 9 ? -9 * unit : unit;
    else if (JOY_REPEAT(DPAD_DOWN))
        sAmount += sAmount / unit % 10 == 0 ? 9 * unit : -unit;
    else
        return;

    sAmount = min(sAmount, sMaxAmount);
    PlaySE(SE_SELECT);
    PrintTransfer(task);
}

// Follows CheckMomTransfer. VAR_RESULT is TRUE if money changed hands.
void OpenMomTransfer(struct ScriptContext *ctx)
{
    static const struct WindowTemplate sTemplate =
    {
        .bg = 0,
        .tilemapLeft = 1,
        .tilemapTop = 1,
        .width = WINDOW_WIDTH,
        .height = 6,
        .paletteNum = 15,
        .baseBlock = 8,
    };
    struct Task *task;

    Script_RequestEffects(SCREFF_V1 | SCREFF_HARDWARE | SCREFF_SAVE);
    task = &gTasks[CreateTask(Task_MomTransfer, 80)];
    sAmount = 0;
    task->tWithdraw = gSpecialVar_0x8004 == MOM_WITHDRAW;
    task->tWindowId = AddWindow(&sTemplate);
    DrawStdWindowFrame(task->tWindowId, TRUE);
    PrintTransfer(task);
}

#endif // IS_HGSS
