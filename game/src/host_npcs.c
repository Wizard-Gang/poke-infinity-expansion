#include "global.h"
#include "host_npcs.h"

#if HOST_INTERFACE || TESTING
#include "event_data.h"
#include "event_object_movement.h"
#include "event_scripts.h"
#include "field_effect.h"
#include "field_player_avatar.h"
#include "field_screen_effect.h"
#include "fieldmap.h"
#include "follower_npc.h"
#include "heal_location.h"
#include "host_battles.h"
#include "host_catalog.h"
#include "host_platform.h"
#include "load_save.h"
#include "main.h"
#include "malloc.h"
#include "menu.h"
#include "metatile_behavior.h"
#include "new_game.h"
#include "overworld.h"
#include "plaza.h"
#include "plaza_exhibition.h"
#include "safari_zone.h"
#include "save.h"
#include "script.h"
#include "sound.h"
#include "sprite.h"
#include "task.h"
#include "test_area.h"
#include "constants/event_objects.h"
#include "constants/field_effects.h"
#include "constants/follower_npc.h"
#include "constants/heal_locations.h"
#include "constants/plaza.h"
#include "constants/region_map_sections.h"
#include "constants/songs.h"

STATIC_ASSERT(HOST_NPCS_SIZE <= HOST_REPLY_PAYLOAD, HostNpcsFitReply);
STATIC_ASSERT(HOST_NPC_LOCALID > LOCALID_BERRY_BLENDER_PLAYER_END
           && HOST_NPC_LOCALID + HOST_NPC_SLOTS - 1 <= LOCALID_OW_ENCOUNTER_END - OWE_SPAWNS_MAX, HostNpcLocalIds);

struct HostNpc
{
    u8 id, look, facing;
    u8 drawn; // the id its object was spawned for
    u8 aside; // updates left out of the player's way
    s16 x, y;
};

struct HostNpcs
{
    u8 mapGroup, mapNum, talkId, any;
    u8 pushSlot, pushed; // whom the player walks against, and for how many updates
    u8 caller, calling; // a call that waits for the player's step to end
    u32 calledAt;
    struct HostNpc slots[HOST_NPC_SLOTS];
};

static EWRAM_DATA struct HostNpcs sNpcs = {0};

void HostNpcs_Init(void)
{
    memset(&sNpcs, 0, sizeof(sNpcs));
}

static bool32 IsTrainer(const struct ObjectEvent *object)
{
    return (u8)(object->localId - HOST_NPC_LOCALID) < HOST_NPC_SLOTS;
}

// A trainer, or a Pokemon battling on the court.
bool32 HostNpcs_IsObject(const struct ObjectEvent *object)
{
    return IsTrainer(object) || HostBattles_IsObject(object);
}

static u16 LookGraphics(u32 look)
{
    return ((const struct TrainerLook *)gTrainerLookTable.data)[look].graphics;
}

static struct ObjectEvent *FindObject(u32 slot)
{
    for (u32 i = 0; i < OBJECT_EVENTS_COUNT; i++)
        if (gObjectEvents[i].active && gObjectEvents[i].localId == HOST_NPC_LOCALID + slot)
            return &gObjectEvents[i];
    return NULL;
}

static s32 ReadS16(const u8 *p)
{
    return (s16)(p[0] | (p[1] << 8));
}

u32 HostNpcs_Command(const u8 *p, u8 *reply, u16 *replyLen)
{
    if (p[2] || p[3])
        return HOST_INVALID;
    for (u32 i = 0; i < HOST_NPC_SLOTS; i++)
    {
        const u8 *row = &p[HOST_NPCS_ROWS + i * HOST_NPC_ROW];
        if (row[HOST_NPC_SHOWN])
            return HOST_INVALID;
        if (!row[HOST_NPC_ID])
        {
            for (u32 j = 0; j < HOST_NPC_ROW; j++)
                if (row[j])
                    return HOST_INVALID;
            continue;
        }
        if (row[HOST_NPC_LOOK] >= gTrainerLookTable.count
         || row[HOST_NPC_FACING] < DIR_SOUTH || row[HOST_NPC_FACING] > DIR_EAST
         || ReadS16(&row[HOST_NPC_X]) < 0 || ReadS16(&row[HOST_NPC_Y]) < 0)
            return HOST_INVALID;
        for (u32 j = 0; j < i; j++)
            if (p[HOST_NPCS_ROWS + j * HOST_NPC_ROW] == row[HOST_NPC_ID])
                return HOST_INVALID;
    }
    sNpcs.mapGroup = p[0];
    sNpcs.mapNum = p[1];
    memcpy(reply, p, HOST_NPCS_SIZE);
    for (u32 i = 0; i < HOST_NPC_SLOTS; i++)
    {
        u8 *row = &reply[HOST_NPCS_ROWS + i * HOST_NPC_ROW];
        struct HostNpc *npc = &sNpcs.slots[i];
        const struct ObjectEvent *object = FindObject(i);

        npc->id = row[HOST_NPC_ID];
        npc->look = row[HOST_NPC_LOOK];
        npc->x = ReadS16(&row[HOST_NPC_X]);
        npc->y = ReadS16(&row[HOST_NPC_Y]);
        npc->facing = row[HOST_NPC_FACING];
        if (npc->id)
            sNpcs.any = TRUE;
        if (object != NULL && npc->id && npc->drawn == npc->id)
        {
            s32 x = object->currentCoords.x - MAP_OFFSET, y = object->currentCoords.y - MAP_OFFSET;
            row[HOST_NPC_X] = x;
            row[HOST_NPC_X + 1] = x >> 8;
            row[HOST_NPC_Y] = y;
            row[HOST_NPC_Y + 1] = y >> 8;
            row[HOST_NPC_FACING] = object->facingDirection;
            row[HOST_NPC_SHOWN] = TRUE;
        }
    }
    *replyLen = HOST_NPCS_SIZE;
    return HOST_OK;
}

