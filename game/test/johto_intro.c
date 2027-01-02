#include "global.h"
#include "host_platform.h"
#include "data.h"
#include "gpu_regs.h"
#include "load_save.h"
#include "main.h"
#include "main_menu.h"
#include "malloc.h"
#include "overworld.h"
#include "menu.h"
#include "palette.h"
#include "pokemon.h"
#include "rtc.h"
#include "save.h"
#include "sprite.h"
#include "string_util.h"
#include "strings.h"
#include "task.h"
#include "text.h"
#include "test/test.h"
#include "test_runner.h"
#include "constants/characters.h"
#include "constants/trainers.h"

// Run with BUILD=heartgold. Professor Birch opens a new game in the other games.
#if IS_HGSS

// The help that the player reads, and what the clock makes Oak say, come before the speech.
static const u8 *const sHelpAll[] =
{
    gText_Oak_HelpAsk,
    gText_Oak_HelpControls,
    gText_Oak_HelpAsk,
    gText_Oak_HelpAdventure,
    gText_Oak_HelpAsk,
    gText_Oak_GreetingEvening,
};

static const u8 *const sHelpNone[] =
{
    gText_Oak_HelpAsk,
    gText_Oak_GreetingMidnight,
};

struct IntroCase
{
    const u8 *const *help;
    u32 helpLines;
    s32 hour;
    bool32 pressB;
};

static const struct IntroCase sReadAll = { sHelpAll, ARRAY_COUNT(sHelpAll), 17, FALSE };
static const struct IntroCase sReadNone = { sHelpNone, ARRAY_COUNT(sHelpNone), 2, TRUE };

static const u8 *const sSpeech[] =
{
    gText_Oak_Welcome,
    gText_ThisIsAPokemon,
    gText_Oak_MainSpeech,
    gText_Oak_AndYouAre,
    gText_Oak_BoyOrGirl,
    gText_Oak_WhatsYourName,
    gText_Oak_SoItsPlayer,
    gText_Oak_YourePlayer,
    gText_Oak_AreYouReady,
};

static const u8 sHoennWords[][11] = { _("BIRCH"), _("LITTLEROOT"), _("HOENN") };

static EWRAM_DATA struct
{
    u32 frames, lastFrames, keyboardFrames;
    MainCallback speech; // What runs the speech, outside the keyboard.
    const struct IntroCase *test;
    u32 line;         // The next line of the help and the speech.
    u32 asked;        // How often the game offered help.
    bool8 oak, marill, lotad, hoenn, done;
    u16 saveStatus;
    u8 last[0x200];   // The text that the scene showed last.
    u8 expected[0x200];
} sIntro = {0};

static bool32 Contains(const u8 *text, const u8 *word)
{
    u32 length = StringLength(word);

    for (; *text != EOS; text++)
    {
        if (StringCompareN(text, word, length) == 0)
            return TRUE;
    }
    return FALSE;
}

// Whether a visible sprite uses these colors. Color 0 is transparent.
static bool32 IsShown(const u16 *palette)
{
    for (u32 i = 0; i < MAX_SPRITES; i++)
    {
        if (gSprites[i].inUse && !gSprites[i].invisible
         && memcmp(&gPlttBufferUnfaded[OBJ_PLTT_ID(gSprites[i].oam.paletteNum) + 1], palette + 1, PLTT_SIZEOF(15)) == 0)
            return TRUE;
    }
    return FALSE;
}

static void CB2_IntroEnd(void)
{
    gTestRunnerFrameHook = NULL;
    gTestRunnerKeys = 0;
    SetVBlankCallback(NULL);
    SetHBlankCallback(NULL);
    ResetTasks();
    ResetSpriteData();
    ResetPaletteFade();
    InitHeap(gHeap, HEAP_SIZE);
    gSaveFileStatus = sIntro.saveStatus;
    SetMainCallback2(CB2_TestRunner);
}

static u32 CountLines(void)
{
    return sIntro.test->helpLines + ARRAY_COUNT(sSpeech);
}

static const u8 *GetLine(u32 line)
{
    return line < sIntro.test->helpLines ? sIntro.test->help[line] : sSpeech[line - sIntro.test->helpLines];
}

