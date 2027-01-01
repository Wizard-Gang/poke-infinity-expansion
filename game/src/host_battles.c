#include "global.h"
#include "host_battles.h"

#if HOST_INTERFACE || TESTING
#include "battle.h"
#include "battle_interface.h"
#include "event_object_movement.h"
#include "field_player_avatar.h"
#include "fieldmap.h"
#include "host_interface.h"
#include "host_npcs.h"
#include "move.h"
#include "overworld.h"
#include "plaza_exhibition.h"
#include "pokemon.h"
#include "sprite.h"
#include "constants/event_object_movement.h"
#include "constants/event_objects.h"

const u8 gPlazaSpots[PLAZA_SPOT_COUNT][2] = {PLAZA_SPOTS};

STATIC_ASSERT(HOST_BATTLES_SIZE <= PLAZA_MATCH_START_SIZE, HostBattlesFitHandlerCopy);
STATIC_ASSERT(HOST_BATTLE_LOCALID + HOST_BATTLES * PLAZA_SIDES <= LOCALID_BERRY_BLENDER_PLAYER_END - 4, HostBattleLocalIds);

// ---- The battle's side: writing down what happens ----

struct ShowBattler
{
    u16 graphics; // 0 while nobody is out
    u16 hp;
    u8 slot, started;
};

EWRAM_DATA struct HostShow gHostShow = {0};
static EWRAM_DATA struct ShowBattler sShown[PLAZA_SIDES] = {0};
static EWRAM_DATA u8 sAttacker = 0; // battler + 1 whose attack is not written down yet
static EWRAM_DATA u8 sAttackAction = 0;

void HostShow_Begin(void)
{
    memset(&gHostShow, 0, sizeof(gHostShow));
    memset(sShown, 0, sizeof(sShown));
    sAttacker = 0;
}

static u32 ShowSeat(u32 battler)
{
    return IsOnPlayerSide(battler) ? gPlazaExhibition.localSide : gPlazaExhibition.localSide ^ 1;
}

static void Write(enum HostShowKind kind, u32 battler, u32 graphics)
{
    u32 seat = ShowSeat(battler), n = gHostShow.count % HOST_SHOW_EVENTS;

    gHostShow.kinds[n] = kind;
    gHostShow.seats[n] = seat;
    gHostShow.graphics[n] = graphics;
    if (kind == HOST_SHOW_FAINT || graphics)
        gHostShow.out[seat] = graphics;
    gHostShow.count++;
}

static bool32 Showing(void)
{
    return PlazaBattleActive() && gPlazaExhibition.mode != PLAZA_MODE_COOP && gBattleStruct != NULL;
}

// What the other player sees: the disguise of Illusion, the shape after Transform.
static u32 BattlerGraphics(u32 battler)
{
    struct Pokemon *mon = GetBattlerMon(battler);
    enum Species species = gBattleMons[battler].species;

    if (gBattleStruct->illusion[battler].state == ILLUSION_ON)
    {
        mon = gBattleStruct->illusion[battler].mon;
        species = GetMonData(mon, MON_DATA_SPECIES);
    }
    return GetGraphicsIdForMon(species, IsMonShiny(mon), GetMonGender(mon) == MON_FEMALE);
}

// An attack is written down with the damage it does, so that both are seen together: in the
// battle seconds of animation lie between them. One that does none waits for the action's end.
static void FlushAttack(void)
{
    if (sAttacker)
        Write(HOST_SHOW_ATTACK, sAttacker - 1, 0);
    sAttacker = 0;
}

void HostShow_UseMove(void)
{
    if (!Showing())
        return;
    FlushAttack();
    if (GetMoveCategory(gCurrentMove) == DAMAGE_CATEGORY_STATUS)
    {
        Write(HOST_SHOW_STATUS, gBattlerAttacker, 0);
        return;
    }
    sAttacker = gBattlerAttacker + 1;
    sAttackAction = gCurrentTurnActionNumber;
}

