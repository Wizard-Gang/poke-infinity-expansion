#include "global.h"
#include "host_interface.h"
#include "host_cable.h"
#include "link.h"
#include "main.h"

#if HOST_INTERFACE || TESTING

// A serial cable moves one command a frame. Nothing limits this one, so a block does not hold the
// battle up for as many frames as it has commands.
#define STEPS_PER_FRAME 24

EWRAM_DATA struct HostCable gHostCable = {0};
static EWRAM_DATA struct
{
    bool8 active;
    u8 id;
    u32 echoWritten, echoTaken;
    u16 echo[HOST_CABLE_COMMANDS][CMD_LENGTH]; // a game also receives what it sends
} sCable = {0};

void HostCable_Plug(u32 id)
{
    memset(&gHostCable, 0, sizeof(gHostCable));
    memset(&sCable, 0, sizeof(sCable));
    gWirelessCommType = 0;
    sCable.id = id;
    sCable.active = TRUE;
    HostAgent_Plug(NULL);
}

void HostCable_Unplug(void)
{
    if (sCable.active && IsLinkOpen())
        CloseLink();
    sCable.active = FALSE;
    HostAgent_Plug(NULL);
    gLinkStatus = 0;
}

bool32 HostCable_Active(void)
{
    return sCable.active;
}

u32 HostCable_Id(void)
{
    return sCable.id;
}

u32 HostCable_Command(const u8 *payload, u8 *reply, u16 *replyLen)
{
    u32 at[2] = {(uintptr_t)&gHostCable.out - (uintptr_t)&gHostMailbox, (uintptr_t)&gHostCable.in - (uintptr_t)&gHostMailbox};
    u16 size[2] = {HOST_CABLE_COMMANDS, sizeof(gHostCable.out.commands[0])};

    if (!sCable.active || HostAgent_Active())
        return HOST_BAD_STATE;
    memcpy(reply, at, sizeof(at));
    memcpy(&reply[sizeof(at)], size, sizeof(size));
    *replyLen = HOST_CABLE_REPLY;
    return HOST_OK;
}

// The next block may not overwrite one the game has yet to read: it waits in its ring.
static bool32 Take(u32 player, const u16 *command, bool32 any)
{
    if (!any || (command[0] == LINKCMD_INIT_BLOCK && gBlockReceivedStatus[player]))
    {
        memset(gRecvCmds[player], 0, sizeof(gRecvCmds[player]));
        return FALSE;
    }
    memcpy(gRecvCmds[player], command, sizeof(gRecvCmds[player]));
    return TRUE;
}

static bool32 Exchange(void)
{
    struct HostCableRing *out = &gHostCable.out;
    const volatile struct HostCableRing *in = &gHostCable.in;
    u32 slot, moved = 0;

    if (gSendCmd[0] != 0) // LINKCMD_NONE is another number, and nothing sends it
    {
        slot = out->written % HOST_CABLE_COMMANDS;
        memcpy(out->commands[slot], gSendCmd, sizeof(gSendCmd));
        memcpy(sCable.echo[sCable.echoWritten++ % HOST_CABLE_COMMANDS], gSendCmd, sizeof(gSendCmd));
        *(volatile u32 *)&out->written = out->written + 1;
        moved = 1;
    }
    memset(gRecvCmds, 0, sizeof(gRecvCmds));
    if (Take(sCable.id, sCable.echo[sCable.echoTaken % HOST_CABLE_COMMANDS], sCable.echoTaken != sCable.echoWritten))
        sCable.echoTaken++, moved = 1;
    slot = out->taken % HOST_CABLE_COMMANDS;
    if (Take(sCable.id ^ 1, (const u16 *)in->commands[slot], out->taken != in->written))
        out->taken++, moved = 1;
    return moved;
}

void HostCable_Run(void)
{
    gLinkStatus = sCable.id | (2 << LINK_STAT_PLAYER_COUNT_SHIFT) | LINK_STAT_CONN_ESTABLISHED | (sCable.id == 0 ? LINK_STAT_MASTER : 0);
    for (u32 i = 0; i < STEPS_PER_FRAME && IsLinkOpen(); i++)
    {
        // With either ring full the command stays in gSendCmd, and the link waits with it.
        if (gHostCable.out.written - *(volatile u32 *)&gHostCable.in.taken >= HOST_CABLE_COMMANDS
         || sCable.echoWritten - sCable.echoTaken >= HOST_CABLE_COMMANDS)
            break;
        bool32 moved = HostAgent_Step(sCable.echoTaken);
        moved |= Exchange();
        LinkMain2(&gMain.heldKeys);
        if (!moved && gLinkCallback == NULL)
            break;
    }
}

#endif