// Runs once per frame: reads what the scene shows and presses the next key.
static void IntroHook(void)
{
    static const u16 keys[] = { START_BUTTON, 0, 0, 0, A_BUTTON, 0, 0, 0 };

    if (sIntro.done)
        return;

    gTestRunnerKeys = TEST_RUNNER_KEYS_ON | keys[sIntro.frames++ % ARRAY_COUNT(keys)];
    // On the keyboard, START moves to OK. A waits for that, because it would type a letter before.
    if (sIntro.line == sIntro.test->helpLines + 6 && gMain.callback2 != sIntro.speech && ++sIntro.keyboardFrames < 120)
        gTestRunnerKeys &= ~A_BUTTON;

    // In the help menu: B, or each row in turn.
    if (sIntro.line > 0 && GetLine(sIntro.line - 1) == gText_Oak_HelpAsk)
    {
        if (sIntro.test->pressB && (gTestRunnerKeys & A_BUTTON))
            gTestRunnerKeys ^= A_BUTTON | B_BUTTON;
        else if (Menu_GetCursorPos() != sIntro.asked - 1 && (gTestRunnerKeys & A_BUTTON))
            gTestRunnerKeys ^= A_BUTTON | DPAD_DOWN;
    }

    if (gMain.callback2 == CB2_NewGame)
    {
        sIntro.done = TRUE;
        SetMainCallback2(CB2_IntroEnd);
        EXPECT_EQ(sIntro.line, CountLines());
        EXPECT(sIntro.oak);
        EXPECT(sIntro.marill);
        EXPECT(!sIntro.lotad);
        EXPECT(!sIntro.hoenn);
        // The keyboard was left empty.
        EXPECT_EQ(StringCompare(gSaveBlock2Ptr->playerName, gSaveBlock2Ptr->playerGender == MALE ? COMPOUND_STRING("Ethan") : COMPOUND_STRING("Lyra")), 0);
        return;
    }

    sIntro.oak |= IsShown(GetTrainerFrontPicPalette(TRAINER_PIC_PROFESSOR_OAK_FRLG));
    sIntro.marill |= IsShown(GetMonSpritePalFromSpecies(SPECIES_MARILL, FALSE, FALSE));
    sIntro.lotad |= IsShown(GetMonSpritePalFromSpecies(SPECIES_LOTAD, FALSE, FALSE));

    if (StringCompare(sIntro.last, gStringVar4) != 0)
    {
        memcpy(sIntro.last, gStringVar4, sizeof(sIntro.last) - 1);
        for (u32 i = 0; i < ARRAY_COUNT(sHoennWords); i++)
            sIntro.hoenn |= Contains(sIntro.last, sHoennWords[i]);
        if (sIntro.line < CountLines())
        {
            StringExpandPlaceholders(sIntro.expected, GetLine(sIntro.line));
            if (StringCompare(sIntro.expected, sIntro.last) == 0)
            {
                sIntro.asked += GetLine(sIntro.line) == gText_Oak_HelpAsk;
                sIntro.line++;
                sIntro.speech = gMain.callback2;
            }
        }
    }

    if (sIntro.frames > 12000)
        Test_ExitWithResult(TEST_RESULT_FAIL, SourceLine(0), ":LThe speech stopped before line %d", sIntro.line);
}

static void Intro_Run(void *data)
{
    memset(&sIntro, 0, sizeof(sIntro));
    sIntro.test = data;
    sIntro.last[0] = EOS;
    sIntro.saveStatus = gSaveFileStatus;
    gSaveFileStatus = SAVE_STATUS_EMPTY;
    gStringVar4[0] = EOS;
    gSaveBlock2Ptr->optionsTextSpeed = OPTIONS_TEXT_SPEED_FAST;
    RtcCalcLocalTimeOffset(0, sIntro.test->hour, 0, 0);
    MainMenu_TestReset();
    ResetPaletteFade();
    EnableInterrupts(INTR_FLAG_VBLANK);
    SetMainCallback2(CB2_InitMainMenu);
    gTestRunnerFrameHook = IntroHook;
}

static void Intro_TearDown(void *data)
{
    gTestRunnerFrameHook = NULL;
    gTestRunnerKeys = 0;
    SetVBlankCallback(NULL);
}

static bool32 Intro_CheckProgress(void *data)
{
    bool32 progress = sIntro.frames != sIntro.lastFrames;

    sIntro.lastFrames = sIntro.frames;
    return progress;
}

static const struct TestRunner sIntroRunner =
{
    .run = Intro_Run,
    .tearDown = Intro_TearDown,
    .checkProgress = Intro_CheckProgress,
};

__attribute__((section(".tests"), used)) static const struct Test sIntroTest =
{
    .name = "Professor Oak opens a new Johto game with a Marill and never speaks of Hoenn",
    .filename = __FILE__,
    .runner = &sIntroRunner,
    .data = (void *)&sReadAll,
    .sourceLine = __LINE__,
};

__attribute__((section(".tests"), used)) static const struct Test sIntroTestB =
{
    .name = "B skips the help before Professor Oak's speech",
    .filename = __FILE__,
    .runner = &sIntroRunner,
    .data = (void *)&sReadNone,
    .sourceLine = __LINE__,
};

