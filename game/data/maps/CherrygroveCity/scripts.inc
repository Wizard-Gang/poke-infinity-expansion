CherrygroveCity_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, CherrygroveCity_OnTransition
	.byte 0

CherrygroveCity_OnTransition:
	setflag FLAG_TEMP_11 @ The rival only comes for his scene.
	end

CherrygroveCity_EventScript_GuideGent::
	lockall
	startfollowerscene
	applymovement LOCALID_CHERRYGROVE_CITY_GUIDE_GENT, CherrygroveCity_Movement_GentNotices
	waitmovement 0
	playbgm MUS_RG_FOLLOW_ME, FALSE
	getplayerxy VAR_0x8004, VAR_0x8005
	call_if_eq VAR_0x8005, 13, CherrygroveCity_EventScript_Meet13
	call_if_eq VAR_0x8005, 14, CherrygroveCity_EventScript_Meet14
	call_if_eq VAR_0x8005, 15, CherrygroveCity_EventScript_Meet15
	call_if_eq VAR_0x8005, 16, CherrygroveCity_EventScript_Meet16
	applymovement LOCALID_PLAYER, CherrygroveCity_Movement_PlayerLooksUp
	waitmovement LOCALID_CHERRYGROVE_CITY_GUIDE_GENT
	waitmovement LOCALID_PLAYER
	msgbox CherrygroveCity_Text_FollowMe, MSGBOX_DEFAULT
	closemessage
	call_if_eq VAR_0x8005, 13, CherrygroveCity_EventScript_RunOff13
	call_if_eq VAR_0x8005, 14, CherrygroveCity_EventScript_RunOff14
	call_if_eq VAR_0x8005, 15, CherrygroveCity_EventScript_RunOff15
	call_if_eq VAR_0x8005, 16, CherrygroveCity_EventScript_RunOff16
	waitmovement LOCALID_CHERRYGROVE_CITY_GUIDE_GENT
	applymovement LOCALID_PLAYER, CherrygroveCity_Movement_PlayerLooksLeft
	waitmovement LOCALID_PLAYER
	msgbox CherrygroveCity_Text_TooFast, MSGBOX_DEFAULT
	closemessage
	call_if_eq VAR_0x8005, 13, CherrygroveCity_EventScript_GoToCenter13
	call_if_eq VAR_0x8005, 14, CherrygroveCity_EventScript_GoToCenter14
	call_if_eq VAR_0x8005, 15, CherrygroveCity_EventScript_GoToCenter15
	call_if_eq VAR_0x8005, 16, CherrygroveCity_EventScript_GoToCenter16
	waitmovement LOCALID_CHERRYGROVE_CITY_GUIDE_GENT
	waitmovement LOCALID_PLAYER
	msgbox CherrygroveCity_Text_PokemonCenter, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_CHERRYGROVE_CITY_GUIDE_GENT, CherrygroveCity_Movement_GentToMart
	applymovement LOCALID_PLAYER, CherrygroveCity_Movement_PlayerToMart
	waitmovement LOCALID_CHERRYGROVE_CITY_GUIDE_GENT
	waitmovement LOCALID_PLAYER
	msgbox CherrygroveCity_Text_Mart, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_CHERRYGROVE_CITY_GUIDE_GENT, CherrygroveCity_Movement_GentToRoute30
	applymovement LOCALID_PLAYER, CherrygroveCity_Movement_PlayerToRoute30
	waitmovement LOCALID_CHERRYGROVE_CITY_GUIDE_GENT
	waitmovement LOCALID_PLAYER
	msgbox CherrygroveCity_Text_Route30, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_CHERRYGROVE_CITY_GUIDE_GENT, CherrygroveCity_Movement_GentToSea
	applymovement LOCALID_PLAYER, CherrygroveCity_Movement_PlayerToSea
	waitmovement LOCALID_CHERRYGROVE_CITY_GUIDE_GENT
	waitmovement LOCALID_PLAYER
	msgbox CherrygroveCity_Text_Sea, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_CHERRYGROVE_CITY_GUIDE_GENT, CherrygroveCity_Movement_GentToHouse
	applymovement LOCALID_PLAYER, CherrygroveCity_Movement_PlayerToHouse
	waitmovement LOCALID_CHERRYGROVE_CITY_GUIDE_GENT
	waitmovement LOCALID_PLAYER
	msgbox CherrygroveCity_Text_MyHouse, MSGBOX_DEFAULT
	closemessage
	setflag FLAG_RECEIVED_RUNNING_SHOES
	setflag FLAG_SYS_B_DASH
	playfanfare MUS_OBTAIN_ITEM
	message CherrygroveCity_Text_ReceivedShoes
	waitmessage
	waitfanfare
	msgbox CherrygroveCity_Text_HoldB, MSGBOX_DEFAULT
	call CherrygroveCity_EventScript_GetMapCard
	closemessage
	applymovement LOCALID_CHERRYGROVE_CITY_GUIDE_GENT, CherrygroveCity_Movement_GentGoesHome
	waitmovement 0
	playse SE_EXIT
	removeobject LOCALID_CHERRYGROVE_CITY_GUIDE_GENT
	fadedefaultbgm
	setvar VAR_CHERRYGROVE_CITY_STATE, 1
	endfollowerscene
	releaseall
	end

