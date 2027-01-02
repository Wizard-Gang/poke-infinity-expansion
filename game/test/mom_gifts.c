#include "global.h"
#include "bg.h"
#include "dma3.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "fieldmap.h"
#include "item.h"
#include "main.h"
#include "menu.h"
#include "mom_savings.h"
#include "money.h"
#include "overworld.h"
#include "script.h"
#include "sprite.h"
#include "string_util.h"
#include "task.h"
#include "text.h"
#include "constants/event_objects.h"
#include "constants/map_groups.h"
#include "constants/map_scripts.h"
#include "test/test.h"

// Run with BUILD=heartgold. The other games have no Mom who saves money.
#if IS_HGSS

extern const u8 Johto_EventScript_DeliveryMan[];

void CheckMomGifts(struct ScriptContext *ctx);
void RemoveMomGift(struct ScriptContext *ctx);
void CheckMomTransfer(struct ScriptContext *ctx);
void OpenMomTransfer(struct ScriptContext *ctx);

#define BOUGHT VarGet(VAR_MOM_GIFTS_BOUGHT)

static const struct
{
    u32 savings;
    u32 price;
    enum Item item;
} sExpected[] =
{
    {900, 600, ITEM_SUPER_POTION},
    {4000, 270, ITEM_REPEL},
    {7000, 600, ITEM_SUPER_POTION},
    {10000, 100, ITEM_SILK_SCARF},
    {15000, 3000, ITEM_MOON_STONE},
    {19000, 900, ITEM_HYPER_POTION},
    {30000, 200, ITEM_CHOICE_SCARF},
    {40000, 200, ITEM_MUSCLE_BAND},
    {50000, 200, ITEM_FOCUS_SASH},
};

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

static void Start(void)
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
}

static void Reset(u32 savings, u32 bought)
{
    VarSet(VAR_MOM_SAVINGS_STATE, MOM_SAVES_MONEY);
    VarSet(VAR_MOM_GIFTS_BOUGHT, bought);
    VarSet(VAR_MOM_GIFTS_WAITING_1, 0);
    VarSet(VAR_MOM_GIFTS_WAITING_2, 0);
    SetMomSavings(savings);
    SetMoney(&gSaveBlock1Ptr->money, 0);
}

static void CleanUp(void)
{
    Reset(0, 0);
    VarSet(VAR_MOM_SAVINGS_STATE, MOM_HAS_NOT_ASKED);
}

static void End(void)
{
    ScriptContext_Init();
    UnlockPlayerFieldControls();
    ResetTasks();
    DestroySprite(&gSprites[gObjectEvents[0].spriteId]);
    memset(gObjectEvents, 0, sizeof(gObjectEvents));
    FreeAllOverworldWindowBuffers();
    ClearBag();
    CleanUp();
}

// Mom's part of these winnings is `share`.
static void Win(u32 share)
{
    SendWinningsToMom(share * 4);
}

// The real amount box, with the right digit chosen for 1, 10, 100, ...
static void DepositPowerOfTen(u32 digit)
{
    SetMoney(&gSaveBlock1Ptr->money, 100000);
    gSpecialVar_0x8004 = MOM_DEPOSIT;
    CheckMomTransfer(NULL);
    OpenMomTransfer(NULL);
    while (digit--)
        Frame(DPAD_LEFT);
    Frame(DPAD_UP);
    Frame(A_BUTTON);
}

static u32 Waiting(void)
{
    CheckMomGifts(NULL);
    return gSpecialVar_Result;
}

TEST("Mom buys each of nine gifts once, in order and for its price")
{
    for (u32 i = 0; i < ARRAY_COUNT(sExpected); i++)
    {
        Reset(sExpected[i].savings - 2, i);
        Win(1);
        EXPECT_EQ(Waiting(), 0);
        EXPECT_EQ(GetMomSavings(), sExpected[i].savings - 1);
        Win(1);
        EXPECT_EQ(Waiting(), 1);
        EXPECT_EQ(gSpecialVar_0x8004, sExpected[i].item);
        EXPECT_EQ(gSpecialVar_0x8005, 1);
        EXPECT_EQ(BOUGHT, i + 1);
        EXPECT_EQ(GetMomSavings(), sExpected[i].savings - sExpected[i].price);
    }

    // Savings far above every amount still bring one gift at a time.
    Reset(60000, 0);
    Win(1);
    Win(1);
    EXPECT_EQ(Waiting(), 2);
    EXPECT_EQ(BOUGHT, 2);
    CleanUp();
}

TEST("Mom buys Berries at a multiple of 3,000, for battle winnings only")
{
    u32 bought, savings;

    PARAMETRIZE { bought = MOM_GIFTS_COUNT; savings = 65999; }
    PARAMETRIZE { bought = 2; savings = 5999; }

    Start();
    Reset(savings - 1, bought);
    Win(1);
    EXPECT_EQ(Waiting(), 0);
    Win(1);
    EXPECT_EQ(Waiting(), 1);
    EXPECT_GE(gSpecialVar_0x8004, ITEM_CHILAN_BERRY);
    EXPECT_LE(gSpecialVar_0x8004, ITEM_BABIRI_BERRY);
    EXPECT_EQ(gSpecialVar_0x8005, 5);
    EXPECT_EQ(GetMomSavings(), savings + 1 - 100);
    EXPECT_EQ(BOUGHT, bought);

    Reset(savings, bought);
    DepositPowerOfTen(0);
    EXPECT_EQ(GetMomSavings(), savings + 1);
    EXPECT_EQ(Waiting(), 0);
    End();
}

