#include "global.h"
#include "battle.h"
#include "battle_script_commands.h"
#include "battle_scripts.h"
#include "battle_setup.h"
#include "bg.h"
#include "dma3.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "main.h"
#include "malloc.h"
#include "menu.h"
#include "mom_savings.h"
#include "money.h"
#include "script.h"
#include "sprite.h"
#include "string_util.h"
#include "task.h"
#include "text.h"
#include "constants/battle_script_commands.h"
#include "constants/event_objects.h"
#include "constants/opponents.h"
#include "test/test.h"

// Run with BUILD=heartgold. The other games have no Mom who saves money.
#if IS_HGSS

extern const u8 NewBarkTown_House1_1F_EventScript_Mom[];
extern const u8 NewBarkTown_House1_1F_Text_WhereToGo[];
extern const u8 NewBarkTown_House1_1F_Text_SaveYourMoney[];
extern const u8 NewBarkTown_House1_1F_Text_AboutYourMoney[];
extern const u8 NewBarkTown_House1_1F_Text_WhatShallWeDo[];
extern const u8 NewBarkTown_House1_1F_Text_HowMuchDeposit[];
extern const u8 NewBarkTown_House1_1F_Text_HowMuchWithdraw[];
extern const u8 NewBarkTown_House1_1F_Text_NothingToDeposit[];
extern const u8 NewBarkTown_House1_1F_Text_MomIsFull[];
extern const u8 NewBarkTown_House1_1F_Text_NothingSaved[];
extern const u8 NewBarkTown_House1_1F_Text_PlayerIsFull[];

extern void (*const gBattleScriptingCommandsTable[])(void);

#define MONEY GetMoney(&gSaveBlock1Ptr->money)
#define STATE VarGet(VAR_MOM_SAVINGS_STATE)
#define DEPOSIT 0
#define WITHDRAW 1
#define TOGGLE 2

static void Frame(u16 key)
{
    gMain.newKeys = gMain.newAndRepeatedKeys = key;
    ScriptContext_RunScript();
    RunTasks();
    RunTextPrinters();
    gMain.newKeys = gMain.newAndRepeatedKeys = 0;
    ClearDma3Requests();
    ClearSpriteCopyRequests();
}

static bool32 TalkEnded(void)
{
    return !ArePlayerFieldControlsLocked();
}

// Runs until the script waits for a choice under `text`.
static bool32 Asks(const u8 *text)
{
    u8 expected[200];

    StringExpandPlaceholders(expected, text);
    for (u32 i = 0; i < 3000 && !TalkEnded(); i++)
    {
        if (!ScriptContext_IsEnabled())
        {
            for (u32 j = 0; j < 10; j++) // the YES/NO box ignores keys at first
                Frame(0);
            return StringCompare(gStringVar4, expected) == 0;
        }
        Frame(i % 2 ? A_BUTTON : 0);
    }
    return FALSE;
}

// Runs to the end of the talk. TRUE if `text` was the last thing that she said.
static bool32 EndsWith(const u8 *text)
{
    u8 expected[200];

    StringExpandPlaceholders(expected, text);
    for (u32 i = 0; i < 3000 && !TalkEnded(); i++)
        Frame(i % 2 ? A_BUTTON : 0);
    return TalkEnded() && StringCompare(gStringVar4, expected) == 0;
}

static bool32 Ends(void)
{
    return EndsWith(gStringVar4) || TalkEnded();
}

static void Talk(void)
{
    ScriptContext_SetupScript(NewBarkTown_House1_1F_EventScript_Mom);
    LockPlayerFieldControls();
}

static void Press(u16 key, u32 times)
{
    while (times--)
        Frame(key);
}

static bool32 OpenMenu(u32 row)
{
    Talk();
    if (!Asks(NewBarkTown_House1_1F_Text_AboutYourMoney))
        return FALSE;
    Frame(A_BUTTON);
    if (!Asks(NewBarkTown_House1_1F_Text_WhatShallWeDo))
        return FALSE;
    Press(DPAD_DOWN, row);
    Frame(A_BUTTON);
    return TRUE;
}

