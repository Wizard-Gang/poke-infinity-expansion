VioletCityNorth_MapScripts::
	map_script MAP_SCRIPT_ON_FRAME_TABLE, VioletCityNorth_OnFrame
	.byte 0

VioletCityNorth_OnFrame:
	map_script_2 VAR_VIOLET_CITY_STATE, 1, Johto_EventScript_ElmCallsAboutEgg
	.2byte 0

VioletCityNorth_EventScript_Earl::
	lockall
	applymovement LOCALID_VIOLET_CITY_EARL, VioletCityNorth_Movement_Spin
	waitmovement 0
	faceplayer
	msgbox VioletCityNorth_Text_Bonjour, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, YES, VioletCityNorth_EventScript_EarlWon
	msgbox VioletCityNorth_Text_FollowMe, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_VIOLET_CITY_EARL, VioletCityNorth_Movement_Spin
	waitmovement 0
	fadescreen FADE_TO_BLACK
	playse SE_EXIT
	setflag FLAG_VIOLET_CITY_EARL_AT_SCHOOL
	removeobject LOCALID_VIOLET_CITY_EARL
	waitse
	fadescreen FADE_FROM_BLACK
	releaseall
	end

VioletCityNorth_EventScript_EarlWon:
	msgbox VioletCityNorth_Text_VeryNice, MSGBOX_DEFAULT
	releaseall
	end

VioletCityNorth_EventScript_PrimeTime::
	msgbox VioletCityNorth_Text_PrimeTime, MSGBOX_NPC
	end

VioletCityNorth_EventScript_MapMarks::
	msgbox VioletCityNorth_Text_MapMarks, MSGBOX_NPC
	end

VioletCityNorth_EventScript_TowerSign::
	msgbox VioletCityNorth_Text_TowerSign, MSGBOX_SIGN
	end

VioletCityNorth_Movement_Spin:
	face_left
	face_up
	face_right
	face_down
	face_left
	face_up
	face_right
	face_down
	step_end

VioletCityNorth_Text_Bonjour:
	.string "Bonjour! You are Trainer?\p"
	.string "Battle Gym Leader, win you did?$"

VioletCityNorth_Text_VeryNice:
	.string "Ooh, la la! Very indeed nice!$"

VioletCityNorth_Text_FollowMe:
	.string "Is that so? Then study shall you!\n"
	.string "Follow me!$"

VioletCityNorth_Text_PrimeTime:
	.string "Hey, you’re a Pokémon Trainer?\p"
	.string "If you beat the Gym Leader here, you’ll\n"
	.string "be ready for prime time!$"

VioletCityNorth_Text_MapMarks:
	.string "Did you know that Pokégear allows you\n"
	.string "to put marks and memos on its Map?\p"
	.string "I’d love to have one of those\n"
	.string "Pokégears, but my mom won’t let me.$"

VioletCityNorth_Text_TowerSign:
	.string "Sprout Tower\p"
	.string "Experience the Way of Pokémon\n"
	.string "to Cast Aside Your Doubts.$"