void HostShow_Frame(void)
{
    if (!Showing())
        return;
    if (sAttacker && (gCurrentTurnActionNumber != sAttackAction || gBattleOutcome != 0))
        FlushAttack();
    for (u32 battler = 0; battler < PLAZA_SIDES; battler++)
    {
        struct ShowBattler *shown = &sShown[battler];
        const struct BattlePokemon *mon = &gBattleMons[battler];
        u32 slot = gBattlerPartyIndexes[battler], graphics;

        // Its HP box first appears when the trainer sends it out.
        if (!shown->started && (mon->species == SPECIES_NONE || gSprites[gHealthboxSpriteIds[battler]].invisible))
            continue;
        shown->started = TRUE;
        // Between a switch and its data the battler is half one Pokemon and half the other.
        if (mon->personality != GetMonData(GetBattlerMon(battler), MON_DATA_PERSONALITY))
            continue;
        if (shown->graphics && slot == shown->slot)
        {
            if (mon->hp < shown->hp)
            {
                FlushAttack();
                Write(HOST_SHOW_HIT, battler, 0);
            }
            shown->hp = mon->hp;
            if (mon->hp == 0)
            {
                shown->graphics = 0;
                Write(HOST_SHOW_FAINT, battler, 0);
                continue;
            }
            graphics = BattlerGraphics(battler);
            if (graphics != shown->graphics)
                Write(HOST_SHOW_CHANGE, battler, shown->graphics = graphics);
        }
        else if (mon->hp != 0)
        {
            FlushAttack(); // U-turn and the like
            shown->slot = slot;
            shown->hp = mon->hp;
            Write(HOST_SHOW_SEND, battler, shown->graphics = BattlerGraphics(battler));
        }
    }
}

static s32 TrainerX(u32 spot, u32 seat)
{
    return gPlazaSpots[spot][0] + MAP_OFFSET + (seat ? PLAZA_SPOT_LENGTH : 0);
}

static s32 SpotY(u32 spot)
{
    return gPlazaSpots[spot][1] + MAP_OFFSET;
}

static u32 SeatDirection(u32 seat)
{
    return seat ? DIR_WEST : DIR_EAST;
}

// After the battle the player stands on their own place on the court, where the others saw them
// fight, and faces the rival.
void HostBattles_TakePlace(u32 spot, u32 seat)
{
    struct ObjectEvent *player = &gObjectEvents[gPlayerAvatar.objectEventId];

    gSaveBlock1Ptr->pos.x = TrainerX(spot, seat) - MAP_OFFSET;
    gSaveBlock1Ptr->pos.y = SpotY(spot) - MAP_OFFSET;
    // The others come back at once, each where the host says, instead of walking there.
    for (u32 i = 0; i < OBJECT_EVENTS_COUNT; i++)
        if (gObjectEvents[i].active && HostNpcs_IsObject(&gObjectEvents[i]))
            RemoveObjectEvent(&gObjectEvents[i]);
    MoveObjectEventToMapCoords(player, TrainerX(spot, seat), SpotY(spot));
    ObjectEventTurn(player, SeatDirection(seat));
    RemoveObjectEventsOutsideView();
    TrySpawnObjectEvents(0, 0);
}

// ---- The field's side: acting it out ----

#define BLINK_UPDATES 32
#define BLINK_HALF    4

struct ShowPokemon
{
    u16 graphics; // who should be out, or 0
    u16 drawn;    // whom its object was spawned for
    u8 blink;
    bool8 ball;    // comes out of its ball when it is next drawn
    bool8 leaving; // on its way into the ball
    bool8 change;  // take the new form without the ball
};

struct ShowBattle
{
    u8 id, spot, played;
    bool8 ended;
    struct HostShow show;
    struct ShowPokemon mons[PLAZA_SIDES];
};

struct HostBattles
{
    u8 mapGroup, mapNum, any;
    u8 rows[HOST_BATTLES][HOST_BATTLE_ROW]; // as last sent; a new id waits for the old battle to leave
    struct ShowBattle battles[HOST_BATTLES];
};

static EWRAM_DATA struct HostBattles sBattles = {0};

void HostBattles_Init(void)
{
    memset(&sBattles, 0, sizeof(sBattles));
    HostShow_Begin();
}

bool32 HostBattles_IsObject(const struct ObjectEvent *object)
{
    return (u8)(object->localId - HOST_BATTLE_LOCALID) < HOST_BATTLES * PLAZA_SIDES;
}

static struct ObjectEvent *FindPokemon(u32 battle, u32 seat)
{
    u32 id = GetObjectEventIdByLocalId(HOST_BATTLE_LOCALID + battle * PLAZA_SIDES + seat);
    return id < OBJECT_EVENTS_COUNT ? &gObjectEvents[id] : NULL;
}

