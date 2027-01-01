#ifndef GUARD_CONSTANTS_VARS_KANTO_H
#define GUARD_CONSTANTS_VARS_KANTO_H

// Kanto's own block of saved variables in an Emerald build. FireRed builds use vars_frlg.h.
// Names match vars_frlg.h. Append new variables at the end and raise NUM_KANTO_VARS.
// Never define a Kanto variable as 0: a coord event on variable 0 runs its script in a
// blocking loop, which freezes the game.

#define KANTO_VARS_START 0x4100

#define VAR_RENEWABLE_ITEM_STEP_COUNTER                                        0x4100
#define VAR_MASSAGE_COOLDOWN_STEP_COUNTER                                      0x4101
#define VAR_RESORT_GOREGEOUS_STEP_COUNTER                                      0x4102
#define VAR_RESORT_GORGEOUS_REQUESTED_MON                                      0x4103
#define VAR_ELEVATOR_FLOOR                                                     0x4104
#define VAR_RESORT_GORGEOUS_REWARD                                             0x4105
#define VAR_HERACROSS_SIZE_RECORD                                              0x4106
#define VAR_MAGIKARP_SIZE_RECORD                                               0x4107
#define VAR_TRAINER_CARD_MON_ICON_TINT_IDX                                     0x4108
#define VAR_TRAINER_CARD_MON_ICON_1                                            0x4109
#define VAR_TRAINER_CARD_MON_ICON_2                                            0x410A
#define VAR_TRAINER_CARD_MON_ICON_3                                            0x410B
#define VAR_TRAINER_CARD_MON_ICON_4                                            0x410C
#define VAR_TRAINER_CARD_MON_ICON_5                                            0x410D
#define VAR_TRAINER_CARD_MON_ICON_6                                            0x410E
#define VAR_HOF_BRAG_STATE                                                     0x410F
#define VAR_EGG_BRAG_STATE                                                     0x4110
#define VAR_LINK_WIN_BRAG_STATE                                                0x4111
#define VAR_MAP_SCENE_PALLET_TOWN_OAK                                          0x4112
#define VAR_MAP_SCENE_VIRIDIAN_CITY_OLD_MAN                                    0x4113
#define VAR_MAP_SCENE_CERULEAN_CITY_RIVAL                                      0x4114
#define VAR_VERMILION_CITY_TICKET_CHECK_TRIGGER                                0x4115
#define VAR_MAP_SCENE_ROUTE22                                                  0x4116
#define VAR_MAP_SCENE_PALLET_TOWN_PROFESSOR_OAKS_LAB                           0x4117
#define VAR_MAP_SCENE_PALLET_TOWN_PLAYERS_HOUSE_2F                             0x4118
#define VAR_MAP_SCENE_VIRIDIAN_CITY_MART                                       0x4119
#define VAR_MAP_SCENE_PALLET_TOWN_RIVALS_HOUSE                                 0x411A
#define VAR_MAP_SCENE_POKEMON_TOWER_6F                                         0x411B
#define VAR_MAP_SCENE_VIRIDIAN_CITY_GYM_DOOR                                   0x411C
#define VAR_MAP_SCENE_S_S_ANNE_2F_CORRIDOR                                     0x411D
#define VAR_MAP_SCENE_SILPH_CO_7F                                              0x411E
#define VAR_MAP_SCENE_POKEMON_TOWER_2F                                         0x411F
#define VAR_MAP_SCENE_ROUTE16                                                  0x4120
#define VAR_MAP_SCENE_ROUTE23                                                  0x4121
#define VAR_MAP_SCENE_SILPH_CO_11F                                             0x4122
#define VAR_MAP_SCENE_PEWTER_CITY_MUSEUM_1F                                    0x4123
#define VAR_MAP_SCENE_ROUTE5_ROUTE6_ROUTE7_ROUTE8_GATES                        0x4124
#define VAR_MAP_SCENE_SEAFOAM_ISLANDS_B4F                                      0x4125
#define VAR_MAP_SCENE_VICTORY_ROAD_1F                                          0x4126
#define VAR_MAP_SCENE_VICTORY_ROAD_2F_BOULDER1                                 0x4127
#define VAR_MAP_SCENE_VICTORY_ROAD_2F_BOULDER2                                 0x4128
#define VAR_MAP_SCENE_VICTORY_ROAD_3F                                          0x4129
#define VAR_MAP_SCENE_POKEMON_LEAGUE                                           0x412A
#define VAR_MAP_SCENE_CINNABAR_ISLAND_POKEMON_LAB_EXPERIMENT_ROOM_WHICH_FOSSIL 0x412B
#define VAR_MAP_SCENE_CINNABAR_ISLAND_POKEMON_LAB_EXPERIMENT_ROOM_REVIVE_STATE 0x412C
#define VAR_MAP_SCENE_ROUTE24                                                  0x412D
#define VAR_MAP_SCENE_PEWTER_CITY                                              0x412E
#define VAR_CABLE_CLUB_STATE_FRLG                                              0x412F
#define VAR_MAP_SCENE_PALLET_TOWN_SIGN_LADY                                    0x4130
#define VAR_MAP_SCENE_CINNABAR_ISLAND                                          0x4131
#define VAR_MAP_SCENE_SAFFRON_CITY_POKEMON_TRAINER_FAN_CLUB                    0x4132
#define VAR_MAP_SCENE_SEVEN_ISLAND_HOUSE_ROOM1                                 0x4133
#define VAR_MAP_SCENE_ONE_ISLAND_HARBOR                                        0x4134
#define VAR_MAP_SCENE_ONE_ISLAND_POKEMON_CENTER_1F                             0x4135
#define VAR_MAP_SCENE_TWO_ISLAND                                               0x4136
#define VAR_MAP_SCENE_TWO_ISLAND_JOYFUL_GAME_CORNER                            0x4137
#define VAR_MAP_SCENE_THREE_ISLAND                                             0x4138
#define VAR_MAP_SCENE_POKEMON_CENTER_TEALA                                     0x4139
#define VAR_MAP_SCENE_CERULEAN_CITY_ROCKET                                     0x413A
#define VAR_MAP_SCENE_VERMILION_CITY                                           0x413B
#define VAR_MAP_SCENE_MT_EMBER_EXTERIOR                                        0x413C
#define VAR_MAP_SCENE_ICEFALL_CAVE_BACK                                        0x413D
#define VAR_MAP_SCENE_SAFFRON_CITY_DOJO                                        0x413E
#define VAR_MAP_SCENE_TRAINER_TOWER                                            0x413F
#define VAR_MAP_SCENE_FIVE_ISLAND_LOST_CAVE_ROOM10                             0x4140
#define VAR_MAP_SCENE_FIVE_ISLAND_RESORT_GORGEOUS                              0x4141
#define VAR_MAP_SCENE_INDIGO_PLATEAU_EXTERIOR                                  0x4142
#define VAR_MAP_SCENE_FOUR_ISLAND                                              0x4143
#define VAR_MAP_SCENE_ROCKET_WAREHOUSE                                         0x4144
#define VAR_MAP_SCENE_SIX_ISLAND_POKEMON_CENTER_1F                             0x4145
#define VAR_MAP_SCENE_CINNABAR_ISLAND_2                                        0x4146
#define VAR_MAP_SCENE_MT_MOON_B2F                                              0x4147

// 0x4148 to 0x414F are free.
#define NUM_KANTO_VARS 80

#endif // GUARD_CONSTANTS_VARS_KANTO_H
