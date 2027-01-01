// Native battle decisions, E05 (include/plaza_exhibition.h). src/plaza.c includes
// this after plaza_match.h in host and test builds only, so the standalone
// cartridge links none of it. Seats are absolute sides; a seat's battler is the
// player battler when the seat is localSide.
#include "battle.h"
#include "battle_controllers.h"
#include "battle_gimmick.h"
#include "battle_scripts.h"
#include "battle_interface.h"
#include "battle_gfx_sfx_util.h"
#include "battle_main.h"
#include "battle_setup.h"
#include "battle_util.h"
#include "battle_z_move.h"
#include "bxpy.h"
#include "party_menu.h"
#include "data.h"
#include "constants/battle_ai.h"
#include "constants/party_menu.h"
#include "constants/hold_effects.h"
#include "constants/trainers.h"

#define BATTLE (EX.battle)
#define PLAZA_TRAINER_ID 1 // any ordinary ID: PlazaBattleTrainer answers for it while the battle runs

static EWRAM_DATA MainCallback sBattleAfter = NULL;
static EWRAM_DATA struct Trainer sBattleTrainer = {0};

bool32 PlazaBattleActive(void);
#include "plaza_field.h"

bool32 PlazaBattleActive(void)
{
    return EX.state == PLAZA_EXHIBITION_ACTIVE && BATTLE.phase == PLAZA_BATTLE_RUNNING;
}

bool32 PlazaBattleLinked(void)
{
    return PlazaBattleActive() && LINKED;
}

bool32 PlazaAgentChooses(u32 battler)
{
    return PlazaBattleActive() && AGENT && (battler == B_BATTLER_1 || (battler == B_BATTLER_0 && EX.mode == PLAZA_MODE_AGENTS));
}

u32 PlazaRivalPic(void)
{
    return PlazaPic(EX.look);
}

bool32 PlazaExhibitionBattlePending(void)
{
    return EX.state == PLAZA_EXHIBITION_ACTIVE && BATTLE.phase == PLAZA_BATTLE_PENDING;
}

const struct Trainer *PlazaBattleTrainer(u16 trainerId)
{
    if (!PlazaBattleActive() || trainerId != PLAZA_TRAINER_ID)
        return NULL;
    return &sBattleTrainer;
}

// Co-op seats are the two player positions; the CPU side has no seat (PLAZA_SIDES).
static u32 SeatOf(u32 battler)
{
    if (FIELD_COOP)
        return !IsOnPlayerSide(battler) ? PLAZA_SIDES : GetBattlerPosition(battler) == B_POSITION_PLAYER_LEFT ? 0 : 1;
    return IsOnPlayerSide(battler) ? EX.localSide : EX.localSide ^ 1;
}

// Only a field match asks the host for choices. A Plaza match runs on the game's own
// menus and its trainer AI.
static bool32 SeatPrompts(u32 seat)
{
    return FIELD.on && (EX.mode == PLAZA_MODE_DUEL || seat < PLAZA_SIDES);
}

static void AddLegal(struct PlazaPrompt *p, u32 type, u32 arg)
{
    if (p->count < PLAZA_LEGAL_MAX)
    {
        p->legal[p->count][0] = type;
        p->legal[p->count][1] = arg;
        p->count++;
    }
}

// The engine's own switch rule from HandleTurnActionSelectionState (B_ACTION_SWITCH).
static void Enumerate(struct PlazaPrompt *p)
{
    u32 battler = p->battler;
    u32 unusable = CheckMoveLimitations(battler, 0, MOVE_LIMITATIONS_ALL) & ((1 << MAX_MON_MOVES) - 1);

    p->count = p->flags = 0;
    p->active = gBattlerPartyIndexes[battler];
    p->turn = gBattleResults.battleTurnCounter + 1;
    for (u32 slot = 0; slot < MAX_MON_MOVES; slot++)
        if (!(unusable & (1 << slot)))
            AddLegal(p, PLAZA_CHOICE_MOVE, slot);
    if (p->count == 0)
        AddLegal(p, PLAZA_CHOICE_STRUGGLE, 0);
}

