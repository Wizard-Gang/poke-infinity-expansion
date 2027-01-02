#include "global.h"
#include "bg.h"
#include "dma3.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "item.h"
#include "main.h"
#include "menu.h"
#include "pokemon.h"
#include "script.h"
#include "script_pokemon_util.h"
#include "sprite.h"
#include "task.h"
#include "text.h"
#include "constants/event_objects.h"
#include "test/test.h"

// Run with BUILD=heartgold. The other games have no Mystery Egg.
#if IS_HGSS

extern const u8 NewBarkTown_ElmsLab_1F_EventScript_Elm[];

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
static bool32 TalkToElm(void)
{
    ScriptContext_SetupScript(NewBarkTown_ElmsLab_1F_EventScript_Elm);
    LockPlayerFieldControls();
    for (u32 i = 0; i < 6000 && ArePlayerFieldControlsLocked(); i++)
        Frame(i % 2 ? A_BUTTON : 0);
    return !ArePlayerFieldControlsLocked();
}

static void Start(u32 species, bool32 egg)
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
    VarSet(VAR_ELMS_LAB_STATE, 7);
    ZeroPlayerPartyMons();
    CreateMonWithIVs(&gParties[B_TRAINER_PLAYER][0], SPECIES_CHIKORITA, 9, 7, OTID_STRUCT_PRESET(1), 30);
    CreateMonWithIVs(&gParties[B_TRAINER_PLAYER][1], species, 1, 7, OTID_STRUCT_PRESET(1), 30);
    if (egg)
        SetMonData(&gParties[B_TRAINER_PLAYER][1], MON_DATA_IS_EGG, &egg);
    CalculatePlayerPartyCount();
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
    ZeroPlayerPartyMons();
    CalculatePlayerPartyCount();
    VarSet(VAR_ELMS_LAB_STATE, 0);
}

TEST("Elm gives one Everstone for the Pokémon that hatched from the Mystery Egg")
{
    enum Species species;

    PARAMETRIZE { species = SPECIES_TOGEPI; }
    PARAMETRIZE { species = SPECIES_TOGETIC; }
    PARAMETRIZE { species = SPECIES_TOGEKISS; }

    Start(species, FALSE);
    EXPECT(TalkToElm());
    EXPECT(CheckBagHasItem(ITEM_EVERSTONE, 1));
    EXPECT_EQ(VarGet(VAR_ELMS_LAB_STATE), 8);
    EXPECT(TalkToElm());
    EXPECT(!CheckBagHasItem(ITEM_EVERSTONE, 2));
    EXPECT_EQ(VarGet(VAR_ELMS_LAB_STATE), 8);
    End();
}

TEST("Elm gives nothing for the Egg or for another Pokémon")
{
    enum Species species;
    bool32 egg;

    PARAMETRIZE { species = SPECIES_TOGEPI; egg = TRUE; }
    PARAMETRIZE { species = SPECIES_PIDGEY; egg = FALSE; }

    Start(species, egg);
    EXPECT(TalkToElm());
    EXPECT(!CheckBagHasItem(ITEM_EVERSTONE, 1));
    EXPECT_EQ(VarGet(VAR_ELMS_LAB_STATE), 7);
    End();
}

TEST("Elm keeps the Everstone for a player with a full Bag")
{
    Start(SPECIES_TOGEPI, FALSE);
    for (u32 i = 0; i < BAG_ITEMS_COUNT; i++)
    {
        gBagPockets[POCKET_ITEMS].itemSlots[i].itemId = ITEM_POTION;
        gBagPockets[POCKET_ITEMS].itemSlots[i].quantity = MAX_BAG_ITEM_CAPACITY;
    }
    EXPECT(TalkToElm());
    EXPECT(!CheckBagHasItem(ITEM_EVERSTONE, 1));
    EXPECT_EQ(VarGet(VAR_ELMS_LAB_STATE), 7);

    ClearBag();
    EXPECT(TalkToElm());
    EXPECT(CheckBagHasItem(ITEM_EVERSTONE, 1));
    EXPECT_EQ(VarGet(VAR_ELMS_LAB_STATE), 8);
    End();
}

#endif // IS_HGSS
