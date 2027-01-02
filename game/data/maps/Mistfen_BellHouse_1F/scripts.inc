Mistfen_BellHouse_1F_MapScripts::
	.byte 0

Mistfen_BellHouse_1F_EventScript_HushLower::
	trainerbattle_single TRAINER_SINNOH_HUSH_BELL_HOUSE_1, Mistfen_BellHouse_1F_Text_HushLowerIntro, Mistfen_BellHouse_1F_Text_HushLowerDefeat
	msgbox Mistfen_BellHouse_1F_Text_HushLowerPostBattle, MSGBOX_AUTOCLOSE
	end

Mistfen_BellHouse_1F_EventScript_HushUpper::
	trainerbattle_single TRAINER_SINNOH_HUSH_BELL_HOUSE_2, Mistfen_BellHouse_1F_Text_HushUpperIntro, Mistfen_BellHouse_1F_Text_HushUpperDefeat
	msgbox Mistfen_BellHouse_1F_Text_HushUpperPostBattle, MSGBOX_AUTOCLOSE
	end

Mistfen_BellHouse_1F_EventScript_Drum::
	lockall
	goto_if_set FLAG_CAUGHT_MISTFEN_ROTOM, Mistfen_BellHouse_1F_EventScript_DrumEmpty
	goto_if_eq VAR_STILLWATER_STATE, 0, Mistfen_BellHouse_1F_EventScript_DrumStill
	msgbox Mistfen_BellHouse_1F_Text_DrumHums, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Mistfen_BellHouse_1F_EventScript_LeaveDrum
	closemessage
	playmoncry SPECIES_ROTOM, CRY_MODE_ENCOUNTER
	delay 40
	waitmoncry
	setwildbattle SPECIES_ROTOM, 32
	dowildbattle
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_eq VAR_RESULT, B_OUTCOME_CAUGHT, Mistfen_BellHouse_1F_EventScript_CaughtRotom
@ It comes back until the player catches it.
	msgbox Mistfen_BellHouse_1F_Text_DrumRests, MSGBOX_DEFAULT
	releaseall
	end

Mistfen_BellHouse_1F_EventScript_CaughtRotom:
	setflag FLAG_CAUGHT_MISTFEN_ROTOM
	releaseall
	end

Mistfen_BellHouse_1F_EventScript_DrumStill:
	msgbox Mistfen_BellHouse_1F_Text_DrumStill, MSGBOX_DEFAULT
Mistfen_BellHouse_1F_EventScript_LeaveDrum:
	releaseall
	end

Mistfen_BellHouse_1F_EventScript_DrumEmpty:
	msgbox Mistfen_BellHouse_1F_Text_DrumEmpty, MSGBOX_DEFAULT
	releaseall
	end

Mistfen_BellHouse_1F_Text_HushLowerIntro:
	.string "…You found the way. Without a sound?$"

Mistfen_BellHouse_1F_Text_HushLowerDefeat:
	.string "…I heard that.$"

Mistfen_BellHouse_1F_Text_HushLowerPostBattle:
	.string "…The marsh is quiet now. Isn’t it\n"
	.string "better?$"

Mistfen_BellHouse_1F_Text_HushUpperIntro:
	.string "…Every stair creaks. I hate this\n"
	.string "house.$"

Mistfen_BellHouse_1F_Text_HushUpperDefeat:
	.string "…It creaks even louder now.$"

Mistfen_BellHouse_1F_Text_HushUpperPostBattle:
	.string "…Morrow is upstairs. He can hear you\n"
	.string "breathe.$"

Mistfen_BellHouse_1F_Text_DrumStill:
	.string "An old drum that once turned the\n"
	.string "bell’s gears. It’s cold.$"

Mistfen_BellHouse_1F_Text_DrumHums:
	.string "The old drum hums, though nothing\n"
	.string "drives it. Sparks jump around its\l"
	.string "rim. Touch it?$"

Mistfen_BellHouse_1F_Text_DrumRests:
	.string "The drum spins once and stops.\n"
	.string "Whatever is in there is still\l"
	.string "watching.$"

Mistfen_BellHouse_1F_Text_DrumEmpty:
	.string "The old drum is cold and still.$"