// Answer the engine's request from the accepted ACTION, as the controller's own UI would.
static void Answer(u32 battler, struct PlazaPrompt *p, u32 command)
{
    switch (command)
    {
    case CONTROLLER_CHOOSEACTION:
        if (p->choice == PLAZA_CHOICE_SWITCH)
        {
            BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_SWITCH, 0);
            p->followUp = CONTROLLER_CHOOSEPOKEMON;
        }
        else
        {
            // Struggle is B_ACTION_USE_MOVE with no usable move: the engine asks no move.
            BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_USE_MOVE, 0);
            p->followUp = p->choice == PLAZA_CHOICE_STRUGGLE ? 0 : CONTROLLER_CHOOSEMOVE;
        }
        break;
    case CONTROLLER_CHOOSEMOVE:
        if (p->choice == PLAZA_CHOICE_SWITCH || p->choice == PLAZA_CHOICE_STRUGGLE)
        {
            // A move request opened on its own: back out to the action menu, as B does.
            BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_EXEC_SCRIPT, 0xFFFF);
            p->followUp = CONTROLLER_CHOOSEACTION;
        }
        else
        {
            enum Move move = gBattleMons[battler].moves[p->arg];
            u32 target = GetDefaultSelectionTarget(battler, GetBattlerMoveSelectionTargetType(battler, move));
            u32 gimmick = p->choice == PLAZA_CHOICE_MEGA || p->choice == PLAZA_CHOICE_Z ? RET_GIMMICK : 0;
            BtlController_EmitTwoReturnValues(battler, B_COMM_TO_ENGINE, B_ACTION_EXEC_SCRIPT, p->arg | gimmick | (target << 8));
        }
        break;
    case CONTROLLER_CHOOSEPOKEMON:
        if (IsOnPlayerSide(battler))
        {
            BtlController_EmitChosenMonReturnValue(battler, B_COMM_TO_ENGINE, p->arg, gBattleStruct->battlerPartyOrders[battler]);
        }
        else
        {
            gBattleStruct->monToSwitchIntoId[battler] = p->arg;
            BtlController_EmitChosenMonReturnValue(battler, B_COMM_TO_ENGINE, p->arg, NULL);
        }
        break;
    }
    BtlController_Complete(battler);
}

// Called by Player/OpponentBufferRunCommand every frame its battler has a request.
bool32 PlazaBattleTakeCommand(u32 battler)
{
    u32 command, seat;
    struct PlazaPrompt *p;

    if (!PlazaBattleActive() || !IsBattleControllerActiveOnLocal(battler))
        return FALSE;
    command = gBattleResources->bufferA[battler][0];
    if (command != CONTROLLER_CHOOSEACTION && command != CONTROLLER_CHOOSEMOVE && command != CONTROLLER_CHOOSEPOKEMON)
        return FALSE;
    if (LINKED)
    {
        if (battler != B_BATTLER_0 || !PlazaAgentChooses(battler))
            return FALSE;
        OpponentHandleChoice(battler); // this game's own player is an agent
        return TRUE;
    }
    seat = SeatOf(battler);
    if (!SeatPrompts(seat))
        return FALSE;
    p = &BATTLE.prompts[seat];
    if (BATTLE.forfeit)
        return TRUE; // a seat forfeited: no request is answered again
    if (!p->pending)
    {
        if (p->followUp == command)
        {
            p->followUp = 0;
            Answer(battler, p, command);
            return TRUE;
        }
        p->followUp = 0;
        p->pending = command;
        p->battler = battler;
        p->kind = command == CONTROLLER_CHOOSEPOKEMON ? PLAZA_PROMPT_REPLACE : PLAZA_PROMPT_ACTION;
        p->waiting = TRUE; // the ID comes next frame, in seat order
        return TRUE;
    }
    if (p->answered)
    {
        p->answered = FALSE;
        p->pending = 0;
        Answer(battler, p, command);
    }
    return TRUE;
}

