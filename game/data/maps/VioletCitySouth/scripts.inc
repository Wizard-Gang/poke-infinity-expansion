VioletCitySouth_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, VioletCitySouth_OnTransition
	map_script MAP_SCRIPT_ON_FRAME_TABLE, VioletCitySouth_OnFrame
	.byte 0

VioletCitySouth_OnTransition:
	call_if_ne VAR_VIOLET_CITY_STATE, 3, VioletCitySouth_EventScript_HideKimonoGirl
	end

VioletCitySouth_EventScript_HideKimonoGirl:
	setflag FLAG_TEMP_11
	return

VioletCitySouth_OnFrame:
	map_script_2 VAR_VIOLET_CITY_STATE, 1, Johto_EventScript_ElmCallsAboutEgg
	map_script_2 VAR_VIOLET_CITY_STATE, 3, VioletCitySouth_EventScript_KimonoGirl
	.2byte 0

@ Falkner is beaten. Both halves of the city call this, because the player can leave the Gym's half at once.
Johto_EventScript_ElmCallsAboutEgg::
	lockall
	setvar VAR_VIOLET_CITY_STATE, 2
	pokenavcall Johto_Text_ElmCallsAboutEgg
	waitmessage
	delay 30
	releaseall
	end

@ She waits outside the Poké Mart when the player comes out with the Egg.
VioletCitySouth_EventScript_KimonoGirl::
	lockall
	startfollowerscene
	setvar VAR_VIOLET_CITY_STATE, 4
	playbgm MUS_ENCOUNTER_FEMALE, FALSE
	applymovement LOCALID_VIOLET_CITY_KIMONO_GIRL, VioletCitySouth_Movement_KimonoGirlComes
	waitmovement 0
	msgbox VioletCitySouth_Text_ThatEgg, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_VIOLET_CITY_KIMONO_GIRL, VioletCitySouth_Movement_KimonoGirlStepsUp
	waitmovement 0
	msgbox VioletCitySouth_Text_HandedOn, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_VIOLET_CITY_KIMONO_GIRL, VioletCitySouth_Movement_KimonoGirlStepsBack
	waitmovement 0
	msgbox VioletCitySouth_Text_ImportantEgg, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_VIOLET_CITY_KIMONO_GIRL, VioletCitySouth_Movement_KimonoGirlDances
	waitmovement 0
	msgbox VioletCitySouth_Text_CountingOnYou, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_VIOLET_CITY_KIMONO_GIRL, VioletCitySouth_Movement_KimonoGirlLeaves
	waitmovement 0
	fadedefaultbgm
	removeobject LOCALID_VIOLET_CITY_KIMONO_GIRL
	endfollowerscene
	releaseall
	end

VioletCitySouth_EventScript_ShardMan::
	lock
	faceplayer
	msgbox VioletCitySouth_Text_ShardDeBerry, MSGBOX_DEFAULT
	message VioletCitySouth_Text_WhichShard
	waitmessage
	dynmultichoice 0, 0, FALSE, 5, 4, DYN_MULTICHOICE_CB_NONE, VioletCitySouth_Text_RedShard, VioletCitySouth_Text_BlueShard, VioletCitySouth_Text_YellowShard, VioletCitySouth_Text_GreenShard, VioletCitySouth_Text_Exit
	copyvar VAR_0x8008, VAR_RESULT
	goto_if_eq VAR_0x8008, 0, VioletCitySouth_EventScript_RedShard
	goto_if_eq VAR_0x8008, 1, VioletCitySouth_EventScript_BlueShard
	goto_if_eq VAR_0x8008, 2, VioletCitySouth_EventScript_YellowShard
	goto_if_eq VAR_0x8008, 3, VioletCitySouth_EventScript_GreenShard
VioletCitySouth_EventScript_ShardManLater:
	msgbox VioletCitySouth_Text_ComeBack, MSGBOX_DEFAULT
	release
	end

VioletCitySouth_EventScript_RedShard:
	checkitem ITEM_RED_SHARD
	goto_if_eq VAR_RESULT, FALSE, VioletCitySouth_EventScript_ShardManLater
	checkitemspace ITEM_CHERI_BERRY
	goto_if_eq VAR_RESULT, FALSE, VioletCitySouth_EventScript_ShardManFull
	checkitemspace ITEM_PECHA_BERRY
	goto_if_eq VAR_RESULT, FALSE, VioletCitySouth_EventScript_ShardManFull
	checkitemspace ITEM_LEPPA_BERRY
	goto_if_eq VAR_RESULT, FALSE, VioletCitySouth_EventScript_ShardManFull
	msgbox VioletCitySouth_Text_SetA, MSGBOX_DEFAULT
	removeitem ITEM_RED_SHARD
	giveitem ITEM_CHERI_BERRY
	giveitem ITEM_PECHA_BERRY
	giveitem ITEM_LEPPA_BERRY
	goto VioletCitySouth_EventScript_ShardManLater

