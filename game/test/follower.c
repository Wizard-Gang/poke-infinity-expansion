#include "global.h"
#include "battle.h"
#include "event_data.h"
#include "constants/flags.h"
#include "event_object_movement.h"
#include "field_player_avatar.h"
#include "load_save.h"
#include "pokemon.h"
#include "script.h"
#include "sprite.h"
#include "task.h"
#include "test/overworld_script.h"
#include "test/test.h"
#include "constants/event_object_movement.h"
#include "constants/event_objects.h"
#include "constants/map_groups.h"

#define PARTY gParties[B_TRAINER_PLAYER]
static const u8 sReaction[] = {0};
static const struct PartyFollowerProfile sOn = { .enabled = TRUE, .reaction = sReaction };
static const struct PartyFollowerProfile sOff = { .reaction = sReaction };

static void SetupFollower(void)
{
    ResetSpriteData();
    ResetObjectEvents();
    gPlayerAvatar.objectEventId = 0;
    gPlayerAvatar.flags = PLAYER_AVATAR_FLAG_ON_FOOT;
    gObjectEvents[0].active = TRUE;
    gObjectEvents[0].localId = OBJ_EVENT_ID_PLAYER;
    for (u32 i = 0; i < PARTY_SIZE; i++)
        ZeroMonData(&PARTY[i]);
    CreateMon(&PARTY[0], SPECIES_TREECKO, 5, 0, OTID_STRUCT_PRESET(0));
    CreateMon(&PARTY[1], SPECIES_TORCHIC, 5, 0, OTID_STRUCT_PRESET(0));
    PARTY[0].hp = PARTY[1].hp = 10;
}

static u32 PartyObjects(void)
{
    u32 count = 0;
    for (u32 i = 0; i < OBJECT_EVENTS_COUNT; i++)
        if (gObjectEvents[i].active && gObjectEvents[i].localId == OBJ_EVENT_ID_FOLLOWER)
            count++;
    return count;
}

TEST("Follower selects the first eligible member after reordering and removes an empty party")
{
    SetupFollower();
    EXPECT(GetFirstLiveMon() == &PARTY[0]);
    struct Pokemon swap = PARTY[0];
    PARTY[0] = PARTY[1];
    PARTY[1] = swap;
    EXPECT_EQ(GetMonData(GetFirstLiveMon(), MON_DATA_SPECIES), SPECIES_TORCHIC);
    PARTY[0].hp = 0;
    EXPECT(GetFirstLiveMon() == &PARTY[1]);
    PARTY[0].hp = 1;
    PARTY[0].box.isEgg = TRUE;
    EXPECT(GetFirstLiveMon() == &PARTY[1]);
    RefreshPartyFollower(&sOn, FALSE);
    EXPECT_EQ(PartyObjects(), 1);
    PARTY[1].hp = 0;
    EXPECT(GetFirstLiveMon() == NULL);
    RefreshPartyFollower(&sOn, FALSE);
    EXPECT_EQ(PartyObjects(), 0);
}

TEST("Follower refresh preserves exits, restrictions and scripted escort ownership")
{
    SetupFollower();
    UpdateFollowingPokemon();
    EXPECT_EQ(PartyObjects(), GAME_HAS_FOLLOWERS ? 1 : 0);
    RefreshPartyFollower(&sOn, FALSE);
    EXPECT_EQ(PartyObjects(), 1);
    struct ObjectEvent *follower = GetFollowerObject();
    ObjectEventTurn(follower, DIR_EAST);
    EXPECT(follower->facingDirection == DIR_EAST);
    EXPECT_EQ(GetObjectObjectCollidesWith(&gObjectEvents[0], follower->currentCoords.x,
                                         follower->currentCoords.y, FALSE), OBJECT_EVENTS_COUNT);
    gPlayerAvatar.flags = PLAYER_AVATAR_FLAG_SURFING;
    EXPECT(!IsFollowerVisible());
    gPlayerAvatar.flags = PLAYER_AVATAR_FLAG_ON_FOOT;
    RefreshPartyFollower(&sOn, FALSE);
    EXPECT_EQ(PartyObjects(), 1);
    struct ObjectEvent *escort = &gObjectEvents[OBJECT_EVENTS_COUNT - 1];
    escort->active = TRUE;
    escort->localId = 7;
    escort->currentCoords.x = 10;
    escort->currentCoords.y = 12;
    EXPECT_EQ(GetObjectObjectCollidesWith(&gObjectEvents[0], 10, 12, FALSE), OBJECT_EVENTS_COUNT - 1);
    RefreshPartyFollower(&sOn, TRUE);
    EXPECT_EQ(PartyObjects(), 0);
    EXPECT(escort->active);
    EXPECT_EQ(escort->currentCoords.x, 10);
    EXPECT_EQ(escort->currentCoords.y, 12);
}

