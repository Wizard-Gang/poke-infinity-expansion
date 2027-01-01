// Native exhibition lifecycle (include/plaza_exhibition.h). src/plaza.c includes
// this in host and test builds only, so the standalone cartridge links none of it.
#include "host_cable.h"
#include "host_interface.h"
#include "main.h"
#include "plaza_exhibition.h"

EWRAM_DATA struct PlazaExhibition gPlazaExhibition = {0};
static EWRAM_DATA u32 sCaps = 0; // the caps negotiated for the command being handled
#define EX (gPlazaExhibition)
// A match on the court is a link battle over the host's cable (host_cable.h): two games, each with one
// of the players, or one game with an agent at the other end (host_agent.c).
#define LINKED (!EX.field.on)
#define AGENT (LINKED && EX.mode != PLAZA_MODE_DUEL)

void PlazaExhibitionSetCaps(u32 caps)
{
    sCaps = caps;
}

static u32 ReadU32(const u8 *b)
{
    return b[0] | (b[1] << 8) | (b[2] << 16) | ((u32)b[3] << 24);
}

static void WriteU32(u8 *b, u32 value)
{
    b[0] = value;
    b[1] = value >> 8;
    b[2] = value >> 16;
    b[3] = value >> 24;
}

// FNV-1a over the pre-match state: the party through the battle options.
u32 PlazaExhibitionChecksum(void)
{
    const u8 *bytes = (const u8 *)EX.party;
    u32 hash = 0x811C9DC5;
    for (u32 i = 0; i < offsetof(struct PlazaExhibition, checksum) - offsetof(struct PlazaExhibition, party); i++)
        hash = (hash ^ bytes[i]) * 0x01000193;
    return hash;
}

// The party holds the six rentals of the checked-in build, as PlazaRecover sees them.
static bool32 RentalParty(void)
{
    if (!PLAZA.active || COUNT != PARTY_SIZE)
        return FALSE;
    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        const struct Rental *r = &PLAZA.current.mons[i];
        if (r->set >= ARRAY_COUNT(gPlazaSets) || !PARTY[i].box.hasSpecies
         || PARTY[i].box.personality != RentalPersonality(r) || PARTY[i].level != PLAZA_LEVEL)
            return FALSE;
    }
    return TRUE;
}

// A match begins, changes and ends only checked in on the court, out of battle, with a safe box.
static bool32 Ready(void)
{
    return gSaveBlock1Ptr && gSaveBlock3Ptr && gPokemonStoragePtr && PLAZA.active && SafeBox()
        && OnCourt() && !gMain.inBattle;
}

// Put the six pre-match rentals back and end the match. A damaged snapshot
// rebuilds the checked-in build instead; if even that is unusable the party is
// left for PlazaRecover, which returns the originals from the box.
static void Restore(void)
{
    if (EX.partyCount == PARTY_SIZE && EX.checksum == PlazaExhibitionChecksum())
    {
        memcpy(PARTY, EX.party, sizeof(EX.party));
        COUNT = EX.partyCount;
        gSaveBlock1Ptr->bag = EX.bag;
        gSaveBlock1Ptr->money = EX.money;
        gSaveBlock2Ptr->optionsBattleStyle = EX.battleStyle;
        gSaveBlock2Ptr->optionsBattleSceneOff = EX.battleSceneOff;
    }
    else
    {
        bool32 valid = TRUE;
        for (u32 i = 0; i < PARTY_SIZE; i++)
            if (!PlazaValid(&PLAZA.current.mons[i]))
                valid = FALSE;
        if (valid)
        {
            for (u32 i = 0; i < PARTY_SIZE; i++)
                PlazaCreate(&PARTY[i], &PLAZA.current.mons[i]);
            COUNT = PARTY_SIZE;
        }
    }
    ZeroEnemyPartyMons();
    HostCable_Unplug();
    memset(&EX, 0, sizeof(EX));
}

bool32 PlazaCourtReady(void)
{
    return EX.state != PLAZA_EXHIBITION_ACTIVE && Ready();
}

u32 PlazaExhibitionMatch(const u8 *p, u8 *reply, u16 *replyLen)
{
    struct PlazaWireTeam wire;
    struct RentalTeam team;
    u32 matchId = ReadU32(p), local = p[5];

    memcpy(wire.bytes, &p[PLAZA_MATCH_TEAM], sizeof(wire.bytes));
    if (!matchId || (p[4] != PLAZA_MODE_DUEL && p[4] != PLAZA_MODE_AGENT && p[4] != PLAZA_MODE_AGENTS) || local >= (p[4] == PLAZA_MODE_DUEL ? PLAZA_SIDES : 1) || p[6] >= gTrainerLookTable.count || p[7] > PLAZA_SPOT_COUNT
     || !PlazaUnpackTeam(&team, &wire))
        return HOST_INVALID;
    for (u32 i = 0; i < PARTY_SIZE; i++)
        if (!PlazaValid(&team.mons[i]))
            return HOST_INVALID;
    if (!PlazaCourtReady() || !RentalParty())
        return HOST_BAD_STATE;

    memset(&EX, 0, sizeof(EX));
    memcpy(EX.party, PARTY, sizeof(EX.party));
    EX.partyCount = COUNT;
    EX.bag = gSaveBlock1Ptr->bag;
    EX.money = gSaveBlock1Ptr->money;
    EX.battleStyle = gSaveBlock2Ptr->optionsBattleStyle;
    EX.battleSceneOff = gSaveBlock2Ptr->optionsBattleSceneOff;
    EX.spot = p[7];
    EX.checksum = PlazaExhibitionChecksum();
    EX.matchId = matchId;
    EX.mode = p[4];
    EX.localSide = local;
    EX.look = p[6];
    memcpy(EX.rival, team.name, sizeof(EX.rival));
    EX.state = PLAZA_EXHIBITION_ACTIVE;
    EX.battle.phase = PLAZA_BATTLE_PENDING;
    HostShow_Begin();
    HostCable_Plug(local);
    if (AGENT)
        HostAgent_Plug(EX.rival);
    ZeroEnemyPartyMons();
    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        PlazaCreate(&PARTY[i], &PLAZA.current.mons[i]);
        PlazaCreate(&gParties[B_TRAINER_OPPONENT_A][i], &team.mons[i]);
    }
    gPartiesCount[B_TRAINER_OPPONENT_A] = PARTY_SIZE;

    WriteU32(reply, matchId);
    reply[4] = EX.mode;
    reply[5] = local;
    *replyLen = 8;
    return HOST_OK;
}

