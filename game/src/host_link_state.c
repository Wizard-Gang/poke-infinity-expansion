#include "global.h"
#include "battle.h"
#include "battle_controllers.h"
#include "battle_gfx_sfx_util.h"
#include "battle_interface.h"
#include "battle_main.h"
#include "host_cable.h"
#include "main.h"
#include "plaza_exhibition.h"
#include "pokemon.h"

#if HOST_INTERFACE || TESTING

// Only the link master runs the battle. The other game is told what to show, but its own menus read
// more than that: Mega and Z-Moves on offer, stat stages, forms, weather, timers. The master sends
// what has changed of it ahead of each controller command, as runs of bytes against the last copy.

#define STATE_BLOCK  240 // with the link buffer's header and padding this still fits one SendBlock
#define STATE_SHADOW 2560
#define STATE_BATTLERS 2
#define STATE_GAP    4   // a run ends after this many bytes that are the same

struct StatePart
{
    void *data;
    u16 size;
    bool16 sides; // an array of two by side: the other game has them the other way round
};

static EWRAM_DATA u8 sShadow[STATE_SHADOW] = {0};
static EWRAM_DATA bool8 sSent = FALSE;

#define SAME(field, count)  {(field), sizeof((field)[0]) * (count), FALSE}
#define WHOLE(field)        {&(field), sizeof(field), FALSE}
#define BY_SIDE(field)      {(field), sizeof((field)[0]) * NUM_BATTLE_SIDES, TRUE}

static bool32 GetPart(u32 index, struct StatePart *part)
{
    const struct StatePart parts[] =
    {
        SAME(gBattleMons, STATE_BATTLERS),
        WHOLE(gBattleWeather),
        WHOLE(gFieldStatuses),
        WHOLE(gFieldTimers),
        WHOLE(gBattleTurnCounter),
        WHOLE(gBattleResults.battleTurnCounter),
        SAME(&gPlazaExhibition.battle.endReason, offsetof(struct PlazaBattle, gone) - offsetof(struct PlazaBattle, endReason)),
        SAME(gBattleStruct->choicedMove, STATE_BATTLERS),
        SAME(gLastMoves, STATE_BATTLERS),
        WHOLE(gBattleStruct->weatherDuration),
        WHOLE(gBattleStruct->weatherDurationTotal),
        SAME(gBattleStruct->zmove.possibleZMoves, STATE_BATTLERS),
        SAME(gBattleStruct->zmove.baseMoves, STATE_BATTLERS),
        SAME(gBattleStruct->gimmick.usableGimmick, STATE_BATTLERS),
        WHOLE(gBattleStruct->gimmick.activatedThisTurn),
        SAME(gBattleStruct->gimmick.activated, STATE_BATTLERS),
        BY_SIDE(gBattleStruct->gimmick.activeGimmick),
        BY_SIDE(gBattleStruct->partyState),
        BY_SIDE(gBattleStruct->hazardsQueue),
        BY_SIDE(gBattleStruct->numHazards),
        BY_SIDE(gSideStatuses),
        BY_SIDE(gSideTimers),
        BY_SIDE(gParties),
    };

    if (index >= ARRAY_COUNT(parts))
        return FALSE;
    *part = parts[index];
    return TRUE;
}

// An open party screen holds the party in its own order.
static bool32 PartiesInOrder(void)
{
    return gMain.callback2 == BattleMainCB2;
}

void HostLinkState_Reset(void)
{
    sSent = FALSE;
}

static void Flush(enum BattlerId battler, u8 *block, u32 *used)
{
    if (*used > 1)
    {
        block[0] = *used;
        PrepareBufferDataTransferLink(battler, B_COMM_STATE, *used, block);
    }
    *used = 1;
}

// The block starts with its length. A run is a u16 position over all the parts, a u8 length and the bytes.
void HostLinkState_Send(enum BattlerId battler)
{
    u8 block[STATE_BLOCK];
    u32 used = 1, base = 0;
    struct StatePart part;

    if (!HostCable_Active() || HostAgent_Active() || !HasAnyBattleFlags(BATTLE_TYPE_IS_MASTER) || !PartiesInOrder())
        return;
    for (u32 index = 0; GetPart(index, &part); base += part.size, index++)
    {
        const u8 *now = part.data;
        u8 *old = &sShadow[base];

        assertf(base + part.size <= STATE_SHADOW, "the link state is too large");
        for (u32 i = 0; i < part.size;)
        {
            u32 end, last, room;

            if (sSent && now[i] == old[i])
            {
                i++;
                continue;
            }
            if (used + 4 > STATE_BLOCK)
                Flush(battler, block, &used);
            room = min(part.size - i, STATE_BLOCK - used - 3);
            for (end = last = 1; end < room && end - last < STATE_GAP; end++)
            {
                if (!sSent || now[i + end] != old[i + end])
                    last = end + 1;
            }
            block[used++] = base + i;
            block[used++] = (base + i) >> 8;
            block[used++] = last;
            memcpy(&block[used], &now[i], last);
            memcpy(&old[i], &now[i], last);
            used += last;
            i += last;
        }
    }
    Flush(battler, block, &used);
    sSent = TRUE;
}

