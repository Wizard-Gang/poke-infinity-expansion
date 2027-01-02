Route203_MapScripts::
	.byte 0

Route203_EventScript_Camper::
	msgbox Route203_Text_Camper, MSGBOX_NPC
	end

Route203_EventScript_RoadSign::
	msgbox Route203_Text_RoadSign, MSGBOX_SIGN
	end

Route203_Text_Camper:
	.string "Three patches of grass, three chances\n"
	.string "to find something new.$"

Route203_Text_RoadSign:
	.string "ROUTE 203\n"
	.string "East: OREBURGH GATE$"

Route203_EventScript_Tilda::
	trainerbattle_single TRAINER_SINNOH_TILDA, Route203_Text_TildaIntro, Route203_Text_TildaLose
	msgbox Route203_Text_TildaAfter, MSGBOX_AUTOCLOSE
	end

Route203_Text_TildaIntro:
	.string "Mind the grass. My partner is napping\n"
	.string "in it. Oh, now it is awake!$"

Route203_Text_TildaLose:
	.string "Back to sleep, little one.$"

Route203_Text_TildaAfter:
	.string "The gate east of here is dark, but\n"
	.string "it is short.$"

Route203_EventScript_RivalStops::
	lockall
	playse SE_PIN
	applymovement LOCALID_ROUTE203_RIVAL, Common_Movement_ExclamationMark
	waitmovement LOCALID_ROUTE203_RIVAL
	msgbox Route203_Text_RivalIntro, MSGBOX_DEFAULT
	closemessage
	switch VAR_STARTER_MON
	case 0, Route203_EventScript_BattleChimchar
	case 1, Route203_EventScript_BattlePiplup
	case 2, Route203_EventScript_BattleTurtwig
	releaseall
	end

@ A lost battle ends the script, so the rival waits here again.
Route203_EventScript_BattleTurtwig:
	trainerbattle_no_intro TRAINER_SINNOH_RIVAL_2_TURTWIG, Route203_Text_RivalLose
	goto Route203_EventScript_RivalLeaves

Route203_EventScript_BattleChimchar:
	trainerbattle_no_intro TRAINER_SINNOH_RIVAL_2_CHIMCHAR, Route203_Text_RivalLose
	goto Route203_EventScript_RivalLeaves

Route203_EventScript_BattlePiplup:
	trainerbattle_no_intro TRAINER_SINNOH_RIVAL_2_PIPLUP, Route203_Text_RivalLose
	goto Route203_EventScript_RivalLeaves

Route203_EventScript_RivalLeaves:
	checkitem ITEM_PARCEL
	call_if_eq VAR_RESULT, TRUE, Route203_EventScript_HandOverParcel
	msgbox Route203_Text_RivalGoes, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	setflag FLAG_HIDE_ROUTE_203_RIVAL
	removeobject LOCALID_ROUTE203_RIVAL
	setvar VAR_ROUTE203_STATE, 1
	fadescreen FADE_FROM_BLACK
	releaseall
	end

Route203_EventScript_HandOverParcel:
	msgbox Route203_Text_Parcel, MSGBOX_DEFAULT
	removeitem ITEM_PARCEL
	return

Route203_Text_RivalIntro:
	.string "There you are, {PLAYER}! I have been\n"
	.string "counting trees to pass the time.\p"
	.string "Show me what your team learned on\n"
	.string "the way here!$"

Route203_Text_RivalLose:
	.string "I counted on winning that one.$"

Route203_Text_Parcel:
	.string "A parcel from home? You carried it all\n"
	.string "this way for me? Thank you!$"

Route203_Text_RivalGoes:
	.string "There is a Gym past the gate. I will\n"
	.string "train first and see you there!$"
