#include "global.h"
#include "bg.h"
#include "dma3.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "main.h"
#include "menu.h"
#include "overworld.h"
#include "palette.h"
#include "script.h"
#include "sprite.h"
#include "start_menu.h"
#include "string_util.h"
#include "task.h"
#include "text.h"
#include "constants/event_objects.h"
#include "constants/map_groups.h"
#include "test/test.h"

// Run with BUILD=heartgold. The other games have no Map Card.
#if IS_HGSS

extern const u8 CherrygroveCity_EventScript_GetMapCard[];
extern const u8 CherrygroveCity_Text_ReceivedMapCard[];
extern const u8 CherrygroveCity_Text_ReadTheMap[];

u32 StartMenu_TestRows(const u8 **rows, u32 *cursor);

static void Start(bool32 pokegear, u32 tour)
{
    static const struct BgTemplate bg = {.bg = 0, .mapBaseIndex = 31};
    struct ObjectEvent *player = &gObjectEvents[0];

    ResetBgsAndClearDma3BusyFlags(FALSE);
    InitBgsFromTemplates(0, &bg, 1);
    SetDefaultFontsPointer();
    InitStandardTextBoxWindows();
    ResetSpriteData();
    FreeAllSpritePalettes();
    ResetPaletteFade();
    ResetTasks();
    memset(gObjectEvents, 0, sizeof(gObjectEvents));
    gPlayerAvatar.objectEventId = 0;
    player->active = player->isPlayer = TRUE;
    player->localId = LOCALID_PLAYER;
    player->graphicsId = OBJ_EVENT_GFX_BRENDAN_NORMAL;
    player->facingDirection = DIR_NORTH;
    player->spriteId = CreateObjectGraphicsSprite(player->graphicsId, SpriteCallbackDummy, 80, 80, 0);
    gSaveBlock1Ptr->location.mapGroup = MAP_GROUP(MAP_CHERRYGROVE_CITY);
    gSaveBlock1Ptr->location.mapNum = MAP_NUM(MAP_CHERRYGROVE_CITY);
    gMapHeader = *Overworld_GetMapHeaderByGroupAndId(MAP_GROUP(MAP_CHERRYGROVE_CITY), MAP_NUM(MAP_CHERRYGROVE_CITY));
    if (pokegear)
        FlagSet(FLAG_RECEIVED_POKEGEAR);
    else
        FlagClear(FLAG_RECEIVED_POKEGEAR);
    VarSet(VAR_CHERRYGROVE_CITY_STATE, tour);
}

static void End(void)
{
    ScriptContext_Init();
    UnlockPlayerFieldControls();
    ResetTasks();
    ResetSpriteData();
    ResetPaletteFade();
    memset(gObjectEvents, 0, sizeof(gObjectEvents));
    FreeAllOverworldWindowBuffers();
    FlagClear(FLAG_RECEIVED_POKEGEAR);
    VarSet(VAR_CHERRYGROVE_CITY_STATE, 0);
}

static void Frame(u16 key)
{
    gMain.newKeys = gMain.newAndRepeatedKeys = key;
    ScriptContext_RunScript();
    RunTasks();
    RunTextPrinters();
    UpdatePaletteFade();
    gMain.newKeys = gMain.newAndRepeatedKeys = 0;
    TransferPlttBuffer(); // A fade waits for it.
    ClearDma3Requests();
    ClearSpriteCopyRequests();
}

// Opens the real start menu. Returns the row of the Pokégear, or -1.
static s32 OpenMenu(void)
{
    const u8 *rows[12];
    u32 cursor, count = 0;

    ShowStartMenu();
    for (u32 i = 0; i < 60 && count == 0; i++)
    {
        Frame(0);
        count = StartMenu_TestRows(rows, &cursor);
    }
    EXPECT_GT(count, 0);
    for (u32 i = 0; i < count; i++)
    {
        EXPECT_NE(StringCompare(rows[i], COMPOUND_STRING("POKéNAV")), 0);
        if (StringCompare(rows[i], COMPOUND_STRING("POKéGEAR")) == 0)
            return (s32)i - (s32)cursor;
    }
    return -1;
}

TEST("The Pokégear is in the menu once the Guide Gent gave the Map Card")
{
    u32 pokegear, tour, shown;

    PARAMETRIZE { pokegear = TRUE;  tour = 0; shown = FALSE; }
    PARAMETRIZE { pokegear = FALSE; tour = 1; shown = FALSE; }
    PARAMETRIZE { pokegear = TRUE;  tour = 1; shown = TRUE; }
    PARAMETRIZE { pokegear = TRUE;  tour = 4; shown = TRUE; }

    Start(pokegear, tour);
    EXPECT_EQ(OpenMenu() >= 0, shown);
    End();
}

static void ScreenFrame(u16 key)
{
    gMain.newKeys = gMain.newAndRepeatedKeys = key;
    gMain.callback2();
    gMain.newKeys = gMain.newAndRepeatedKeys = 0;
    TransferPlttBuffer(); // A fade waits for it.
    ClearDma3Requests();
    ClearSpriteCopyRequests();
}

TEST("The Pokégear opens the map, and closing it returns to the menu")
{
    MainCallback field = gMain.callback2, vblank = gMain.vblankCallback;
    s32 row;

    Start(TRUE, 1);
    row = OpenMenu();
    ASSUME(row >= 0);
    while (row--)
        Frame(DPAD_DOWN);
    Frame(A_BUTTON);
    for (u32 i = 0; i < 120 && gMain.callback2 == field; i++)
        Frame(0);
    EXPECT(gMain.callback2 != field);

    for (u32 i = 0; i < 120; i++)
        ScreenFrame(0);
    EXPECT(gMain.callback2 != CB2_ReturnToFieldWithOpenMenu); // The map waits for the player.
    EXPECT(!gPaletteFade.active);
    ScreenFrame(B_BUTTON);
    for (u32 i = 0; i < 120 && gMain.callback2 != CB2_ReturnToFieldWithOpenMenu; i++)
        ScreenFrame(0);
    EXPECT(gMain.callback2 == CB2_ReturnToFieldWithOpenMenu);
    SetMainCallback2(field);
    SetVBlankCallback(vblank);
    End();
}

TEST("The Guide Gent's second gift is the Map Card")
{
    bool32 received = FALSE;

    Start(TRUE, 0);
    LockPlayerFieldControls();
    ScriptContext_SetupScript(CherrygroveCity_EventScript_GetMapCard);
    for (u32 i = 0; i < 6000 && ArePlayerFieldControlsLocked(); i++)
    {
        Frame(i % 2 ? A_BUTTON : 0);
        if (StringCompare(gStringVar4, CherrygroveCity_Text_ReceivedMapCard) == 0)
            received = TRUE;
    }
    EXPECT(received);
    EXPECT(!ArePlayerFieldControlsLocked());
    EXPECT_EQ(StringCompare(gStringVar4, CherrygroveCity_Text_ReadTheMap), 0);
    End();
}

#endif // IS_HGSS
