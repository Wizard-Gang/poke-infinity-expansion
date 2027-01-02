#include "global.h"
#include "battle.h"
#include "battle_controllers.h"
#include "battle_main.h"
#include "battle_message.h"
#include "battle_setup.h"
#include "bg.h"
#include "dma3.h"
#include "graphics.h"
#include "item.h"
#include "item_menu.h"
#include "load_save.h"
#include "main.h"
#include "menu.h"
#include "overworld.h"
#include "palette.h"
#include "pokemon.h"
#include "script.h"
#include "sprite.h"
#include "string_util.h"
#include "task.h"
#include "text.h"
#include "trainer.h"
#include "constants/script_commands.h"
#include "constants/trainers.h"
#include "test/battle.h"
#include "test/test.h"

// Run with BUILD=heartgold. The other games have no lesson on Route 29.
#if IS_HGSS

extern const u8 Route29_EventScript_FriendCatchesRattata[];

static EWRAM_DATA bool8 sLessonIsOver = FALSE;
static EWRAM_DATA u8 sScript[6] = {0}; // call Route29_EventScript_FriendCatchesRattata, end

struct Lesson
{
    struct BattleTest battle; // First, because the engine's reports read it after the last turn.
    enum Gender gender;
};

static void CB2_LessonIsOver(void)
{
    sLessonIsOver = TRUE;
}

static void SetUpWindows(void)
{
    static const struct BgTemplate bg = {.bg = 0, .mapBaseIndex = 31};

    ResetBgsAndClearDma3BusyFlags(FALSE);
    InitBgsFromTemplates(0, &bg, 1);
    SetDefaultFontsPointer();
    InitStandardTextBoxWindows();
    ResetSpriteData();
    FreeAllSpritePalettes();
    ResetTasks();
}

static void Frame(u16 key)
{
    gMain.newKeys = gMain.newAndRepeatedKeys = key;
    ScriptContext_RunScript();
    RunTasks();
    RunTextPrinters();
    UpdatePaletteFade();
    TransferPlttBuffer();
    gMain.newKeys = gMain.newAndRepeatedKeys = 0;
    ClearDma3Requests();
    ClearSpriteCopyRequests();
}

// The string has no end before the first message.
static bool32 IsOnScreen(const u8 *part)
{
    u32 length = StringLength(part);

    for (u32 i = 0; i + length <= sizeof(gDisplayedStringBattle) && gDisplayedStringBattle[i] != EOS; i++)
    {
        if (StringCompareN(&gDisplayedStringBattle[i], part, length) == 0)
            return TRUE;
    }
    return FALSE;
}

static void GiveMon(u32 slot, enum Species species, u32 level)
{
    CreateMon(&gParties[B_TRAINER_PLAYER][slot], species, level, 1, OTID_STRUCT_PLAYER_ID);
    CalculatePlayerPartyCount();
}