static void Start(u32 money, u32 savings, u32 state)
{
    static const struct BgTemplate bg = {.bg = 0, .mapBaseIndex = 31};
    struct ObjectEvent *player = &gObjectEvents[0];

    ResetBgsAndClearDma3BusyFlags(FALSE);
    InitBgsFromTemplates(0, &bg, 1);
    SetDefaultFontsPointer();
    InitStandardTextBoxWindows();
    ResetSpriteData();
    FreeAllSpritePalettes();
    ResetTasks();
    memset(gObjectEvents, 0, sizeof(gObjectEvents));
    gPlayerAvatar.objectEventId = 0;
    player->active = player->isPlayer = TRUE;
    player->localId = LOCALID_PLAYER;
    player->graphicsId = OBJ_EVENT_GFX_BRENDAN_NORMAL;
    player->facingDirection = DIR_NORTH;
    player->spriteId = CreateObjectGraphicsSprite(player->graphicsId, SpriteCallbackDummy, 80, 80, 0);
    gSelectedObjectEvent = 1; // Nobody has to turn around.
    FlagSet(FLAG_SYS_POKEMON_GET);
    FlagSet(FLAG_RECEIVED_POKEGEAR);
    VarSet(VAR_ELMS_LAB_STATE, 5);
    VarSet(VAR_MOM_SAVINGS_STATE, state);
    SetMoney(&gSaveBlock1Ptr->money, money);
    SetMomSavings(savings);
    VarSet(VAR_MOM_GIFTS_BOUGHT, MOM_GIFTS_COUNT); // test/mom_gifts.c is about what she buys
}

static void End(void)
{
    ScriptContext_Init();
    UnlockPlayerFieldControls();
    ResetTasks();
    DestroySprite(&gSprites[gObjectEvents[0].spriteId]);
    memset(gObjectEvents, 0, sizeof(gObjectEvents));
    FreeAllOverworldWindowBuffers();
    FlagClear(FLAG_SYS_POKEMON_GET);
    FlagClear(FLAG_RECEIVED_POKEGEAR);
    VarSet(VAR_ELMS_LAB_STATE, 0);
    VarSet(VAR_MOM_SAVINGS_STATE, MOM_HAS_NOT_ASKED);
    SetMoney(&gSaveBlock1Ptr->money, 0);
    SetMomSavings(0);
    VarSet(VAR_MOM_GIFTS_BOUGHT, 0);
}

TEST("Mom offers to save money once Elm has the Egg, and remembers the answer")
{
    u32 key, state;

    PARAMETRIZE { key = A_BUTTON; state = MOM_SAVES_MONEY; }
    PARAMETRIZE { key = B_BUTTON; state = MOM_SAVES_NOTHING; }

    Start(3000, 0, MOM_HAS_NOT_ASKED);
    VarSet(VAR_ELMS_LAB_STATE, 4);
    Talk();
    EXPECT(EndsWith(NewBarkTown_House1_1F_Text_WhereToGo));
    EXPECT_EQ(STATE, MOM_HAS_NOT_ASKED);

    VarSet(VAR_ELMS_LAB_STATE, 5);
    Talk();
    EXPECT(Asks(NewBarkTown_House1_1F_Text_SaveYourMoney));
    Frame(key);
    EXPECT(Ends());
    EXPECT_EQ(STATE, state);

    // The third row turns it around, and back.
    EXPECT(OpenMenu(TOGGLE));
    EXPECT(Ends());
    EXPECT_EQ(STATE, MOM_SAVES_MONEY + MOM_SAVES_NOTHING - state);
    EXPECT(OpenMenu(TOGGLE));
    EXPECT(Ends());
    EXPECT_EQ(STATE, state);
    EXPECT_EQ(MONEY, 3000);
    EXPECT_EQ(GetMomSavings(), 0);
    End();
}

