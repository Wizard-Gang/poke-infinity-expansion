Route202_MapScripts::
	.byte 0

Route202_EventScript_Hiker::
	msgbox Route202_Text_Hiker, MSGBOX_NPC
	end

Route202_EventScript_SignSouth::
	msgbox Route202_Text_SignSouth, MSGBOX_SIGN
	end

Route202_EventScript_SignNorth::
	msgbox Route202_Text_SignNorth, MSGBOX_SIGN
	end

Route202_Text_Hiker:
	.string "The path bends twice before the city.\n"
	.string "I have counted it on every trip.$"

Route202_Text_SignSouth:
	.string "ROUTE 202\n"
	.string "South: SANDGEM TOWN$"

Route202_Text_SignNorth:
	.string "ROUTE 202\n"
	.string "North: JUBILIFE CITY$"

Route202_EventScript_Perrin::
	trainerbattle_single TRAINER_SINNOH_PERRIN, Route202_Text_PerrinIntro, Route202_Text_PerrinLose
	msgbox Route202_Text_PerrinAfter, MSGBOX_AUTOCLOSE
	end

Route202_Text_PerrinIntro:
	.string "I have walked this bend all morning\n"
	.string "waiting for somebody to battle!$"

Route202_Text_PerrinLose:
	.string "That was worth the wait.$"

Route202_Text_PerrinAfter:
	.string "North is the city. Rest there first.$"