@ The Pokégear shows the map once VAR_CHERRYGROVE_CITY_STATE is 1.
CherrygroveCity_EventScript_GetMapCard::
	msgbox CherrygroveCity_Text_OneMoreGift, MSGBOX_DEFAULT
	playfanfare MUS_OBTAIN_ITEM
	message CherrygroveCity_Text_ReceivedMapCard
	waitmessage
	waitfanfare
	msgbox CherrygroveCity_Text_ReadTheMap, MSGBOX_DEFAULT
	return

CherrygroveCity_EventScript_Meet13:
	applymovement LOCALID_CHERRYGROVE_CITY_GUIDE_GENT, CherrygroveCity_Movement_GentComesToRow13
	return

CherrygroveCity_EventScript_RunOff13:
	applymovement LOCALID_CHERRYGROVE_CITY_GUIDE_GENT, CherrygroveCity_Movement_GentRunsFromRow13
	return

CherrygroveCity_EventScript_GoToCenter13:
	applymovement LOCALID_CHERRYGROVE_CITY_GUIDE_GENT, CherrygroveCity_Movement_GentToCenterFromRow13
	applymovement LOCALID_PLAYER, CherrygroveCity_Movement_PlayerToCenterFromRow13
	return

CherrygroveCity_EventScript_Meet14:
	applymovement LOCALID_CHERRYGROVE_CITY_GUIDE_GENT, CherrygroveCity_Movement_GentComesToRow14
	return

CherrygroveCity_EventScript_RunOff14:
	applymovement LOCALID_CHERRYGROVE_CITY_GUIDE_GENT, CherrygroveCity_Movement_GentRunsFromRow14
	return

CherrygroveCity_EventScript_GoToCenter14:
	applymovement LOCALID_CHERRYGROVE_CITY_GUIDE_GENT, CherrygroveCity_Movement_GentToCenterFromRow14
	applymovement LOCALID_PLAYER, CherrygroveCity_Movement_PlayerToCenterFromRow14
	return

CherrygroveCity_EventScript_Meet15:
	applymovement LOCALID_CHERRYGROVE_CITY_GUIDE_GENT, CherrygroveCity_Movement_GentComesToRow15
	return

CherrygroveCity_EventScript_RunOff15:
	applymovement LOCALID_CHERRYGROVE_CITY_GUIDE_GENT, CherrygroveCity_Movement_GentRunsFromRow15
	return

CherrygroveCity_EventScript_GoToCenter15:
	applymovement LOCALID_CHERRYGROVE_CITY_GUIDE_GENT, CherrygroveCity_Movement_GentToCenterFromRow15
	applymovement LOCALID_PLAYER, CherrygroveCity_Movement_PlayerToCenterFromRow15
	return

