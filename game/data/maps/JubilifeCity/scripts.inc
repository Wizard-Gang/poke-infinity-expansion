JubilifeCity_MapScripts::
	.byte 0

JubilifeCity_EventScript_Gardener::
	msgbox JubilifeCity_Text_Gardener, MSGBOX_NPC
	end

JubilifeCity_EventScript_Courier::
	msgbox JubilifeCity_Text_Courier, MSGBOX_NPC
	end

JubilifeCity_EventScript_CitySign::
	msgbox JubilifeCity_Text_CitySign, MSGBOX_SIGN
	end

JubilifeCity_Text_Gardener:
	.string "I planted the flowers by the school.\n"
	.string "The pupils water them, mostly.$"

JubilifeCity_Text_Courier:
	.string "Every road I walk starts at this\n"
	.string "crossing. My boots agree.$"

JubilifeCity_Text_CitySign:
	.string "JUBILIFE CITY\n"
	.string "Where the roads meet$"
