CherrygroveCity_MapScripts::
	.byte 0

CherrygroveCity_EventScript_GuideGent::
	lockall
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
	closemessage
	applymovement LOCALID_CHERRYGROVE_CITY_GUIDE_GENT, CherrygroveCity_Movement_GentGoesHome
	waitmovement 0
	playse SE_EXIT
	removeobject LOCALID_CHERRYGROVE_CITY_GUIDE_GENT
	fadedefaultbgm
	setvar VAR_CHERRYGROVE_CITY_STATE, 1
	releaseall
	end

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