static void ClosePrompt(struct PlazaPrompt *p)
{
    p->requestId = 0;
    p->waiting = p->answered = p->followUp = 0;
}

static u32 Remaining(u32 trainer)
{
    u32 n = 0;
    for (u32 i = 0; i < PLAZA_PICKS; i++)
        if (IsMonValidAndAliveForBattle(&gParties[trainer][i]))
            n++;
    return n;
}

// Counted when the outcome is decided: the battle's exit zeroes the opponent's
// party (ZeroEnemyPartyMons) before CB2_PlazaBattleEnd runs.
// Co-op counts by side: the players, then the CPU.
static void CountRemaining(void)
{
    u32 players = FIELD_COOP ? 0 : EX.localSide;
    BATTLE.remaining[players] = Remaining(B_TRAINER_PLAYER);
    BATTLE.remaining[players ^ 1] = Remaining(B_TRAINER_OPPONENT_A);
    if (FIELD.on)
        FieldAlive();
}

#include "plaza_clock.h"

// gBattleOutcome as a side. In a link battle it also carries a flag for a run.
static u32 OutcomeSide(u32 outcome)
{
    u32 local = FIELD_COOP ? 0 : EX.localSide;

    switch (outcome & ~B_OUTCOME_LINK_BATTLE_RAN)
    {
    case B_OUTCOME_WON:
        return PLAZA_OUTCOME_SIDE0 + local;
    case B_OUTCOME_LOST:
        return PLAZA_OUTCOME_SIDE0 + (local ^ 1);
    default:
        return PLAZA_OUTCOME_DRAW;
    }
}

bool32 PlazaRivalGone(void)
{
    return PlazaBattleLinked() && BATTLE.gone;
}

// Only the link master's battle knows how it ended. The other game gets it with the rest of the
// battle's state (host_link_state.c), ahead of the words.
static void DecideLinked(void)
{
    if (gBattleOutcome == 0 || BATTLE.decided)
        return;
    if (gBattleOutcome & B_OUTCOME_LINK_BATTLE_RAN)
    {
        u32 side = OutcomeSide(gBattleOutcome);
        BATTLE.endReason = PLAZA_END_FORFEIT;
        BATTLE.forfeit = side == PLAZA_OUTCOME_DRAW ? 0 : 1 + (side == PLAZA_OUTCOME_SIDE0);
    }
    else if (BATTLE.endReason == PLAZA_END_NONE)
    {
        BATTLE.endReason = PLAZA_END_KNOCKOUT;
    }
    BATTLE.decided = OutcomeSide(gBattleOutcome);
}

// The rest of the battle needs the other game, so it stops here, the way a recorded battle does
// when the player presses B.
static void LeaveLinked(void)
{
    CountRemaining(); // leaving clears the rival's party
    ResetPaletteFadeControl();
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
    SetMainCallback2(CB2_QuitRecordedBattle);
}

// CB2_HandleStartBattle waits for blocks from the other game before BattleMainCB1 runs.
bool32 PlazaRivalGoneAtStart(void)
{
    if (!PlazaRivalGone())
        return FALSE;
    gPreBattleCallback1 = gMain.callback1;
    LeaveLinked();
    return TRUE;
}

static EWRAM_DATA u8 sEndText[96] = {0};

// How a battle ended, then what PlazaBattleRecord makes of the streak.
static const u8 *EndText(bool32 won, u32 streak, const u8 *text)
{
    u8 *end = StringCopy(sEndText, text);

    if (won)
        end = StringCopy(end, COMPOUND_STRING("\pWin streak: "));
    else if (streak != 0)
        end = StringCopy(end, COMPOUND_STRING("\pYour win streak ends at "));
    else
        return sEndText;
    end = ConvertIntToDecimalStringN(end, min(streak + won, MAX_STREAK), STR_CONV_MODE_LEFT_ALIGN, 4);
    StringCopy(end, won ? COMPOUND_STRING("!") : COMPOUND_STRING("."));
    return sEndText;
}