// The widest line of a text, in the font of the speech.
static u32 WidestLine(const u8 *text)
{
    u8 line[0x80];
    u32 length = 0, widest = 0;

    for (;; text++)
    {
        if (*text != EOS && *text != CHAR_NEWLINE && *text != CHAR_PROMPT_SCROLL && *text != CHAR_PROMPT_CLEAR)
        {
            line[length++] = *text;
            continue;
        }
        line[length] = EOS;
        widest = max(widest, GetStringWidth(FONT_NORMAL, line, 0));
        length = 0;
        if (*text == EOS)
            return widest;
    }
}

TEST("A new Johto game suggests Ethan for a boy and Lyra for a girl")
{
    // The bytes after the name are 0 and the last one ends the string.
    static const u8 lyra[PLAYER_NAME_LENGTH] = _("Lyra"), ethan[PLAYER_NAME_LENGTH] = _("Ethan");
    u32 gender;

    PARAMETRIZE { gender = FEMALE; }
    PARAMETRIZE { gender = MALE; }

    memset(gSaveBlock2Ptr->playerName, 0x55, sizeof(gSaveBlock2Ptr->playerName));
    gSaveBlock2Ptr->playerGender = gender;
    NewGameBirchSpeech_SetDefaultPlayerName(0);
    EXPECT_EQ(memcmp(gSaveBlock2Ptr->playerName, gender == MALE ? ethan : lyra, PLAYER_NAME_LENGTH), 0);
    EXPECT_EQ(gSaveBlock2Ptr->playerName[PLAYER_NAME_LENGTH], EOS);
    gSaveBlock2Ptr->playerGender = MALE;
}

TEST("Professor Oak's first line changes at 4:00, 11:00, 16:00 and 19:00")
{
    static const struct { s32 hour, minute; const u8 *line; } times[] =
    {
        {  0,  0, gText_Oak_GreetingMidnight }, {  3, 59, gText_Oak_GreetingMidnight },
        {  4,  0, gText_Oak_GreetingMorning },  { 10, 59, gText_Oak_GreetingMorning },
        { 11,  0, gText_Oak_GreetingDay },      { 15, 59, gText_Oak_GreetingDay },
        { 16,  0, gText_Oak_GreetingEvening },  { 18, 59, gText_Oak_GreetingEvening },
        { 19,  0, gText_Oak_GreetingNight },    { 23, 59, gText_Oak_GreetingNight },
    };

    for (u32 i = 0; i < ARRAY_COUNT(times); i++)
    {
        RtcCalcLocalTimeOffset(1, times[i].hour, times[i].minute, 0);
        EXPECT(OakSpeech_GetGreeting(gLocalTime.hours, 0) == times[i].line);
    }
}

TEST("Without a clock Professor Oak says the line of midday")
{
    EXPECT(OakSpeech_GetGreeting(0, 0) == gText_Oak_GreetingMidnight);
    EXPECT(OakSpeech_GetGreeting(0, RTC_ERR_POWER_FAILURE) == gText_Oak_GreetingDay);
    EXPECT(OakSpeech_GetGreeting(0, RTC_INIT_ERROR) == gText_Oak_GreetingDay);
}

TEST("Every line of Professor Oak's speech fits in its box with the widest name")
{
    static const u8 tooWide[] = _("Hi!\nWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW\pHi!");
    static const u8 *const help[] =
    {
        gText_Oak_HelpAsk, gText_Oak_HelpControls, gText_Oak_HelpAdventure, gText_Oak_GreetingMidnight,
        gText_Oak_GreetingMorning, gText_Oak_GreetingDay, gText_Oak_GreetingEvening, gText_Oak_GreetingNight,
    };
    static const u8 *const rows[] = { gText_Oak_HelpMenuControls, gText_Oak_HelpMenuAdventure, gText_Oak_HelpMenuNone };
    const u32 boxWidth = 27 * 8;

    for (u32 i = 0; i < ARRAY_COUNT(help); i++)
        EXPECT_LE(WidestLine(help[i]), boxWidth);
    // The cursor takes the first 8 pixels of the menu.
    for (u32 i = 0; i < ARRAY_COUNT(rows); i++)
        EXPECT_LE(WidestLine(rows[i]) + 8, 14 * 8);

    for (u32 i = 0; i < PLAYER_NAME_LENGTH; i++)
        gSaveBlock2Ptr->playerName[i] = CHAR_W;
    gSaveBlock2Ptr->playerName[PLAYER_NAME_LENGTH] = EOS;

    EXPECT_GT(WidestLine(tooWide), boxWidth);
    for (u32 i = 0; i < ARRAY_COUNT(sSpeech); i++)
    {
        StringExpandPlaceholders(gStringVar4, sSpeech[i]);
        EXPECT_GT(WidestLine(gStringVar4), 0);
        EXPECT_LE(WidestLine(gStringVar4), boxWidth);
    }
}

#endif // IS_HGSS
