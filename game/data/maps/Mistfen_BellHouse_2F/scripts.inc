Mistfen_BellHouse_2F_MapScripts::
	map_script MAP_SCRIPT_ON_LOAD, Mistfen_BellHouse_2F_OnLoad
	.byte 0

Mistfen_BellHouse_2F_OnLoad::
	call_if_ge VAR_STILLWATER_STATE, 1, Mistfen_BellHouse_2F_EventScript_HangClapper
	end

Mistfen_BellHouse_2F_EventScript_HangClapper:
	setmetatile 6, 3, METATILE_SinnohMistfenBellHouse_ClapperLeft, TRUE
	setmetatile 7, 3, METATILE_SinnohMistfenBellHouse_ClapperRight, TRUE
	return

@ After this battle the Hush leaves, the Fog Bell rings again, and Isolde goes home to open the Gym.
Mistfen_BellHouse_2F_EventScript_Morrow::
	lockall
	faceplayer
	msgbox Mistfen_BellHouse_2F_Text_MorrowIntro, MSGBOX_DEFAULT
	trainerbattle_no_intro TRAINER_SINNOH_HUSH_MORROW, Mistfen_BellHouse_2F_Text_MorrowDefeat
	msgbox Mistfen_BellHouse_2F_Text_MorrowAfter, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_MISTFEN_BELL_HOUSE_2F_MORROW
	setflag FLAG_HIDE_MISTFEN_BELL_HOUSE_HUSH
	settrainerflag TRAINER_SINNOH_HUSH_BELL_HOUSE_1
	settrainerflag TRAINER_SINNOH_HUSH_BELL_HOUSE_2
	setflag FLAG_HIDE_MISTFEN_ISOLDE
	clearflag FLAG_HIDE_MISTFEN_BELL_HOUSE_ISOLDE
	addobject LOCALID_MISTFEN_BELL_HOUSE_2F_ISOLDE
	fadescreen FADE_FROM_BLACK
	applymovement LOCALID_PLAYER, Mistfen_BellHouse_2F_Movement_PlayerNoticesIsolde
	waitmovement LOCALID_PLAYER
	msgbox Mistfen_BellHouse_2F_Text_IsoldeArrives, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	setvar VAR_STILLWATER_STATE, 1
	call Mistfen_BellHouse_2F_EventScript_HangClapper
	special DrawWholeMapView
	playse SE_M_HEAL_BELL
	waitse
	playse SE_M_HEAL_BELL
	waitse
	fadescreen FADE_FROM_BLACK
	msgbox Mistfen_BellHouse_2F_Text_IsoldeBellRings, MSGBOX_DEFAULT
	msgbox Mistfen_BellHouse_2F_Text_IsoldeTideClapper, MSGBOX_DEFAULT
	playfanfare MUS_OBTAIN_ITEM
	message Mistfen_BellHouse_2F_Text_ReceivedTideClapper
	waitmessage
	waitfanfare
	setflag FLAG_RECEIVED_SALTMERE_CLAPPER
	msgbox Mistfen_BellHouse_2F_Text_IsoldeLeaves, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_MISTFEN_BELL_HOUSE_2F_ISOLDE
	setflag FLAG_HIDE_MISTFEN_BELL_HOUSE_ISOLDE
	fadescreen FADE_FROM_BLACK
	releaseall
	end

Mistfen_BellHouse_2F_Movement_PlayerNoticesIsolde:
	emote_exclamation_mark
	delay_16
	walk_in_place_faster_right
	step_end

Mistfen_BellHouse_2F_EventScript_Bell::
	goto_if_ge VAR_STILLWATER_STATE, 1, Mistfen_BellHouse_2F_EventScript_BellRings
	msgbox Mistfen_BellHouse_2F_Text_BellSilent, MSGBOX_SIGN
	end

Mistfen_BellHouse_2F_EventScript_BellRings:
	msgbox Mistfen_BellHouse_2F_Text_BellRings, MSGBOX_SIGN
	end

Mistfen_BellHouse_2F_Text_MorrowIntro:
	.string "Morrow: …Two stairs creaked. Then\n"
	.string "three. You don’t know how to walk\l"
	.string "softly.\p"
	.string "This bell called people home for two\n"
	.string "hundred years. All night long. Who\l"
	.string "could sleep?\p"
	.string "Now the fog lies still, and so does\n"
	.string "everyone in it.\p"
	.string "I am Morrow, of the Hush. Lie still,\n"
	.string "too.$"

Mistfen_BellHouse_2F_Text_MorrowDefeat:
	.string "…So much noise in one small Trainer.$"

Mistfen_BellHouse_2F_Text_MorrowAfter:
	.string "Morrow: …Keep them, then. This\n"
	.string "clapper, and the one from the sea.\p"
	.string "They were heavy. And they hummed in\n"
	.string "my sleep.\p"
	.string "One voice more or less won’t matter.\n"
	.string "We have other bells to visit.$"

Mistfen_BellHouse_2F_Text_IsoldeArrives:
	.string "Isolde: Are you hurt? I saw gray\n"
	.string "coats running through the reeds, and\l"
	.string "I came as fast as I could.\p"
	.string "You have the clapper! Quick, let me\n"
	.string "hang it.$"

Mistfen_BellHouse_2F_Text_IsoldeBellRings:
	.string "Isolde: There. Do you hear that? One\n"
	.string "stroke for every traveler who hasn’t\l"
	.string "come home.\p"
	.string "The fog’s already thinning. They’ll\n"
	.string "all find their way now.$"

Mistfen_BellHouse_2F_Text_IsoldeTideClapper:
	.string "Isolde: But this second clapper\n"
	.string "isn’t ours. It’s green with salt.\p"
	.string "It has to be the one from Saltmere’s\n"
	.string "tide bell. Will you take it back to\l"
	.string "its keeper?$"

Mistfen_BellHouse_2F_Text_ReceivedTideClapper:
	.string "{PLAYER} put the clapper of the tide\n"
	.string "bell away with care.$"

Mistfen_BellHouse_2F_Text_IsoldeLeaves:
	.string "Isolde: I can put my lantern down at\n"
	.string "last and open the Gym.\p"
	.string "Come and see me in Stillwater. I’d\n"
	.string "like to thank you with a proper\l"
	.string "battle!$"

Mistfen_BellHouse_2F_Text_BellSilent:
	.string "The Fog Bell. Two hundred years of\n"
	.string "hands have polished its rim.\p"
	.string "Its clapper is missing.$"

Mistfen_BellHouse_2F_Text_BellRings:
	.string "The Fog Bell. It swings by itself\n"
	.string "and calls out over the marsh.$"