// RemoveObjectEventIfOutsideView's area: outside it the engine removes objects.
bool32 HostNpcs_InView(s32 x, s32 y)
{
    s32 left = gSaveBlock1Ptr->pos.x - 2, top = gSaveBlock1Ptr->pos.y;
    return x >= left && x <= left + 19 && y >= top && y <= top + 16;
}

// Nobody stands on the tile or is stepping off it, and it can be walked on.
bool32 HostNpcs_TileFree(s32 x, s32 y)
{
    if (MapGridGetCollisionAt(x, y))
        return FALSE;
    for (u32 i = 0; i < OBJECT_EVENTS_COUNT; i++)
    {
        const struct ObjectEvent *o = &gObjectEvents[i];
        if (o->active && ((o->currentCoords.x == x && o->currentCoords.y == y)
                       || (o->previousCoords.x == x && o->previousCoords.y == y)))
            return FALSE;
    }
    return TRUE;
}

u32 HostNpcs_PlayerDistance(s32 x, s32 y)
{
    const struct ObjectEvent *player = &gObjectEvents[gPlayerAvatar.objectEventId];

    return abs(x - player->currentCoords.x) + abs(y - player->currentCoords.y);
}

// What a host object is worth when there are too few, and how far off the player it counts as.
static enum HostObjectRank ObjectRank(const struct ObjectEvent *object, u32 *distance)
{
    s32 x = object->currentCoords.x, y = object->currentCoords.y;
    enum HostObjectRank rank = HOST_RANK_IDLE;

    if (IsTrainer(object))
    {
        const struct HostNpc *npc = &sNpcs.slots[object->localId - HOST_NPC_LOCALID];
        if (HostBattles_At(npc->x + MAP_OFFSET, npc->y + MAP_OFFSET, &x))
            rank = HOST_RANK_BATTLING;
    }
    else
    {
        s16 trainerX, trainerY;
        rank = HOST_RANK_POKEMON;
        if (HostBattles_TrainerTile(object, &trainerX, &trainerY))
            HostBattles_At(trainerX, trainerY, &x);
    }
    *distance = HostNpcs_PlayerDistance(x, y);
    return rank;
}

// The map's own people come first, then the host's objects by rank, the nearest of a rank before
// the others. Two tiles nearer at least, so that two at the same distance do not take turns.
static bool32 Displaces(enum HostObjectRank rank, u32 distance, const struct ObjectEvent *object)
{
    u32 away;
    enum HostObjectRank other = ObjectRank(object, &away);

    return other < rank || (other == rank && away >= distance + 2);
}

static bool32 MakeRoom(enum HostObjectRank rank, u32 distance, u32 need)
{
    u32 spare = 0, displaced = 0;

    need += HOST_NPC_SPARE_OBJECTS;
    for (u32 i = 0; i < OBJECT_EVENTS_COUNT; i++)
    {
        const struct ObjectEvent *object = &gObjectEvents[i];
        if (!object->active)
            spare++;
        else if (HostNpcs_IsObject(object) && Displaces(rank, distance, object))
            displaced++;
    }
    if (spare + displaced < need)
        return FALSE;
    while (spare < need)
    {
        struct ObjectEvent *worst = NULL;
        enum HostObjectRank worstRank = rank;
        u32 worstAway = 0;
        for (u32 i = 0; i < OBJECT_EVENTS_COUNT; i++)
        {
            struct ObjectEvent *object = &gObjectEvents[i];
            u32 away;
            enum HostObjectRank other;
            if (!object->active || !HostNpcs_IsObject(object) || !Displaces(rank, distance, object))
                continue;
            other = ObjectRank(object, &away);
            if (worst == NULL || other < worstRank || (other == worstRank && away > worstAway))
            {
                worst = object;
                worstRank = other;
                worstAway = away;
            }
        }
        if (worst == NULL)
            return FALSE;
        if (IsTrainer(worst))
            RemoveObjectEvent(worst);
        else
            HostBattles_Drop(worst);
        spare = 0;
        for (u32 i = 0; i < OBJECT_EVENTS_COUNT; i++)
            spare += !gObjectEvents[i].active;
    }
    return TRUE;
}

// need: how many objects must fit, this one included.
struct ObjectEvent *HostNpcs_Spawn(u32 localId, u16 graphicsId, s32 x, s32 y, u32 movementType,
                                   enum HostObjectRank rank, u32 distance, u32 need)
{
    u32 elevation = MapGridGetElevationAt(x, y), id;
    struct ObjectEventTemplate template = {
        .localId = localId,
        .graphicsId = graphicsId,
        .x = x - MAP_OFFSET,
        .y = y - MAP_OFFSET,
        .elevation = elevation == 0 || elevation == 15 ? 3 : elevation, // 0 and 15 take any
        .movementType = movementType,
    };

    if (IndexOfSpritePaletteTag(GetObjectEventGraphicsInfo(graphicsId)->paletteTag) == 0xFF
     && IndexOfSpritePaletteTag(TAG_NONE) == 0xFF)
        return NULL; // it would take another object's colors
    if (!MakeRoom(rank, distance, need))
        return NULL;
    id = SpawnSpecialObjectEvent(&template);
    return id < OBJECT_EVENTS_COUNT ? &gObjectEvents[id] : NULL;
}