static s32 PokemonX(u32 spot, u32 seat)
{
    return TrainerX(spot, seat) + gDirectionToVectors[SeatDirection(seat)].x;
}

static s32 CenterX(u32 spot)
{
    return TrainerX(spot, 0) + PLAZA_SPOT_LENGTH / 2;
}

static u32 ReadShow(struct HostShow *show, const u8 *b)
{
    memcpy(show, b, sizeof(*show)); // the engine is little-endian too
    if (show->pad[0] || show->pad[1] || show->pad[2])
        return HOST_INVALID;
    for (u32 seat = 0; seat < PLAZA_SIDES; seat++)
        if (show->out[seat] && !(show->out[seat] & OBJ_EVENT_MON))
            return HOST_INVALID;
    for (u32 i = 0; i < HOST_SHOW_EVENTS; i++)
    {
        u32 kind = show->kinds[i], graphics = show->graphics[i];
        bool32 needs = kind == HOST_SHOW_SEND || kind == HOST_SHOW_CHANGE;
        if (kind >= HOST_SHOW_KINDS || show->seats[i] >= PLAZA_SIDES || needs != (graphics != 0) || (needs && !(graphics & OBJ_EVENT_MON)))
            return HOST_INVALID;
    }
    return HOST_OK;
}

u32 HostBattles_Command(const u8 *p, u8 *reply, u16 *replyLen)
{
    struct HostShow show;

    if (p[2] || p[3])
        return HOST_INVALID;
    for (u32 i = 0; i < HOST_BATTLES; i++)
    {
        const u8 *row = &p[HOST_BATTLES_ROWS + i * HOST_BATTLE_ROW];
        if (row[HOST_BATTLE_SPOT] >= PLAZA_SPOT_COUNT || ReadShow(&show, &row[HOST_BATTLE_SHOW]) != HOST_OK)
            return HOST_INVALID;
        for (u32 j = 0; j < HOST_BATTLE_ROW && !row[HOST_BATTLE_ID]; j++)
            if (row[j])
                return HOST_INVALID;
        for (u32 j = 0; j < i && row[HOST_BATTLE_ID]; j++)
        {
            const u8 *other = &p[HOST_BATTLES_ROWS + j * HOST_BATTLE_ROW];
            if (other[HOST_BATTLE_ID] && (other[HOST_BATTLE_ID] == row[HOST_BATTLE_ID] || other[HOST_BATTLE_SPOT] == row[HOST_BATTLE_SPOT]))
                return HOST_INVALID;
        }
    }
    sBattles.mapGroup = p[0];
    sBattles.mapNum = p[1];
    memcpy(sBattles.rows, &p[HOST_BATTLES_ROWS], sizeof(sBattles.rows));
    for (u32 i = 0; i < HOST_BATTLES; i++)
    {
        const u8 *row = sBattles.rows[i];
        struct ShowBattle *battle = &sBattles.battles[i];
        if (row[HOST_BATTLE_ID])
            sBattles.any = TRUE;
        if (battle->id && battle->id == row[HOST_BATTLE_ID] && !battle->ended)
            ReadShow(&battle->show, &row[HOST_BATTLE_SHOW]);
        for (u32 seat = 0; seat < PLAZA_SIDES; seat++)
            if (battle->id == row[HOST_BATTLE_ID] && FindPokemon(i, seat) != NULL)
                reply[i] |= 1 << seat;
    }
    *replyLen = HOST_BATTLES;
    return HOST_OK;
}

// Whoever is out now, without the way there.
static void Skip(struct ShowBattle *battle)
{
    battle->played = battle->show.count;
    for (u32 seat = 0; seat < PLAZA_SIDES; seat++)
    {
        battle->mons[seat].graphics = battle->show.out[seat];
        battle->mons[seat].ball = FALSE;
        battle->mons[seat].change = TRUE;
    }
}

static void Begin(struct ShowBattle *battle, const u8 *row)
{
    memset(battle, 0, sizeof(*battle));
    battle->id = row[HOST_BATTLE_ID];
    battle->spot = row[HOST_BATTLE_SPOT];
    ReadShow(&battle->show, &row[HOST_BATTLE_SHOW]);
    if (battle->show.count > PLAZA_SIDES) // more than both leads coming out
        Skip(battle);
}

