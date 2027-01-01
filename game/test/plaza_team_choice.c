#include "global.h"
#include "bg.h"
#include "dma3.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "item.h"
#include "main.h"
#include "menu.h"
#include "plaza.h"
#include "pokemon_storage_system.h"
#include "script.h"
#include "sprite.h"
#include "string_util.h"
#include "task.h"
#include "text.h"
#include "trainer_pokemon_sprites.h"
#include "constants/event_objects.h"
#include "constants/maps.h"
#include "test/test.h"

// The real map scripts, driven by key presses. The attendant and the gate offer the
// fixed teams. The clerk also offers the saved ones and a random one.
#define PARTY (gParties[B_TRAINER_PLAYER])
#define PLAZA (gSaveBlock3Ptr->plaza)
#define CHECKED_IN PLAZA_TEAMS // the team that is checked in
#define EDITED_IV 30

extern const u8 LittlerootTown_TestArea_EventScript_Attendant[];
extern const u8 LittlerootTown_TestArea_EventScript_Gate[];
extern const u8 LittlerootTown_TestArea_EventScript_Teams[];

static void Frame(u16 key)
{
    gMain.newKeys = gMain.newAndRepeatedKeys = key;
    ScriptContext_RunScript();
    RunTasks();
    gMain.newKeys = gMain.newAndRepeatedKeys = 0;
    ClearDma3Requests();
    ClearSpriteCopyRequests();
}

static bool32 TalkEnded(void)
{
    return !ArePlayerFieldControlsLocked();
}

// Runs until the script waits for a choice under `text`. FALSE if it ends or asks something else.
static bool32 Asks(const u8 *text)
{
    for (u32 i = 0; i < 600; i++)
    {
        if (TalkEnded())
            return FALSE;
        if (!ScriptContext_IsEnabled())
        {
            for (u32 j = 0; j < 10; j++) // the YES/NO box ignores keys at first
                Frame(0);
            return StringCompare(gStringVar4, text) == 0;
        }
        Frame(0);
    }
    return FALSE;
}

#define ASKS_TEAM() Asks(COMPOUND_STRING("Which team?"))
#define ASKS_UNSAVED() Asks(COMPOUND_STRING("This team isn't saved.\nChange it anyway?"))
#define ASKS_CLERK() Asks(COMPOUND_STRING("What would you like to do?"))

static void Choose(u32 row)
{
    for (u32 i = 0; i < row; i++)
        Frame(DPAD_DOWN);
    Frame(A_BUTTON);
}

static bool32 Ends(void)
{
    for (u32 i = 0; i < 600 && !TalkEnded(); i++)
        Frame(0);
    return TalkEnded();
}

static void EnterPlaza(bool32 hall)
{
    static const struct BgTemplate bg = {.bg = 0, .mapBaseIndex = 31};
    struct ObjectEvent *player = &gObjectEvents[0];

    ResetBgsAndClearDma3BusyFlags(FALSE);
    InitBgsFromTemplates(0, &bg, 1);
    SetDefaultFontsPointer();
    InitStandardTextBoxWindows();
    ResetSpriteData();
    FreeAllSpritePalettes();
    ResetAllPicSprites();
    ResetTasks();
    ResetPokemonStorageSystem();
    memset(&PLAZA, 0, sizeof(PLAZA));
    SetBagItemsPointers();
    ClearBag();
    ZeroPlayerPartyMons();
    CreateMonWithIVs(&PARTY[0], SPECIES_TORCHIC, 9, 7, OTID_STRUCT_PRESET(1), 30);
    CalculatePlayerPartyCount();

    memset(gObjectEvents, 0, sizeof(gObjectEvents));
    gPlayerAvatar.objectEventId = 0;
    player->active = player->isPlayer = TRUE;
    player->localId = LOCALID_PLAYER;
    player->graphicsId = OBJ_EVENT_GFX_BRENDAN_NORMAL;
    player->facingDirection = DIR_NORTH;
    player->spriteId = CreateObjectGraphicsSprite(player->graphicsId, SpriteCallbackDummy, 80, 80, 0);
    gSelectedObjectEvent = 1; // nobody has to turn around

    if (hall)
    {
        gSaveBlock1Ptr->location.mapGroup = MAP_GROUP(MAP_LITTLEROOT_TOWN_TEST_AREA);
        gSaveBlock1Ptr->location.mapNum = MAP_NUM(MAP_LITTLEROOT_TOWN_TEST_AREA);
    }
    else
    {
        gSaveBlock1Ptr->location.mapGroup = MAP_GROUP(MAP_LITTLEROOT_TOWN_PLAZA_VENDORS);
        gSaveBlock1Ptr->location.mapNum = MAP_NUM(MAP_LITTLEROOT_TOWN_PLAZA_VENDORS);
    }
}

