TwinleafTown_RivalsHouse_2F_MapScripts::
	map_script MAP_SCRIPT_ON_FRAME_TABLE, TwinleafTown_RivalsHouse_2F_OnFrame
	.byte 0

TwinleafTown_RivalsHouse_2F_OnFrame:
	map_script_2 VAR_TWINLEAF_RIVALS_ROOM_STATE, 0, TwinleafTown_RivalsHouse_2F_EventScript_Rival
	.2byte 0

TwinleafTown_RivalsHouse_2F_EventScript_Wii::
	msgbox TwinleafTown_RivalsHouse_2F_Text_ItsAWii, MSGBOX_SIGN
	end

TwinleafTown_RivalsHouse_2F_EventScript_PC::
	lockall
	msgbox TwinleafTown_RivalsHouse_2F_Text_PCAdventureRules, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

TwinleafTown_RivalsHouse_2F_EventScript_Rival::
	lockall
	msgbox TwinleafTown_RivalsHouse_2F_Text_TakeBagAndJournal, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_TWINLEAF_TOWN_RIVALS_HOUSE_2F_RIVAL, TwinleafTown_RivalsHouse_2F_Movement_RivalNoticePlayer
	waitmovement LOCALID_TWINLEAF_TOWN_RIVALS_HOUSE_2F_RIVAL
	playbgm MUS_RG_ENCOUNTER_RIVAL, FALSE
	msgbox TwinleafTown_RivalsHouse_2F_Text_WaitingOnTheRoad, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_TWINLEAF_TOWN_RIVALS_HOUSE_2F_RIVAL, TwinleafTown_RivalsHouse_2F_Movement_RivalLeave
	applymovement LOCALID_PLAYER, TwinleafTown_RivalsHouse_2F_Movement_PlayerMoveAwayFromStairs
	waitmovement LOCALID_TWINLEAF_TOWN_RIVALS_HOUSE_2F_RIVAL
	waitmovement LOCALID_PLAYER
	playse SE_EXIT
	removeobject LOCALID_TWINLEAF_TOWN_RIVALS_HOUSE_2F_RIVAL
	fadedefaultbgm
	setflag FLAG_TWINLEAF_RIVAL_LEFT_HOME
	setvar VAR_TWINLEAF_RIVALS_ROOM_STATE, 1
	setvar VAR_TWINLEAF_TOWN_EXIT_STATE, 2
	releaseall
	end

TwinleafTown_RivalsHouse_2F_Movement_RivalNoticePlayer:
	walk_in_place_left
	emote_exclamation_mark
	step_end

TwinleafTown_RivalsHouse_2F_Movement_RivalLeave:
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_up
	walk_fast_left
	walk_fast_left
	walk_fast_left
	set_invisible
	step_end

TwinleafTown_RivalsHouse_2F_Movement_PlayerMoveAwayFromStairs:
	delay_16
	delay_16
	walk_down
	walk_in_place_up
	step_end

TwinleafTown_RivalsHouse_2F_Text_ItsAWii:
	.string "It’s a Wii!\n"
	.string "It’s controlled by a Wii Remote!$"

TwinleafTown_RivalsHouse_2F_Text_PCAdventureRules:
	.string "{PLAYER} checked the PC screen.\p"
	.string "Adventure Rule No. 1\n"
	.string "The START Button opens the menu!\p"
	.string "Adventure Rule No. 2\n"
	.string "Record your progress with SAVE.\p"
	.string "There is nothing else on here...$"

TwinleafTown_RivalsHouse_2F_Text_TakeBagAndJournal:
	.string "{RIVAL}: ...I’d better take\n"
	.string "my Bag and Journal, too...$"

TwinleafTown_RivalsHouse_2F_Text_WaitingOnTheRoad:
	.string "Oh, hey, {PLAYER}!\p"
	.string "I’ll be waiting on the road!\n"
	.string "It’s a $10 million fine if you’re late!$"