static void PlazaBattleRecord(void);

const u8 *PlazaRivalLeft(void)
{
    u32 local = PLAZA_OUTCOME_SIDE0 + EX.localSide;
    u32 streak = gSaveBlock3Ptr->plazaStreak;

    HostCable_Unplug();
    if (!BATTLE.decided)
    {
        BATTLE.decided = local;
        BATTLE.endReason = PLAZA_END_FORFEIT;
        BATTLE.forfeit = (EX.localSide ^ 1) + 1;
    }
    StringCopy(gStringVar1, EX.rival);
    PlazaBattleRecord();
    return EndText(BATTLE.outcome == local, streak, BATTLE.outcome == local ? COMPOUND_STRING("{STR_VAR_1} left the match.\nYou win!")
        : BATTLE.outcome == PLAZA_OUTCOME_DRAW ? COMPOUND_STRING("{STR_VAR_1} left the match.\nIt was a draw.")
        : COMPOUND_STRING("{STR_VAR_1} left the match.\nYou had already lost it."));
}

bool32 PlazaBattleFrame(void)
{
    if (!PlazaBattleActive())
        return FALSE;
    HostShow_Frame();
    if (LINKED)
    {
        DecideLinked();
        if (BATTLE.gone)
        {
            if (gMain.callback2 == BattleMainCB2)
                LeaveLinked();
            if (gMain.callback2 == CB2_QuitRecordedBattle)
                return TRUE;
            ClockLeaveScreen(); // the party or another screen of this player's own
        }
        else if (!BATTLE.decided)
        {
            ClockFrame();
        }
        else
        {
            ClockHide();
            CountRemaining();
        }
        return FALSE;
    }
    if (BATTLE.forfeit && BATTLE.endReason == PLAZA_END_NONE)
    {
        u32 loser = BATTLE.forfeit - 1;
        for (u32 seat = 0; seat < PLAZA_SIDES; seat++)
        {
            struct PlazaPrompt *p = &BATTLE.prompts[seat];
            if (p->pending)
                BtlController_Complete(p->battler);
            ClosePrompt(p);
            p->pending = 0;
        }
        BATTLE.endReason = PLAZA_END_FORFEIT;
        // A co-op forfeit by either ally loses for the whole player side.
        gBattleOutcome = FIELD_COOP || loser == EX.localSide ? B_OUTCOME_LOST : B_OUTCOME_WON;
        CountRemaining();
        PlazaBattleEndNow();
        return FALSE;
    }
    if (gBattleOutcome != 0 && BATTLE.endReason == PLAZA_END_NONE)
    {
        BATTLE.endReason = PLAZA_END_KNOCKOUT; // not shown until CB2_PlazaBattleEnd sets the outcome
        CountRemaining();
    }
    else if (BATTLE.endReason == PLAZA_END_NONE)
    {
        FieldAlive();
    }
    for (u32 seat = 0; seat < PLAZA_SIDES; seat++)
    {
        struct PlazaPrompt *p = &BATTLE.prompts[seat];
        if (p->waiting)
        {
            p->waiting = FALSE;
            Enumerate(p);
            p->requestId = ++BATTLE.lastRequestId;
        }
    }
    return FALSE;
}

// The last words of a link battle, which each game says for its own player. A knockout keeps the game's.
const u8 *PlazaBattleEndText(u32 outcome, const u8 *text)
{
    if (!PlazaBattleLinked())
        return text;
    if (BATTLE.endReason == PLAZA_END_FORFEIT)
        text = outcome == B_OUTCOME_WON ? COMPOUND_STRING("{B_LINK_OPPONENT1_NAME} gave up.\nYou win!")
            : outcome == B_OUTCOME_LOST ? COMPOUND_STRING("You gave up.\n{B_LINK_OPPONENT1_NAME} wins!")
            : COMPOUND_STRING("You both gave up.\nIt's a draw!");
    else if (BATTLE.endReason == PLAZA_END_TIME)
        text = outcome == B_OUTCOME_WON ? COMPOUND_STRING("Time is up, and you are ahead.\nYou win!")
            : outcome == B_OUTCOME_LOST ? COMPOUND_STRING("Time is up, and {B_LINK_OPPONENT1_NAME} is ahead.\n{B_LINK_OPPONENT1_NAME} wins!")
            : COMPOUND_STRING("Time is up, and you are even.\nIt's a draw!");
    return EndText(outcome == B_OUTCOME_WON, gSaveBlock3Ptr->plazaStreak, text);
}