static void CheckIn(bool32 edited)
{
    gSpecialVar_Result = CHECKED_IN;
    PlazaTakeTeam();
    EXPECT_EQ(gSpecialVar_Result, TRUE);
    if (edited)
    {
        PLAZA.current.mons[0].iv[STAT_HP] = EDITED_IV;
        PLAZA.dirty = TRUE;
    }
}

static void LeavePlaza(void)
{
    ScriptContext_Init();
    UnlockPlayerFieldControls();
    ResetTasks();
    DestroySprite(&gSprites[gObjectEvents[0].spriteId]);
    memset(gObjectEvents, 0, sizeof(gObjectEvents));
    FreeAllOverworldWindowBuffers();
}

// Opens the list of teams at the attendant or the clerk.
static void AskForTeams(bool32 clerk)
{
    ScriptContext_SetupScript(clerk ? LittlerootTown_TestArea_EventScript_Teams : LittlerootTown_TestArea_EventScript_Attendant);
    if (clerk)
    {
        EXPECT(ASKS_CLERK());
        Choose(0);
    }
    EXPECT(ASKS_TEAM());
}

static bool32 HasPreset(u32 index)
{
    struct RentalTeam team;
    PlazaPreset(&team, index);
    return memcmp(&PLAZA.current.mons, &team.mons, sizeof(team.mons)) == 0;
}

TEST("Plaza team choice asks before it replaces an unsaved team and keeps it on NO")
{
    struct RentalTeam edited;
    u32 clerk;
    bool32 no;
    PARAMETRIZE { clerk = FALSE; no = TRUE; }
    PARAMETRIZE { clerk = TRUE; no = TRUE; }
    PARAMETRIZE { clerk = FALSE; no = FALSE; } // B is NO too
    PARAMETRIZE { clerk = TRUE; no = FALSE; }

    EnterPlaza(!clerk);
    CheckIn(TRUE);
    edited = PLAZA.current;
    AskForTeams(clerk);
    Choose(1);
    EXPECT(ASKS_UNSAVED());
    if (no)
        Choose(1);
    else
        Frame(B_BUTTON);
    EXPECT(ASKS_TEAM()); // back to the list
    EXPECT_EQ(memcmp(&PLAZA.current, &edited, sizeof(edited)), 0);
    Frame(B_BUTTON);
    if (clerk)
    {
        EXPECT(ASKS_CLERK());
        Frame(B_BUTTON);
    }
    EXPECT(Ends());
    EXPECT_EQ(memcmp(&PLAZA.current, &edited, sizeof(edited)), 0);
    EXPECT(PLAZA.dirty);
    LeavePlaza();
}

TEST("Plaza team choice replaces an unsaved team on YES")
{
    u32 clerk;
    PARAMETRIZE { clerk = FALSE; }
    PARAMETRIZE { clerk = TRUE; }

    EnterPlaza(!clerk);
    CheckIn(TRUE);
    AskForTeams(clerk);
    Choose(1);
    EXPECT(ASKS_UNSAVED());
    Choose(0);
    EXPECT(Ends());
    EXPECT(HasPreset(1));
    EXPECT(!PLAZA.dirty);
    LeavePlaza();
}

TEST("Plaza team choice takes a team at once when nothing is lost")
{
    u32 clerk;
    bool32 rented;
    PARAMETRIZE { clerk = FALSE; rented = TRUE; }
    PARAMETRIZE { clerk = TRUE; rented = TRUE; }
    PARAMETRIZE { clerk = FALSE; rented = FALSE; }

    EnterPlaza(!clerk);
    if (rented)
        CheckIn(FALSE);
    AskForTeams(clerk);
    Choose(1);
    EXPECT(Ends()); // a question would wait for an answer
    EXPECT(HasPreset(1));
    EXPECT(!PLAZA.dirty);
    LeavePlaza();
}

TEST("Plaza team choice at the gate checks in without a question")
{
    EnterPlaza(TRUE);
    ScriptContext_SetupScript(LittlerootTown_TestArea_EventScript_Gate);
    EXPECT(ASKS_TEAM());
    Choose(1);
    for (u32 i = 0; i < 60 && ScriptContext_IsEnabled() && !PlazaActive(); i++)
        Frame(0);
    EXPECT(PlazaActive());
    EXPECT(HasPreset(1));
    EXPECT(!PLAZA.dirty);
    LeavePlaza();
}

TEST("Plaza team choice offers saved teams at the clerk only")
{
    struct RentalTeam saved;
    u32 clerk;
    PARAMETRIZE { clerk = FALSE; }
    PARAMETRIZE { clerk = TRUE; }

    EnterPlaza(!clerk);
    PlazaPreset(&saved, 2);
    saved.mons[0].iv[STAT_HP] = EDITED_IV;
    PLAZA.slots[0] = saved;
    CheckIn(FALSE);
    AskForTeams(clerk);
    Choose(0);
    EXPECT(Ends());
    if (clerk)
        EXPECT_EQ(memcmp(&PLAZA.current.mons, &saved.mons, sizeof(saved.mons)), 0);
    else
        EXPECT(HasPreset(0));
    LeavePlaza();
}