TEST("Money moves to Mom and back by the chosen amount")
{
    Start(300000, 70000, MOM_SAVES_MONEY);

    // 200,030: three tens, then a two five places to the left of the last digit
    EXPECT(OpenMenu(DEPOSIT));
    EXPECT(Asks(NewBarkTown_House1_1F_Text_HowMuchDeposit));
    Press(DPAD_LEFT, 1);
    Press(DPAD_UP, 3);
    Press(DPAD_LEFT, 9);
    Press(DPAD_UP, 2);
    Frame(A_BUTTON);
    EXPECT(Ends());
    EXPECT_EQ(MONEY, 99970);
    EXPECT_EQ(GetMomSavings(), 270030);

    // Down from 0 is 9, and no amount is more than she has.
    EXPECT(OpenMenu(WITHDRAW));
    EXPECT(Asks(NewBarkTown_House1_1F_Text_HowMuchWithdraw));
    Press(DPAD_DOWN, 1);
    Frame(A_BUTTON);
    EXPECT(Ends());
    EXPECT_EQ(MONEY, 99979);
    EXPECT_EQ(GetMomSavings(), 270021);

    EXPECT(OpenMenu(WITHDRAW));
    EXPECT(Asks(NewBarkTown_House1_1F_Text_HowMuchWithdraw));
    Press(DPAD_LEFT, 5);
    Press(DPAD_UP, 5);
    Frame(A_BUTTON);
    EXPECT(Ends());
    EXPECT_EQ(MONEY, 370000);
    EXPECT_EQ(GetMomSavings(), 0);

    EXPECT(OpenMenu(DEPOSIT));
    EXPECT(Asks(NewBarkTown_House1_1F_Text_HowMuchDeposit));
    Press(DPAD_UP, 5);
    Frame(B_BUTTON);
    EXPECT(Ends());
    EXPECT_EQ(MONEY, 370000);
    EXPECT_EQ(GetMomSavings(), 0);
    End();
}

TEST("Mom moves nothing that is not there or has no room")
{
    u32 row, money, savings;
    const u8 *text;

    PARAMETRIZE { row = DEPOSIT;  money = 0;         savings = 500;       text = NewBarkTown_House1_1F_Text_NothingToDeposit; }
    PARAMETRIZE { row = DEPOSIT;  money = 500;       savings = MAX_MONEY; text = NewBarkTown_House1_1F_Text_MomIsFull; }
    PARAMETRIZE { row = WITHDRAW; money = 500;       savings = 0;         text = NewBarkTown_House1_1F_Text_NothingSaved; }
    PARAMETRIZE { row = WITHDRAW; money = MAX_MONEY; savings = 500;       text = NewBarkTown_House1_1F_Text_PlayerIsFull; }

    Start(money, savings, MOM_SAVES_NOTHING);
    EXPECT(OpenMenu(row));
    EXPECT(EndsWith(text));
    EXPECT_EQ(MONEY, money);
    EXPECT_EQ(GetMomSavings(), savings);
    End();
}

TEST("A transfer stops at the limit of the other side")
{
    Start(900000, MAX_MONEY - 5, MOM_SAVES_MONEY);
    EXPECT(OpenMenu(DEPOSIT));
    EXPECT(Asks(NewBarkTown_House1_1F_Text_HowMuchDeposit));
    Press(DPAD_LEFT, 5);
    Press(DPAD_UP, 1);
    Frame(A_BUTTON);
    EXPECT(Ends());
    EXPECT_EQ(MONEY, 899995);
    EXPECT_EQ(GetMomSavings(), MAX_MONEY);
    End();
}

