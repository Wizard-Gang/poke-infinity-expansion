OreburghCity_MapScripts::
	.byte 0

OreburghCity_EventScript_Foreman::
	msgbox OreburghCity_Text_Foreman, MSGBOX_NPC
	end

OreburghCity_EventScript_CitySign::
	msgbox OreburghCity_Text_CitySign, MSGBOX_SIGN
	end

OreburghCity_Text_Foreman:
	.string "We cut this town out of the hill,\n"
	.string "one cart of stone at a time.$"

OreburghCity_Text_CitySign:
	.string "OREBURGH CITY\n"
	.string "Built on stone and hard work$"