CherrygroveCity_EventScript_Meet16:
	applymovement LOCALID_CHERRYGROVE_CITY_GUIDE_GENT, CherrygroveCity_Movement_GentComesToRow16
	return

CherrygroveCity_EventScript_RunOff16:
	applymovement LOCALID_CHERRYGROVE_CITY_GUIDE_GENT, CherrygroveCity_Movement_GentRunsFromRow16
	return

CherrygroveCity_EventScript_GoToCenter16:
	applymovement LOCALID_CHERRYGROVE_CITY_GUIDE_GENT, CherrygroveCity_Movement_GentToCenterFromRow16
	applymovement LOCALID_PLAYER, CherrygroveCity_Movement_PlayerToCenterFromRow16
	return

CherrygroveCity_EventScript_MysticWater::
	lock
	faceplayer
	goto_if_set FLAG_RECEIVED_MYSTIC_WATER_CHERRYGROVE, CherrygroveCity_EventScript_BackToFishing
	msgbox CherrygroveCity_Text_MysticWater, MSGBOX_DEFAULT
	giveitem ITEM_MYSTIC_WATER
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	setflag FLAG_RECEIVED_MYSTIC_WATER_CHERRYGROVE
CherrygroveCity_EventScript_BackToFishing:
	msgbox CherrygroveCity_Text_BackToFishing, MSGBOX_DEFAULT
	release
	end

CherrygroveCity_EventScript_LostToTrainers::
	msgbox CherrygroveCity_Text_LostToTrainers, MSGBOX_NPC
	end

CherrygroveCity_EventScript_Together::
	msgbox CherrygroveCity_Text_Together, MSGBOX_NPC
	end

CherrygroveCity_EventScript_CitySign::
	msgbox CherrygroveCity_Text_CitySign, MSGBOX_SIGN
	end

CherrygroveCity_EventScript_GentsHouseSign::
	msgbox CherrygroveCity_Text_GentsHouseSign, MSGBOX_SIGN
	end

CherrygroveCity_EventScript_Rival::
	lockall
	startfollowerscene
	applymovement LOCALID_PLAYER, CherrygroveCity_Movement_PlayerNotices
	waitmovement 0
	playbgm MUS_RG_ENCOUNTER_RIVAL, FALSE
	getplayerxy VAR_0x8004, VAR_0x8005
	setobjectxyperm LOCALID_CHERRYGROVE_CITY_RIVAL, 71, VAR_0x8005
	clearflag FLAG_TEMP_11
	addobject LOCALID_CHERRYGROVE_CITY_RIVAL
	applymovement LOCALID_CHERRYGROVE_CITY_RIVAL, CherrygroveCity_Movement_RivalComes
	waitmovement 0
	msgbox CherrygroveCity_Text_RivalIntro, MSGBOX_DEFAULT
	closemessage
	call_if_eq VAR_STARTER_MON, 0, CherrygroveCity_EventScript_RivalCyndaquil
	call_if_eq VAR_STARTER_MON, 1, CherrygroveCity_EventScript_RivalTotodile
	call_if_eq VAR_STARTER_MON, 2, CherrygroveCity_EventScript_RivalChikorita
	@ The story goes on after a defeat too.
	setvar VAR_CHERRYGROVE_CITY_STATE, 4
	playbgm MUS_RG_RIVAL_EXIT, FALSE
	msgbox CherrygroveCity_Text_RivalGreatest, MSGBOX_DEFAULT
	closemessage
	playse SE_SLIDING_DOOR
	getplayerxy VAR_0x8004, VAR_0x8005
	call_if_eq VAR_0x8005, 14, CherrygroveCity_EventScript_RivalPushesDown
	call_if_ne VAR_0x8005, 14, CherrygroveCity_EventScript_RivalPushesUp
	waitmovement LOCALID_PLAYER
	waitmovement LOCALID_CHERRYGROVE_CITY_RIVAL
	msgbox CherrygroveCity_Text_RivalTrainerCard, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_CHERRYGROVE_CITY_RIVAL, CherrygroveCity_Movement_RivalLeaves
	applymovement LOCALID_PLAYER, CherrygroveCity_Movement_PlayerLooksAfterRival
	waitmovement LOCALID_CHERRYGROVE_CITY_RIVAL
	waitmovement LOCALID_PLAYER
	removeobject LOCALID_CHERRYGROVE_CITY_RIVAL
	fadedefaultbgm
	endfollowerscene
	releaseall
	end