// The real battle script and its commands. Returns what the Trainer paid in total.
static u32 WinBattle(bool32 *toldAboutMom)
{
    u32 before = MONEY + GetMomSavings();
    struct BattleStruct *backup = gBattleStruct;

    gBattleStruct = AllocZeroed(sizeof(*gBattleStruct));
    gBattleStruct->moneyMultiplier = 1;
    gBattleTypeFlags = BATTLE_TYPE_TRAINER;
    gBattleOutcome = B_OUTCOME_WON;
    TRAINER_BATTLE_PARAM.opponentA = TRAINER_JOHTO_LEADER_FALKNER;

    gBattlescriptCurrInstr = BattleScript_LocalBattleWonReward;
    gBattleScriptingCommandsTable[*gBattlescriptCurrInstr]();
    while (*gBattlescriptCurrInstr != B_SCR_OP_CALLNATIVE)
        gBattlescriptCurrInstr++; // The two commands between show how much it was.
    gBattleScriptingCommandsTable[*gBattlescriptCurrInstr]();
    *toldAboutMom = *gBattlescriptCurrInstr == B_SCR_OP_PRINTSTRING;
    if (*toldAboutMom)
        EXPECT_EQ(StringCompare(gBattleStruct->trainerSlideMsg, COMPOUND_STRING("Sent some to Mom!\p")), 0);

    Free(gBattleStruct);
    gBattleStruct = backup;
    gBattleOutcome = 0;
    gBattleTypeFlags = 0;
    return MONEY + GetMomSavings() - before;
}

TEST("A quarter of the winnings goes to Mom only while she saves")
{
    u32 state, money, savings, winnings;
    bool32 told;

    PARAMETRIZE { state = MOM_SAVES_MONEY;   money = 1000; }
    PARAMETRIZE { state = MOM_SAVES_NOTHING; money = 1000; }
    PARAMETRIZE { state = MOM_HAS_NOT_ASKED; money = 1000; }
    PARAMETRIZE { state = MOM_SAVES_MONEY;   money = MAX_MONEY; }

    VarSet(VAR_MOM_SAVINGS_STATE, state);
    SetMoney(&gSaveBlock1Ptr->money, money);
    SetMomSavings(65500); // The sum needs both variables.
    VarSet(VAR_MOM_GIFTS_BOUGHT, MOM_GIFTS_COUNT);
    winnings = WinBattle(&told);
    savings = GetMomSavings() - 65500;

    if (money == MAX_MONEY)
    {
        EXPECT_EQ(winnings, 0);
        EXPECT_EQ(savings, 0);
    }
    else
    {
        EXPECT_GE(winnings, 4);
        EXPECT_EQ(savings, state == MOM_SAVES_MONEY ? winnings / 4 : 0);
    }
    EXPECT_EQ(told, savings != 0);
    VarSet(VAR_MOM_SAVINGS_STATE, MOM_HAS_NOT_ASKED);
    SetMoney(&gSaveBlock1Ptr->money, 0);
    SetMomSavings(0);
    VarSet(VAR_MOM_GIFTS_BOUGHT, 0);
}

TEST("The player keeps the winnings that do not fit with Mom")
{
    u32 savings, winnings;
    bool32 told;

    PARAMETRIZE { savings = MAX_MONEY - 3; }
    PARAMETRIZE { savings = MAX_MONEY; }

    VarSet(VAR_MOM_SAVINGS_STATE, MOM_SAVES_MONEY);
    SetMoney(&gSaveBlock1Ptr->money, 1000);
    SetMomSavings(savings);
    VarSet(VAR_MOM_GIFTS_BOUGHT, MOM_GIFTS_COUNT);
    winnings = WinBattle(&told);
    EXPECT_EQ(GetMomSavings(), MAX_MONEY);
    EXPECT_EQ(MONEY, 1000 + winnings - (MAX_MONEY - savings));
    EXPECT_GT(winnings / 4, 3); // or her limit would not matter
    EXPECT_EQ(told, savings != MAX_MONEY);
    VarSet(VAR_MOM_SAVINGS_STATE, MOM_HAS_NOT_ASKED);
    SetMoney(&gSaveBlock1Ptr->money, 0);
    SetMomSavings(0);
    VarSet(VAR_MOM_GIFTS_BOUGHT, 0);
}

#endif // IS_HGSS
