Fernway_MapScripts::
	.byte 0

Fernway_EventScript_Hiker::
	msgbox Fernway_Text_Hiker, MSGBOX_NPC
	end

Fernway_EventScript_SignSouth::
	msgbox Fernway_Text_SignSouth, MSGBOX_SIGN
	end

Fernway_EventScript_SignNorth::
	msgbox Fernway_Text_SignNorth, MSGBOX_SIGN
	end

Fernway_Text_Hiker:
	.string "The path bends twice before the city.\n"
	.string "I have counted it on every trip.$"

Fernway_Text_SignSouth:
	.string "FERNWAY\n"
	.string "South: COPPERWICK$"

Fernway_Text_SignNorth:
	.string "FERNWAY\n"
	.string "North: LARKMOOR$"

Fernway_EventScript_Perrin::
	trainerbattle_single TRAINER_SINNOH_PERRIN, Fernway_Text_PerrinIntro, Fernway_Text_PerrinLose
	msgbox Fernway_Text_PerrinAfter, MSGBOX_AUTOCLOSE
	end

Fernway_Text_PerrinIntro:
	.string "I have walked this bend all morning\n"
	.string "waiting for somebody to battle!$"

Fernway_Text_PerrinLose:
	.string "That was worth the wait.$"

Fernway_Text_PerrinAfter:
	.string "North is the city. Rest there first.$"