static void Spawn(u32 slot, struct HostNpc *npc, s32 x, s32 y)
{
    s32 centerX = x;
    enum HostObjectRank rank = HostBattles_At(x, y, &centerX) ? HOST_RANK_BATTLING : HOST_RANK_IDLE;
    struct ObjectEvent *object = HostNpcs_Spawn(HOST_NPC_LOCALID + slot, LookGraphics(npc->look), x, y,
        MOVEMENT_TYPE_NONE, rank, HostNpcs_PlayerDistance(centerX, y), 1);

    if (object == NULL)
        return;
    npc->drawn = npc->id;
    ObjectEventTurn(object, npc->facing);
}

static bool32 Step(struct ObjectEvent *object, u32 dir, u32 distance)
{
    s32 x = object->currentCoords.x + gDirectionToVectors[dir].x;
    s32 y = object->currentCoords.y + gDirectionToVectors[dir].y;

    if (GetCollisionAtCoords(object, x, y, dir) != COLLISION_NONE)
        return FALSE;
    // The person behind it may run or ride: catch up as soon as it is a tile late.
    ObjectEventSetHeldMovement(object, distance > 4 ? GetWalkFasterMovementAction(dir)
        : distance > 1 ? GetWalkFastMovementAction(dir) : GetWalkNormalMovementAction(dir));
    return TRUE;
}

// One tile, around a blocked one when the other axis also gets closer.
static bool32 StepToward(struct ObjectEvent *object, s32 dx, s32 dy, u32 distance)
{
    u32 across = dx > 0 ? DIR_EAST : DIR_WEST, along = dy > 0 ? DIR_SOUTH : DIR_NORTH;
    bool32 acrossFirst = abs(dx) >= abs(dy);

    if (Step(object, acrossFirst ? across : along, distance))
        return TRUE;
    return dx != 0 && dy != 0 && Step(object, acrossFirst ? along : across, distance);
}

// A blocked NPC waits: neither the player nor the NPC ever shares a tile.
static void Walk(struct ObjectEvent *object, const struct HostNpc *npc, s32 x, s32 y)
{
    s32 dx = x - object->currentCoords.x, dy = y - object->currentCoords.y;
    u32 distance = abs(dx) + abs(dy);

    if (distance == 0)
    {
        if (object->facingDirection != npc->facing)
            ObjectEventSetHeldMovement(object, GetFaceDirectionMovementAction(npc->facing));
        return;
    }
    StepToward(object, dx, dy, distance);
}

// They are solid, so one could close a doorway. Walking against one for a second makes it
// leave the map until the player is off its tile.
static u32 PushedSlot(void)
{
    static const u16 sKeys[] = {[DIR_SOUTH] = DPAD_DOWN, [DIR_NORTH] = DPAD_UP, [DIR_WEST] = DPAD_LEFT, [DIR_EAST] = DPAD_RIGHT};
    const struct ObjectEvent *player = &gObjectEvents[gPlayerAvatar.objectEventId];
    u32 dir = player->facingDirection;

    if (dir < DIR_SOUTH || dir > DIR_EAST || !(gMain.heldKeys & sKeys[dir]))
        return HOST_NPC_SLOTS;
    for (u32 i = 0; i < HOST_NPC_SLOTS; i++)
    {
        const struct ObjectEvent *object = FindObject(i);
        if (object != NULL && object->currentCoords.x == player->currentCoords.x + gDirectionToVectors[dir].x
         && object->currentCoords.y == player->currentCoords.y + gDirectionToVectors[dir].y)
        {
            s32 centerX;
            return HostBattles_At(object->currentCoords.x, object->currentCoords.y, &centerX) ? HOST_NPC_SLOTS : i;
        }
    }
    return HOST_NPC_SLOTS;
}

void HostNpcs_Update(void)
{
    bool32 enabled = *(volatile u32 *)&gHostMailbox.host.caps & gHostDescriptor.caps & HOST_CAP_NPCS;
    bool32 here, held;

    // As for the map's own people: no new step while a script or menu holds the field.
    held = ArePlayerFieldControlsLocked() || ScriptContext_IsEnabled();
    HostBattles_Update(*(volatile u32 *)&gHostMailbox.host.caps & gHostDescriptor.caps & HOST_CAP_SHOW, held);
    if (!sNpcs.any)
        return;
    here = enabled && sNpcs.mapGroup == gSaveBlock1Ptr->location.mapGroup
        && sNpcs.mapNum == gSaveBlock1Ptr->location.mapNum;
    sNpcs.any = FALSE;
    u32 pushSlot = held ? HOST_NPC_SLOTS : PushedSlot();
    if (pushSlot != sNpcs.pushSlot)
        sNpcs.pushed = 0;
    sNpcs.pushSlot = pushSlot;
    if (pushSlot < HOST_NPC_SLOTS && ++sNpcs.pushed >= HOST_NPC_PUSH)
    {
        sNpcs.pushed = 0;
        RemoveObjectEvent(FindObject(pushSlot));
        sNpcs.slots[pushSlot].aside = HOST_NPC_PUSH;
    }
    for (u32 i = 0; i < HOST_NPC_SLOTS; i++)
    {
        struct HostNpc *npc = &sNpcs.slots[i];
        struct ObjectEvent *object = FindObject(i);
        s32 x = npc->x + MAP_OFFSET, y = npc->y + MAP_OFFSET;

        if (npc->id || object != NULL)
            sNpcs.any = TRUE;
        if (held && enabled)
            continue;
        if (object != NULL)
        {
            s32 distance = abs(x - object->currentCoords.x) + abs(y - object->currentCoords.y);
            if (!npc->id || !here || npc->drawn != npc->id || !HostNpcs_InView(x, y)
             || object->graphicsId != LookGraphics(npc->look)
             || (distance > HOST_NPC_WALK_TILES && HostNpcs_TileFree(x, y)))
            {
                RemoveObjectEvent(object);
                object = NULL;
            }
        }
        if (object == NULL)
        {
            if (npc->aside)
                npc->aside--;
            else if (npc->id && here && HostNpcs_InView(x, y) && HostNpcs_TileFree(x, y))
                Spawn(i, npc, x, y);
            continue;
        }
        ObjectEventClearHeldMovementIfFinished(object);
        if (!object->heldMovementActive && !object->frozen)
            Walk(object, npc, x, y);
    }
}

