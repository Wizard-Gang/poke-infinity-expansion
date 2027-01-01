#include "global.h"
#include "bg.h"
#include "dma3.h"
#include "event_data.h"
#include "host_cable.h"
#include "host_interface.h"
#include "load_save.h"
#include "main.h"
#include "menu.h"
#include "host_catalog.h"
#include "data.h"
#include "decompress.h"
#include "palette.h"
#include "plaza.h"
#include "test_area.h"
#include "trainer.h"
#include "sprite.h"
#include "task.h"
#include "text.h"
#include "trainer_pokemon_sprites.h"
#include "plaza_exhibition.h"
#include "plaza_transport.h"
#include "pokemon_storage_system.h"
#include "save.h"
#include "constants/characters.h"
#include "constants/items.h"
#include "constants/maps.h"
#include "battle.h"
#include "bxpy.h"
#include "battle_gimmick.h"
#include "battle_main.h"
#include "test/battle.h"
#include "test/test.h"
#include "test_runner.h"

#define ATLAS 0
#define NOVA 1
#define STAGE_SEQ 1000

#define PARTY (gParties[B_TRAINER_PLAYER])
#define COUNT (gPartiesCount[B_TRAINER_PLAYER])
#define OPPONENTS (gParties[B_TRAINER_OPPONENT_A])
#define BOX (gPokemonStoragePtr->checkIn)

static void ResetHost(void)
{
    memset(&gHostMailbox, 0, sizeof(gHostMailbox));
    HostInterface_Init();
    gHostMailbox.host.caps = HOST_CAPS;
}

static void Send(u32 seq, u16 id, const u8 *payload, u16 len)
{
    memset(gHostMailbox.command.payload, 0xAA, sizeof(gHostMailbox.command.payload));
    memcpy(gHostMailbox.command.payload, payload, len);
    gHostMailbox.command.id = id;
    gHostMailbox.command.len = len;
    gHostMailbox.command.seq = seq;
    HostInterface_Update();
}

static void MatchPayload(u8 *p, u32 a, u32 b, u32 c)
{
    memset(p, 0, PLAZA_MATCH_SIZE);
    p[0] = a;
    p[1] = a >> 8;
    p[2] = a >> 16;
    p[3] = a >> 24;
    p[4] = b;
    p[5] = c;
}

static u32 Match(u32 seq, u16 id, u32 a, u32 b, u32 c)
{
    u8 p[PLAZA_MATCH_SIZE];
    MatchPayload(p, a, b, c);
    Send(seq, id, p, PLAZA_MATCH_SIZE);
    return gHostMailbox.reply.status;
}

// Atlas, checked in, against `rival`.
static u32 StartMatch(u32 seq, u32 matchId, u32 mode, u32 rival)
{
    u8 p[PLAZA_MATCH_START_SIZE];
    struct RentalTeam team;
    struct PlazaWireTeam wire;

    MatchPayload(p, matchId, mode, 0);
    PlazaPreset(&team, rival);
    PlazaPackTeam(&wire, &team);
    memcpy(&p[PLAZA_MATCH_TEAM], wire.bytes, sizeof(wire.bytes));
    Send(seq, HOST_CMD_MATCH, p, sizeof(p));
    return gHostMailbox.reply.status;
}

static void AtCourt(void)
{
    gSaveBlock1Ptr->location.mapGroup = MAP_GROUP(MAP_LITTLEROOT_TOWN_TEST_AREA);
    gSaveBlock1Ptr->location.mapNum = MAP_NUM(MAP_LITTLEROOT_TOWN_TEST_AREA);
    gSaveBlock1Ptr->pos.x = PLAZA_COURT_ENTRY_X;
    gSaveBlock1Ptr->pos.y = PLAZA_COURT_ENTRY_Y;
}

static void AtLobby(void)
{
    AtCourt();
    gSaveBlock1Ptr->pos.x = PLAZA_LOBBY_ENTRY_X;
    gSaveBlock1Ptr->pos.y = PLAZA_LOBBY_ENTRY_Y;
}

