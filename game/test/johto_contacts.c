#include "global.h"
#include "battle.h"
#include "battle_setup.h"
#include "bg.h"
#include "dma3.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "field_player_avatar.h"
#include "m4a.h"
#include "main.h"
#include "malloc.h"
#include "match_call.h"
#include "menu.h"
#include "overworld.h"
#include "random.h"
#include "rtc.h"
#include "script.h"
#include "sprite.h"
#include "string_util.h"
#include "task.h"
#include "text.h"
#include "trainer_see.h"
#include "constants/battle.h"
#include "constants/characters.h"
#include "constants/event_objects.h"
#include "constants/map_groups.h"
#include "constants/trainers.h"
#include "test/test.h"

// Run with BUILD=heartgold. The other games have none of these maps.
#if IS_HGSS

extern const u8 Route30_EventScript_Joey[];
extern const u8 Route30_EventScript_JoeyAfterBattle[];
extern const u8 Route31_EventScript_Wade[];
extern const u8 Route31_EventScript_WadeAfterBattle[];

#define BOX_WIDTH  (27 * 8)
#define CALL_WIDTH (28 * 8 - 32) // The text starts beside the icon of the phone.

static const struct
{
    u16 trainerId;
    u16 map;
    const u8 *script;
    const u8 *afterBattle;
    const u8 *name;
    const u8 *otherName;
} sContacts[REMATCH_JOHTO_ENTRIES] =
{
    [REMATCH_JOEY] = {TRAINER_JOHTO_YOUNGSTER_JOEY, MAP_ROUTE30, Route30_EventScript_Joey, Route30_EventScript_JoeyAfterBattle, COMPOUND_STRING("Joey"), COMPOUND_STRING("Wade")},
    [REMATCH_WADE] = {TRAINER_JOHTO_BUG_CATCHER_WADE, MAP_ROUTE31, Route31_EventScript_Wade, Route31_EventScript_WadeAfterBattle, COMPOUND_STRING("Wade"), COMPOUND_STRING("Joey")},
};

// The messages themselves, with as much of match_call.c as their file needs.
enum { STR_SPECIES_IN_ROUTE = 2, STR_NONE = -1 };
enum { GEN_TOPIC_PERSONAL = 1 };
enum { B_TOPIC_WILD = 1, B_TOPIC_NEGATIVE, B_TOPIC_POSITIVE };
enum { REQ_TOPIC_SAME_ROUTE = 1, REQ_TOPIC_DIFF_ROUTE };
#define TEXT_ID(topic, id) (id)
#define BATTLE_TEXT_IDS(msgId) {msgId, msgId, msgId}
struct MatchCallText { const u8 *text; s8 stringVarFuncIds[3]; };
struct MatchCallTrainerTextInfo
{
    u16 trainerId;
    u16 battleTopicTextIds[3];
    u16 generalTextId;
    u16 sameRouteMatchCallTextId;
    u16 differentRouteMatchCallTextId;
};
#include "../src/data/contacts_johto.h"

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
    gObjectEvents[1] = *player; // The trainer
    gObjectEvents[1].isPlayer = FALSE;
    gObjectEvents[1].localId = gSpecialVar_LastTalked = 1;
    gObjectEvents[1].mapNum = gSaveBlock1Ptr->location.mapNum;
    gObjectEvents[1].mapGroup = gSaveBlock1Ptr->location.mapGroup;
    gObjectEvents[1].spriteId = CreateObjectGraphicsSprite(player->graphicsId, SpriteCallbackDummy, 80, 64, 0);
    gSelectedObjectEvent = 1;
    gTrainerApproachedPlayer = FALSE;
    for (u32 i = 0; i < PLAYER_NAME_LENGTH; i++)
        gSaveBlock2Ptr->playerName[i] = CHAR_W;
    gSaveBlock2Ptr->playerName[PLAYER_NAME_LENGTH] = EOS;
    FlagSet(FLAG_HAS_MATCH_CALL);
    for (u32 i = 0; i < REMATCH_JOHTO_ENTRIES; i++)
    {
        FlagClear(TRAINER_REGISTERED_FLAGS_START + i);
        ClearTrainerFlag(sContacts[i].trainerId);
        gSaveBlock1Ptr->trainerRematches[i] = 0;
    }
    memset(&gSaveBlock1Ptr->calls, 0, sizeof(gSaveBlock1Ptr->calls));
}

