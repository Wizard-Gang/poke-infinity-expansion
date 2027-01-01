#ifndef GUARD_PLAZA_EXHIBITION_H
#define GUARD_PLAZA_EXHIBITION_H

#include "main.h"
#include "plaza_transport.h"

// Native exhibition lifecycle. A match runs inside a Plaza check-in: the six
// rentals are in the party and the originals are in the Check-in Box. MATCH names
// the rival and its six rentals; it saves the pre-match party, bag, money and
// battle options and builds both full teams with PlazaCreate. The game does the
// rest on its own screens: the ban and the team preview (Bring X Pick Y,
// bxpy.h), then a link battle: with the other player's game, or with an agent the trainer AI plays.
// FINISH and ABORT put the six pre-match rentals back; only checkout or
// recovery off the court returns the adventure party. The match lives in EWRAM
// alone, never in the save or the Check-in Box: a reset ends it, and a save
// written during it stores the pre-match party. Only host and test builds link
// this (src/plaza_match.h, included by src/plaza.c).

// MATCH command, little-endian, len PLAZA_MATCH_START_SIZE: u32 matchId (nonzero),
// u8 mode (DUEL, AGENT or AGENTS), u8 localSide (side 0 is the link master, so it is 0 against an agent), u8 look, u8 spot, then the rival's v1 team
// record (plaza_transport.h), whose name is the rival's. look is the rival's index in
// the catalog's looks, as in FIELD_START; 0 is Brendan. spot is 0, or 1 + the index in
// PLAZA_SPOTS where the others see this battle: the player stands there when it is over.
#define PLAZA_MATCH_TEAM 8
#define PLAZA_MATCH_START_SIZE (PLAZA_MATCH_TEAM + PLAZA_WIRE_TEAM_SIZE)

// FINISH: u32 matchId, u8 outcome, u8 pad[3].
// ABORT: u32 matchId (0 for whichever is active), u8 reason, u8 pad[3].
#define PLAZA_MATCH_SIZE 8

// GONE: u32 matchId, in a duel only. The other player is not coming back: whoever is left wins, in
// the preview, on the court or in the battle, unless the battle was decided already. Safe to repeat.
#define PLAZA_GONE_SIZE 4

#define PLAZA_SIDES 2

enum PlazaMode
{
    PLAZA_MODE_NONE,
    PLAZA_MODE_DUEL,  // two players, one per side; on the court each in their own game, by link battle
    PLAZA_MODE_COOP,  // players share a side; E05 assigns the controllers
    PLAZA_MODE_AGENT, // on the court against an agent, whose end of the link this game holds (host_agent.c)
    PLAZA_MODE_AGENTS, // the same, and this game's own player is an agent too
    PLAZA_MODE_COUNT,
};

enum PlazaOutcome
{
    PLAZA_OUTCOME_NONE,
    PLAZA_OUTCOME_SIDE0,
    PLAZA_OUTCOME_SIDE1,
    PLAZA_OUTCOME_DRAW,
    PLAZA_OUTCOME_COUNT,
};

enum PlazaAbortReason
{
    PLAZA_ABORT_NONE,
    PLAZA_ABORT_CANCEL,
    PLAZA_ABORT_DISCONNECT,
    PLAZA_ABORT_TIMEOUT,
    PLAZA_ABORT_COUNT,
};

enum PlazaExhibitionState
{
    PLAZA_EXHIBITION_NONE,
    PLAZA_EXHIBITION_ACTIVE = 2,
};

// E05 battle decisions of field matches (HOST_CAP_BATTLE, bit 4). Seats are absolute sides.
#define PLAZA_LEGAL_MAX 16
#define PLAZA_LEGAL_SIZE 12  // LEGAL: matchId u32, requestId u32, seat u8, pad u8[3]
// Each reply entry is type, arg, target (0) and, with HOST_CAP_SCORES in singles, how good the
// choice looks from what that seat can see: 1 to 255, higher is better. Otherwise 0.
#define PLAZA_ACTION_SIZE 16 // ACTION: matchId u32, requestId u32, seat, type, arg, target, pad u8[4]