CherrygroveCity_EventScript_RivalCyndaquil:
	trainerbattle_earlyrival TRAINER_JOHTO_RIVAL_CYNDAQUIL, RIVAL_BATTLE_HEAL_AFTER, CherrygroveCity_Text_RivalDefeat, CherrygroveCity_Text_RivalVictory
	return

CherrygroveCity_EventScript_RivalTotodile:
	trainerbattle_earlyrival TRAINER_JOHTO_RIVAL_TOTODILE, RIVAL_BATTLE_HEAL_AFTER, CherrygroveCity_Text_RivalDefeat, CherrygroveCity_Text_RivalVictory
	return

CherrygroveCity_EventScript_RivalChikorita:
	trainerbattle_earlyrival TRAINER_JOHTO_RIVAL_CHIKORITA, RIVAL_BATTLE_HEAL_AFTER, CherrygroveCity_Text_RivalDefeat, CherrygroveCity_Text_RivalVictory
	return

CherrygroveCity_EventScript_RivalPushesDown:
	applymovement LOCALID_PLAYER, CherrygroveCity_Movement_PushedDown
	applymovement LOCALID_CHERRYGROVE_CITY_RIVAL, CherrygroveCity_Movement_RivalPassesAbove
	return

CherrygroveCity_EventScript_RivalPushesUp:
	applymovement LOCALID_PLAYER, CherrygroveCity_Movement_PushedUp
	applymovement LOCALID_CHERRYGROVE_CITY_RIVAL, CherrygroveCity_Movement_RivalPassesBelow
	return

CherrygroveCity_Movement_GentNotices:
	emote_exclamation_mark
	step_end

CherrygroveCity_Movement_PlayerLooksUp:
	walk_in_place_up
	step_end

CherrygroveCity_Movement_PlayerLooksLeft:
	walk_in_place_left
	step_end

CherrygroveCity_Movement_GentComesToRow13:
	delay_8
	step_end

CherrygroveCity_Movement_GentRunsFromRow13:
	walk_fast_left
	walk_fast_left
	walk_fast_up
	walk_fast_up
	emote_exclamation_mark
	walk_in_place_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_right
	step_end

CherrygroveCity_Movement_GentToCenterFromRow13:
	walk_fast_left
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_in_place_fast_down
	delay_8
	delay_8
	delay_8
	delay_8
	walk_in_place_fast_up
	step_end

CherrygroveCity_Movement_PlayerToCenterFromRow13:
	walk_left
	walk_left
	walk_up
	walk_up
	delay_16
	step_end

CherrygroveCity_Movement_GentComesToRow14:
	walk_down
	step_end

CherrygroveCity_Movement_GentRunsFromRow14:
	walk_fast_left
	walk_fast_left
	walk_fast_up
	walk_fast_up
	walk_fast_up
	delay_16
	walk_in_place_fast_down
	delay_16
	delay_16
	delay_16
	delay_16
	emote_exclamation_mark
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_right
	step_end

CherrygroveCity_Movement_GentToCenterFromRow14:
	walk_fast_left
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_in_place_fast_down
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	walk_in_place_fast_up
	step_end

CherrygroveCity_Movement_PlayerToCenterFromRow14:
	walk_left
	walk_left
	walk_up
	walk_up
	walk_up
	delay_16
	step_end

CherrygroveCity_Movement_GentComesToRow15:
	walk_down
	walk_down
	step_end

CherrygroveCity_Movement_GentRunsFromRow15:
	walk_fast_left
	walk_fast_left
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	delay_16
	walk_in_place_fast_down
	delay_16
	delay_16
	delay_16
	delay_16
	emote_exclamation_mark
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_right
	step_end