static void End(void)
{
    ScriptContext_Init();
    UnlockPlayerFieldControls();
    ResetTasks();
    DestroySprite(&gSprites[gObjectEvents[0].spriteId]);
    DestroySprite(&gSprites[gObjectEvents[1].spriteId]);
    memset(gObjectEvents, 0, sizeof(gObjectEvents));
    FreeAllOverworldWindowBuffers();
    FlagClear(FLAG_HAS_MATCH_CALL);
    for (u32 i = 0; i < REMATCH_JOHTO_ENTRIES; i++)
    {
        FlagClear(TRAINER_REGISTERED_FLAGS_START + i);
        ClearTrainerFlag(sContacts[i].trainerId);
        gSaveBlock1Ptr->trainerRematches[i] = 0;
    }
    memset(&gSaveBlock1Ptr->calls, 0, sizeof(gSaveBlock1Ptr->calls));
}

static u32 CountRegistered(void)
{
    u32 n = 0;

    for (u32 i = 0; i < REMATCH_HOENN_ENTRIES; i++)
        n += FlagGet(TRAINER_REGISTERED_FLAGS_START + i);
    return n;
}

// Runs a real script until it ends. A answers Yes and B answers No. Returns how many texts it showed.
static u32 Talk(const u8 *script, u32 key)
{
    static EWRAM_DATA u8 last[0x200];
    u32 texts = 0;

    gStringVar4[0] = last[0] = EOS;
    ScriptContext_SetupScript(script);
    LockPlayerFieldControls();
    for (u32 i = 0; i < 6000 && ArePlayerFieldControlsLocked(); i++)
    {
        gMain.newKeys = gMain.newAndRepeatedKeys = i % 2 ? key : 0;
        ScriptContext_RunScript();
        RunTasks();
        RunTextPrinters();
        for (u32 who = 0; who < 2; who++)
        {
            if (gObjectEvents[who].heldMovementActive)
                gObjectEvents[who].heldMovementFinished = TRUE; // No sprites run here, and the two only turn
        }
        gMain.newKeys = gMain.newAndRepeatedKeys = 0;
        m4aMPlayAllStop(); // No sound runs here, and the script waits for the fanfare to end
        ClearDma3Requests();
        ClearSpriteCopyRequests();
        if (StringCompare(last, gStringVar4) != 0)
        {
            StringCopy(last, gStringVar4);
            EXPECT_LE(WidestLine(last), BOX_WIDTH);
            texts++;
        }
    }
    EXPECT(!ArePlayerFieldControlsLocked());
    return texts;
}

// The player stands on a map.
static void Visit(u32 map)
{
    gMapHeader = *Overworld_GetMapHeaderByGroupAndId(MAP_GROUP(map), MAP_NUM(map));
}

// Walks for a day, with a call possible every ten minutes. Returns how many calls came and checks who called.
static u32 CallsInADay(u32 caller)
{
    u32 calls = 0;

    for (u32 minute = 1440; minute < 2880; minute += 10)
    {
        u32 contact = ContactCall(&gContactProfile, &gSaveBlock1Ptr->calls, minute, 0, TRUE);
        if (contact == CONTACT_NONE)
            continue;
        EXPECT_EQ(contact, caller);
        calls++;
    }
    return calls;
}

TEST("Joey and Wade only give their number to a player who says yes")
{
    u32 who;

    PARAMETRIZE { who = REMATCH_JOEY; }
    PARAMETRIZE { who = REMATCH_WADE; }

    Start();
    EXPECT_EQ(ContactFind(&gContactProfile, sContacts[who].trainerId), who);

    // The battle is won, and the script goes on right after it.
    SetTrainerFlag(sContacts[who].trainerId);
    EXPECT_EQ(CountRegistered(), 0);
    EXPECT_EQ(Talk(sContacts[who].afterBattle, B_BUTTON), 2); // The question and the goodbye
    EXPECT_EQ(CountRegistered(), 0);

    EXPECT_EQ(Talk(sContacts[who].script, B_BUTTON), 2); // He asks again
    EXPECT_EQ(CountRegistered(), 0);
    EXPECT_EQ(Talk(sContacts[who].script, A_BUTTON), 3);
    EXPECT_EQ(CountRegistered(), 1);
    EXPECT(ContactRegistered(&gContactProfile, who));

    EXPECT_EQ(Talk(sContacts[who].script, A_BUTTON), 1); // He has the number and does not ask
    EXPECT_EQ(CountRegistered(), 1);
    End();
}

