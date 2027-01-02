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
