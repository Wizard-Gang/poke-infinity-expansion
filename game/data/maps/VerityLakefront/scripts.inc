VerityLakefront_MapScripts::
	.byte 0

VerityLakefront_EventScript_TrainerTipsSignpost::
	msgbox VerityLakefront_Text_LakeVerityAhead, MSGBOX_SIGN
	end

VerityLakefront_EventScript_Rival::
	msgbox VerityLakefront_Text_NothingToFear, MSGBOX_NPC
	end

VerityLakefront_EventScript_WereAtTheLake::
	lockall
	getplayerxy VAR_0x8004, VAR_0x8005
	call_if_eq VAR_0x8004, 48, VerityLakefront_EventScript_RivalJoinsLeft
	call_if_eq VAR_0x8004, 49, VerityLakefront_EventScript_RivalJoinsRight
	applymovement LOCALID_PLAYER, VerityLakefront_Movement_PlayerFaceRival
	waitmovement LOCALID_PLAYER
	msgbox VerityLakefront_Text_WereAtTheLake, MSGBOX_DEFAULT
	closemessage
	goto VerityLakefront_EventScript_WalkToLakeVerity

VerityLakefront_EventScript_RivalJoinsLeft:
	applymovement LOCALID_VERITY_LAKEFRONT_RIVAL, VerityLakefront_Movement_RivalJoinsLeft
	waitmovement LOCALID_VERITY_LAKEFRONT_RIVAL
	return

VerityLakefront_EventScript_RivalJoinsRight:
	applymovement LOCALID_VERITY_LAKEFRONT_RIVAL, VerityLakefront_Movement_RivalJoinsRight
	waitmovement LOCALID_VERITY_LAKEFRONT_RIVAL
	return

VerityLakefront_EventScript_WalkToLakeVerity:
	applymovement LOCALID_PLAYER, VerityLakefront_Movement_PlayerEnterLakeVerity
	applymovement LOCALID_VERITY_LAKEFRONT_RIVAL, VerityLakefront_Movement_RivalEnterLakeVerity
	waitmovement LOCALID_PLAYER
	waitmovement LOCALID_VERITY_LAKEFRONT_RIVAL
	goto VerityLakefront_EventScript_WarpToLakeVerity

VerityLakefront_EventScript_WarpToLakeVerity:
	setvar VAR_VERITY_LAKEFRONT_STATE, 1
	setflag FLAG_HIDE_VERITY_LAKEFRONT_RIVAL
	releaseall
	playse SE_EXIT
	fadescreen FADE_TO_BLACK
	warp MAP_LAKE_VERITY, 46, 54
	waitstate
	releaseall
	end

VerityLakefront_Movement_PlayerFaceRival:
	walk_in_place_down
	step_end

VerityLakefront_Movement_PlayerEnterLakeVerity:
	walk_up
	set_invisible
	step_end

VerityLakefront_Movement_RivalEnterLakeVerity:
	walk_up
	walk_up
	set_invisible
	step_end

VerityLakefront_Movement_RivalJoinsLeft:
	walk_left
	walk_left
	walk_left
	walk_up
	walk_up
	step_end

VerityLakefront_Movement_RivalJoinsRight:
	walk_left
	walk_left
	walk_up
	walk_up
	step_end

VerityLakefront_Text_LakeVerityAhead:
	.string "Lake Verity Ahead\p"
	.string "According to legend, this lake is home\n"
	.string "to the Pokémon said to be “The Being of\l"
	.string "Emotion.”\p"
	.string "It is because of this Pokémon that\n"
	.string "people can experience sorrow and joy.$"

VerityLakefront_Text_WereAtTheLake:
	.string "{RIVAL}: All right!\n"
	.string "We’re at the lake!\p"
	.string "Get ready, because we’re capturing\n"
	.string "that legendary Pokémon.\p"
	.string "Trust me on this one. It’s here.\n"
	.string "It even says so on the sign!$"

VerityLakefront_Text_NothingToFear:
	.string "{RIVAL}: Me and you together,\n"
	.string "we’ve got nothing to fear!$"
