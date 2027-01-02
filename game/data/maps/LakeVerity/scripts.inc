LakeVerity_MapScripts::
	map_script MAP_SCRIPT_ON_FRAME_TABLE, LakeVerity_OnFrame
	map_script MAP_SCRIPT_ON_WARP_INTO_MAP_TABLE, LakeVerity_OnWarp
	.byte 0

LakeVerity_OnFrame:
	map_script_2 VAR_LAKE_VERITY_STATE, 0, LakeVerity_EventScript_Cyrus
	.2byte 0

LakeVerity_OnWarp:
	map_script_2 VAR_LAKE_VERITY_STATE, 0, LakeVerity_EventScript_PlayerLooksUp
	.2byte 0

LakeVerity_EventScript_PlayerLooksUp::
	turnobject LOCALID_PLAYER, DIR_NORTH
	end

LakeVerity_EventScript_Cyrus::
	lockall
	applymovement LOCALID_LAKE_VERITY_RIVAL, LakeVerity_Movement_RivalEnter
	applymovement LOCALID_PLAYER, LakeVerity_Movement_PlayerEnter
	waitmovement LOCALID_LAKE_VERITY_RIVAL
	waitmovement LOCALID_PLAYER
	msgbox LakeVerity_Text_WhatsGoingOn, MSGBOX_DEFAULT
	closemessage
	special SpawnCameraObject
	applymovement LOCALID_CAMERA, LakeVerity_Movement_PanToCyrus
	waitmovement LOCALID_CAMERA
	delay 30
	msgbox LakeVerity_Text_MakeTimeAndSpaceMine, MSGBOX_DEFAULT
	closemessage
	delay 60
	applymovement LOCALID_LAKE_VERITY_CYRUS, LakeVerity_Movement_CyrusWalkToPlayer
	applymovement LOCALID_CAMERA, LakeVerity_Movement_PanBackToPlayer
	waitmovement LOCALID_LAKE_VERITY_CYRUS
	waitmovement LOCALID_CAMERA
	special RemoveCameraObject
	msgbox LakeVerity_Text_AllowMeToPass, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_LAKE_VERITY_RIVAL, LakeVerity_Movement_RivalMoveAwayForCyrus
	applymovement LOCALID_PLAYER, LakeVerity_Movement_PlayerWatchRivalMoveAwayForCyrus
	waitmovement LOCALID_LAKE_VERITY_RIVAL
	waitmovement LOCALID_PLAYER
	applymovement LOCALID_LAKE_VERITY_CYRUS, LakeVerity_Movement_CyrusLeave
	waitmovement LOCALID_LAKE_VERITY_CYRUS
	playse SE_EXIT
	removeobject LOCALID_LAKE_VERITY_CYRUS
	delay 100
	applymovement LOCALID_PLAYER, LakeVerity_Movement_PlayerLookAtExit
	applymovement LOCALID_LAKE_VERITY_RIVAL, LakeVerity_Movement_RivalWalkToExit
	waitmovement LOCALID_PLAYER
	waitmovement LOCALID_LAKE_VERITY_RIVAL
	msgbox LakeVerity_Text_WhatWasThatAbout, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_LAKE_VERITY_RIVAL, LakeVerity_Movement_RivalFacePlayer
	applymovement LOCALID_PLAYER, LakeVerity_Movement_PlayerFaceRival
	waitmovement LOCALID_LAKE_VERITY_RIVAL
	waitmovement LOCALID_PLAYER
	delay 60
	msgbox LakeVerity_Text_LetsCatchThatLegendary, MSGBOX_DEFAULT
	playmoncry SPECIES_MESPRIT, CRY_MODE_ENCOUNTER
	msgbox LakeVerity_Text_LegendaryCry, MSGBOX_DEFAULT
	waitmoncry
	closemessage
	applymovement LOCALID_LAKE_VERITY_RIVAL, LakeVerity_Movement_RivalNoticeAndLookForLegendary
	applymovement LOCALID_PLAYER, LakeVerity_Movement_PlayerWatchRivalLookForLegendary
	waitmovement LOCALID_LAKE_VERITY_RIVAL
	waitmovement LOCALID_PLAYER
	delay 30
	applymovement LOCALID_LAKE_VERITY_RIVAL, LakeVerity_Movement_RivalWalkOnSpotWest
	waitmovement LOCALID_LAKE_VERITY_RIVAL
	msgbox LakeVerity_Text_ThatWasTheLegendaryCrying, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_LAKE_VERITY_RIVAL, LakeVerity_Movement_RivalExclamationMark
	waitmovement LOCALID_LAKE_VERITY_RIVAL
	delay 30
	msgbox LakeVerity_Text_WaitWeDontHavePokeballs, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_LAKE_VERITY_RIVAL, LakeVerity_Movement_RivalLeave
	applymovement LOCALID_PLAYER, LakeVerity_Movement_PlayerWatchRivalLeave
	waitmovement LOCALID_LAKE_VERITY_RIVAL
	waitmovement LOCALID_PLAYER
	setflag FLAG_HIDE_LAKE_VERITY_RIVAL
	removeobject LOCALID_LAKE_VERITY_RIVAL
	playse SE_EXIT
	goto LakeVerity_EventScript_EndRivalFollower