static void RemovePokemon(u32 i)
{
    for (u32 seat = 0; seat < PLAZA_SIDES; seat++)
    {
        struct ObjectEvent *object = FindPokemon(i, seat);
        if (object != NULL)
            RemoveObjectEvent(object);
        sBattles.battles[i].mons[seat].blink = sBattles.battles[i].mons[seat].leaving = 0;
    }
}

void HostBattles_Drop(const struct ObjectEvent *object)
{
    RemovePokemon((object->localId - HOST_BATTLE_LOCALID) / PLAZA_SIDES);
}

static bool32 SpawnPokemon(u32 i, u32 seat)
{
    struct ShowBattle *battle = &sBattles.battles[i];
    struct ShowPokemon *mon = &battle->mons[seat];
    s32 x = PokemonX(battle->spot, seat), y = SpotY(battle->spot);
    // One Pokemon facing nobody looks broken: draw it only if there is room for the other too.
    u32 need = 1 + (battle->mons[seat ^ 1].graphics && FindPokemon(i, seat ^ 1) == NULL);
    struct ObjectEvent *object;

    if (!HostNpcs_InView(x, y) || !HostNpcs_TileFree(x, y))
        return FALSE;
    object = HostNpcs_Spawn(HOST_BATTLE_LOCALID + i * PLAZA_SIDES + seat, mon->graphics, x, y,
        seat ? MOVEMENT_TYPE_WALK_SLOWLY_IN_PLACE_LEFT : MOVEMENT_TYPE_WALK_SLOWLY_IN_PLACE_RIGHT,
        HOST_RANK_POKEMON, HostNpcs_PlayerDistance(CenterX(battle->spot), y), need);
    if (object == NULL)
        return FALSE;
    mon->drawn = mon->graphics;
    ObjectEventTurn(object, SeatDirection(seat));
    object->facingDirectionLocked = TRUE; // it steps back without turning around
    return TRUE;
}

// Brings one Pokemon's object in line with who should be out. TRUE once it has nothing to do;
// one that cannot be drawn never holds up the battle.
static bool32 Settle(u32 i, u32 seat)
{
    struct ShowBattle *battle = &sBattles.battles[i];
    struct ShowPokemon *mon = &battle->mons[seat];
    struct ObjectEvent *object = FindPokemon(i, seat);
    bool32 ball;

    if (object != NULL)
    {
        ObjectEventClearHeldMovementIfFinished(object);
        if (object->heldMovementActive)
            return FALSE;
        if (mon->blink)
        {
            mon->blink--;
            object->invisible = (mon->blink / BLINK_HALF) & 1;
            return FALSE;
        }
        if (mon->drawn == mon->graphics && !mon->leaving)
            return TRUE;
        if (!mon->leaving && !mon->change)
        {
            mon->leaving = TRUE;
            ObjectEventSetHeldMovement(object, MOVEMENT_ACTION_ENTER_POKEBALL);
            return FALSE;
        }
        RemoveObjectEvent(object);
    }
    ball = mon->ball;
    mon->blink = mon->leaving = mon->ball = mon->change = FALSE;
    if (!mon->graphics || !SpawnPokemon(i, seat) || !ball)
        return TRUE;
    ObjectEventSetHeldMovement(FindPokemon(i, seat), MOVEMENT_ACTION_EXIT_POKEBALL);
    return FALSE;
}

static bool32 AtHome(u32 i, u32 seat)
{
    const struct ObjectEvent *object = FindPokemon(i, seat);
    return object == NULL || object->currentCoords.x == PokemonX(sBattles.battles[i].spot, seat);
}

static void Play(u32 i, struct ShowBattle *battle)
{
    u32 n = battle->played++ % HOST_SHOW_EVENTS;
    u32 seat = battle->show.seats[n], direction = SeatDirection(seat);
    struct ShowPokemon *mon = &battle->mons[seat];
    struct ObjectEvent *object = FindPokemon(i, seat);

    switch (battle->show.kinds[n])
    {
    case HOST_SHOW_SEND:
        mon->graphics = battle->show.graphics[n];
        mon->ball = TRUE;
        if (mon->drawn == mon->graphics)
            mon->drawn = 0; // the same species again is still another Pokemon
        break;
    case HOST_SHOW_CHANGE:
        mon->graphics = battle->show.graphics[n];
        mon->change = TRUE;
        break;
    case HOST_SHOW_FAINT:
        mon->graphics = 0;
        break;
    case HOST_SHOW_ATTACK:
        if (object == NULL)
            break;
        if (HostNpcs_TileFree(CenterX(battle->spot), SpotY(battle->spot)))
        {
            ObjectEventSetHeldMovement(object, GetJumpMovementAction(direction));
            break;
        }
        // Someone stands between them.
        ObjectEventSetHeldMovement(object, GetJumpInPlaceMovementAction(direction));
        break;
    case HOST_SHOW_STATUS:
        if (object != NULL)
            ObjectEventSetHeldMovement(object, GetJumpInPlaceMovementAction(direction));
        break;
    case HOST_SHOW_HIT:
        if (object != NULL)
            mon->blink = BLINK_UPDATES;
        break;
    }
}

