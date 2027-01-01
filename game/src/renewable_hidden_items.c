#include "global.h"
#include "event_data.h"
#include "random.h"
#include "renewable_hidden_items.h"
#include "constants/maps.h"

// Hidden items of FireRed / LeafGreen that come back. After enough steps, entering one of
// these maps takes all of them away and then lets one set return on each map.
#if IS_FRLG
#define STEPS_TO_RENEW 1500
#define SET_SIZE 8

struct RenewableHiddenItems
{
    u16 map;
    u16 rare[SET_SIZE];     // 10%
    u16 uncommon[SET_SIZE]; // 30%
    u16 common[SET_SIZE];   // 60%
};

static const struct RenewableHiddenItems sRenewableHiddenItems[] =
{
    {
        .map = MAP_ROUTE20,
        .uncommon = {FLAG_HIDDEN_ITEM_ROUTE20_STARDUST},
    },
    {
        .map = MAP_ROUTE21_NORTH,
        .uncommon = {FLAG_HIDDEN_ITEM_ROUTE21_NORTH_PEARL},
    },
    {
        .map = MAP_UNDERGROUND_PATH_NORTH_SOUTH_TUNNEL,
        .rare = {FLAG_HIDDEN_ITEM_UNDERGROUND_PATH_NORTH_SOUTH_TUNNEL_ETHER},
        .uncommon = {
            FLAG_HIDDEN_ITEM_UNDERGROUND_PATH_NORTH_SOUTH_TUNNEL_POTION,
            FLAG_HIDDEN_ITEM_UNDERGROUND_PATH_NORTH_SOUTH_TUNNEL_ANTIDOTE,
            FLAG_HIDDEN_ITEM_UNDERGROUND_PATH_NORTH_SOUTH_TUNNEL_PARALYZE_HEAL,
            FLAG_HIDDEN_ITEM_UNDERGROUND_PATH_NORTH_SOUTH_TUNNEL_AWAKENING,
            FLAG_HIDDEN_ITEM_UNDERGROUND_PATH_NORTH_SOUTH_TUNNEL_BURN_HEAL,
            FLAG_HIDDEN_ITEM_UNDERGROUND_PATH_NORTH_SOUTH_TUNNEL_ICE_HEAL,
        },
    },
    {
        .map = MAP_UNDERGROUND_PATH_EAST_WEST_TUNNEL,
        .rare = {FLAG_HIDDEN_ITEM_UNDERGROUND_PATH_EAST_WEST_TUNNEL_ETHER},
        .uncommon = {
            FLAG_HIDDEN_ITEM_UNDERGROUND_PATH_EAST_WEST_TUNNEL_POTION,
            FLAG_HIDDEN_ITEM_UNDERGROUND_PATH_EAST_WEST_TUNNEL_ANTIDOTE,
            FLAG_HIDDEN_ITEM_UNDERGROUND_PATH_EAST_WEST_TUNNEL_PARALYZE_HEAL,
            FLAG_HIDDEN_ITEM_UNDERGROUND_PATH_EAST_WEST_TUNNEL_AWAKENING,
            FLAG_HIDDEN_ITEM_UNDERGROUND_PATH_EAST_WEST_TUNNEL_BURN_HEAL,
            FLAG_HIDDEN_ITEM_UNDERGROUND_PATH_EAST_WEST_TUNNEL_ICE_HEAL,
        },
    },
    {
        .map = MAP_SEVEN_ISLAND_TANOBY_RUINS,
        .rare = {
            FLAG_HIDDEN_ITEM_SEVEN_ISLAND_TANOBY_RUINS_HEART_SCALE_4,
            FLAG_HIDDEN_ITEM_SEVEN_ISLAND_TANOBY_RUINS_HEART_SCALE,
            FLAG_HIDDEN_ITEM_SEVEN_ISLAND_TANOBY_RUINS_HEART_SCALE_2,
            FLAG_HIDDEN_ITEM_SEVEN_ISLAND_TANOBY_RUINS_HEART_SCALE_3,
        },
    },
    {
        .map = MAP_MT_MOON_B1F,
        .rare = {
            FLAG_HIDDEN_ITEM_MT_MOON_B1F_TINY_MUSHROOM,
            FLAG_HIDDEN_ITEM_MT_MOON_B1F_TINY_MUSHROOM_2,
            FLAG_HIDDEN_ITEM_MT_MOON_B1F_TINY_MUSHROOM_3,
            FLAG_HIDDEN_ITEM_MT_MOON_B1F_BIG_MUSHROOM,
            FLAG_HIDDEN_ITEM_MT_MOON_B1F_BIG_MUSHROOM_2,
            FLAG_HIDDEN_ITEM_MT_MOON_B1F_BIG_MUSHROOM_3,
        },
        .uncommon = {
            FLAG_HIDDEN_ITEM_MT_MOON_B1F_TINY_MUSHROOM,
            FLAG_HIDDEN_ITEM_MT_MOON_B1F_TINY_MUSHROOM_2,
            FLAG_HIDDEN_ITEM_MT_MOON_B1F_TINY_MUSHROOM_3,
        },
    },
    {
        .map = MAP_THREE_ISLAND_BERRY_FOREST,
        .rare = {
            FLAG_HIDDEN_ITEM_THREE_ISLAND_BERRY_FOREST_BLUK_BERRY,
            FLAG_HIDDEN_ITEM_THREE_ISLAND_BERRY_FOREST_WEPEAR_BERRY,
            FLAG_HIDDEN_ITEM_THREE_ISLAND_BERRY_FOREST_ORAN_BERRY,
            FLAG_HIDDEN_ITEM_THREE_ISLAND_BERRY_FOREST_CHERI_BERRY,
            FLAG_HIDDEN_ITEM_THREE_ISLAND_BERRY_FOREST_ASPEAR_BERRY,
            FLAG_HIDDEN_ITEM_THREE_ISLAND_BERRY_FOREST_PERSIM_BERRY,
            FLAG_HIDDEN_ITEM_THREE_ISLAND_BERRY_FOREST_PINAP_BERRY,
            FLAG_HIDDEN_ITEM_THREE_ISLAND_BERRY_FOREST_LUM_BERRY,
        },
        .uncommon = {
            FLAG_HIDDEN_ITEM_THREE_ISLAND_BERRY_FOREST_BLUK_BERRY,
            FLAG_HIDDEN_ITEM_THREE_ISLAND_BERRY_FOREST_WEPEAR_BERRY,
            FLAG_HIDDEN_ITEM_THREE_ISLAND_BERRY_FOREST_ORAN_BERRY,
            FLAG_HIDDEN_ITEM_THREE_ISLAND_BERRY_FOREST_CHERI_BERRY,
            FLAG_HIDDEN_ITEM_THREE_ISLAND_BERRY_FOREST_ASPEAR_BERRY,
            FLAG_HIDDEN_ITEM_THREE_ISLAND_BERRY_FOREST_PERSIM_BERRY,
            FLAG_HIDDEN_ITEM_THREE_ISLAND_BERRY_FOREST_PINAP_BERRY,
        },
        .common = {
            FLAG_HIDDEN_ITEM_THREE_ISLAND_BERRY_FOREST_RAZZ_BERRY,
            FLAG_HIDDEN_ITEM_THREE_ISLAND_BERRY_FOREST_NANAB_BERRY,
            FLAG_HIDDEN_ITEM_THREE_ISLAND_BERRY_FOREST_CHESTO_BERRY,
            FLAG_HIDDEN_ITEM_THREE_ISLAND_BERRY_FOREST_PECHA_BERRY,
            FLAG_HIDDEN_ITEM_THREE_ISLAND_BERRY_FOREST_RAWST_BERRY,
        },
    },
    {
        .map = MAP_ONE_ISLAND_TREASURE_BEACH,
        .rare = {
            FLAG_HIDDEN_ITEM_ONE_ISLAND_TREASURE_BEACH_ULTRA_BALL,
            FLAG_HIDDEN_ITEM_ONE_ISLAND_TREASURE_BEACH_ULTRA_BALL_2,
            FLAG_HIDDEN_ITEM_ONE_ISLAND_TREASURE_BEACH_STAR_PIECE,
            FLAG_HIDDEN_ITEM_ONE_ISLAND_TREASURE_BEACH_BIG_PEARL,
        },
        .uncommon = {
            FLAG_HIDDEN_ITEM_ONE_ISLAND_TREASURE_BEACH_STARDUST,
            FLAG_HIDDEN_ITEM_ONE_ISLAND_TREASURE_BEACH_STARDUST_2,
            FLAG_HIDDEN_ITEM_ONE_ISLAND_TREASURE_BEACH_PEARL,
            FLAG_HIDDEN_ITEM_ONE_ISLAND_TREASURE_BEACH_PEARL_2,
            FLAG_HIDDEN_ITEM_ONE_ISLAND_TREASURE_BEACH_ULTRA_BALL,
            FLAG_HIDDEN_ITEM_ONE_ISLAND_TREASURE_BEACH_ULTRA_BALL_2,
        },
        .common = {FLAG_HIDDEN_ITEM_ONE_ISLAND_TREASURE_BEACH_ULTRA_BALL, FLAG_HIDDEN_ITEM_ONE_ISLAND_TREASURE_BEACH_ULTRA_BALL_2},
    },
    {
        .map = MAP_THREE_ISLAND_BOND_BRIDGE,
        .uncommon = {FLAG_HIDDEN_ITEM_THREE_ISLAND_BOND_BRIDGE_PEARL, FLAG_HIDDEN_ITEM_THREE_ISLAND_BOND_BRIDGE_STARDUST},
    },
    {
        .map = MAP_FOUR_ISLAND,
        .uncommon = {FLAG_HIDDEN_ITEM_FOUR_ISLAND_PEARL},
        .common = {FLAG_HIDDEN_ITEM_FOUR_ISLAND_ULTRA_BALL},
    },
    {
        .map = MAP_FIVE_ISLAND_MEMORIAL_PILLAR,
        .rare = {FLAG_HIDDEN_ITEM_FIVE_ISLAND_MEMORIAL_PILLAR_BIG_PEARL},
    },
    {
        .map = MAP_FIVE_ISLAND_RESORT_GORGEOUS,
        .rare = {FLAG_HIDDEN_ITEM_FIVE_ISLAND_RESORT_GORGEOUS_NEST_BALL, FLAG_HIDDEN_ITEM_FIVE_ISLAND_RESORT_GORGEOUS_STAR_PIECE},
        .uncommon = {FLAG_HIDDEN_ITEM_FIVE_ISLAND_RESORT_GORGEOUS_STARDUST, FLAG_HIDDEN_ITEM_FIVE_ISLAND_RESORT_GORGEOUS_STARDUST_2},
    },
    {
        .map = MAP_SIX_ISLAND_OUTCAST_ISLAND,
        .rare = {FLAG_HIDDEN_ITEM_SIX_ISLAND_OUTCAST_ISLAND_STAR_PIECE, FLAG_HIDDEN_ITEM_SIX_ISLAND_OUTCAST_ISLAND_NET_BALL},
    },
    {
        .map = MAP_SIX_ISLAND_GREEN_PATH,
        .common = {FLAG_HIDDEN_ITEM_SIX_ISLAND_GREEN_PATH_ULTRA_BALL},
    },
    {
        .map = MAP_SEVEN_ISLAND_TRAINER_TOWER,
        .rare = {FLAG_HIDDEN_ITEM_SEVEN_ISLAND_TRAINER_TOWER_BIG_PEARL},
        .uncommon = {FLAG_HIDDEN_ITEM_SEVEN_ISLAND_TRAINER_TOWER_PEARL},
    },
};