CherrygroveCity_Movement_GentToCenterFromRow15:
	walk_fast_left
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_in_place_fast_down
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	walk_in_place_fast_up
	step_end

CherrygroveCity_Movement_PlayerToCenterFromRow15:
	walk_left
	walk_left
	walk_up
	walk_up
	walk_up
	walk_up
	delay_16
	step_end

CherrygroveCity_Movement_GentComesToRow16:
	walk_down
	walk_down
	walk_down
	step_end

CherrygroveCity_Movement_GentRunsFromRow16:
	walk_fast_left
	walk_fast_left
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	delay_16
	walk_in_place_fast_down
	delay_16
	delay_16
	delay_16
	delay_16
	emote_exclamation_mark
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_right
	step_end

CherrygroveCity_Movement_GentToCenterFromRow16:
	walk_fast_left
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_in_place_fast_down
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	walk_in_place_fast_up
	step_end

CherrygroveCity_Movement_PlayerToCenterFromRow16:
	walk_left
	walk_left
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	delay_16
	step_end

CherrygroveCity_Movement_GentToMart:
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_in_place_fast_right
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	walk_in_place_fast_up
	step_end

CherrygroveCity_Movement_PlayerToMart:
	walk_up
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	delay_16
	delay_16
	walk_in_place_up
	step_end

CherrygroveCity_Movement_GentToRoute30:
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_up
	walk_fast_up
	walk_fast_left
	walk_in_place_fast_right
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	walk_in_place_fast_up
	step_end

CherrygroveCity_Movement_PlayerToRoute30:
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_up
	walk_up
	delay_16
	step_end

CherrygroveCity_Movement_GentToSea:
	walk_fast_down
	walk_fast_down
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_in_place_fast_up
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	walk_in_place_fast_left
	step_end

CherrygroveCity_Movement_PlayerToSea:
	walk_left
	walk_down
	walk_down
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	delay_16
	delay_16
	walk_in_place_left
	step_end

CherrygroveCity_Movement_GentToHouse:
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_in_place_fast_left
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	walk_fast_down
	walk_fast_down
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_in_place_fast_left
	step_end

CherrygroveCity_Movement_PlayerToHouse:
	delay_8
	walk_down
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_down
	walk_down
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	step_end

CherrygroveCity_Movement_GentGoesHome:
	walk_up
	walk_up
	walk_up
	step_end

CherrygroveCity_Text_FollowMe:
	.string "You’re a rookie Trainer, aren’t you? I\n"
	.string "can tell!\p"
	.string "That’s OK! Everyone is a rookie at some\n"
	.string "point!\p"
	.string "If you’d like, I can teach you a few\n"
	.string "things. OK, then! Follow me!$"

CherrygroveCity_Text_TooFast:
	.string "Ohh... I’m sorry. I forgot that you\n"
	.string "weren’t wearing the Running Shoes!\p"
	.string "I’ll try to go as slow as possible, so\n"
	.string "try keeping up!$"

CherrygroveCity_Text_PokemonCenter:
	.string "This is a Pokémon Center. They heal\n"
	.string "your Pokémon in no time at all.\p"
	.string "You’ll be relying on them a lot, so you\n"
	.string "better learn about them.$"

CherrygroveCity_Text_Mart:
	.string "This is a Pokémon Mart. They sell Poké\n"
	.string "Balls for catching wild Pokémon and\l"
	.string "other useful items.$"

CherrygroveCity_Text_Route30:
	.string "Route 30 is out this way.\p"
	.string "Trainers will be battling their Pokémon\n"
	.string "there.\p"
	.string "If you go a little farther, you’ll see Mr.\n"
	.string "Pokémon’s House.$"

CherrygroveCity_Text_Sea:
	.string "This is the sea, as you can see.\p"
	.string "Some Pokémon are found only in water.$"

CherrygroveCity_Text_MyHouse:
	.string "Here... It’s my house!\p"
	.string "For your effort keeping up with me, I’ll\n"
	.string "give you my Running Shoes! They’re still\l"
	.string "warm!\p"
	.string "... ...\p"
	.string "Got you, didn’t I? Don’t worry, these\n"
	.string "are brand new!$"

