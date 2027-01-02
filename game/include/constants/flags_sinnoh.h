#ifndef GUARD_CONSTANTS_FLAGS_SINNOH_H
#define GUARD_CONSTANTS_FLAGS_SINNOH_H

// Sinnoh's flags are the first 768 of the reserved ones. See docs/contracts/id-registry.md.
// Append new flags at the end, because a save keeps them by number.
#define SINNOH_FLAGS_START RESERVED_FLAGS_START

#define FLAG_HIDE_LAKE_VERITY_CYRUS                         (SINNOH_FLAGS_START + 0x000)
#define FLAG_HIDE_LAKE_VERITY_RIVAL                         (SINNOH_FLAGS_START + 0x001)
#define FLAG_HIDE_ROUTE_201_ASSISTANT                       (SINNOH_FLAGS_START + 0x002)
#define FLAG_HIDE_ROUTE_201_BRIEFCASE                       (SINNOH_FLAGS_START + 0x003)
#define FLAG_HIDE_ROUTE_201_PROF_ROWAN                      (SINNOH_FLAGS_START + 0x004)
#define FLAG_HIDE_ROUTE_201_RIVAL                           (SINNOH_FLAGS_START + 0x005)
#define FLAG_HIDE_SANDGEM_TOWN_ASSISTANT                    (SINNOH_FLAGS_START + 0x006)
#define FLAG_HIDE_SANDGEM_TOWN_LAB_ASSISTANT                (SINNOH_FLAGS_START + 0x007)
#define FLAG_HIDE_SANDGEM_TOWN_LAB_PROF_ROWAN               (SINNOH_FLAGS_START + 0x008)
#define FLAG_HIDE_SANDGEM_TOWN_PROF_ROWAN                   (SINNOH_FLAGS_START + 0x009)
#define FLAG_HIDE_SANDGEM_TOWN_RIVAL                        (SINNOH_FLAGS_START + 0x00A)
#define FLAG_HIDE_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_RIVALS_MOM (SINNOH_FLAGS_START + 0x00B)
#define FLAG_HIDE_TWINLEAF_TOWN_PLAYERS_HOUSE_2F_RIVAL      (SINNOH_FLAGS_START + 0x00C)
#define FLAG_HIDE_TWINLEAF_TOWN_RIVAL                       (SINNOH_FLAGS_START + 0x00D)
#define FLAG_HIDE_TWINLEAF_TOWN_RIVALS_HOUSE_2F_RIVAL       (SINNOH_FLAGS_START + 0x00E)
#define FLAG_HIDE_VERITY_LAKEFRONT_RIVAL                    (SINNOH_FLAGS_START + 0x00F)
#define FLAG_RECEIVED_RIVALS_PARCEL                         (SINNOH_FLAGS_START + 0x010)
#define FLAG_RECEIVED_ROUTE_201_POTION                      (SINNOH_FLAGS_START + 0x011)
#define FLAG_TWINLEAF_MOM_WARNED_PLAYER                     (SINNOH_FLAGS_START + 0x012)
#define FLAG_TWINLEAF_RIVAL_LEFT_HOME                       (SINNOH_FLAGS_START + 0x013)
#define FLAG_TWINLEAF_TALKED_TO_MOM                         (SINNOH_FLAGS_START + 0x014)
#define FLAG_TWINLEAF_TALKED_TO_RIVALS_MOM                  (SINNOH_FLAGS_START + 0x015)
#define FLAG_HIDDEN_ITEM_VERITY_LAKEFRONT_TINY_MUSHROOM     (SINNOH_FLAGS_START + 0x016)
#define FLAG_HIDE_BRIAR_LANE_CLAPPER                        (SINNOH_FLAGS_START + 0x017)
#define FLAG_ITEM_BRIAR_LANE_POTION                         (SINNOH_FLAGS_START + 0x018)
#define FLAG_ITEM_BRIAR_LANE_POKE_BALL                      (SINNOH_FLAGS_START + 0x019)
#define FLAG_SINNOH_BADGE01_GET                             (SINNOH_FLAGS_START + 0x01A)
#define FLAG_SINNOH_BADGE02_GET                             (SINNOH_FLAGS_START + 0x01B)
#define FLAG_SINNOH_BADGE03_GET                             (SINNOH_FLAGS_START + 0x01C)
#define FLAG_SINNOH_BADGE04_GET                             (SINNOH_FLAGS_START + 0x01D)
#define FLAG_SINNOH_BADGE05_GET                             (SINNOH_FLAGS_START + 0x01E)
#define FLAG_SINNOH_BADGE06_GET                             (SINNOH_FLAGS_START + 0x01F)
#define FLAG_SINNOH_BADGE07_GET                             (SINNOH_FLAGS_START + 0x020)
#define FLAG_SINNOH_BADGE08_GET                             (SINNOH_FLAGS_START + 0x021)
#define FLAG_HIDE_COPPERWICK_RIVAL                          (SINNOH_FLAGS_START + 0x022)
#define FLAG_RECEIVED_COPPERWICK_GYM_TM                     (SINNOH_FLAGS_START + 0x023)

// 64 to 93 belong to Tollgate Road, Hushwood and Fernhollow.
#define FLAG_ITEM_TOLLGATE_ROAD_SUPER_POTION                (SINNOH_FLAGS_START + 0x040)
#define FLAG_ITEM_TOLLGATE_ROAD_REPEL                       (SINNOH_FLAGS_START + 0x041)
#define FLAG_ITEM_HUSHWOOD_GREAT_BALL                       (SINNOH_FLAGS_START + 0x042)
#define FLAG_ITEM_HUSHWOOD_NET_BALL                         (SINNOH_FLAGS_START + 0x043)
#define FLAG_ITEM_HUSHWOOD_LEAF_STONE                       (SINNOH_FLAGS_START + 0x044)
#define FLAG_ITEM_HUSHWOOD_SILVER_POWDER                    (SINNOH_FLAGS_START + 0x045)
#define FLAG_RECEIVED_FERNHOLLOW_CLEANSE_TAG                (SINNOH_FLAGS_START + 0x046)
#define FLAG_RECEIVED_TM62_FERNHOLLOW                       (SINNOH_FLAGS_START + 0x047)

#endif // GUARD_CONSTANTS_FLAGS_SINNOH_H
