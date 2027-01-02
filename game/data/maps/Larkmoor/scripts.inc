Larkmoor_MapScripts::
	.byte 0

Larkmoor_EventScript_Gardener::
	msgbox Larkmoor_Text_Gardener, MSGBOX_NPC
	end

Larkmoor_EventScript_Courier::
	msgbox Larkmoor_Text_Courier, MSGBOX_NPC
	end

Larkmoor_EventScript_CitySign::
	msgbox Larkmoor_Text_CitySign, MSGBOX_SIGN
	end

Larkmoor_Text_Gardener:
	.string "I planted the flowers by the school.\n"
	.string "The pupils water them, mostly.$"

Larkmoor_Text_Courier:
	.string "Every road I walk starts at this\n"
	.string "crossing. My boots agree.$"

Larkmoor_Text_CitySign:
	.string "LARKMOOR\n"
	.string "Where the roads meet$"