VioletCitySouth_EventScript_BlueShard:
	checkitem ITEM_BLUE_SHARD
	goto_if_eq VAR_RESULT, FALSE, VioletCitySouth_EventScript_ShardManLater
	checkitemspace ITEM_ORAN_BERRY
	goto_if_eq VAR_RESULT, FALSE, VioletCitySouth_EventScript_ShardManFull
	checkitemspace ITEM_CHESTO_BERRY
	goto_if_eq VAR_RESULT, FALSE, VioletCitySouth_EventScript_ShardManFull
	checkitemspace ITEM_WIKI_BERRY
	goto_if_eq VAR_RESULT, FALSE, VioletCitySouth_EventScript_ShardManFull
	msgbox VioletCitySouth_Text_SetB, MSGBOX_DEFAULT
	removeitem ITEM_BLUE_SHARD
	giveitem ITEM_ORAN_BERRY
	giveitem ITEM_CHESTO_BERRY
	giveitem ITEM_WIKI_BERRY
	goto VioletCitySouth_EventScript_ShardManLater

VioletCitySouth_EventScript_YellowShard:
	checkitem ITEM_YELLOW_SHARD
	goto_if_eq VAR_RESULT, FALSE, VioletCitySouth_EventScript_ShardManLater
	checkitemspace ITEM_ASPEAR_BERRY
	goto_if_eq VAR_RESULT, FALSE, VioletCitySouth_EventScript_ShardManFull
	checkitemspace ITEM_SITRUS_BERRY
	goto_if_eq VAR_RESULT, FALSE, VioletCitySouth_EventScript_ShardManFull
	checkitemspace ITEM_IAPAPA_BERRY
	goto_if_eq VAR_RESULT, FALSE, VioletCitySouth_EventScript_ShardManFull
	msgbox VioletCitySouth_Text_SetC, MSGBOX_DEFAULT
	removeitem ITEM_YELLOW_SHARD
	giveitem ITEM_ASPEAR_BERRY
	giveitem ITEM_SITRUS_BERRY
	giveitem ITEM_IAPAPA_BERRY
	goto VioletCitySouth_EventScript_ShardManLater

VioletCitySouth_EventScript_GreenShard:
	checkitem ITEM_GREEN_SHARD
	goto_if_eq VAR_RESULT, FALSE, VioletCitySouth_EventScript_ShardManLater
	checkitemspace ITEM_RAWST_BERRY
	goto_if_eq VAR_RESULT, FALSE, VioletCitySouth_EventScript_ShardManFull
	checkitemspace ITEM_LUM_BERRY
	goto_if_eq VAR_RESULT, FALSE, VioletCitySouth_EventScript_ShardManFull
	checkitemspace ITEM_AGUAV_BERRY
	goto_if_eq VAR_RESULT, FALSE, VioletCitySouth_EventScript_ShardManFull
	msgbox VioletCitySouth_Text_SetD, MSGBOX_DEFAULT
	removeitem ITEM_GREEN_SHARD
	giveitem ITEM_RAWST_BERRY
	giveitem ITEM_LUM_BERRY
	giveitem ITEM_AGUAV_BERRY
	goto VioletCitySouth_EventScript_ShardManLater

VioletCitySouth_EventScript_ShardManFull:
	msgbox VioletCitySouth_Text_TooManyBerries, MSGBOX_DEFAULT
	release
	end

VioletCitySouth_EventScript_Ghosts::
	msgbox VioletCitySouth_Text_Ghosts, MSGBOX_NPC
	end

VioletCitySouth_EventScript_Falkner::
	msgbox VioletCitySouth_Text_Falkner, MSGBOX_NPC
	end

VioletCitySouth_EventScript_Walking::
	msgbox VioletCitySouth_Text_Walking, MSGBOX_NPC
	end

VioletCitySouth_EventScript_Buildings::
	msgbox VioletCitySouth_Text_Buildings, MSGBOX_NPC
	end

VioletCitySouth_EventScript_SchoolSign::
	msgbox VioletCitySouth_Text_SchoolSign, MSGBOX_SIGN
	end

VioletCitySouth_EventScript_CitySign::
	msgbox VioletCitySouth_Text_CitySign, MSGBOX_SIGN
	end

VioletCitySouth_EventScript_GymSign::
	msgbox VioletCitySouth_Text_GymSign, MSGBOX_SIGN
	end

VioletCitySouth_Movement_KimonoGirlComes:
	emote_exclamation_mark
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_up
	step_end

VioletCitySouth_Movement_KimonoGirlStepsUp:
	walk_up
	step_end