TEST("Follower uses the active profile reaction and clears sprites on disable")
{
    SetupFollower();
    struct ScriptContext ctx = {0};
    RefreshPartyFollower(&sOn, FALSE);
    EXPECT_EQ(PartyObjects(), 1);
    u32 sprite = GetFollowerObject()->spriteId;
    EXPECT(!TryPartyFollowerReaction(&sOff, &ctx));
    EXPECT(ctx.scriptPtr == NULL);
    EXPECT(TryPartyFollowerReaction(&sOn, &ctx));
    EXPECT(ctx.scriptPtr == sReaction);
    RefreshPartyFollower(&sOff, FALSE);
    EXPECT_EQ(PartyObjects(), 0);
    EXPECT(!gSprites[sprite].inUse);
    EXPECT(!TryPartyFollowerReaction(&sOn, &ctx));
}

TEST("Follower warp and reload remove duplicate objects and leave no stale sprite")
{
    SetupFollower();
    RefreshPartyFollower(&sOn, FALSE);
    EXPECT_EQ(PartyObjects(), 1);
    struct ObjectEvent *first = GetFollowerObject();
    // Simulate two map generations by hiding the old ID for one spawn.
    first->localId = 8;
    RefreshPartyFollower(&sOn, FALSE);
    struct ObjectEvent *second = GetFollowerObject();
    EXPECT(second != NULL && first != second);
    first->localId = OBJ_EVENT_ID_FOLLOWER;
    EXPECT_EQ(PartyObjects(), 2);
    RefreshPartyFollower(&sOn, FALSE);
    EXPECT_EQ(PartyObjects(), 1);
    EXPECT(first->active != second->active);
    u32 sprite = GetFollowerObject()->spriteId;
    EXPECT(gSprites[sprite].inUse);
    FlagSet(FLAG_TEMP_HIDE_FOLLOWER);
    RefreshPartyFollower(&sOn, FALSE);
    FlagClear(FLAG_TEMP_HIDE_FOLLOWER);
    EXPECT_EQ(PartyObjects(), 0);
    EXPECT(!gSprites[sprite].inUse);
    RefreshPartyFollower(&sOn, FALSE);
    EXPECT_EQ(PartyObjects(), 1);
    sprite = GetFollowerObject()->spriteId;
    RemoveFollowingPokemon();
    RemoveFollowingPokemon();
    EXPECT_EQ(PartyObjects(), 0);
    EXPECT(!gSprites[sprite].inUse);
}

// Run with BUILD=heartgold. The other games have followers off.
#if GAME_HAS_FOLLOWERS

asm(".set FLAG_TEMP_HIDE_FOLLOWER, " STR(FLAG_TEMP_HIDE_FOLLOWER) "\n");

static bool32 FollowerIs(enum Species species)
{
    struct ObjectEvent *follower = GetFollowerObject();

    return PartyObjects() == 1 && OW_SPECIES(follower) == species && gSprites[follower->spriteId].inUse;
}

static void PlacePlayer(u32 map)
{
    gSaveBlock1Ptr->location.mapGroup = MAP_GROUP(map);
    gSaveBlock1Ptr->location.mapNum = MAP_NUM(map);
    gObjectEvents[0].active = TRUE;
    gObjectEvents[0].localId = OBJ_EVENT_ID_PLAYER;
}

static const u8 *StartScene(void)
{
    return OVERWORLD_SCRIPT(startfollowerscene;);
}

static void RunFrames(const u8 *script)
{
    ScriptContext_SetupScript(script);
    for (u32 i = 0; i < 300 && ScriptContext_RunScript(); i++)
    {
        RunTasks();
        AnimateSprites();
    }
    EXPECT(!ScriptContext_IsEnabled()); // The script came to its end.
}