// The E03 `start` row: `size` originals in the box and `preset` checked in on the court.
static void CheckInPreset(u32 size, u32 preset)
{
    static const u16 species[] = {SPECIES_ZIGZAGOON, SPECIES_WURMPLE, SPECIES_TREECKO, SPECIES_TORCHIC, SPECIES_MUDKIP, SPECIES_RALTS};
    struct RentalTeam team;
    struct PlazaWireTeam wire;

    ResetPokemonStorageSystem();
    memset(&gSaveBlock3Ptr->plaza, 0, sizeof(gSaveBlock3Ptr->plaza));
    ZeroPlayerPartyMons();
    ZeroEnemyPartyMons();
    for (u32 i = 0; i < size; i++)
        CreateMon(&PARTY[i], species[i], 5, i, OTID_STRUCT_PLAYER_ID);
    CalculatePlayerPartyCount();
    gMain.inBattle = FALSE;
    AtLobby();
    ResetHost();
    PlazaPreset(&team, preset);
    PlazaPackTeam(&wire, &team);
    Send(STAGE_SEQ, HOST_CMD_STAGE_TEAM, wire.bytes, PLAZA_WIRE_TEAM_SIZE);
    EXPECT_EQ(gHostMailbox.reply.status, HOST_OK);
    EXPECT(HostInterface_GetStagedTeam(&team));
    EXPECT(PlazaCheckIn(&team));
    AtCourt();
}

// The runner clears the save blocks between tests but not storage or the host:
// leave no check-in, rental or host opt-in behind for later tests.
static void EndPlaza(void)
{
    gMain.inBattle = FALSE;
    HostCable_Unplug();
    memset(&gPlazaExhibition, 0, sizeof(gPlazaExhibition));
    ResetPokemonStorageSystem();
    memset(&gSaveBlock3Ptr->plaza, 0, sizeof(gSaveBlock3Ptr->plaza));
    ZeroPlayerPartyMons();
    ZeroEnemyPartyMons();
    memset(&gHostMailbox, 0, sizeof(gHostMailbox));
    HostInterface_Init();
    EXPECT(!PlazaActive());
}

TEST("Plaza match builds both level 50 teams, and only a played battle can be finished")
{
    struct Pokemon before[PARTY_SIZE];

    CheckInPreset(2, ATLAS);
    memcpy(before, PARTY, sizeof(before));
    EXPECT_EQ(StartMatch(1, 0, PLAZA_MODE_AGENT, NOVA), HOST_INVALID);
    EXPECT_EQ(StartMatch(2, 7, PLAZA_MODE_COOP, NOVA), HOST_INVALID);
    AtLobby();
    EXPECT_EQ(StartMatch(3, 7, PLAZA_MODE_AGENT, NOVA), HOST_BAD_STATE);
    AtCourt();
    EXPECT_EQ(StartMatch(4, 7, PLAZA_MODE_AGENT, NOVA), HOST_OK);
    EXPECT_EQ(StartMatch(5, 8, PLAZA_MODE_AGENT, NOVA), HOST_BAD_STATE);
    EXPECT(PlazaExhibitionBattlePending());
    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        EXPECT_EQ(GetMonData(&PARTY[i], MON_DATA_SPECIES), gPlazaSpecies[gPlazaTeams[ATLAS][i]]);
        EXPECT_EQ(GetMonData(&OPPONENTS[i], MON_DATA_SPECIES), gPlazaSpecies[gPlazaTeams[NOVA][i]]);
        EXPECT_EQ(PARTY[i].level, 50);
        EXPECT_EQ(OPPONENTS[i].level, 50);
    }
    EXPECT_EQ(Match(6, HOST_CMD_FINISH, 7, PLAZA_OUTCOME_SIDE0, 0), HOST_BAD_STATE);
    ZeroMonData(&PARTY[0]);
    EXPECT_EQ(Match(7, HOST_CMD_ABORT, 7, PLAZA_ABORT_CANCEL, 0), HOST_OK);
    EXPECT_EQ(memcmp(PARTY, before, sizeof(before)), 0);
    EXPECT_EQ(GetMonData(&OPPONENTS[0], MON_DATA_SPECIES), SPECIES_NONE);
    EXPECT(PlazaCheckOut());
    EXPECT_EQ(COUNT, 2);
    EndPlaza();
}