// As in the Frontier, anything but a win ends the streak.
static void CountStreak(void)
{
    u16 *streak = &gSaveBlock3Ptr->plazaStreak, *best = &gSaveBlock3Ptr->plazaBest;

    if (BATTLE.outcome == (EX.localSide == 0 ? PLAZA_OUTCOME_SIDE0 : PLAZA_OUTCOME_SIDE1))
        *streak = min(*streak + 1, MAX_STREAK);
    else
        *streak = 0;
    *best = max(*best, *streak);
}

static void PlazaBattleRecord(void)
{
    if (BATTLE.decided)
    {
        BATTLE.outcome = BATTLE.decided;
    }
    else if (BATTLE.endReason == PLAZA_END_FORFEIT)
    {
        // The other side wins whatever happened on the field.
        BATTLE.outcome = !FIELD_COOP && BATTLE.forfeit - 1 == 1 ? PLAZA_OUTCOME_SIDE0 : PLAZA_OUTCOME_SIDE1;
    }
    else
    {
        if (BATTLE.endReason == PLAZA_END_NONE)
        {
            BATTLE.endReason = PLAZA_END_KNOCKOUT;
            CountRemaining();
        }
        BATTLE.outcome = OutcomeSide(gBattleOutcome);
    }
    BATTLE.turns = gBattleResults.battleTurnCounter + 1;
    for (u32 seat = 0; seat < PLAZA_SIDES; seat++)
    {
        ClosePrompt(&BATTLE.prompts[seat]);
        BATTLE.prompts[seat].pending = 0;
    }
    BATTLE.phase = PLAZA_BATTLE_DONE;
    if (FIELD.on)
        FieldRestore();
    else
        CountStreak();
}

static void CB2_PlazaBattleEnd(void)
{
    if (PlazaRivalGone())
    {
        BattleSetup_PlazaRivalLeft(PlazaRivalLeft());
        return;
    }
    PlazaBattleRecord();
    SetMainCallback2(sBattleAfter);
}

void PlazaExhibitionPrepareBattle(MainCallback after)
{
    memset(&sBattleTrainer, 0, sizeof(sBattleTrainer));
    if (FIELD.on)
        FieldPrepare(&sBattleTrainer);

    memset(&gTrainerBattleParameter, 0, sizeof(gTrainerBattleParameter));
    TRAINER_BATTLE_PARAM.opponentA = LINKED ? TRAINER_LINK_OPPONENT : PLAZA_TRAINER_ID;
    gPartnerTrainerId = TRAINER_NONE;
    gBattleTypeFlags = BATTLE_TYPE_TRAINER | (FIELD_COOP ? BATTLE_TYPE_DOUBLE : 0) | (LINKED ? BATTLE_TYPE_LINK : 0);
    // The match saved the battle style; FINISH and ABORT put it back.
    gSaveBlock2Ptr->optionsBattleStyle = OPTIONS_BATTLE_STYLE_SET;
    sBattleAfter = after;
    gMain.savedCallback = CB2_PlazaBattleEnd;
    // The last battle's outcome is still set, and BeginBattleIntro clears it only
    // after PlazaBattleFrame's first call, which would count it as this battle's end.
    gBattleOutcome = 0;
    memset(&sClock, 0, sizeof(sClock));
    BATTLE.phase = PLAZA_BATTLE_RUNNING;
}

