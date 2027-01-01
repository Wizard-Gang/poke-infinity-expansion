#include "global.h"
#include "battle.h"
#include "battle_controllers.h"
#include "battle_util.h"
#include "host_cable.h"
#include "link.h"
#include "main.h"
#include "task.h"
#include "test/test.h"

// The other end answers each block with the same block, as the World's agents do.
static void Mirror(void)
{
    struct HostCable *c = &gHostCable;

    for (; c->in.taken != c->out.written; c->in.taken++)
    {
        const u16 *command = c->out.commands[c->in.taken % HOST_CABLE_COMMANDS];
        if (command[0] == LINKCMD_INIT_BLOCK || command[0] == LINKCMD_CONT_BLOCK || command[0] == LINKCMD_READY_CLOSE_LINK)
            memcpy(c->in.commands[c->in.written++ % HOST_CABLE_COMMANDS], command, CMD_LENGTH * 2);
    }
}

static void Frames(u32 n)
{
    while (n--)
    {
        RunTasks(); // OpenLink's own task
        HostCable_Run();
        Mirror();
    }
}

TEST("Host cable: link players, blocks in order and the close pass between two games")
{
    u8 data[200];

    for (u32 i = 0; i < sizeof(data); i++)
        data[i] = i * 7;
    HostCable_Plug(0);
    OpenLink();
    Frames(10);
    EXPECT(gReceivedRemoteLinkPlayers);
    EXPECT_EQ(GetLinkPlayerCount(), 2);
    EXPECT(IsLinkMaster());

    EXPECT(SendBlock(0, data, sizeof(data)));
    Frames(4);
    EXPECT(IsLinkTaskFinished());
    EXPECT_EQ(GetBlockReceivedStatus(), 3);
    EXPECT_EQ(memcmp(gBlockRecvBuffer[1], data, sizeof(data)), 0);

    // Another block waits until the first has been read.
    data[0] = 99;
    EXPECT(SendBlock(0, data, sizeof(data)));
    Frames(4);
    EXPECT_EQ(((u8 *)gBlockRecvBuffer[1])[0], 0);
    ResetBlockReceivedFlags();
    Frames(4);
    EXPECT_EQ(GetBlockReceivedStatus(), 3);
    EXPECT_EQ(((u8 *)gBlockRecvBuffer[1])[0], 99);

    SetCloseLinkCallback();
    Frames(4);
    EXPECT(!gReceivedRemoteLinkPlayers);
    HostCable_Unplug();
    EXPECT(!HostCable_Active());
}

TEST("Host cable: a command waits for this game even when the other one has finished it")
{
    u32 flags = gBattleTypeFlags, exec = gBattleControllerExecFlags, id;

    PARAMETRIZE { id = 0; }
    PARAMETRIZE { id = 1; }
    HostCable_Plug(id);
    gBattleTypeFlags = BATTLE_TYPE_LINK;
    gBattleControllerExecFlags = 0;
    MarkBattleControllerActiveForPlayer(B_BATTLER_0, 0);
    MarkBattleControllerActiveForPlayer(B_BATTLER_0, 1);
    MarkBattleControllerIdleForPlayer(B_BATTLER_0, id ^ 1);
    EXPECT(HasBattleControllerCommand(B_BATTLER_0));
    EXPECT(!HasBattleControllerCommand(B_BATTLER_1));
    MarkBattleControllerIdleForPlayer(B_BATTLER_0, id);
    EXPECT(!HasBattleControllerCommand(B_BATTLER_0));
    HostCable_Unplug();
    gBattleTypeFlags = flags;
    gBattleControllerExecFlags = exec;
}