static void Act(u32 i)
{
    struct ShowBattle *battle = &sBattles.battles[i];
    bool32 settled = TRUE, home = AtHome(i, 0) && AtHome(i, 1);

    if ((u8)(battle->show.count - battle->played) > HOST_SHOW_EVENTS)
        Skip(battle);
    for (u32 seat = 0; seat < PLAZA_SIDES; seat++)
        if (!Settle(i, seat))
            settled = FALSE;
    // The blow lands while the attacker is still across the middle.
    if (settled && battle->played != battle->show.count
     && (home || battle->show.kinds[battle->played % HOST_SHOW_EVENTS] == HOST_SHOW_HIT))
    {
        Play(i, battle);
        settled = FALSE;
    }
    for (u32 seat = 0; seat < PLAZA_SIDES; seat++)
    {
        struct ObjectEvent *object = FindPokemon(i, seat);
        if (AtHome(i, seat))
            continue;
        settled = FALSE;
        if (!object->heldMovementActive && !battle->mons[seat].blink)
            ObjectEventSetHeldMovement(object, GetWalkFastMovementAction(SeatDirection(seat ^ 1)));
    }
    if (!settled || !battle->ended)
        return;
    if (battle->mons[0].graphics || battle->mons[1].graphics)
        battle->mons[0].graphics = battle->mons[1].graphics = 0; // back into their balls
    else
        memset(battle, 0, sizeof(*battle));
}

// Called with the trainers' update. No new step while a script or menu holds the field.
void HostBattles_Update(bool32 enabled, bool32 held)
{
    bool32 here = enabled && sBattles.mapGroup == gSaveBlock1Ptr->location.mapGroup
        && sBattles.mapNum == gSaveBlock1Ptr->location.mapNum;

    if (!sBattles.any || (held && enabled))
        return;
    sBattles.any = FALSE;
    for (u32 i = 0; i < HOST_BATTLES; i++)
    {
        const u8 *row = sBattles.rows[i];
        struct ShowBattle *battle = &sBattles.battles[i];
        if (!here && battle->id)
        {
            RemovePokemon(i);
            memset(battle, 0, sizeof(*battle));
        }
        if (battle->id && battle->id != row[HOST_BATTLE_ID])
            battle->ended = TRUE;
        if (here && !battle->id && row[HOST_BATTLE_ID])
            Begin(battle, row);
        if (battle->id)
            Act(i);
        if (battle->id || row[HOST_BATTLE_ID])
            sBattles.any = TRUE;
    }
}

bool32 HostBattles_TrainerTile(const struct ObjectEvent *object, s16 *x, s16 *y)
{
    u32 n = object->localId - HOST_BATTLE_LOCALID;
    const struct ShowBattle *battle = &sBattles.battles[n / PLAZA_SIDES];

    if (!HostBattles_IsObject(object) || !battle->id)
        return FALSE;
    *x = TrainerX(battle->spot, n % PLAZA_SIDES);
    *y = SpotY(battle->spot);
    return TRUE;
}

bool32 HostBattles_At(s32 x, s32 y, s32 *centerX)
{
    for (u32 i = 0; i < HOST_BATTLES; i++)
    {
        const u8 *row = sBattles.rows[i];
        u32 spot = row[HOST_BATTLE_SPOT];
        if (row[HOST_BATTLE_ID] && y == SpotY(spot) && (x == TrainerX(spot, 0) || x == TrainerX(spot, 1)))
        {
            *centerX = CenterX(spot);
            return TRUE;
        }
    }
    return FALSE;
}

#endif // HOST_INTERFACE || TESTING