// Keep the first picks that share no species or item, then fill up from the lowest slots.
static void PlazaFillPicks(struct Pokemon *party, u8 *picks)
{
    u8 wanted[PARTY_SIZE * 2];
    u32 count = 0;

    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        wanted[i] = i < PLAZA_PICKS ? picks[i] : BXPY_EMPTY_MON;
        wanted[PARTY_SIZE + i] = i;
        picks[i] = BXPY_EMPTY_MON;
    }
    for (u32 i = 0; i < ARRAY_COUNT(wanted) && count < PLAZA_PICKS; i++)
    {
        u32 slot = wanted[i], j;

        if (slot >= PARTY_SIZE)
            continue;
        for (j = 0; j < count; j++)
        {
            u32 item = GetMonData(&party[slot], MON_DATA_HELD_ITEM);
            if (picks[j] == slot || GetMonData(&party[slot], MON_DATA_SPECIES) == GetMonData(&party[picks[j]], MON_DATA_SPECIES)
             || (item != ITEM_NONE && item == GetMonData(&party[picks[j]], MON_DATA_HELD_ITEM)))
                break;
        }
        if (j == count)
            picks[count++] = slot;
    }
    // Six of one species: the clause cannot be met, so the lowest slots go.
    for (u32 slot = 0; slot < PARTY_SIZE && count < PLAZA_PICKS; slot++)
    {
        u32 j;
        for (j = 0; j < count && picks[j] != slot; j++)
            ;
        if (j == count)
            picks[count++] = slot;
    }
}

// An agent picks as a trainer does in Bring X Pick Y, from the lists of both teams.
static void AgentPicks(enum BattlerId battler, u8 *picks)
{
    BXPY_ChooseMons(battler, BATTLE_TYPE_TRAINER, PLAZA_PICKS, picks);
    PlazaFillPicks(gParties[battler == B_BATTLER_0 ? B_TRAINER_PLAYER : B_TRAINER_OPPONENT_A], picks);
}

static void TakePicks(enum BattleTrainer trainer, u8 *picks)
{
    BXPY_SelectPartyMembers(gParties[trainer], picks, trainer);
    gPartiesCount[trainer] = PLAZA_PICKS;
}

// Both sides pick before either team shrinks to its three, so an agent never sees what the other
// side brings. Another player picks in their own game, and the link battle brings those three over.
static void StartLinked(u8 *own)
{
    u8 rival[PARTY_SIZE];

    if (AGENT)
        AgentPicks(B_BATTLER_1, rival);
    TakePicks(B_TRAINER_PLAYER, own);
    if (AGENT)
        TakePicks(B_TRAINER_OPPONENT_A, rival);
    BattleSetup_WaitForPlazaRival(EX.rival);
}

// The player has picked, run out of time or given up.
static void PreviewDone(void)
{
    u8 own[PARTY_SIZE];

    if (gSelectedOrderFromParty[0] == 0 && !PlazaPreviewTimedOut())
    {
        BATTLE.forfeit = EX.localSide + 1;
        BATTLE.endReason = PLAZA_END_FORFEIT;
        CB2_PlazaBattleEnd();
        return;
    }
    for (u32 i = 0; i < PARTY_SIZE; i++)
        own[i] = gSelectedOrderFromParty[i] ? gSelectedOrderFromParty[i] - 1 : BXPY_EMPTY_MON;
    PlazaFillPicks(gParties[B_TRAINER_PLAYER], own);
    StartLinked(own);
}

void PlazaMatchPreview(void)
{
    if (EX.spot)
        HostBattles_TakePlace(EX.spot - 1, EX.localSide);
    if (EX.mode == PLAZA_MODE_AGENTS)
    {
        u8 own[PARTY_SIZE];
        AgentPicks(B_BATTLER_0, own);
        StartLinked(own);
        return;
    }
    PlazaPreviewOpen(EX.rival, PreviewDone);
}

