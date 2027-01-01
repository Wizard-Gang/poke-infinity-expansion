#ifndef GUARD_HOST_CABLE_H
#define GUARD_HOST_CABLE_H

#include "battle.h"
#include "link.h"

// The link cable of a host build. While it is plugged in, link.c hands its commands to these two
// rings instead of the serial port, and everything above that (blocks, link players, the link
// battle) runs unchanged. The host only carries commands from one game's `out` to the other
// game's `in`, in order and without gaps. Counts run from HostCable_Plug and never wrap in a match.
#define HOST_CABLE_COMMANDS 64 // a power of two

struct HostCableRing
{
    u32 written;  // commands put into this ring
    u32 taken;    // commands taken out of the other ring
    u16 commands[HOST_CABLE_COMMANDS][CMD_LENGTH];
};

struct HostCable
{
    struct HostCableRing out; // only the engine writes this
    struct HostCableRing in;  // only the host writes this, after HostCable_Plug has cleared it
};

// CABLE 0x002D, len 0: s32 offset of `out` from the mailbox, s32 offset of `in`, u16 commands in a
// ring, u16 bytes in a command. HOST_BAD_STATE while no cable is plugged in: a duel's MATCH plugs
// it in, and its FINISH or ABORT takes it out. Also while an agent is at the other end.
#define HOST_CABLE_REPLY 12

#if HOST_INTERFACE || TESTING
extern struct HostCable gHostCable;
void HostCable_Plug(u32 id); // id 0 is the link master: its game runs the battle
void HostCable_Unplug(void);
bool32 HostCable_Active(void);
u32 HostCable_Id(void);
u32 HostCable_Command(const u8 *payload, u8 *reply, u16 *replyLen);
// host_agent.c: a rival without a game, at the other end of this game's own cable.
void HostAgent_Plug(const u8 *name); // after HostCable_Plug, which leaves NULL
bool32 HostAgent_Active(void);
bool32 HostAgent_Step(u32 heard);
bool32 HostAgent_Speaks(enum BattlerId battler, u32 bufferId, u32 size, const u8 *data);
// host_link_state.c: the master keeps the other game's copy of the battle up to date.
void HostLinkState_Reset(void);
void HostLinkState_Send(enum BattlerId battler);
bool32 HostLinkState_Receive(enum BattlerId battler, const u8 *block);
// HostLinkShow_Send is in battle_controllers.h.
bool32 HostLinkShow_Receive(enum BattlerId battler, const u8 *show);
void HostCable_Run(void); // once a frame, in place of LinkMain1 and LinkMain2
#endif

#endif // GUARD_HOST_CABLE_H