const u8 *HostNpcs_Script(const struct ObjectEvent *object)
{
    s16 x, y;

    if (IsTrainer(object))
    {
        sNpcs.talkId = sNpcs.slots[object->localId - HOST_NPC_LOCALID].drawn;
        return HostNpcs_EventScript_Talk;
    }
    // A battling Pokemon answers with its trainer's words.
    if (HostBattles_TrainerTile(object, &x, &y))
        for (u32 i = 0; i < HOST_NPC_SLOTS; i++)
        {
            const struct HostNpc *npc = &sNpcs.slots[i];
            if (npc->id && npc->x == x - MAP_OFFSET && npc->y == y - MAP_OFFSET)
            {
                sNpcs.talkId = npc->id;
                return HostNpcs_EventScript_Talk;
            }
        }
    return NULL;
}

u32 HostNpcs_TalkId(void)
{
    return sNpcs.talkId;
}

static bool32 HostObjectAt(s32 x, s32 y)
{
    for (u32 i = 0; i < HOST_NPC_SLOTS; i++)
    {
        const struct ObjectEvent *object = FindObject(i);
        if (object != NULL && object->currentCoords.x == x && object->currentCoords.y == y)
            return TRUE;
    }
    return FALSE;
}

// A tile whose script would run, a way out, or one of the map's own people.
static bool32 EventAt(const struct MapEvents *events, const struct ObjectEventTemplate *people, s32 x, s32 y)
{
    for (u32 i = 0; i < events->coordEventCount; i++)
        if (events->coordEvents[i].x == x && events->coordEvents[i].y == y)
            return TRUE;
    for (u32 i = 0; i < events->warpCount; i++)
        if (events->warps[i].x == x && events->warps[i].y == y)
            return TRUE;
    for (u32 i = 0; i < events->objectEventCount; i++)
    {
        const struct ObjectEventTemplate *t = &people[i];
        if (t->x == x && t->y == y && !FlagGet(t->flagId))
            return TRUE;
    }
    return FALSE;
}

// Search outward from the player, by the player's own collision rules, for a free tile next to
// (toX, toY). Coordinates are the map's, without MAP_OFFSET. Nothing is passed that a walk
// could not pass, so a teleport never skips a part of the story.
static bool32 FindWayBeside(s32 toX, s32 toY, s16 *landX, s16 *landY)
{
    s32 width = gMapHeader.mapLayout->width, height = gMapHeader.mapLayout->height;
    struct ObjectEvent walker = gObjectEvents[gPlayerAvatar.objectEventId];
    u32 first = 0, last = 0;
    bool32 found = FALSE;
    s32 x = walker.currentCoords.x - MAP_OFFSET, y = walker.currentCoords.y - MAP_OFFSET;
    u8 *seen; // the elevation on arrival, plus 1
    u16 *queue;

    if (x < 0 || y < 0 || x >= width || y >= height || toX >= width || toY >= height)
        return FALSE;
    seen = AllocZeroed(width * height);
    queue = Alloc(width * height * sizeof(*queue));
    if (seen != NULL && queue != NULL)
    {
        walker.trackedByCamera = FALSE;
        seen[y * width + x] = walker.currentElevation + 1;
        queue[last++] = y * width + x;
    }
    while (first < last && !found)
    {
        u32 from = queue[first++];
        s32 fromX = from % width, fromY = from / width;
        for (u32 dir = DIR_SOUTH; dir <= DIR_EAST; dir++)
        {
            u32 elevation, collision;
            x = fromX + gDirectionToVectors[dir].x;
            y = fromY + gDirectionToVectors[dir].y;
            if (x < 0 || y < 0 || x >= width || y >= height || seen[y * width + x])
                continue;
            walker.currentCoords.x = fromX + MAP_OFFSET;
            walker.currentCoords.y = fromY + MAP_OFFSET;
            walker.currentMetatileBehavior = MapGridGetMetatileBehaviorAt(fromX + MAP_OFFSET, fromY + MAP_OFFSET);
            walker.currentElevation = seen[from] - 1;
            collision = GetCollisionAtCoords(&walker, x + MAP_OFFSET, y + MAP_OFFSET, dir);
            if ((collision != COLLISION_NONE
              && !(collision == COLLISION_OBJECT_EVENT && HostObjectAt(x + MAP_OFFSET, y + MAP_OFFSET)))
             || MetatileBehavior_IsSurfableWaterOrUnderwater(MapGridGetMetatileBehaviorAt(x + MAP_OFFSET, y + MAP_OFFSET))
             || EventAt(gMapHeader.events, gSaveBlock1Ptr->objectEventTemplates, x, y))
                continue;
            elevation = MapGridGetElevationAt(x + MAP_OFFSET, y + MAP_OFFSET);
            seen[y * width + x] = (elevation == 15 ? walker.currentElevation : elevation) + 1;
            queue[last++] = y * width + x;
            if (abs(x - toX) + abs(y - toY) == 1 && HostNpcs_TileFree(x + MAP_OFFSET, y + MAP_OFFSET))
            {
                *landX = x;
                *landY = y;
                found = TRUE;
                break;
            }
        }
    }
    TRY_FREE_AND_SET_NULL(seen);
    TRY_FREE_AND_SET_NULL(queue);
    return found;
}