VioletCitySouth_Movement_KimonoGirlStepsBack:
	lock_facing_direction
	walk_slow_down
	unlock_facing_direction
	step_end

VioletCitySouth_Movement_KimonoGirlDances:
	face_right
	delay_4
	face_down
	delay_4
	face_left
	delay_4
	face_up
	delay_4
	face_right
	delay_4
	face_down
	delay_4
	face_left
	delay_4
	face_up
	delay_4
	step_end

VioletCitySouth_Movement_KimonoGirlLeaves:
	walk_down
	walk_down
	walk_left
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	step_end

VioletCitySouth_Text_ThatEgg:
	.string "Me oh my... That Egg must be...!$"

VioletCitySouth_Text_HandedOn:
	.string "I see... So it was handed from Mr.\n"
	.string "Pokémon to Professor Elm, then from\l"
	.string "Professor Elm to you.\p"
	.string "Now I get it...$"

VioletCitySouth_Text_ImportantEgg:
	.string "That Egg is truly an important Egg.\n"
	.string "Please do take good care of it for me.\p"
	.string "Is that understood?$"

VioletCitySouth_Text_CountingOnYou:
	.string "I am counting on you.$"

VioletCitySouth_Text_ShardDeBerry:
	.string "Shard de Berry! Shard de Berry!\p"
	.string "Yah, yah! I trade Berry for a Shard.\p"
	.string "If ya bring me some Shards, I will give\n"
	.string "ya three Berries, yah.$"

VioletCitySouth_Text_WhichShard:
	.string "Which Shard will ya trade for de Berry?$"

VioletCitySouth_Text_RedShard:
	.string "Red Shard$"

VioletCitySouth_Text_BlueShard:
	.string "Blue Shard$"

VioletCitySouth_Text_YellowShard:
	.string "Yellow Shard$"

VioletCitySouth_Text_GreenShard:
	.string "Green Shard$"

VioletCitySouth_Text_Exit:
	.string "Exit$"

VioletCitySouth_Text_SetA:
	.string "I’ll give ya de Berry set A for de Red\n"
	.string "Shard, yah.$"

VioletCitySouth_Text_SetB:
	.string "I’ll give ya de Berry set B for de Blue\n"
	.string "Shard, yah.$"

VioletCitySouth_Text_SetC:
	.string "I’ll give ya de Berry set C for de Yellow\n"
	.string "Shard, yah.$"

VioletCitySouth_Text_SetD:
	.string "I’ll give ya de Berry set D for de Green\n"
	.string "Shard, yah.$"

VioletCitySouth_Text_ComeBack:
	.string "Yah, yah! Come back when ya’ve changed\n"
	.string "ya mind, yah.$"

VioletCitySouth_Text_TooManyBerries:
	.string "Ya already have many Berries of dis\n"
	.string "set.\p"
	.string "Come back when ya need more, yah.$"

VioletCitySouth_Text_Ghosts:
	.string "There have been reports of Ghost-type\n"
	.string "Pokémon appearing in Sprout Tower.\p"
	.string "They say Normal-type Pokémon moves\n"
	.string "have no effect on them.$"

VioletCitySouth_Text_Falkner:
	.string "Falkner, from the Violet City Pokémon\n"
	.string "Gym, is a fine Trainer!\p"
	.string "He inherited his father’s Gym and has\n"
	.string "done a great job with it.$"

VioletCitySouth_Text_Walking:
	.string "You cannot have your Pokémon out\n"
	.string "walking with you in some places.\p"
	.string "Places like buildings, caves, and where\n"
	.string "there are huge crowds.\p"
	.string "But all you have to do is to put it in a\n"
	.string "Poké Ball!$"

VioletCitySouth_Text_Buildings:
	.string "We care about the traditional buildings\n"
	.string "around here. That’s why even the Poké\l"
	.string "Mart and Pokémon Center are painted a\l"
	.string "bit somberly to blend in.$"

VioletCitySouth_Text_SchoolSign:
	.string "Pokémon School\p"
	.string "Earl will show you all\n"
	.string "there is to Pokémon!$"

VioletCitySouth_Text_CitySign:
	.string "Violet City\n"
	.string "The City of Nostalgic Scents$"

VioletCitySouth_Text_GymSign:
	.string "Violet City Pokémon Gym\n"
	.string "Leader: Falkner\l"
	.string "The Elegant Master of Flying Pokémon$"

Johto_Text_ElmCallsAboutEgg:
	.string "Hello, {PLAYER}? We’ve discovered\n"
	.string "something!\p"
	.string "The details are...well, I can’t really say\n"
	.string "anything, but we want you to carry that\l"
	.string "Egg!\p"
	.string "My assistant is at the Poké Mart in\n"
	.string "Violet City. Could you go meet him and\l"
	.string "pick up that Egg?$"
