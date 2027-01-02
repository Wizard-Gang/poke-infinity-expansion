TidebellCave_MapScripts::
	.byte 0

TidebellCave_EventScript_Fergus::
	trainerbattle_single TRAINER_SINNOH_HIKER_FERGUS, TidebellCave_Text_FergusIntro, TidebellCave_Text_FergusDefeat
	msgbox TidebellCave_Text_FergusPostBattle, MSGBOX_AUTOCLOSE
	end

TidebellCave_EventScript_Edgar::
	trainerbattle_single TRAINER_SINNOH_RUIN_MANIAC_EDGAR, TidebellCave_Text_EdgarIntro, TidebellCave_Text_EdgarDefeat
	msgbox TidebellCave_Text_EdgarPostBattle, MSGBOX_AUTOCLOSE
	end

TidebellCave_EventScript_ChamberSign::
	msgbox TidebellCave_Text_ChamberSign, MSGBOX_SIGN
	end

TidebellCave_Text_FergusIntro:
	.string "Solid rock on every side! There’s\n"
	.string "nothing like it!$"

TidebellCave_Text_FergusDefeat:
	.string "You hit like a landslide!$"

TidebellCave_Text_FergusPostBattle:
	.string "The roof here carries every sound.\n"
	.string "The bell used to shake my teeth.$"

TidebellCave_Text_EdgarIntro:
	.string "Old shells, old salt, old stories.\n"
	.string "This cave keeps them all!$"

TidebellCave_Text_EdgarDefeat:
	.string "Buried! I’m buried!$"

TidebellCave_Text_EdgarPostBattle:
	.string "They hung the bell in here because\n"
	.string "the cave makes it louder. Clever\l"
	.string "folk.$"

TidebellCave_Text_ChamberSign:
	.string "Bell chamber ahead\p"
	.string "Ring only at the turn of the tide.$"