#include "data/map_group_count.h"

extern const struct MapHeader *const *const gMapGroups[];

static bool32 Matches(u32 a, u32 b) // elevations a step can join
{
    return a == b || a == 0 || b == 0 || a == 15 || b == 15;
}

static u32 StoredBehavior(const struct MapLayout *layout, u32 metatile)
{
    u32 primary = GetNumMetatilesInPrimary(layout);
    const u16 *attributes = metatile < primary ? layout->primaryTileset->metatileAttributes
                                               : layout->secondaryTileset->metatileAttributes;

    return attributes[metatile < primary ? metatile : metatile - primary] & METATILE_ATTR_BEHAVIOR_MASK;
}

// A map that is not loaded is read as it is stored, without what its scripts change on arrival.
static bool32 StoredTile(const struct MapHeader *header, s32 x, s32 y, u32 *elevation)
{
    const struct MapLayout *layout = header->mapLayout;
    u32 block, behavior;

    if (x < 0 || y < 0 || x >= layout->width || y >= layout->height)
        return FALSE;
    block = layout->map[y * layout->width + x];
    if (UNPACK_COLLISION(block))
        return FALSE;
    behavior = StoredBehavior(layout, UNPACK_METATILE(block));
    *elevation = UNPACK_ELEVATION(block);
    return !MetatileBehavior_IsSurfableWaterOrUnderwater(behavior) && !MetatileBehavior_IsForcedMovementTile(behavior)
        && !MetatileBehavior_IsEastBlocked(behavior) && !MetatileBehavior_IsWestBlocked(behavior)
        && !MetatileBehavior_IsNorthBlocked(behavior) && !MetatileBehavior_IsSouthBlocked(behavior)
        && !MetatileBehavior_IsIsolatedVerticalRail(behavior) && !MetatileBehavior_IsIsolatedHorizontalRail(behavior)
        && !MetatileBehavior_IsVerticalRail(behavior) && !MetatileBehavior_IsHorizontalRail(behavior)
        && !MetatileBehavior_IsBumpySlope(behavior);
}

// Where Fly lands, and the flag that says this trainer has been there on their own.
static const struct { u16 location, flag; } sFlyPlaces[] =
{
    {HEAL_LOCATION_LITTLEROOT_TOWN_BRENDANS_HOUSE, FLAG_VISITED_LITTLEROOT_TOWN},
    {HEAL_LOCATION_OLDALE_TOWN, FLAG_VISITED_OLDALE_TOWN},
    {HEAL_LOCATION_DEWFORD_TOWN, FLAG_VISITED_DEWFORD_TOWN},
    {HEAL_LOCATION_LAVARIDGE_TOWN, FLAG_VISITED_LAVARIDGE_TOWN},
    {HEAL_LOCATION_FALLARBOR_TOWN, FLAG_VISITED_FALLARBOR_TOWN},
    {HEAL_LOCATION_VERDANTURF_TOWN, FLAG_VISITED_VERDANTURF_TOWN},
    {HEAL_LOCATION_PACIFIDLOG_TOWN, FLAG_VISITED_PACIFIDLOG_TOWN},
    {HEAL_LOCATION_PETALBURG_CITY, FLAG_VISITED_PETALBURG_CITY},
    {HEAL_LOCATION_SLATEPORT_CITY, FLAG_VISITED_SLATEPORT_CITY},
    {HEAL_LOCATION_MAUVILLE_CITY, FLAG_VISITED_MAUVILLE_CITY},
    {HEAL_LOCATION_RUSTBORO_CITY, FLAG_VISITED_RUSTBORO_CITY},
    {HEAL_LOCATION_FORTREE_CITY, FLAG_VISITED_FORTREE_CITY},
    {HEAL_LOCATION_LILYCOVE_CITY, FLAG_VISITED_LILYCOVE_CITY},
    {HEAL_LOCATION_MOSSDEEP_CITY, FLAG_VISITED_MOSSDEEP_CITY},
    {HEAL_LOCATION_SOOTOPOLIS_CITY, FLAG_VISITED_SOOTOPOLIS_CITY},
    {HEAL_LOCATION_EVER_GRANDE_CITY, FLAG_VISITED_EVER_GRANDE_CITY},
    {HEAL_LOCATION_EVER_GRANDE_CITY_POKEMON_LEAGUE, FLAG_LANDMARK_POKEMON_LEAGUE},
};

static bool32 HasBeenTo(u32 group, u32 num)
{
    for (u32 i = 0; i < ARRAY_COUNT(sFlyPlaces); i++)
    {
        const struct HealLocation *place = GetHealLocation(sFlyPlaces[i].location);
        if (place->mapGroup == group && place->mapNum == num && FlagGet(sFlyPlaces[i].flag))
            return TRUE;
    }
    return FALSE;
}