enum PlazaPromptKind
{
    PLAZA_PROMPT_NONE,
    PLAZA_PROMPT_ACTION,
    PLAZA_PROMPT_REPLACE,
};

#define PLAZA_PROMPT_MEGA    (1 << 0)
#define PLAZA_PROMPT_Z       (1 << 1)
#define PLAZA_PROMPT_TRAPPED (1 << 2)

enum PlazaChoice
{
    PLAZA_CHOICE_NONE,
    PLAZA_CHOICE_MOVE,
    PLAZA_CHOICE_MEGA,
    PLAZA_CHOICE_Z,
    PLAZA_CHOICE_SWITCH,
    PLAZA_CHOICE_STRUGGLE,
    PLAZA_CHOICE_FORFEIT, // never listed
    PLAZA_CHOICE_COUNT,
};

enum PlazaEndReason
{
    PLAZA_END_NONE,
    PLAZA_END_KNOCKOUT,
    PLAZA_END_FORFEIT,
    PLAZA_END_TIME, // the game clock; most left, then most HP, wins
};

enum PlazaBattlePhase
{
    PLAZA_BATTLE_NONE,
    PLAZA_BATTLE_PENDING, // accepted; the field starts it when the player is free
    PLAZA_BATTLE_RUNNING, // from the ban screen or the start transition until the battle returns
    PLAZA_BATTLE_DONE,    // the outcome is recorded
};

struct PlazaPrompt
{
    u32 requestId;           // 0 while no prompt is open
    u8 kind, count, flags, active;
    u16 turn;                // battleTurnCounter + 1 when the prompt opened
    u8 waiting;              // the engine asked this seat and no ID is assigned yet
    u8 pending;              // the controller request held for the host (CONTROLLER_CHOOSE*)
    u8 answered;             // an ACTION was accepted and the controller has not answered yet
    u8 followUp;             // the next engine request answered from the same ACTION
    u8 battler, choice, arg, pad;
    u8 legal[PLAZA_LEGAL_MAX][2];
};

struct PlazaBattle
{
    u8 phase, outcome, remaining[PLAZA_SIDES];
    u8 endReason, forfeit; // forfeit: seat + 1 once accepted
    u8 decided;            // a duel's enum PlazaOutcome as soon as the link master knows it
    u8 gone;               // a duel's rival is not coming back
    u16 turns, reserved;
    u32 lastRequestId;
    u32 lastAccepted[PLAZA_SIDES];
    struct PlazaPrompt prompts[PLAZA_SIDES];
};

// E05 field matches (FIELD_LEAD 0x0024, FIELD_START 0x0025). No check-in: each
// seat's lead is its trainer's first healthy non-egg, as a 28-byte record.
#define PLAZA_LEAD_SIZE 28 // personality u32, IVs u32, species u16, moves u16[4], level, ability slot, friendship, EVs[6], nature
#define PLAZA_FIELD_LEAD_REPLY 32
#define PLAZA_FIELD_NAME 8 // game charset, EOS-padded
#define PLAZA_FIELD_START_SIZE (8 + PLAZA_LEAD_SIZE + PLAZA_FIELD_NAME) // matchId, mode, localSide, look, pad, lead, name
#define PLAZA_FIELD_START_REPLY 16
#define PLAZA_CPU_PAIRS 6

struct PlazaField
{
    u8 on, seatsAlive, cpuPair, localSlot;
    u8 look, pad[3];
    u8 name[PLAZA_FIELD_NAME];
    u8 leads[PLAZA_SIDES][PLAZA_LEAD_SIZE]; // by seat
};

