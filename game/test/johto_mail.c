#include "global.h"
#include "bg.h"
#include "dma3.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "main.h"
#include "menu.h"
#include "pokemon.h"
#include "script.h"
#include "sprite.h"
#include "string_util.h"
#include "task.h"
#include "text.h"
#include "constants/characters.h"
#include "constants/event_objects.h"
#include "test/test.h"

// Run with BUILD=heartgold. The other games have none of these maps.
#if IS_HGSS

extern const u8 NewBarkTown_House1_2F_EventScript_PC[];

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

// The widest line of a text, in the font of the message box.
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

static void Start(u32 gender)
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
    gSaveBlock2Ptr->playerGender = gender;
    for (u32 i = 0; i < PLAYER_NAME_LENGTH; i++)
        gSaveBlock2Ptr->playerName[i] = CHAR_W;
    gSaveBlock2Ptr->playerName[PLAYER_NAME_LENGTH] = EOS;
}

static void End(void)
{
    ScriptContext_Init();
    UnlockPlayerFieldControls();
    ResetTasks();
    DestroySprite(&gSprites[gObjectEvents[0].spriteId]);
    memset(gObjectEvents, 0, sizeof(gObjectEvents));
    FreeAllOverworldWindowBuffers();
    gSaveBlock2Ptr->playerGender = MALE;
}

// Runs the real script with one key pressed until it ends. Returns how many texts it showed.
static u32 UsePC(u32 gender, u32 key)
{
    static EWRAM_DATA u8 last[0x200];
    const u8 *friend = gender == MALE ? COMPOUND_STRING("Lyra") : COMPOUND_STRING("Ethan");
    const u8 *other = gender == MALE ? COMPOUND_STRING("Ethan") : COMPOUND_STRING("Lyra");
    u32 texts = 0;

    gStringVar4[0] = last[0] = EOS;
    ScriptContext_SetupScript(NewBarkTown_House1_2F_EventScript_PC);
    LockPlayerFieldControls();
    for (u32 i = 0; i < 6000 && ArePlayerFieldControlsLocked(); i++)
    {
        gMain.newKeys = gMain.newAndRepeatedKeys = i % 2 ? key : 0;
        ScriptContext_RunScript();
        RunTasks();
        RunTextPrinters();
        gMain.newKeys = gMain.newAndRepeatedKeys = 0;
        ClearDma3Requests();
        ClearSpriteCopyRequests();
        if (StringCompare(last, gStringVar4) != 0)
        {
            StringCopy(last, gStringVar4);
            EXPECT_LE(WidestLine(last), 27 * 8);
            EXPECT(!Contains(last, other));
            if (texts > 0)
                EXPECT(Contains(last, friend));
            texts++;
        }
    }
    EXPECT(!ArePlayerFieldControlsLocked());
    return texts;
}

TEST("The bedroom PC in New Bark Town holds a Mail from the friend")
{
    u32 gender;

    PARAMETRIZE { gender = MALE; }
    PARAMETRIZE { gender = FEMALE; }

    Start(gender);
    EXPECT_EQ(UsePC(gender, A_BUTTON), 3); // The Mailbox, the question and the Mail.
    EXPECT_EQ(UsePC(gender, A_BUTTON), 3);
    End();
}

TEST("The player can leave the Mail on the bedroom PC unread")
{
    u32 gender;

    PARAMETRIZE { gender = MALE; }
    PARAMETRIZE { gender = FEMALE; }

    Start(gender);
    EXPECT_EQ(UsePC(gender, B_BUTTON), 2);
    End();
}

#endif // IS_HGSS