TEST("Winning against Joey or Wade registers nobody")
{
    u32 who;
    MainCallback callback1 = gMain.callback1, callback2 = gMain.callback2, savedCallback = gMain.savedCallback;
    u32 outcome = gBattleOutcome, types = gBattleTypeFlags;

    PARAMETRIZE { who = REMATCH_JOEY; }
    PARAMETRIZE { who = REMATCH_WADE; }

    Start();
    memset(&gTrainerBattleParameter, 0, sizeof(gTrainerBattleParameter));
    TRAINER_BATTLE_PARAM.opponentA = sContacts[who].trainerId;
    BattleSetup_StartRematchBattle(); // Both ways to end a battle register in the same function.
    gBattleOutcome = B_OUTCOME_WON;
    gMain.savedCallback();
    EXPECT(HasTrainerBeenFought(sContacts[who].trainerId));
    EXPECT_EQ(CountRegistered(), 0);

    gMain.callback1 = callback1;
    gMain.savedCallback = savedCallback;
    SetMainCallback2(callback2);
    gBattleOutcome = outcome;
    gBattleTypeFlags = types;
    memset(&gTrainerBattleParameter, 0, sizeof(gTrainerBattleParameter));
    End();
}

TEST("Joey and Wade ask for no number before the player has the Pokegear")
{
    u32 who;

    PARAMETRIZE { who = REMATCH_JOEY; }
    PARAMETRIZE { who = REMATCH_WADE; }

    Start();
    FlagClear(FLAG_HAS_MATCH_CALL);
    SetTrainerFlag(sContacts[who].trainerId);
    EXPECT_EQ(Talk(sContacts[who].afterBattle, A_BUTTON), 0);
    EXPECT_EQ(Talk(sContacts[who].script, A_BUTTON), 1);
    EXPECT_EQ(CountRegistered(), 0);
    End();
}

TEST("Joey and Wade call from another route and never on their own")
{
    u32 who;
    struct MapHeader map = gMapHeader;

    PARAMETRIZE { who = REMATCH_JOEY; }
    PARAMETRIZE { who = REMATCH_WADE; }

    Start();
    ContactRegister(&gContactProfile, sContacts[who].trainerId);
    SetTrainerFlag(sContacts[who].trainerId);

    Visit(sContacts[who].map);
    EXPECT_EQ(CallsInADay(who), 0);

    Visit(MAP_ROUTE29);
    memset(&gSaveBlock1Ptr->calls, 0, sizeof(gSaveBlock1Ptr->calls));
    EXPECT_GT(CallsInADay(who), 0);

    Visit(sContacts[who ^ 1].map); // The route of the other one is fine
    memset(&gSaveBlock1Ptr->calls, 0, sizeof(gSaveBlock1Ptr->calls));
    EXPECT_GT(CallsInADay(who), 0);

    gMapHeader = map;
    End();
}

TEST("Joey and Wade never ask for a rematch, with every badge")
{
    struct MapHeader map = gMapHeader;

    Start();
    for (u32 i = 0; i < NUM_BADGES; i++)
        FlagSet(gBadgeFlags[i]);
    for (u32 who = 0; who < REMATCH_JOHTO_ENTRIES; who++)
    {
        ContactRegister(&gContactProfile, sContacts[who].trainerId);
        SetTrainerFlag(sContacts[who].trainerId);
    }
    for (u32 i = 0; i < 200; i++)
    {
        for (u32 who = 0; who < REMATCH_JOHTO_ENTRIES; who++)
        {
            gSaveBlock1Ptr->trainerRematchStepCounter = 255;
            TryUpdateRandomTrainerRematches(MAP_GROUP(sContacts[who].map), MAP_NUM(sContacts[who].map));
            Visit(MAP_ROUTE29);
            EXPECT(!SelectMatchCallMessage(sContacts[who].trainerId, gStringVar4));
            EXPECT(!IsFirstTrainerIdReadyForRematch(gRematchTable, sContacts[who].trainerId));
            EXPECT(!ShouldTryRematchBattleForTrainerId(sContacts[who].trainerId));
        }
    }
    gSaveBlock1Ptr->trainerRematchStepCounter = 0;
    for (u32 i = 0; i < NUM_BADGES; i++)
        FlagClear(gBadgeFlags[i]);
    gMapHeader = map;
    End();
}