TEST("A deposit brings one of the nine gifts")
{
    Start();
    Reset(0, 0);
    DepositPowerOfTen(3);
    EXPECT_EQ(Waiting(), 1);
    EXPECT_EQ(gSpecialVar_0x8004, ITEM_SUPER_POTION);
    EXPECT_EQ(GetMomSavings(), 1000 - 600);
    End();
}

TEST("Mom buys nothing while five gifts wait, and then goes on")
{
    Reset(60000, 0);
    for (u32 i = 0; i < 5; i++)
        Win(1);
    EXPECT_EQ(Waiting(), 5);
    EXPECT_EQ(BOUGHT, 5);

    SetMomSavings(59999);
    Win(1);
    EXPECT_EQ(Waiting(), 5);
    EXPECT_EQ(BOUGHT, 5);
    EXPECT_EQ(GetMomSavings(), 60000);

    for (u32 i = 0; i < 5; i++)
    {
        EXPECT_EQ(Waiting(), 5 - i);
        EXPECT_EQ(gSpecialVar_0x8004, sExpected[i].item);
        RemoveMomGift(NULL);
    }
    EXPECT_EQ(Waiting(), 0);
    Win(1);
    EXPECT_EQ(Waiting(), 1);
    EXPECT_EQ(gSpecialVar_0x8004, ITEM_HYPER_POTION);
    CleanUp();
}

// The real script, with A pressed until it ends.
static bool32 TalkToDeliveryMan(void)
{
    ScriptContext_SetupScript(Johto_EventScript_DeliveryMan);
    LockPlayerFieldControls();
    for (u32 i = 0; i < 9000 && ArePlayerFieldControlsLocked(); i++)
        Frame(i % 2 ? A_BUTTON : 0);
    return !ArePlayerFieldControlsLocked();
}

TEST("The delivery man hands over everything once")
{
    enum Item berry;

    Start();
    Reset(60000, 2);
    Win(1); // Super Potion
    Win(1); // Silk Scarf
    VarSet(VAR_MOM_GIFTS_BOUGHT, MOM_GIFTS_COUNT);
    SetMomSavings(65999);
    Win(1);
    EXPECT_EQ(Waiting(), 3);
    berry = ITEM_NONE;
    for (enum Item item = ITEM_CHILAN_BERRY; item <= ITEM_BABIRI_BERRY; item++)
        EXPECT(!CheckBagHasItem(item, 1));

    EXPECT(TalkToDeliveryMan());
    EXPECT_EQ(Waiting(), 0);
    EXPECT(CheckBagHasItem(ITEM_SUPER_POTION, 1));
    EXPECT(!CheckBagHasItem(ITEM_SUPER_POTION, 2));
    EXPECT(CheckBagHasItem(ITEM_SILK_SCARF, 1));
    for (enum Item item = ITEM_CHILAN_BERRY; item <= ITEM_BABIRI_BERRY; item++)
    {
        if (CheckBagHasItem(item, 1))
        {
            EXPECT_EQ(berry, ITEM_NONE);
            berry = item;
        }
    }
    EXPECT_NE(berry, ITEM_NONE);
    EXPECT(CheckBagHasItem(berry, 5));
    EXPECT(!CheckBagHasItem(berry, 6));

    EXPECT(TalkToDeliveryMan());
    EXPECT(!CheckBagHasItem(ITEM_SILK_SCARF, 2));
    End();
}

TEST("The delivery man keeps what does not fit in the Bag")
{
    Start();
    Reset(60000, 3);
    Win(1);
    for (u32 i = 0; i < BAG_ITEMS_COUNT; i++)
    {
        gBagPockets[POCKET_ITEMS].itemSlots[i].itemId = ITEM_POTION;
        gBagPockets[POCKET_ITEMS].itemSlots[i].quantity = MAX_BAG_ITEM_CAPACITY;
    }
    EXPECT(TalkToDeliveryMan());
    EXPECT_EQ(Waiting(), 1);
    EXPECT(!CheckBagHasItem(ITEM_SILK_SCARF, 1));

    ClearBag();
    EXPECT(TalkToDeliveryMan());
    EXPECT_EQ(Waiting(), 0);
    EXPECT(CheckBagHasItem(ITEM_SILK_SCARF, 1));
    End();
}

TEST("The delivery man is in a Poké Mart only while something waits")
{
    u32 map;
    u32 found = 0;

    PARAMETRIZE { map = MAP_CHERRYGROVE_CITY_MART; }
    PARAMETRIZE { map = MAP_VIOLET_CITY_MART; }

    for (u32 waiting = 0; waiting < 2; waiting++)
    {
        Reset(60000, 0);
        if (waiting)
            Win(1);
        gMapHeader = *Overworld_GetMapHeaderByGroupAndId(MAP_GROUP(map), MAP_NUM(map));
        ClearTempFieldEventData();
        RunOnTransitionMapScript();
        for (u32 i = 0; i < gMapHeader.events->objectEventCount; i++)
        {
            const struct ObjectEventTemplate *person = &gMapHeader.events->objectEvents[i];

            if (person->script != Johto_EventScript_DeliveryMan)
                continue;
            found++;
            EXPECT_EQ(FlagGet(person->flagId), !waiting);
        }
    }
    EXPECT_EQ(found, 2);
    ClearTempFieldEventData();
    CleanUp();
}

#endif // IS_HGSS
