DroverRoad_MapScripts::
	.byte 0

DroverRoad_EventScript_Camper::
	msgbox DroverRoad_Text_Camper, MSGBOX_NPC
	end

DroverRoad_EventScript_RoadSign::
	msgbox DroverRoad_Text_RoadSign, MSGBOX_SIGN
	end

DroverRoad_Text_Camper:
	.string "Three patches of grass, three chances\n"
	.string "to find something new.$"

DroverRoad_Text_RoadSign:
	.string "DROVER ROAD\n"
	.string "East: LANTERN PASS$"

DroverRoad_EventScript_Tilda::
	trainerbattle_single TRAINER_SINNOH_TILDA, DroverRoad_Text_TildaIntro, DroverRoad_Text_TildaLose
	msgbox DroverRoad_Text_TildaAfter, MSGBOX_AUTOCLOSE
	end

DroverRoad_Text_TildaIntro:
	.string "Mind the grass. My partner is napping\n"
	.string "in it. Oh, now it is awake!$"

DroverRoad_Text_TildaLose:
	.string "Back to sleep, little one.$"

DroverRoad_Text_TildaAfter:
	.string "The gate east of here is dark, but\n"
	.string "it is short.$"

DroverRoad_EventScript_RivalStops::
	lockall
	playse SE_PIN
	applymovement LOCALID_DROVER_ROAD_RIVAL, Common_Movement_ExclamationMark
	waitmovement LOCALID_DROVER_ROAD_RIVAL
	msgbox DroverRoad_Text_RivalIntro, MSGBOX_DEFAULT
	closemessage
	switch VAR_STARTER_MON
	case 0, DroverRoad_EventScript_BattleChimchar
	case 1, DroverRoad_EventScript_BattlePiplup
	case 2, DroverRoad_EventScript_BattleTurtwig
	releaseall
	end

@ A lost battle ends the script, so the rival waits here again.
DroverRoad_EventScript_BattleTurtwig:
	trainerbattle_no_intro TRAINER_SINNOH_RIVAL_2_TURTWIG, DroverRoad_Text_RivalLose
	goto DroverRoad_EventScript_RivalLeaves

DroverRoad_EventScript_BattleChimchar:
	trainerbattle_no_intro TRAINER_SINNOH_RIVAL_2_CHIMCHAR, DroverRoad_Text_RivalLose
	goto DroverRoad_EventScript_RivalLeaves

DroverRoad_EventScript_BattlePiplup:
	trainerbattle_no_intro TRAINER_SINNOH_RIVAL_2_PIPLUP, DroverRoad_Text_RivalLose
	goto DroverRoad_EventScript_RivalLeaves

DroverRoad_EventScript_RivalLeaves:
	checkitem ITEM_PARCEL
	call_if_eq VAR_RESULT, TRUE, DroverRoad_EventScript_HandOverParcel
	msgbox DroverRoad_Text_RivalGoes, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	setflag FLAG_HIDE_DROVER_ROAD_RIVAL
	removeobject LOCALID_DROVER_ROAD_RIVAL
	setvar VAR_DROVER_ROAD_STATE, 1
	fadescreen FADE_FROM_BLACK
	releaseall
	end

DroverRoad_EventScript_HandOverParcel:
	msgbox DroverRoad_Text_Parcel, MSGBOX_DEFAULT
	removeitem ITEM_PARCEL
	return

DroverRoad_Text_RivalIntro:
	.string "There you are, {PLAYER}! I have been\n"
	.string "counting trees to pass the time.\p"
	.string "Show me what your team learned on\n"
	.string "the way here!$"

DroverRoad_Text_RivalLose:
	.string "I counted on winning that one.$"

DroverRoad_Text_Parcel:
	.string "A parcel from home? You carried it all\n"
	.string "this way for me? Thank you!$"

DroverRoad_Text_RivalGoes:
	.string "There is a Gym past the gate. I will\n"
	.string "train first and see you there!$"