TEST("Plaza match rival picks from its own six and leaves both parties alone")
{
    struct Pokemon before[PARTY_SIZE], rival[PARTY_SIZE];
    u8 mons[PARTY_SIZE];

    CheckInPreset(2, ATLAS);
    EXPECT_EQ(StartMatch(1, 7, PLAZA_MODE_AGENT, NOVA), HOST_OK);
    memcpy(before, PARTY, sizeof(before));
    memcpy(rival, OPPONENTS, sizeof(rival));
    PlazaExhibitionPrepareBattle(NULL);
    BXPY_ChooseMons(B_BATTLER_1, BATTLE_TYPE_TRAINER, PLAZA_PICKS, mons);
    for (u32 i = 0; i < PLAZA_PICKS; i++)
        EXPECT(mons[i] < PARTY_SIZE);
    EXPECT_EQ(memcmp(PARTY, before, sizeof(before)), 0);
    EXPECT_EQ(memcmp(OPPONENTS, rival, sizeof(rival)), 0);
    EndPlaza();
}

// A match owns the party: the gate gives 3 and checks nothing out, the desks do
// nothing, and an open stat list closes. ABORT releases the gate.
static u32 Gate(void)
{
    gSpecialVar_Result = 0xFF;
    PlazaGate();
    return gSpecialVar_Result;
}

static u32 ActiveTasks(void)
{
    u32 n = 0;
    for (u32 i = 0; i < NUM_TASKS; i++)
        n += gTasks[i].isActive;
    return n;
}

TEST("Plaza gate and desks refuse during a match and work again after ABORT")
{
    struct Pokemon originals[PARTY_SIZE], rentals[PARTY_SIZE];
    struct CheckInBox box;

    CheckInPreset(2, ATLAS);
    memcpy(originals, BOX.party, sizeof(originals));
    memcpy(rentals, PARTY, sizeof(rentals));
    box = BOX;
    EXPECT_EQ(Gate(), 1);
    EXPECT_EQ(StartMatch(1, 7, PLAZA_MODE_AGENT, NOVA), HOST_OK);
    EXPECT_EQ(Gate(), 3);
    PlazaLeave();
    EXPECT_EQ(gSpecialVar_Result, FALSE);
    gSpecialVar_Result = PLAZA_TEAMS; // the first preset
    PlazaTakeTeam();
    EXPECT_EQ(gSpecialVar_Result, FALSE);
    EXPECT(PlazaActive());
    EXPECT_EQ(memcmp(PARTY, rentals, sizeof(rentals)), 0);
    EXPECT_EQ(memcmp(&BOX, &box, sizeof(box)), 0);
    EXPECT_EQ(Match(2, HOST_CMD_ABORT, 7, PLAZA_ABORT_DISCONNECT, 0), HOST_OK);
    EXPECT_EQ(memcmp(PARTY, rentals, sizeof(rentals)), 0);
    EXPECT_EQ(Gate(), 1);
    PlazaLeave();
    EXPECT_EQ(gSpecialVar_Result, TRUE);
    EXPECT(!PlazaActive());
    EXPECT_EQ(COUNT, 2);
    EXPECT_EQ(memcmp(PARTY, originals, 2 * sizeof(*originals)), 0);
    EndPlaza();
}

TEST("Plaza stat list left open when a match arrives closes without touching the party")
{
    static const struct BgTemplate bg = {.bg = 0, .mapBaseIndex = 31};
    struct Pokemon rentals[PARTY_SIZE];

    ResetBgsAndClearDma3BusyFlags(FALSE);
    InitBgsFromTemplates(0, &bg, 1);
    SetDefaultFontsPointer();
    InitStandardTextBoxWindows();
    ResetSpriteData();
    FreeAllSpritePalettes();
    ResetAllPicSprites();
    CheckInPreset(2, ATLAS);
    memcpy(rentals, PARTY, sizeof(rentals));
    gSpecialVar_0x8004 = 0;
    gSpecialVar_Result = 0; // EVs
    PlazaTrain();
    RunTasks();
    EXPECT_EQ(ActiveTasks(), 2); // the task and its list wait for keys
    EXPECT_EQ(StartMatch(1, 7, PLAZA_MODE_AGENT, NOVA), HOST_OK);
    gMain.newKeys = gMain.newAndRepeatedKeys = DPAD_RIGHT;
    RunTasks();
    gMain.newKeys = gMain.newAndRepeatedKeys = 0;
    ClearDma3Requests();
    ClearSpriteCopyRequests();
    EXPECT_EQ(ActiveTasks(), 0);
    EXPECT_EQ(memcmp(PARTY, rentals, sizeof(rentals)), 0);
    EXPECT_EQ(Match(2, HOST_CMD_ABORT, 7, PLAZA_ABORT_CANCEL, 0), HOST_OK);
    EXPECT_EQ(Gate(), 1);
    EndPlaza();
    FreeAllOverworldWindowBuffers();
}