// FALSE while this game still acts on what came before: the block waits, as a command would.
bool32 HostLinkState_Receive(enum BattlerId battler, const u8 *block)
{
    struct StatePart part;
    u32 index = 0, base = 0;

    if (HasAnyBattleFlags(BATTLE_TYPE_IS_MASTER))
        return TRUE; // a game also receives what it sends
    if (IsBattleControllerActiveOnLocal(battler) || !PartiesInOrder())
        return FALSE;
    GetPart(0, &part);
    for (u32 at = 1; at + 3 < block[0];) // in order of position
    {
        u32 position = block[at] | (block[at + 1] << 8), size = block[at + 2];

        at += 3;
        while (position >= base + part.size)
        {
            base += part.size;
            if (!GetPart(++index, &part))
                return TRUE;
        }
        for (u32 i = 0; i < size; i++)
        {
            u32 to = position - base + i;
            if (part.sides)
                to = (to + part.size / 2) % part.size;
            ((u8 *)part.data)[to] = block[at + i];
        }
        at += size;
    }
    return TRUE;
}

struct LinkShow
{
    u16 value;
    u8 kind;
    bool8 fixed; // an ability pop-up stays until the script ends it
};

void HostLinkShow_Send(u32 kind, enum BattlerId battler, u32 value)
{
    struct LinkShow show = {value, kind, gBattleScripting.fixedPopup};

    if (!HostCable_Active() || HostAgent_Active() || !HasAnyBattleFlags(BATTLE_TYPE_LINK))
        return;
    if ((kind == HOST_LINK_ABILITY || kind == HOST_LINK_ABILITY_CHANGE) && gBattleScripting.abilityPopupOverwrite)
        show.value = gBattleScripting.abilityPopupOverwrite;
    HostLinkState_Send(battler); // names and health boxes read it
    PrepareBufferDataTransferLink(battler, B_COMM_SHOW, sizeof(show), (u8 *)&show);
}

// FALSE to wait, as above: the last pop-up on that side may still be sliding out.
bool32 HostLinkShow_Receive(enum BattlerId battler, const u8 *data)
{
    struct LinkShow show;

    if (HasAnyBattleFlags(BATTLE_TYPE_IS_MASTER))
        return TRUE;
    if (IsBattleControllerActiveOnLocal(battler) || gMain.callback2 != BattleMainCB2)
        return FALSE;
    memcpy(&show, data, sizeof(show));
    gBattleScripting.fixedPopup = show.fixed;
    switch (show.kind)
    {
    case HOST_LINK_ABILITY:
    case HOST_LINK_ITEM:
        if (gBattleStruct->battlerState[battler].activeAbilityPopUps)
        {
            DestroyAbilityPopUp(battler);
            return FALSE;
        }
        if (show.kind == HOST_LINK_ABILITY)
        {
            CreateAbilityPopUp(battler, show.value, FALSE);
        }
        else
        {
            gLastUsedItem = show.value;
            CreateItemPopUp(battler);
        }
        break;
    case HOST_LINK_ABILITY_CHANGE:
        if (gBattleStruct->battlerState[battler].activeAbilityPopUps)
        {
            gBattleScripting.abilityPopupOverwrite = show.value;
            UpdateAbilityPopup(battler);
            gBattleScripting.abilityPopupOverwrite = ABILITY_NONE;
        }
        break;
    case HOST_LINK_ABILITY_END:
        for (enum BattlerId i = 0; i < gBattlersCount; i++)
            DestroyAbilityPopUp(i);
        break;
    case HOST_LINK_HEALTHBOX:
        UpdateHealthboxAttribute(gHealthboxSpriteIds[battler], GetBattlerMon(battler), show.value);
        if (show.value == HEALTHBOX_ALL && !IsOnPlayerSide(battler))
            SetBattlerShadowSpriteCallback(battler, gBattleMons[battler].species);
        break;
    }
    return TRUE;
}

#endif
