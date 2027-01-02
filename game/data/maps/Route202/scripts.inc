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