static bool32 ArgInRange(u32 type, u32 arg)
{
    switch (type)
    {
    case PLAZA_CHOICE_MOVE:
    case PLAZA_CHOICE_MEGA:
    case PLAZA_CHOICE_Z:
        return arg < MAX_MON_MOVES;
    case PLAZA_CHOICE_SWITCH:
        return arg < PLAZA_PICKS;
    default:
        return arg == 0;
    }
}

// Choice scores (HOST_CAP_SCORES). A plain estimate that only reads the battle: it never rolls,
// and it ignores the target's ability, item and stats beyond its species, which the seat
// may not have seen. The host adds its own judgement or randomness.
static uq4_12_t TypeMatchup(enum Type attack, enum Type def1, enum Type def2)
{
    uq4_12_t mod = GetTypeModifier(attack, def1);
    return def2 == def1 ? mod : uq4_12_multiply(mod, GetTypeModifier(attack, def2));
}

static u32 StageStat(u32 battler, u32 stat, u32 value)
{
    u32 stage = gBattleMons[battler].statStages[stat];
    return max(1, value * gStatStageRatios[stage][0] / gStatStageRatios[stage][1]);
}

// Expected damage in percent of the target's remaining HP.
static u32 DamagePercent(u32 battler, u32 foe, enum Move move, u32 power)
{
    const struct BattlePokemon *atk = &gBattleMons[battler], *def = &gBattleMons[foe];
    bool32 physical = GetMoveCategory(move) == DAMAGE_CATEGORY_PHYSICAL;
    enum Type type = GetMoveType(move);
    uq4_12_t matchup = TypeMatchup(type, def->types[0], def->types[1]);
    u32 attack = physical ? StageStat(battler, STAT_ATK, atk->attack) : StageStat(battler, STAT_SPATK, atk->spAttack);
    u32 base = physical ? GetSpeciesBaseDefense(def->species) : GetSpeciesBaseSpDefense(def->species);
    u32 defense = StageStat(foe, physical ? STAT_DEF : STAT_SPDEF, (2 * base + 52) * def->level / 100 + 5);
    u32 health = max(1, (2 * GetSpeciesBaseHP(def->species) + 52) * def->level / 100 + def->level + 10);
    u32 damage, accuracy = GetMoveAccuracy(move);

    if (matchup == UQ_4_12(0.0))
        return 0;
    if (power <= 1)
        power = 60; // the power varies
    if (IsMultiHitMove(move))
        power *= 3;
    else
        power *= max(1, GetMoveStrikeCount(move));
    damage = (2 * atk->level / 5 + 2) * power * attack / defense / 50 + 2;
    if (type == atk->types[0] || type == atk->types[1])
        damage = damage * 3 / 2;
    if (physical && (atk->status1 & STATUS1_BURN))
        damage /= 2;
    damage = damage * matchup / UQ_4_12(1.0);
    health = max(1, health * def->hp / max(1, def->maxHP)); // the HP bar is on screen
    damage = min(100, damage * 100 / health);
    return accuracy ? damage * accuracy / 100 : damage;
}

static u32 MoveScore(u32 battler, u32 foe, u32 choice, enum Move move)
{
    u32 power = choice == PLAZA_CHOICE_Z ? GetZMovePower(move) : GetMovePower(move);
    u32 score;

    if (GetMoveCategory(move) == DAMAGE_CATEGORY_STATUS)
    {
        // Worth it early on, not when about to faint.
        score = gBattleMons[battler].hp * 2 > gBattleMons[battler].maxHP ? 40 : 15;
        if (GetMoveEffect(move) == EFFECT_NON_VOLATILE_STATUS && gBattleMons[foe].status1)
            score = 1;
        return score;
    }
    score = DamagePercent(battler, foe, move, power);
    if (score == 0)
        return 1;
    if (score >= 90)
        score += GetMovePriority(move) > 0 ? 60 : 40; // likely a knockout
    if (choice == PLAZA_CHOICE_MEGA)
        score += 10;
    return score + 10;
}