// A step off the map at (x, y) enters a town this trainer has been to.
static bool32 LeadsToKnownTown(const struct MapHeader *header, s32 x, s32 y, u32 elevation)
{
    const struct MapLayout *layout = header->mapLayout;
    u32 there;

    for (s32 i = 0; header->connections != NULL && i < header->connections->count; i++)
    {
        const struct MapConnection *connection = &header->connections->connections[i];
        const struct MapHeader *town;
        s32 townX = x - connection->offset, townY = y - connection->offset;

        if (!HasBeenTo(connection->mapGroup, connection->mapNum))
            continue;
        town = Overworld_GetMapHeaderByGroupAndId(connection->mapGroup, connection->mapNum);
        switch (connection->direction)
        {
        case CONNECTION_NORTH:
            if (y != 0)
                continue;
            townY = town->mapLayout->height - 1;
            break;
        case CONNECTION_SOUTH:
            if (y != layout->height - 1)
                continue;
            townY = 0;
            break;
        case CONNECTION_WEST:
            if (x != 0)
                continue;
            townX = town->mapLayout->width - 1;
            break;
        case CONNECTION_EAST:
            if (x != layout->width - 1)
                continue;
            townX = 0;
            break;
        default:
            continue;
        }
        if (StoredTile(town, townX, townY, &there) && Matches(elevation, there))
            return TRUE;
    }
    return FALSE;
}

enum
{
    TILE_NEW,
    TILE_REACHED, // plus the elevation on arrival
    TILE_CLOSED = 0xFE,
    TILE_GOAL,
};

static void CloseTile(u8 *tiles, const struct MapLayout *layout, s32 x, s32 y)
{
    if (x >= 0 && y >= 0 && x < layout->width && y < layout->height)
        tiles[y * layout->width + x] = TILE_CLOSED;
}

// A step there would start a part of the story. Weather and scripts that run on every step are no obstacle.
static bool32 IsArmed(const struct CoordEvent *event)
{
    const u16 *var;

    if (event->script == NULL || event->trigger == TRIGGER_RUN_IMMEDIATELY)
        return FALSE;
    var = GetVarPointer(event->trigger);
    return (var != NULL ? *var : FlagGet(event->trigger)) == event->index;
}

// A trainer who lands at (x, y) can walk, with no field move, to a place they have been to: where Fly
// lands on this map, or a town next to it. So a teleport never strands them or passes a part of the story.
static bool32 WalksToKnownPlace(const struct MapHeader *header, u32 group, u32 num, s32 x, s32 y)
{
    const struct MapEvents *events = header->events;
    s32 width = header->mapLayout->width, height = header->mapLayout->height;
    u32 first = 0, last = 0, elevation;
    bool32 found = FALSE;
    u8 *tiles = AllocZeroed(width * height);
    u16 *queue = Alloc(width * height * sizeof(*queue));

    if (tiles != NULL && queue != NULL && StoredTile(header, x, y, &elevation))
    {
        for (u32 i = 0; i < events->coordEventCount; i++)
        {
            const struct CoordEvent *event = &events->coordEvents[i];
            if (IsArmed(event))
                CloseTile(tiles, header->mapLayout, event->x, event->y);
        }
        for (u32 i = 0; i < events->warpCount; i++)
            CloseTile(tiles, header->mapLayout, events->warps[i].x, events->warps[i].y);
        for (u32 i = 0; i < events->objectEventCount; i++)
        {
            const struct ObjectEventTemplate *object = &events->objectEvents[i];
            if (!FlagGet(object->flagId))
                CloseTile(tiles, header->mapLayout, object->x, object->y);
        }
        for (u32 i = 0; i < ARRAY_COUNT(sFlyPlaces); i++)
        {
            const struct HealLocation *place = GetHealLocation(sFlyPlaces[i].location);
            if (place->mapGroup == group && place->mapNum == num && FlagGet(sFlyPlaces[i].flag))
                tiles[place->y * width + place->x] = TILE_GOAL;
        }
        found = tiles[y * width + x] == TILE_GOAL;
        tiles[y * width + x] = TILE_REACHED + elevation;
        queue[last++] = y * width + x;
    }
    while (first < last && !found)
    {
        u32 from = queue[first++];
        u32 level = tiles[from] - TILE_REACHED;

        x = from % width;
        y = from / width;
        found = LeadsToKnownTown(header, x, y, level);
        for (u32 dir = DIR_SOUTH; dir <= DIR_EAST && !found; dir++)
        {
            s32 toX = x + gDirectionToVectors[dir].x, toY = y + gDirectionToVectors[dir].y;
            u32 to = toY * width + toX;

            if (!StoredTile(header, toX, toY, &elevation) || !Matches(level, elevation)
             || (tiles[to] != TILE_NEW && tiles[to] != TILE_GOAL))
                continue;
            found = tiles[to] == TILE_GOAL;
            tiles[to] = TILE_REACHED + (elevation == 15 ? level : elevation);
            queue[last++] = to;
        }
    }
    TRY_FREE_AND_SET_NULL(tiles);
    TRY_FREE_AND_SET_NULL(queue);
    return found;
}

static bool32 IsPlazaMap(u32 group, u32 num)
{
    return group == MAP_GROUP(MAP_LITTLEROOT_TOWN_TEST_AREA) && num == MAP_NUM(MAP_LITTLEROOT_TOWN_TEST_AREA);
}

// The outdoor maps that Fly and Teleport allow, and the Plaza's lobby: checked-in rentals stay
// on the court, and Safari Balls in the Safari Zone.
static bool32 TeleportMap(const struct MapHeader *header, u32 group, u32 num, s32 y)
{
    if (IsPlazaMap(group, num))
        return y >= PLAZA_LOBBY_Y;
    return Overworld_MapTypeAllowsTeleportAndFly(header->mapType) && !header->mapLayout->isFrlg
        && header->regionMapSectionId != MAPSEC_SAFARI_ZONE;
}

static bool32 FindStoredTileBeside(const struct MapHeader *header, s32 toX, s32 toY, s16 *landX, s16 *landY)
{
    u32 there, elevation;

    if (!StoredTile(header, toX, toY, &there))
        return FALSE;
    for (u32 dir = DIR_SOUTH; dir <= DIR_EAST; dir++)
    {
        s32 x = toX + gDirectionToVectors[dir].x, y = toY + gDirectionToVectors[dir].y;
        if (StoredTile(header, x, y, &elevation) && Matches(there, elevation)
         && !EventAt(header->events, header->events->objectEvents, x, y))
        {
            *landX = x;
            *landY = y;
            return TRUE;
        }
    }
    return FALSE;
}