u32 PlazaExhibitionFinish(const u8 *p, u8 *reply, u16 *replyLen)
{
    u32 matchId = ReadU32(p);
    u32 outcome = p[4];

    if (outcome == PLAZA_OUTCOME_NONE || outcome >= PLAZA_OUTCOME_COUNT || p[5] || p[6] || p[7])
        return HOST_INVALID;
    if (EX.state == PLAZA_EXHIBITION_ACTIVE && EX.field.on)
    {
        // A field match is over once its outcome is recorded: the party is already back.
        if (gMain.inBattle || EX.battle.phase != PLAZA_BATTLE_DONE)
            return HOST_BAD_STATE;
        if (matchId != EX.matchId)
            return HOST_STALE;
        if (outcome != EX.battle.outcome)
            return HOST_INVALID;
        memset(&EX, 0, sizeof(EX));
        WriteU32(reply, matchId);
        reply[4] = outcome;
        reply[5] = COUNT;
        reply[6] = BOX.count;
        *replyLen = 8;
        return HOST_OK;
    }
    if (EX.state != PLAZA_EXHIBITION_ACTIVE || !Ready())
        return HOST_BAD_STATE;
    // Only a recorded outcome can be finished; an unplayed match ends through ABORT.
    if (EX.battle.phase != PLAZA_BATTLE_DONE)
        return HOST_BAD_STATE;
    if (matchId != EX.matchId)
        return HOST_STALE;
    if (outcome != EX.battle.outcome)
        return HOST_INVALID;
    Restore();
    WriteU32(reply, matchId);
    reply[4] = outcome;
    reply[5] = COUNT;
    reply[6] = BOX.count;
    *replyLen = 8;
    return HOST_OK;
}

// Safe to repeat.
u32 PlazaExhibitionAbort(const u8 *p, u8 *reply, u16 *replyLen)
{
    u32 matchId = ReadU32(p);
    u32 reason = p[4], aborted = 0;

    if (reason == PLAZA_ABORT_NONE || reason >= PLAZA_ABORT_COUNT || p[5] || p[6] || p[7])
        return HOST_INVALID;
    if (gMain.inBattle || EX.battle.phase == PLAZA_BATTLE_RUNNING || !gSaveBlock1Ptr || !gSaveBlock3Ptr || !gPokemonStoragePtr)
        return HOST_BAD_STATE;
    if (EX.state == PLAZA_EXHIBITION_ACTIVE && matchId && matchId != EX.matchId)
        return HOST_STALE;
    if (EX.state == PLAZA_EXHIBITION_ACTIVE)
    {
        aborted = EX.matchId;
        if (!EX.field.on) // a field match never holds the party outside its battle
            Restore();
    }
    memset(&EX, 0, sizeof(EX));
    WriteU32(reply, aborted);
    reply[4] = aborted != 0;
    reply[5] = COUNT;
    reply[6] = BOX.count;
    reply[7] = reason;
    *replyLen = 8;
    return HOST_OK;
}

u32 PlazaExhibitionGone(const u8 *p, u8 *reply, u16 *replyLen)
{
    u32 matchId = ReadU32(p);

    if (EX.state != PLAZA_EXHIBITION_ACTIVE || EX.mode != PLAZA_MODE_DUEL || !LINKED)
        return HOST_BAD_STATE;
    if (matchId != EX.matchId)
        return HOST_STALE;
    EX.battle.gone = TRUE;
    WriteU32(reply, matchId);
    *replyLen = PLAZA_GONE_SIZE;
    return HOST_OK;
}

bool32 PlazaExhibitionActive(void)
{
    return EX.state == PLAZA_EXHIBITION_ACTIVE;
}

bool32 PlazaExhibitionHold(bool32 onCourt)
{
    if (EX.field.on)
        return FALSE; // not a court match: nothing to hold or put back
    if (EX.state != PLAZA_EXHIBITION_ACTIVE)
        return FALSE;
    if (gMain.inBattle || onCourt || EX.battle.phase == PLAZA_BATTLE_RUNNING)
        return TRUE;
    Restore();
    return FALSE;
}

const struct Pokemon *PlazaExhibitionSavedParty(u8 *count)
{
    if (EX.state != PLAZA_EXHIBITION_ACTIVE || EX.field.on || EX.checksum != PlazaExhibitionChecksum())
        return NULL;
    *count = EX.partyCount;
    return EX.party;
}
