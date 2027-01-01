#include "global.h"
#include "battle.h"
#include "event_data.h"
#include "constants/flags.h"
#include "event_object_movement.h"
#include "field_player_avatar.h"
#include "pokemon.h"
#include "script.h"
#include "sprite.h"
#include "test/test.h"
#include "constants/event_object_movement.h"
#include "constants/event_objects.h"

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
    EXPECT_EQ(PartyObjects(), 0);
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