struct PlazaExhibition
{
    u8 state, mode, localSide, look; // look: the Plaza rival's; 0 elsewhere
    u32 matchId;
    struct PlazaBattle battle;
    u8 rival[PLAZA_NAME];
    // The pre-match state, checked by `checksum` before it is put back.
    struct Pokemon party[PARTY_SIZE];
    struct Bag bag;
    u32 money;
    u8 partyCount, battleStyle, battleSceneOff, spot;
    u32 checksum;
    struct PlazaField field; // field matches only; zero for Plaza
};

#if PLAZA_EXPORTS
extern struct PlazaExhibition gPlazaExhibition;

// Command handlers for host_interface.c: each returns an enum HostStatus and
// changes nothing unless it returns HOST_OK.
u32 PlazaExhibitionMatch(const u8 *payload, u8 *reply, u16 *replyLen);
u32 PlazaExhibitionFinish(const u8 *payload, u8 *reply, u16 *replyLen);
u32 PlazaExhibitionAbort(const u8 *payload, u8 *reply, u16 *replyLen);
u32 PlazaExhibitionGone(const u8 *payload, u8 *reply, u16 *replyLen);
u32 PlazaExhibitionChecksum(void);

// Engine hooks. PlazaExhibitionHold keeps a match's temporary party on the
// court (TRUE) or ends the match and puts the six rentals back (FALSE).
bool32 PlazaExhibitionActive(void);
bool32 PlazaExhibitionHold(bool32 onCourt);
const struct Pokemon *PlazaExhibitionSavedParty(u8 *count);

// E05. The host caps negotiated for the command being handled (host_interface.c sets them).
void PlazaExhibitionSetCaps(u32 caps);
u32 PlazaExhibitionLegal(const u8 *payload, u8 *reply, u16 *replyLen);
u32 PlazaExhibitionAction(const u8 *payload, u8 *reply, u16 *replyLen);
u32 PlazaFieldLead(const u8 *payload, u8 *reply, u16 *replyLen);
u32 PlazaFieldStart(const u8 *payload, u8 *reply, u16 *replyLen);
// The CPU pair a co-op match faces (matchId mod PLAZA_CPU_PAIRS), for tests.
#if TESTING
void PlazaFieldCpuPair(u32 index, u16 *species, const u16 **moves);
#endif
// E08, for the host's view: the state checks of FIELD_START and MATCH, by themselves.
bool32 PlazaFieldMatchReady(void);
bool32 PlazaCourtReady(void);
bool32 PlazaFieldBattle(void); // TRUE inside a field match's battle

// The one battle start path, for the field and for automated scenarios: set the
// battle up (the caller then runs CB2_InitBattle) and return through `after` once
// the outcome is recorded.
bool32 PlazaExhibitionBattlePending(void);
void PlazaExhibitionPrepareBattle(MainCallback after);
void BattleSetup_StartPlazaExhibition(void); // battle_setup.c: the way out of the field
void PlazaMatchPreview(void); // the ban and the team preview, then BattleSetup_WaitForPlazaRival
void BattleSetup_WaitForPlazaRival(const u8 *rival); // a duel: back to the court until the other game is there too
bool32 PlazaRivalGone(void); // GONE has come, and the match is not over yet
const u8 *PlazaRivalLeft(void); // ends that match; what to tell the player who is left
void BattleSetup_PlazaRivalLeft(const u8 *text); // back to the court with those words
// TRUE only inside an exhibition battle: every engine override checks this.
bool32 PlazaBattleActive(void);
// BattleMainCB1 calls this before the engine each frame: request IDs, forfeits, clocks.
// TRUE when the battle stands still, because its way out has begun.
bool32 PlazaBattleFrame(void);
// Controllers hand the three choice requests of a host seat to the exhibition.
bool32 PlazaBattleTakeCommand(u32 battler);
// battle_main.c: jump straight to the end-of-battle handler for gBattleOutcome.
void PlazaBattleEndNow(void);
#endif

#endif // GUARD_PLAZA_EXHIBITION_H
