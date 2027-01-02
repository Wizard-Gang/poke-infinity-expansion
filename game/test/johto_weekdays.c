#include "global.h"
#include "bg.h"
#include "dma3.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "item.h"
#include "main.h"
#include "malloc.h"
#include "menu.h"
#include "overworld.h"
#include "rtc.h"
#include "script.h"
#include "sprite.h"
#include "string_util.h"
#include "task.h"
#include "text.h"
#include "constants/event_objects.h"
#include "constants/map_groups.h"
#include "constants/map_scripts.h"
#include "constants/siirtc.h"
#include "test/test.h"

// Run with BUILD=heartgold. The other games have none of these maps.
#if IS_HGSS

extern const u8 Route29_EventScript_Tuscany[];

#define A_TUESDAY 3 // The clock starts on a Saturday, day 0.

static void SetDay(s32 day)
{
    RtcCalcLocalTimeOffset(day, 12, 0, 0);
    RtcCalcLocalTime();
}

static bool32 TuscanyIsThere(void)
{
    const struct MapEvents *events = gMapHeader.events;

    for (u32 i = 0; i < events->objectEventCount; i++)
    {
        if (events->objectEvents[i].script == Route29_EventScript_Tuscany)
            return !FlagGet(events->objectEvents[i].flagId);
    }
    return FALSE;
}

static void EnterRoute29(void)
{
    gMapHeader = *Overworld_GetMapHeaderByGroupAndId(MAP_GROUP(MAP_ROUTE29), MAP_NUM(MAP_ROUTE29));
    ClearTempFieldEventData();
    RunOnTransitionMapScript();
}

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

// The real script, with A pressed until it ends.
static bool32 TalkToTuscany(void)
{
    ScriptContext_SetupScript(Route29_EventScript_Tuscany);
    LockPlayerFieldControls();
    for (u32 i = 0; i < 6000 && ArePlayerFieldControlsLocked(); i++)
        Frame(i % 2 ? A_BUTTON : 0);
    return !ArePlayerFieldControlsLocked();
}

static void StartTalks(void)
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
    SetBagItemsPointers();
    ClearBag();
    memset(gObjectEvents, 0, sizeof(gObjectEvents));
    gPlayerAvatar.objectEventId = 0;
    player->active = player->isPlayer = TRUE;
    player->localId = LOCALID_PLAYER;
    player->graphicsId = OBJ_EVENT_GFX_BRENDAN_NORMAL;
    player->facingDirection = DIR_NORTH;
    player->spriteId = CreateObjectGraphicsSprite(player->graphicsId, SpriteCallbackDummy, 80, 80, 0);
    gSelectedObjectEvent = 1; // Nobody has to turn around.
    FlagClear(FLAG_RECEIVED_TWISTED_SPOON_TUSCANY);
}

static void EndTalks(void)
{
    ScriptContext_Init();
    UnlockPlayerFieldControls();
    ResetTasks();
    DestroySprite(&gSprites[gObjectEvents[0].spriteId]);
    memset(gObjectEvents, 0, sizeof(gObjectEvents));
    FreeAllOverworldWindowBuffers();
    FlagClear(FLAG_RECEIVED_TWISTED_SPOON_TUSCANY);
    ClearBag();
    SetDay(0);
}

TEST("Tuscany is on Route 29 on Tuesdays only, and only after the first badge")
{
    u32 badge;

    PARAMETRIZE { badge = FALSE; }
    PARAMETRIZE { badge = TRUE; }

    if (badge)
        FlagSet(FLAG_BADGE01_GET);
    else
        FlagClear(FLAG_BADGE01_GET);

    for (s32 day = 0; day < 2 * WEEKDAY_COUNT; day++)
    {
        SetDay(day);
        EXPECT_EQ(GetDayOfWeek(), (day + WEEKDAY_SAT) % WEEKDAY_COUNT);
        EnterRoute29();
        EXPECT_EQ(TuscanyIsThere(), badge && day % WEEKDAY_COUNT == A_TUESDAY);
    }
    FlagClear(FLAG_BADGE01_GET);
    SetDay(0);
}

TEST("Tuscany gives one Twisted Spoon")
{
    StartTalks();
    SetDay(A_TUESDAY);
    EXPECT(TalkToTuscany());
    EXPECT(FlagGet(FLAG_RECEIVED_TWISTED_SPOON_TUSCANY));
    EXPECT(CheckBagHasItem(ITEM_TWISTED_SPOON, 1));

    SetDay(A_TUESDAY + WEEKDAY_COUNT);
    EXPECT(TalkToTuscany());
    EXPECT(CheckBagHasItem(ITEM_TWISTED_SPOON, 1));
    EXPECT(!CheckBagHasItem(ITEM_TWISTED_SPOON, 2));
    EndTalks();
}

TEST("Tuscany keeps the Twisted Spoon for a player with a full Bag")
{
    StartTalks();
    SetDay(A_TUESDAY);
    for (u32 i = 0; i < BAG_ITEMS_COUNT; i++)
    {
        gBagPockets[POCKET_ITEMS].itemSlots[i].itemId = ITEM_POTION;
        gBagPockets[POCKET_ITEMS].itemSlots[i].quantity = MAX_BAG_ITEM_CAPACITY;
    }
    EXPECT(TalkToTuscany());
    EXPECT(!FlagGet(FLAG_RECEIVED_TWISTED_SPOON_TUSCANY));
    EXPECT(!CheckBagHasItem(ITEM_TWISTED_SPOON, 1));

    ClearBag();
    EXPECT(TalkToTuscany());
    EXPECT(FlagGet(FLAG_RECEIVED_TWISTED_SPOON_TUSCANY));
    EXPECT(CheckBagHasItem(ITEM_TWISTED_SPOON, 1));
    EndTalks();
}

TEST("Tuscany gives nothing once Tuesday is over")
{
    StartTalks();
    SetDay(A_TUESDAY + 1);
    EXPECT(TalkToTuscany());
    EXPECT(!FlagGet(FLAG_RECEIVED_TWISTED_SPOON_TUSCANY));
    EXPECT(!CheckBagHasItem(ITEM_TWISTED_SPOON, 1));
    EndTalks();
}

#endif // IS_HGSS
