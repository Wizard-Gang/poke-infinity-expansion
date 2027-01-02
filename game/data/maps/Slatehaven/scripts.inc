Slatehaven_MapScripts::
	.byte 0

Slatehaven_EventScript_Foreman::
	msgbox Slatehaven_Text_Foreman, MSGBOX_NPC
	end

Slatehaven_EventScript_CitySign::
	msgbox Slatehaven_Text_CitySign, MSGBOX_SIGN
	end

Slatehaven_Text_Foreman:
	.string "We cut this town out of the hill,\n"
	.string "one cart of stone at a time.$"

Slatehaven_Text_CitySign:
	.string "SLATEHAVEN\n"
	.string "Built on stone and hard work$"