static enum HostStatus TeleportAway(u32 group, u32 num, s32 toX, s32 toY, s16 *x, s16 *y)
{
    const struct MapHeader *header;

    if (group >= MAP_GROUPS_COUNT || num >= MAP_GROUP_COUNT[group] || !IsMapBuilt(group, num))
        return HOST_INVALID;
    header = Overworld_GetMapHeaderByGroupAndId(group, num);
    if (!TeleportMap(&gMapHeader, gSaveBlock1Ptr->location.mapGroup, gSaveBlock1Ptr->location.mapNum, gSaveBlock1Ptr->pos.y)
     || PlazaActive() || GetSafariZoneFlag() || !CheckFollowerNPCFlag(FOLLOWER_NPC_FLAG_CAN_LEAVE_ROUTE))
        return HOST_BAD_STATE;
    if (!TeleportMap(header, group, num, toY) || !FindStoredTileBeside(header, toX, toY, x, y)
     || !TeleportMap(header, group, num, *y)
     || (!IsPlazaMap(group, num) && !WalksToKnownPlace(header, group, num, *x, *y))) // the Plaza has its own way back
        return HOST_INVALID;
    Overworld_ResetStateAfterTeleport();
    return HOST_OK;
}

static bool32 FieldOpen(void)
{
    return gMain.callback2 == CB2_Overworld && !ArePlayerFieldControlsLocked() && !ScriptContext_IsEnabled()
        && gPlazaExhibition.state == PLAZA_EXHIBITION_NONE;
}

static bool32 FieldFree(void)
{
    return FieldOpen() && IsPlayerStandingStill();
}

u32 HostNpcs_Teleport(const u8 *p, u8 *reply, u16 *replyLen)
{
    s32 toX = ReadS16(&p[4]), toY = ReadS16(&p[6]);
    s16 x = gSaveBlock1Ptr->pos.x, y = gSaveBlock1Ptr->pos.y;

    if (p[2] || p[3] || toX < 0 || toY < 0)
        return HOST_INVALID;
    if (!FieldFree() || TestPlayerAvatarFlags(PLAYER_AVATAR_FLAG_SURFING | PLAYER_AVATAR_FLAG_UNDERWATER))
        return HOST_BAD_STATE;
    if (p[0] != gSaveBlock1Ptr->location.mapGroup || p[1] != gSaveBlock1Ptr->location.mapNum)
    {
        enum HostStatus status = TeleportAway(p[0], p[1], toX, toY, &x, &y);
        if (status != HOST_OK)
            return status;
        SetWarpDestination(p[0], p[1], WARP_ID_NONE, x, y);
        DoTeleportTileWarp();
    }
    else if (abs(x - toX) + abs(y - toY) != 1)
    {
        if (!FindWayBeside(toX, toY, &x, &y))
            return HOST_INVALID;
        SetWarpDestination(p[0], p[1], WARP_ID_NONE, x, y);
        DoTeleportTileWarp();
    }
    memcpy(reply, p, HOST_TELEPORT_SIZE);
    reply[4] = x;
    reply[5] = x >> 8;
    reply[6] = y;
    reply[7] = y >> 8;
    *replyLen = HOST_TELEPORT_SIZE;
    return HOST_OK;
}

#define tState data[0]

// The script has locked the field. The NPC finishes its step and turns to the player,
// then the host supplies the text through the platform exchange.
static void Task_Talk(u8 taskId)
{
    struct ObjectEvent *object = &gObjectEvents[gSelectedObjectEvent];

    switch (gTasks[taskId].tState)
    {
    case 0:
        if (object->heldMovementActive && !object->heldMovementFinished)
            break;
        ObjectEventClearHeldMovementIfActive(object);
        ObjectEventSetHeldMovement(object, GetFaceDirectionMovementAction(GetOppositeDirection(gSpecialVar_Facing)));
        gTasks[taskId].tState++;
        break;
    case 1:
        if (!object->heldMovementFinished)
            break;
        ObjectEventClearHeldMovementIfActive(object);
        gTasks[taskId].tState++;
        break;
    case 2:
        if (HostPlatform_Offered(HOST_OFFER_NPC) && HostPlatform_Open(HOST_EXCHANGE_NPC))
        {
            HostDialog_Begin();
            gTasks[taskId].tState++;
            break;
        }
        DestroyTask(taskId);
        ScriptContext_Enable();
        break;
    case 3:
        if (HostDialog_Run() == HOST_DIALOG_RUNNING)
            break;
        ClearDialogWindowAndFrame(0, TRUE);
        DestroyTask(taskId);
        ScriptContext_Enable();
        break;
    }
}

void HostNpcs_Talk(void)
{
    u32 taskId = CreateTask(Task_Talk, 80);
    if (sNpcs.talkId == 0) // the host's own call has nobody to turn around
        gTasks[taskId].tState = 2;
}

static struct ObjectEvent *FindCaller(void)
{
    for (u32 i = 0; i < HOST_NPC_SLOTS; i++)
        if (sNpcs.caller && sNpcs.slots[i].drawn == sNpcs.caller && FindObject(i) != NULL)
            return FindObject(i);
    return NULL;
}

static bool32 StepOver(struct ObjectEvent *object)
{
    if (object->heldMovementActive && !object->heldMovementFinished)
        return FALSE;
    ObjectEventClearHeldMovementIfActive(object);
    return TRUE;
}