static void SetFlags(const u16 *flags, bool32 taken)
{
    for (u32 i = 0; i < SET_SIZE && flags[i] != 0; i++)
    {
        if (taken)
            FlagSet(flags[i]);
        else
            FlagClear(flags[i]);
    }
}

void TakeAllRenewableHiddenItems(void)
{
    for (u32 i = 0; i < ARRAY_COUNT(sRenewableHiddenItems); i++)
    {
        SetFlags(sRenewableHiddenItems[i].rare, TRUE);
        SetFlags(sRenewableHiddenItems[i].uncommon, TRUE);
        SetFlags(sRenewableHiddenItems[i].common, TRUE);
    }
}

void IncrementRenewableHiddenItemStepCounter(void)
{
    u32 steps = VarGet(VAR_RENEWABLE_ITEM_STEP_COUNTER);
    if (steps < STEPS_TO_RENEW)
        VarSet(VAR_RENEWABLE_ITEM_STEP_COUNTER, steps + 1);
}

static bool32 IsRenewableHiddenItemMap(void)
{
    u32 map = (gSaveBlock1Ptr->location.mapGroup << 8) | gSaveBlock1Ptr->location.mapNum;
    for (u32 i = 0; i < ARRAY_COUNT(sRenewableHiddenItems); i++)
    {
        if (sRenewableHiddenItems[i].map == map)
            return TRUE;
    }
    return FALSE;
}

void TryRenewHiddenItems(void)
{
    if (VarGet(VAR_RENEWABLE_ITEM_STEP_COUNTER) < STEPS_TO_RENEW || !IsRenewableHiddenItemMap())
        return;

    VarSet(VAR_RENEWABLE_ITEM_STEP_COUNTER, 0);
    TakeAllRenewableHiddenItems();
    for (u32 i = 0; i < ARRAY_COUNT(sRenewableHiddenItems); i++)
    {
        u32 chance = Random() % 100;
        if (chance >= 90)
            SetFlags(sRenewableHiddenItems[i].rare, FALSE);
        else if (chance >= 60)
            SetFlags(sRenewableHiddenItems[i].uncommon, FALSE);
        else
            SetFlags(sRenewableHiddenItems[i].common, FALSE);
    }
}
#endif