// Places and people of Hoenn that its own calls name.
static const u8 *const sHoennWords[] =
{
    COMPOUND_STRING("HOENN"), COMPOUND_STRING("Hoenn"), COMPOUND_STRING("ROUTE 1"), COMPOUND_STRING("PETALBURG"),
    COMPOUND_STRING("RUSTBORO"), COMPOUND_STRING("DEWFORD"), COMPOUND_STRING("SLATEPORT"), COMPOUND_STRING("MAUVILLE"),
    COMPOUND_STRING("FALLARBOR"), COMPOUND_STRING("LAVARIDGE"), COMPOUND_STRING("FORTREE"), COMPOUND_STRING("LILYCOVE"),
    COMPOUND_STRING("MOSSDEEP"), COMPOUND_STRING("SOOTOPOLIS"), COMPOUND_STRING("EVER GRANDE"), COMPOUND_STRING("BATTLE"),
    COMPOUND_STRING("BIRCH"), COMPOUND_STRING("WALLY"), COMPOUND_STRING("TEAM"), COMPOUND_STRING("POKéNAV"),
};

static void CheckMessage(u32 who)
{
    EXPECT_GT(StringLength(gStringVar4), 40);
    EXPECT_LE(WidestLine(gStringVar4), CALL_WIDTH);
    EXPECT(Contains(gStringVar4, sContacts[who].name));
    EXPECT(!Contains(gStringVar4, sContacts[who].otherName));
    EXPECT(!Contains(gStringVar4, COMPOUND_STRING("  "))); // No species is missing
    for (u32 i = 0; i < ARRAY_COUNT(sHoennWords); i++)
        EXPECT(!Contains(gStringVar4, sHoennWords[i]));
}

TEST("Every message of Joey and Wade fits the call window with the longest names")
{
    static const struct MatchCallText *const topics[] =
    {
        sMatchCallWildBattleTexts, sMatchCallNegativeBattleTexts, sMatchCallPositiveBattleTexts,
        sMatchCallPersonalizedTexts, sMatchCallSameRouteBattleRequestTexts, sMatchCallDifferentRouteBattleRequestTexts,
    };

    Start();
    for (u32 i = 0; i < POKEMON_NAME_LENGTH; i++)
        gStringVar1[i] = CHAR_W;
    gStringVar1[POKEMON_NAME_LENGTH] = EOS;
    for (u32 who = 0; who < REMATCH_JOHTO_ENTRIES; who++)
    {
        EXPECT_EQ(sMatchCallTrainers[who].trainerId, gRematchTable[who].trainerIds[0]);
        for (u32 i = 0; i < ARRAY_COUNT(topics); i++)
        {
            StringExpandPlaceholders(gStringVar4, topics[i][who].text);
            CheckMessage(who);
        }
    }
    End();
}

TEST("Joey and Wade pick from four messages each, and ask for a battle only with a team for it")
{
    u32 who, different = 0;
    u32 seen[8];
    struct MapHeader map = gMapHeader;

    PARAMETRIZE { who = REMATCH_JOEY; }
    PARAMETRIZE { who = REMATCH_WADE; }

    Start();
    SetTrainerFlag(sContacts[who].trainerId);
    Visit(MAP_ROUTE29);
    for (u32 i = 0; i < 300; i++)
    {
        u32 j, hash = 0;

        // Each message starts in its own way, and the name of a species comes later.
        SelectMatchCallMessage(sContacts[who].trainerId, gStringVar4);
        CheckMessage(who);
        for (j = 0; j < 24; j++)
            hash = hash * 31 + gStringVar4[j];
        for (j = 0; j < different && seen[j] != hash; j++)
            ;
        if (j == different && different < ARRAY_COUNT(seen))
            seen[different++] = hash;
    }
    EXPECT_EQ(different, 4);

    // The requests are ready for the day when he has a second team. One is for his own route.
    gSaveBlock1Ptr->trainerRematches[who] = 1;
    Visit(sContacts[who].map);
    SelectMatchCallMessage(sContacts[who].trainerId, gStringVar4);
    CheckMessage(who);
    gMapHeader = map;
    End();
}

#endif // IS_HGSS
