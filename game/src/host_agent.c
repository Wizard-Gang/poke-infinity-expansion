#include "global.h"
#include "battle.h"
#include "battle_controllers.h"
#include "host_cable.h"
#include "link.h"
#include "pokemon.h"
#include "string_util.h"
#include "constants/characters.h"

#if HOST_INTERFACE || TESTING

// A World agent has no game of its own. When a player fights one, this is the other end of the
// cable: it reads the ring this game writes and writes the ring this game reads, as a second game
// would. It says yes to every command, since the player's game shows the battle, and gives the three
// choices of its side to the handlers a trainer's Pokémon use (battle_controller_opponent.c).

#define AGENT_ID 1       // the player's game is the link master
#define ROOM_TO_ANSWER 24 // commands; the longest answer is two Pokémon

// A battle message, as PrepareBufferDataTransferLink lays it out.
struct LinkMessage
{
    u8 kind, battler, attacker, target;
    u16 size;
    u8 absent, effect;
    u8 data[BLOCK_BUFFER_SIZE - 8];
};

// The blocks of a link battle, in order. Messages follow until the link closes.
enum
{
    BLOCK_LINK_PLAYER,
    BLOCK_HEADER,
    BLOCK_PARTY,
    BLOCK_RNG_SEED = BLOCK_PARTY + PARTY_SIZE / 2,
    BLOCK_MESSAGE,
};

static EWRAM_DATA struct
{
    bool8 on;
    bool8 choosing;
    u16 size, at;  // of the block that is coming in
    u32 blocks;
    u8 name[PLAYER_NAME_LENGTH + 1];
    u16 block[BLOCK_BUFFER_SIZE / 2];
} ALIGNED(4) sAgent = {0};

void HostAgent_Plug(const u8 *name)
{
    memset(&sAgent, 0, sizeof(sAgent));
    if (name == NULL)
        return;
    StringCopyN(sAgent.name, name, PLAYER_NAME_LENGTH);
    sAgent.name[PLAYER_NAME_LENGTH] = EOS;
    sAgent.on = TRUE;
}

bool32 HostAgent_Active(void)
{
    return sAgent.on;
}

static void SendCommand(const u16 *command)
{
    struct HostCableRing *in = &gHostCable.in;

    memcpy(in->commands[in->written % HOST_CABLE_COMMANDS], command, sizeof(in->commands[0]));
    in->written++;
}

static void SendOwnBlock(const void *block, u32 size)
{
    u16 command[CMD_LENGTH] = {LINKCMD_INIT_BLOCK, size, AGENT_ID + 0x80};

    SendCommand(command);
    command[0] = LINKCMD_CONT_BLOCK;
    for (u32 at = 0; at < size; at += (CMD_LENGTH - 1) * 2)
    {
        memset(&command[1], 0, (CMD_LENGTH - 1) * 2);
        memcpy(&command[1], (const u8 *)block + at, min(size - at, (CMD_LENGTH - 1) * 2));
        SendCommand(command);
    }
}

static void SendMessage(enum BattlerId battler, u32 kind, const u8 *data, u32 size)
{
    struct LinkMessage message = {.kind = kind, .battler = battler, .size = size - size % 4 + 4};

    memcpy(message.data, data, size);
    SendOwnBlock(&message, offsetof(struct LinkMessage, data) + message.size);
}

// While the agent chooses, what its handler tells the engine goes over the cable.
bool32 HostAgent_Speaks(enum BattlerId battler, u32 bufferId, u32 size, const u8 *data)
{
    if (!sAgent.choosing || bufferId != B_COMM_TO_ENGINE)
        return FALSE;
    SendMessage(battler, bufferId, data, size);
    return TRUE;
}

static void ChooseDone(enum BattlerId battler)
{
}

static bool32 IsChoice(u32 command)
{
    return command == CONTROLLER_CHOOSEACTION || command == CONTROLLER_CHOOSEMOVE || command == CONTROLLER_CHOOSEPOKEMON;
}

// This game's own controller for the battler may be busy with the same command, so it gets its
// buffer back untouched.
static void Choose(enum BattlerId battler, const u8 *data, u32 size)
{
    u8 *buffer = gBattleResources->bufferA[battler], saved[BLOCK_BUFFER_SIZE];
    void (*endFunc)(enum BattlerId battler) = gBattlerControllerEndFuncs[battler];
    enum BattlerId target = gBattlerTarget;

    memcpy(saved, buffer, size);
    memcpy(buffer, data, size);
    gBattlerControllerEndFuncs[battler] = ChooseDone;
    sAgent.choosing = TRUE;
    OpponentHandleChoice(battler);
    sAgent.choosing = FALSE;
    gBattlerControllerEndFuncs[battler] = endFunc;
    gBattlerTarget = target;
    memcpy(buffer, saved, size);
}

static void ReadBlock(void)
{
    const struct LinkMessage *message = (const struct LinkMessage *)sAgent.block;
    u8 id[4] = {AGENT_ID};

    switch (sAgent.blocks)
    {
    case BLOCK_LINK_PLAYER:
    {
        struct LinkPlayerBlock *block = (struct LinkPlayerBlock *)sAgent.block;
        block->linkPlayer.id = AGENT_ID;
        block->linkPlayer.trainerId ^= 1;
        StringCopy(block->linkPlayer.name, sAgent.name);
        SendOwnBlock(block, sizeof(*block));
        break;
    }
    case BLOCK_PARTY ... BLOCK_RNG_SEED - 1:
        SendOwnBlock(&gParties[B_TRAINER_OPPONENT_A][(sAgent.blocks - BLOCK_PARTY) * 2], sizeof(struct Pokemon) * 2);
        break;
    case BLOCK_HEADER: // the same version, and three healthy Pokémon too
    case BLOCK_RNG_SEED:
        SendOwnBlock(sAgent.block, sAgent.size);
        break;
    default:
        if (message->kind != B_COMM_TO_CONTROLLER)
            return;
        if (message->battler == B_BATTLER_1 && IsChoice(message->data[0]))
            Choose(message->battler, message->data, message->size);
        SendMessage(message->battler, B_COMM_CONTROLLER_IS_DONE, id, sizeof(id));
        return;
    }
    sAgent.blocks++;
}

// Takes one command. `heard` is how many of its own commands this game has worked through: an answer
// may not overtake the command it is for.
bool32 HostAgent_Step(u32 heard)
{
    struct HostCableRing *in = &gHostCable.in;
    const u16 *command = gHostCable.out.commands[in->taken % HOST_CABLE_COMMANDS];

    if (!sAgent.on || in->taken == heard || in->written - gHostCable.out.taken > HOST_CABLE_COMMANDS - ROOM_TO_ANSWER)
        return FALSE;
    switch (command[0])
    {
    case LINKCMD_INIT_BLOCK:
        sAgent.size = min(command[1], sizeof(sAgent.block));
        sAgent.at = 0;
        break;
    case LINKCMD_CONT_BLOCK:
        if (sAgent.at < sAgent.size)
        {
            memcpy((u8 *)sAgent.block + sAgent.at, &command[1], min(sizeof(sAgent.block) - sAgent.at, (CMD_LENGTH - 1) * 2));
            sAgent.at += (CMD_LENGTH - 1) * 2;
            if (sAgent.at >= sAgent.size)
                ReadBlock();
        }
        break;
    case LINKCMD_READY_CLOSE_LINK:
    case LINKCMD_READY_EXIT_STANDBY:
        SendCommand(command);
        break;
    }
    in->taken++;
    return TRUE;
}

#endif