static void TurnTo(struct ObjectEvent *object, const struct ObjectEvent *other)
{
    ObjectEventSetHeldMovement(object, GetFaceDirectionMovementAction(GetDirectionToFace(
        object->currentCoords.x, object->currentCoords.y, other->currentCoords.x, other->currentCoords.y)));
}

#define tSteps data[1]

// As a trainer who sees the player (src/trainer_see.c), but around corners, and the caller may be
// blocked or somewhere else on the map: then the question comes from where they are.
static void Task_Approach(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    struct ObjectEvent *player = &gObjectEvents[gPlayerAvatar.objectEventId], *caller = FindCaller(), *marked = player;
    s32 dx = 0, dy = 0;

    if (caller != NULL)
    {
        dx = player->currentCoords.x - caller->currentCoords.x;
        dy = player->currentCoords.y - caller->currentCoords.y;
        if (abs(dx) > 7 || dy > 5 || dy < -4)
            caller = NULL; // off the screen
        else if (dy <= 3)
            marked = caller; // further up, the icon would be off the screen
    }
    switch (task->tState)
    {
    case 0:
        if (caller != NULL)
        {
            if (!StepOver(caller))
                break;
            TurnTo(caller, player);
        }
        ObjectEventGetLocalIdAndMap(marked, &gFieldEffectArguments[0], &gFieldEffectArguments[1], &gFieldEffectArguments[2]);
        FieldEffectStart(FLDEFF_EXCLAMATION_MARK_ICON);
        PlaySE(SE_PIN);
        task->tState++;
        break;
    case 1:
        if (!FieldEffectActiveListContains(FLDEFF_EXCLAMATION_MARK_ICON))
            task->tState++;
        break;
    case 2:
        if (caller != NULL)
        {
            if (!StepOver(caller))
                break;
            if (abs(dx) + abs(dy) > 1 && task->tSteps < HOST_CALL_STEPS && StepToward(caller, dx, dy, 1))
            {
                task->tSteps++;
                break;
            }
            TurnTo(caller, player);
            ObjectEventClearHeldMovementIfActive(player);
            TurnTo(player, caller);
        }
        task->tState++;
        break;
    case 3:
        if (caller != NULL && !(StepOver(caller) && StepOver(player)))
            break;
        DestroyTask(taskId);
        ScriptContext_Enable();
        break;
    }
}

void HostNpcs_Approach(void)
{
    CreateTask(Task_Approach, 80);
}

u32 HostNpcs_Call(const u8 *p, u8 *reply, u16 *replyLen)
{
    if (p[1] || p[2] || p[3])
        return HOST_INVALID;
    if (!FieldOpen() || !HostPlatform_Offered(HOST_OFFER_NPC))
        return HOST_BAD_STATE;
    sNpcs.caller = p[0];
    sNpcs.calling = TRUE;
    sNpcs.calledAt = gMain.vblankCounter1;
    return HOST_OK;
}

// The field's input handling comes here once it has found nothing to start on the player's tile,
// so a warp or a script there is never skipped.
bool32 HostNpcs_StartCall(void)
{
    if (!sNpcs.calling)
        return FALSE;
    if (gMain.vblankCounter1 - sNpcs.calledAt > HOST_CALL_WAIT || !HostPlatform_Offered(HOST_OFFER_NPC))
    {
        sNpcs.calling = FALSE;
        return FALSE;
    }
    if (!FieldFree() || TestPlayerAvatarFlags(PLAYER_AVATAR_FLAG_FORCED_MOVE)
     || MetatileBehavior_IsForcedMovementTile(gObjectEvents[gPlayerAvatar.objectEventId].currentMetatileBehavior))
        return FALSE;
    sNpcs.calling = FALSE;
    sNpcs.talkId = 0;
    ScriptContext_SetupScript(HostNpcs_EventScript_Call);
    LockPlayerFieldControls();
    return TRUE;
}

STATIC_ASSERT(HOST_SAVE_REPLY == 8 * (1 + NUM_SECTORS_PER_SLOT) && HOST_SAVE_REPLY <= HOST_REPLY_PAYLOAD, HostSaveFitsReply);

static void SavePart(u8 *dst, const void *data, u32 size)
{
    u32 part[2] = {(uintptr_t)data - (uintptr_t)&gHostMailbox, size};
    memcpy(dst, part, sizeof(part));
}

u32 HostNpcs_Save(const u8 *payload, u8 *reply, u16 *replyLen)
{
    if (!FieldFree() || gDifferentSaveFile)
        return HOST_BAD_STATE;
    SaveMapView();
    UpdateSaveAddresses();
    CopyPartyAndObjectsToSave();
    SavePart(reply, gSaveBlock3Ptr, sizeof(*gSaveBlock3Ptr));
    for (u32 i = 0; i < NUM_SECTORS_PER_SLOT; i++)
        SavePart(&reply[8 * (i + 1)], gRamSaveSectorLocations[i].data, gRamSaveSectorLocations[i].size);
    *replyLen = HOST_SAVE_REPLY;
    return HOST_OK;
}

// Add 16 pixels per tile, and 8 more to reach a trainer's middle and feet.
bool32 HostNpcs_Origin(s16 *x, s16 *y)
{
    if (gMain.callback2 != CB2_Overworld || gSaveBlock1Ptr == NULL)
        return FALSE;
    SetSpritePosToMapCoords(MAP_OFFSET, MAP_OFFSET, x, y);
    *x += gSpriteCoordOffsetX;
    *y += gSpriteCoordOffsetY;
    return TRUE;
}

#endif // HOST_INTERFACE || TESTING