static void PlayLesson(void *data)
{
    enum Gender gender = ((const struct Lesson *)data)->gender;
    enum TrainerPicID friendPic, otherPic;
    const u8 *name, *otherName;
    const u16 *bagPalette;
    bool32 sawName = FALSE, sawPrompt = FALSE, sawPic = FALSE, sawBag = FALSE;
    MainCallback testRunner = gMain.callback2;
    u32 i, frames, hp = 0, maxHp = 0;

    gSaveBlock2Ptr->playerGender = gender;
    friendPic = gender == MALE ? TRAINER_PIC_MAY : TRAINER_PIC_BRENDAN;
    otherPic = gender == MALE ? TRAINER_PIC_BRENDAN : TRAINER_PIC_MAY;
    name = gender == MALE ? COMPOUND_STRING("Lyra") : COMPOUND_STRING("Ethan");
    otherName = gender == MALE ? COMPOUND_STRING("Ethan") : COMPOUND_STRING("Lyra");
    bagPalette = gender == MALE ? gBagScreenFemale_Pal : gBagScreenMale_Pal;

    SetUpWindows();
    SetBagItemsPointers();
    ClearBag();
    EXPECT(AddBagItem(ITEM_POTION, 3));
    EXPECT(AddBagItem(ITEM_POKE_BALL, 2));
    ZeroPlayerPartyMons();
    GiveMon(0, SPECIES_CHIKORITA, 6);
    GiveMon(1, SPECIES_SENTRET, 3);
    sLessonIsOver = FALSE;

    // The script, up to the battle.
    sScript[0] = SCR_OP_CALL;
    for (i = 0; i < 4; i++)
        sScript[i + 1] = (u32)Route29_EventScript_FriendCatchesRattata >> (8 * i);
    sScript[5] = SCR_OP_END;
    ScriptContext_SetupScript(sScript);
    gBattleTypeFlags = 0;
    for (i = 0; i < 6000 && !HasAnyBattleFlags(BATTLE_TYPE_CATCH_TUTORIAL); i++)
        Frame(i % 2 ? A_BUTTON : 0);
    EXPECT(HasAnyBattleFlags(BATTLE_TYPE_CATCH_TUTORIAL));
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_MARILL);

    // The battle plays itself. Its transition and the return to the map are left out.
    ResetTasks();
    FreeAllOverworldWindowBuffers();
    memset(gBattleTestRunnerState, 0, sizeof(*gBattleTestRunnerState)); // The engine reports to it in tests.
    gBattleTestRunnerState->data.turns = 1; // It expects no TURNs.
    gMain.savedCallback = CB2_LessonIsOver;
    SetMainCallback2(CB2_InitBattle);
    for (frames = 0; frames < 8000 && !sLessonIsOver; frames++)
    {
        if (gMain.callback1)
            gMain.callback1();
        gMain.callback2();
        VBlankIntrWait();
        if (gMain.inBattle)
        {
            if (gBattleMons[B_BATTLER_1].maxHP != 0)
            {
                hp = gBattleMons[B_BATTLER_1].hp;
                maxHp = gBattleMons[B_BATTLER_1].maxHP;
            }
            sawName |= IsOnScreen(name);
            sawPrompt |= IsOnScreen(COMPOUND_STRING("What will")) && IsOnScreen(name);
            sawPic |= IndexOfSpritePaletteTag(GetTrainerPicTag(friendPic, FALSE)) != 0xFF;
            EXPECT(!IsOnScreen(otherName));
            EXPECT(!IsOnScreen(COMPOUND_STRING("WALLY")));
            EXPECT_EQ(IndexOfSpritePaletteTag(GetTrainerPicTag(otherPic, FALSE)), 0xFF);
        }
        if (memcmp(gPlttBufferUnfaded, bagPalette, PLTT_SIZE_4BPP) == 0)
            sawBag = TRUE;
    }
    EXPECT(sLessonIsOver);
    EXPECT_EQ(gBattleOutcome, B_OUTCOME_CAUGHT);
    // Two hits without critical hits. Damage varies from 85 to 100 percent, so this covers the strongest two.
    EXPECT_LT(hp, maxHp);
    EXPECT_LT((maxHp - hp) * 100 / 85 + 2, maxHp);
    EXPECT(sawName);
    EXPECT(sawPrompt);
    EXPECT(sawPic);
    EXPECT(sawBag);

    // The rest of the script.
    SetVBlankCallback(NULL);
    SetUpWindows();
    SetMainCallback2(testRunner);
    ScriptContext_Enable();
    for (i = 0; i < 100 && ScriptContext_IsEnabled(); i++)
        Frame(0);
    EXPECT(!ScriptContext_IsEnabled());
    EXPECT_EQ(CalculatePlayerPartyCount(), 2);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_CHIKORITA);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_LEVEL), 6);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][1], MON_DATA_SPECIES), SPECIES_SENTRET);
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_POTION), 3);
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_POKE_BALL), 2);

    ScriptContext_Init();
    ResetTasks();
    FreeAllOverworldWindowBuffers();
    ClearBag();
    ZeroPlayerPartyMons();
    UnlockPlayerFieldControls();
    gSaveBlock2Ptr->playerGender = MALE;
    gBattleTypeFlags = 0;
    MoveSaveBlocks_ResetHeap();
}

static void EndLesson(void *data)
{
    TestFreeConfigData();
}

static void AfterBattle(void *results, const u32 i, struct BattlePokemon *player, struct BattlePokemon *opponent)
{
}

// A battle resets the heap, where the runner behind TEST keeps its state.
static const struct TestRunner sLessonRunner =
{
    .run = PlayLesson,
    .tearDown = EndLesson,
};

#define LESSON_TEST(_name, _gender) \
    static const struct Lesson CAT(sLesson, __LINE__) = \
    { \
        .battle = {.type = BATTLE_TEST_SINGLES, .function = {.singles = AfterBattle}}, \
        .gender = _gender, \
    }; \
    __attribute__((section(".tests"), used)) static const struct Test CAT(sTest, __LINE__) = \
    { \
        .name = _name, \
        .filename = __FILE__, \
        .runner = &sLessonRunner, \
        .sourceLine = __LINE__, \
        .data = (void *)&CAT(sLesson, __LINE__), \
    }

LESSON_TEST("Lyra catches a Rattata for a boy, and the party and the Bag stay as they were", MALE);
LESSON_TEST("Ethan catches a Rattata for a girl, and the party and the Bag stay as they were", FEMALE);

#endif // IS_HGSS