CherrygroveCity_Text_ReceivedShoes:
	.string "{PLAYER} received the Running Shoes\n"
	.string "from the Guide Gent!$"

CherrygroveCity_Text_HoldB:
	.string "The instructions read, “Hold the\n"
	.string "B Button down to sprint.”$"

CherrygroveCity_Text_OneMoreGift:
	.string "And one more thing! Let me put this in\n"
	.string "your Pokégear.$"

CherrygroveCity_Text_ReceivedMapCard::
	.string "The Map Card was added to the\n"
	.string "Pokégear!$"

CherrygroveCity_Text_ReadTheMap::
	.string "Now your Pokégear shows a map. You can\n"
	.string "open it from the menu at any time.\p"
	.string "I wish you luck on your journey!$"

CherrygroveCity_Text_MysticWater:
	.string "A Pokémon I caught had an item. I think\n"
	.string "it’s Mystic Water.\p"
	.string "I don’t need it, so do you want it?$"

CherrygroveCity_Text_BackToFishing:
	.string "Back to fishing for me, then.$"

CherrygroveCity_Text_LostToTrainers:
	.string "I battled the Trainers on the road. My\n"
	.string "Pokémon lost.\p"
	.string "They’re a mess! I must take them to a\n"
	.string "Pokémon Center.$"

CherrygroveCity_Text_Together:
	.string "When you’re with Pokémon, going\n"
	.string "anywhere is fun.$"

CherrygroveCity_Text_CitySign:
	.string "Cherrygrove City\n"
	.string "The City of Fragrant Flowers$"

CherrygroveCity_Text_GentsHouseSign:
	.string "Guide Gent’s House\n"
	.string "Full-of-Energy, High-Speed Old Man$"

CherrygroveCity_Movement_PlayerNotices:
	emote_exclamation_mark
	step_end

CherrygroveCity_Movement_RivalComes:
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	step_end

CherrygroveCity_Movement_PushedDown:
	face_up
	lock_facing_direction
	walk_fast_down
	unlock_facing_direction
	step_end

CherrygroveCity_Movement_PushedUp:
	face_down
	lock_facing_direction
	walk_fast_up
	unlock_facing_direction
	step_end

CherrygroveCity_Movement_RivalPassesAbove:
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	emote_exclamation_mark
	walk_in_place_fast_down
	delay_16
	walk_in_place_fast_up
	delay_16
	walk_in_place_fast_down
	delay_16
	walk_in_place_right
	delay_16
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_in_place_down
	step_end

CherrygroveCity_Movement_RivalPassesBelow:
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	emote_exclamation_mark
	walk_in_place_fast_down
	delay_16
	walk_in_place_fast_up
	delay_16
	walk_in_place_fast_down
	delay_16
	walk_in_place_right
	delay_16
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_in_place_up
	step_end

CherrygroveCity_Movement_RivalLeaves:
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	step_end

CherrygroveCity_Movement_PlayerLooksAfterRival:
	delay_16
	delay_16
	walk_in_place_left
	step_end

CherrygroveCity_Text_RivalIntro:
	.string "...\p"
	.string "You got a Pokémon at the Lab. What a\n"
	.string "waste.\p"
	.string "That’s a Pokémon that’s too good for a\n"
	.string "wimp like you.\p"
	.string "... Don’t you get what I’m saying?\p"
	.string "Well, I too have a good Pokémon. I’ll\n"
	.string "show you what I mean!$"

CherrygroveCity_Text_RivalDefeat:
	.string "...Humph! Are you happy you won?$"

CherrygroveCity_Text_RivalVictory:
	.string "...Humph! That was a waste of time.$"

CherrygroveCity_Text_RivalGreatest:
	.string "...\p"
	.string "Do you want to know who I am? ...\p"
	.string "I’m going to be the world’s greatest\n"
	.string "Pokémon Trainer.$"

CherrygroveCity_Text_RivalTrainerCard:
	.string "Give it back! That’s my Trainer Card!\p"
	.string "Oh no! You saw my name...$"
