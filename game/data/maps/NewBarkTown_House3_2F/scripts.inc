NewBarkTown_House3_2F_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, NewBarkTown_House3_2F_OnTransition
	.byte 0

NewBarkTown_House3_2F_OnTransition:
	checkplayergender
	call_if_eq VAR_RESULT, MALE, NewBarkTown_House3_2F_EventScript_FriendIsLyra
	call_if_eq VAR_RESULT, FEMALE, NewBarkTown_House3_2F_EventScript_FriendIsEthan
	end

NewBarkTown_House3_2F_EventScript_FriendIsLyra:
	setvar VAR_OBJ_GFX_ID_0, OBJ_EVENT_GFX_RIVAL_MAY_NORMAL
	return

NewBarkTown_House3_2F_EventScript_FriendIsEthan:
	setvar VAR_OBJ_GFX_ID_0, OBJ_EVENT_GFX_RIVAL_BRENDAN_NORMAL
	return

NewBarkTown_House3_2F_EventScript_Friend::
	lock
	faceplayer
	goto_if_set FLAG_SYS_POKEMON_GET, NewBarkTown_House3_2F_EventScript_FriendAfterStarter
	checkplayergender
	call_if_eq VAR_RESULT, MALE, NewBarkTown_House3_2F_EventScript_GoToTheLabLyra
	call_if_eq VAR_RESULT, FEMALE, NewBarkTown_House3_2F_EventScript_GoToTheLabEthan
	release
	end

NewBarkTown_House3_2F_EventScript_FriendAfterStarter:
	bufferpartymonnick STR_VAR_2, 0
	checkplayergender
	call_if_eq VAR_RESULT, MALE, NewBarkTown_House3_2F_EventScript_LooksGoodLyra
	call_if_eq VAR_RESULT, FEMALE, NewBarkTown_House3_2F_EventScript_LooksGoodEthan
	release
	end

NewBarkTown_House3_2F_EventScript_GoToTheLabLyra:
	msgbox NewBarkTown_House3_2F_Text_GoToTheLabLyra, MSGBOX_DEFAULT
	return

NewBarkTown_House3_2F_EventScript_GoToTheLabEthan:
	msgbox NewBarkTown_House3_2F_Text_GoToTheLabEthan, MSGBOX_DEFAULT
	return

NewBarkTown_House3_2F_EventScript_LooksGoodLyra:
	msgbox NewBarkTown_House3_2F_Text_LooksGoodLyra, MSGBOX_DEFAULT
	return

NewBarkTown_House3_2F_EventScript_LooksGoodEthan:
	msgbox NewBarkTown_House3_2F_Text_LooksGoodEthan, MSGBOX_DEFAULT
	return

NewBarkTown_House3_2F_EventScript_Marill::
	lock
	faceplayer
	playmoncry SPECIES_MARILL, CRY_MODE_NORMAL
	msgbox NewBarkTown_House3_2F_Text_Marill, MSGBOX_DEFAULT
	waitmoncry
	release
	end

NewBarkTown_House3_2F_EventScript_Wii::
	msgbox NewBarkTown_House3_2F_Text_Wii, MSGBOX_SIGN
	end

NewBarkTown_House3_2F_EventScript_PC::
	msgbox NewBarkTown_House3_2F_Text_PC, MSGBOX_SIGN
	end

NewBarkTown_House3_2F_Text_GoToTheLabLyra:
	.string "Lyra: {PLAYER}!\p"
	.string "Professor Elm was looking for you. Did\n"
	.string "you go to his lab?$"

NewBarkTown_House3_2F_Text_GoToTheLabEthan:
	.string "Ethan: {PLAYER}!\p"
	.string "Professor Elm was looking for you. Did\n"
	.string "you go to his lab?$"

NewBarkTown_House3_2F_Text_LooksGoodLyra:
	.string "Lyra: My Marill is super cute... But\n"
	.string "your {STR_VAR_2} looks pretty good, too,\l"
	.string "{PLAYER}!$"

NewBarkTown_House3_2F_Text_LooksGoodEthan:
	.string "Ethan: My Marill is super cool... But\n"
	.string "your {STR_VAR_2} looks pretty good, too,\l"
	.string "{PLAYER}!$"

NewBarkTown_House3_2F_Text_Marill:
	.string "Marill: Qurururoon.$"

NewBarkTown_House3_2F_Text_Wii:
	.string "It’s a Wii!\p"
	.string "Wii is huge in Johto, too!$"

NewBarkTown_House3_2F_Text_PC:
	.string "You shouldn’t mess with someone else’s\n"
	.string "PC!$"