LakeVerity_EventScript_EndRivalFollower:
	setvar VAR_ROUTE201_STATE, 4
	setvar VAR_LAKE_VERITY_STATE, 1
	releaseall
	end

LakeVerity_Movement_RivalEnter:
	walk_fast_up
	step_end

LakeVerity_Movement_PlayerEnter:
	walk_up
	step_end

LakeVerity_Movement_PanToCyrus:
	delay_16
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	step_end

LakeVerity_Movement_CyrusWalkToPlayer:
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_left
	walk_down
	walk_down
	walk_down
	walk_down
	step_end

LakeVerity_Movement_PanBackToPlayer:
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	step_end

LakeVerity_Movement_RivalMoveAwayForCyrus:
	walk_right
	walk_in_place_left
	step_end

LakeVerity_Movement_PlayerWatchRivalMoveAwayForCyrus:
	walk_in_place_right
	step_end

LakeVerity_Movement_CyrusLeave:
	walk_down
	walk_down
	walk_down
	set_invisible
	step_end

LakeVerity_Movement_PlayerLookAtExit:
	walk_in_place_down
	step_end

LakeVerity_Movement_RivalWalkToExit:
	walk_left
	walk_in_place_down
	step_end

LakeVerity_Movement_RivalFacePlayer:
	walk_in_place_fast_left
	step_end

LakeVerity_Movement_PlayerFaceRival:
	walk_in_place_right
	step_end

LakeVerity_Movement_RivalNoticeAndLookForLegendary:
	emote_exclamation_mark
	walk_fast_up
	walk_fast_up
	walk_fast_up
	delay_16
	delay_16
	delay_16
	walk_in_place_fast_left
	delay_16
	walk_in_place_fast_up
	delay_16
	delay_16
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_in_place_fast_left
	step_end

LakeVerity_Movement_PlayerWatchRivalLookForLegendary:
	delay_16
	delay_16
	delay_16
	delay_16
	walk_in_place_up
	delay_16
	delay_16
	delay_16
	delay_16
	delay_16
	delay_16
	delay_16
	delay_16
	delay_16
	walk_in_place_right
	step_end

LakeVerity_Movement_RivalWalkOnSpotWest:
	walk_in_place_fast_left
	walk_in_place_fast_left
	walk_in_place_fast_left
	walk_in_place_fast_left
	step_end

LakeVerity_Movement_RivalExclamationMark:
	emote_exclamation_mark
	step_end

LakeVerity_Movement_RivalLeave:
	walk_fast_down
	walk_fast_down
	step_end

LakeVerity_Movement_PlayerWatchRivalLeave:
	walk_in_place_down
	step_end

LakeVerity_Text_WhatsGoingOn:
	.string "{RIVAL}: What’s going on...?$"

LakeVerity_Text_MakeTimeAndSpaceMine:
	.string "...The flowing time...\n"
	.string "...The expanding space...\p"
	.string "I will make it all mine one day...\n"
	.string "Cyrus is my name. Remember it...\p"
	.string "Until then, sleep while you can,\n"
	.string "legendary Pokémon of the lake bed...$"

LakeVerity_Text_AllowMeToPass:
	.string "Allow me to pass.\n"
	.string "Step aside.$"

LakeVerity_Text_WhatWasThatAbout:
	.string "{RIVAL}: What was that about?\n"
	.string "Weird guy...$"

LakeVerity_Text_LetsCatchThatLegendary:
	.string "OK, {PLAYER}!\n"
	.string "Let’s catch that legendary Pokémon!$"

LakeVerity_Text_LegendaryCry:
	.string "Kyauuun!$"

LakeVerity_Text_ThatWasTheLegendaryCrying:
	.string "{RIVAL}: !\n"
	.string "Did you hear that, {PLAYER}?!\p"
	.string "That was the legendary Pokémon crying!\n"
	.string "That had to be it!\p"
	.string "OK! This is our chance!\n"
	.string "Let’s catch it!$"

LakeVerity_Text_WaitWeDontHavePokeballs:
	.string "...Wait!\n"
	.string "What...?!\p"
	.string "We don’t have anything on us!\p"
	.string "You know, Poké Balls!\n"
	.string "P-O-K-accent-E Balls!\p"
	.string "If we don’t have those, we can’t catch\n"
	.string "Pokémon or take them around with us!\p"
	.string "...Do you think Prof. Rowan’d give us\n"
	.string "some if we asked him?\p"
	.string "You know, you remember what he said,\n"
	.string "don’t you?\p"
	.string "He said to visit him at his lab if we\n"
	.string "needed anything.\p"
	.string "OK, {PLAYER}!\n"
	.string "I’ll race you!\p"
	.string "First one to the professor’s lab in\n"
	.string "Sandgem Town rules!$"