TEST("Follower in this game matches the lead after a refresh, a warp and a reload")
{
    SetupFollower();
    PlacePlayer(MAP_NEW_BARK_TOWN);
    UpdateFollowingPokemon();
    EXPECT(FollowerIs(SPECIES_TREECKO));
    UpdateFollowingPokemon();
    EXPECT(FollowerIs(SPECIES_TREECKO));

    // A warp starts with no objects.
    ResetSpriteData();
    ResetObjectEvents();
    PlacePlayer(MAP_ROUTE29);
    UpdateFollowingPokemon();
    EXPECT(FollowerIs(SPECIES_TREECKO));

    // The save keeps the objects, and the reload makes their sprites again.
    SaveObjectEvents();
    ResetSpriteData();
    ResetObjectEvents();
    LoadObjectEvents();
    SpawnObjectEventsOnReturnToField(0, 0);
    UpdateFollowingPokemon();
    EXPECT(FollowerIs(SPECIES_TREECKO));

    PARTY[0].hp = 0;
    UpdateFollowingPokemon();
    EXPECT(FollowerIs(SPECIES_TORCHIC));
}

TEST("Follower in this game does not exist without a healthy Pokemon")
{
    SetupFollower();
    PlacePlayer(MAP_NEW_BARK_TOWN);
    ZeroMonData(&PARTY[0]);
    ZeroMonData(&PARTY[1]);
    UpdateFollowingPokemon();
    EXPECT_EQ(PartyObjects(), 0);
    RunFrames(StartScene());
    EXPECT_EQ(PartyObjects(), 0);
    RUN_OVERWORLD_SCRIPT(endfollowerscene;);
    EXPECT_EQ(PartyObjects(), 0);
}

TEST("Follower stays away during a scene, also when the field refreshes, and returns after it")
{
    u32 sprite, visible;

    PARAMETRIZE { visible = FALSE; }
    PARAMETRIZE { visible = TRUE; }

    SetupFollower();
    PlacePlayer(MAP_NEW_BARK_TOWN);
    UpdateFollowingPokemon();
    EXPECT_EQ(PartyObjects(), 1);
    sprite = GetFollowerObject()->spriteId;
    GetFollowerObject()->invisible = !visible; // A visible one goes back into its Poke Ball first.

    RunFrames(StartScene());
    EXPECT_EQ(PartyObjects(), 0);
    EXPECT(!gSprites[sprite].inUse);
    UpdateFollowingPokemon();
    EXPECT_EQ(PartyObjects(), 0);

    RunFrames(OVERWORLD_SCRIPT(endfollowerscene; releaseall;));
    EXPECT(FollowerIs(SPECIES_TREECKO));
    EXPECT(GetFollowerObject()->invisible); // It appears with the player's next step.
    EXPECT(!GetFollowerObject()->frozen);
    UpdateFollowingPokemon();
    EXPECT(FollowerIs(SPECIES_TREECKO));
}

void GetFollowerAction(struct ScriptContext *ctx); // Scripts call it by name, so no header has it.

TEST("Follower in this game answers with one of the engine's reactions")
{
    struct ScriptContext ctx = {0};

    SetupFollower();
    PlacePlayer(MAP_NEW_BARK_TOWN);
    UpdateFollowingPokemon();
    GetFollowerAction(&ctx);
    EXPECT(ctx.scriptPtr != NULL);
}

TEST("Follower gives way when every object slot is taken")
{
    SetupFollower();
    PlacePlayer(MAP_NEW_BARK_TOWN);
    for (u32 i = 1; i < OBJECT_EVENTS_COUNT; i++)
    {
        gObjectEvents[i].active = TRUE;
        gObjectEvents[i].localId = i;
    }
    UpdateFollowingPokemon();
    EXPECT_EQ(PartyObjects(), 0);
    gObjectEvents[OBJECT_EVENTS_COUNT - 1].active = FALSE;
    UpdateFollowingPokemon();
    EXPECT(FollowerIs(SPECIES_TREECKO));
}

#endif // GAME_HAS_FOLLOWERS