static u32 ChoiceScore(const struct PlazaPrompt *p, u32 type, u32 arg)
{
    u32 foe = p->battler ^ BIT_SIDE;

    if (type == PLAZA_CHOICE_STRUGGLE)
        return 30;
    return MoveScore(p->battler, foe, type, gBattleMons[p->battler].moves[arg]);
}

u32 PlazaExhibitionLegal(const u8 *p, u8 *reply, u16 *replyLen)
{
    u32 matchId = ReadU32(p), requestId = ReadU32(p + 4), seat = p[8];
    const struct PlazaPrompt *q;
    bool32 scores = !FIELD_COOP && (*(volatile u32 *)&gHostMailbox.host.caps & gHostDescriptor.caps & HOST_CAP_SCORES);

    if (seat >= PLAZA_SIDES || !matchId || !requestId || p[9] || p[10] || p[11])
        return HOST_INVALID;
    if (EX.state != PLAZA_EXHIBITION_ACTIVE || BATTLE.phase != PLAZA_BATTLE_RUNNING)
        return HOST_BAD_STATE;
    q = &BATTLE.prompts[seat];
    if (matchId != EX.matchId || requestId != q->requestId)
        return HOST_STALE;
    WriteU32(reply, matchId);
    WriteU32(reply + 4, requestId);
    reply[8] = seat;
    reply[9] = q->kind;
    reply[10] = q->count;
    reply[11] = q->flags;
    reply[12] = q->turn;
    reply[13] = q->turn >> 8;
    reply[14] = q->active;
    reply[15] = 0;
    for (u32 i = 0; i < q->count; i++)
    {
        reply[16 + 4 * i] = q->legal[i][0];
        reply[17 + 4 * i] = q->legal[i][1];
        reply[18 + 4 * i] = 0; // target: 0 in singles
        reply[19 + 4 * i] = scores ? ChoiceScore(q, q->legal[i][0], q->legal[i][1]) : 0;
    }
    *replyLen = 16 + 4 * q->count;
    return HOST_OK;
}

u32 PlazaExhibitionAction(const u8 *p, u8 *reply, u16 *replyLen)
{
    u32 matchId = ReadU32(p), requestId = ReadU32(p + 4);
    u32 seat = p[8], type = p[9], arg = p[10], target = p[11];
    struct PlazaPrompt *q;
    bool32 listed = FALSE;

    if (seat >= PLAZA_SIDES || !matchId || !requestId || type == PLAZA_CHOICE_NONE || type >= PLAZA_CHOICE_COUNT
     || !ArgInRange(type, arg) || target || p[12] || p[13] || p[14] || p[15])
        return HOST_INVALID;
    if (EX.state != PLAZA_EXHIBITION_ACTIVE || BATTLE.phase != PLAZA_BATTLE_RUNNING || !SeatPrompts(seat))
        return HOST_BAD_STATE;
    q = &BATTLE.prompts[seat];
    if (matchId != EX.matchId || requestId != q->requestId)
        return HOST_STALE;
    for (u32 i = 0; i < q->count; i++)
        if (q->legal[i][0] == type && q->legal[i][1] == arg)
            listed = TRUE;
    if (type != PLAZA_CHOICE_FORFEIT && !listed)
        return HOST_INVALID; // the prompt stays open

    BATTLE.lastAccepted[seat] = requestId;
    q->requestId = 0;
    if (type == PLAZA_CHOICE_FORFEIT)
    {
        // Every open request closes now; PlazaBattleFrame ends the battle next frame.
        BATTLE.forfeit = seat + 1;
        for (u32 s = 0; s < PLAZA_SIDES; s++)
        {
            BATTLE.prompts[s].requestId = 0;
            BATTLE.prompts[s].waiting = FALSE;
        }
    }
    else
    {
        q->choice = type;
        q->arg = arg;
        q->answered = TRUE;
    }
    WriteU32(reply, matchId);
    WriteU32(reply + 4, requestId);
    reply[8] = seat;
    reply[9] = type;
    reply[10] = arg;
    reply[11] = target;
    *replyLen = 12;
    return HOST_OK;
}

#undef BATTLE
