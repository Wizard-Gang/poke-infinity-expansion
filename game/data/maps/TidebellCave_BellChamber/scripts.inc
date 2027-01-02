TidebellCave_BellChamber_MapScripts::
	.byte 0

TidebellCave_BellChamber_EventScript_HushLeft::
	trainerbattle_single TRAINER_SINNOH_HUSH_TIDEBELL_1, TidebellCave_BellChamber_Text_HushLeftIntro, TidebellCave_BellChamber_Text_HushLeftDefeat
	msgbox TidebellCave_BellChamber_Text_HushLeftPostBattle, MSGBOX_AUTOCLOSE
	end

TidebellCave_BellChamber_EventScript_HushRight::
	trainerbattle_single TRAINER_SINNOH_HUSH_TIDEBELL_2, TidebellCave_BellChamber_Text_HushRightIntro, TidebellCave_BellChamber_Text_HushRightDefeat
	msgbox TidebellCave_BellChamber_Text_HushRightPostBattle, MSGBOX_AUTOCLOSE
	end

@ The Hush leaves after this battle, and Halvard goes home to open the Gym.
TidebellCave_BellChamber_EventScript_Vesper::
	lockall
	faceplayer
	msgbox TidebellCave_BellChamber_Text_VesperIntro, MSGBOX_DEFAULT
	trainerbattle_no_intro TRAINER_SINNOH_HUSH_VESPER, TidebellCave_BellChamber_Text_VesperDefeat
	msgbox TidebellCave_BellChamber_Text_VesperAfter, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_TIDEBELL_CAVE_BELL_CHAMBER_VESPER
	removeobject LOCALID_TIDEBELL_CAVE_BELL_CHAMBER_HUSH_LEFT
	removeobject LOCALID_TIDEBELL_CAVE_BELL_CHAMBER_HUSH_RIGHT
	setflag FLAG_HIDE_TIDEBELL_CAVE_HUSH
	settrainerflag TRAINER_SINNOH_HUSH_TIDEBELL_1
	settrainerflag TRAINER_SINNOH_HUSH_TIDEBELL_2
	setvar VAR_SALTMERE_STATE, 1
	clearflag FLAG_HIDE_TIDEBELL_CAVE_HALVARD
	addobject LOCALID_TIDEBELL_CAVE_BELL_CHAMBER_HALVARD
	fadescreen FADE_FROM_BLACK
	applymovement LOCALID_PLAYER, TidebellCave_BellChamber_Movement_PlayerNoticesHalvard
	waitmovement LOCALID_PLAYER
	msgbox TidebellCave_BellChamber_Text_HalvardArrives, MSGBOX_DEFAULT
	closemessage
	delay 30
	msgbox TidebellCave_BellChamber_Text_HalvardBell, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_TIDEBELL_CAVE_BELL_CHAMBER_HALVARD
	setflag FLAG_HIDE_TIDEBELL_CAVE_HALVARD
	fadescreen FADE_FROM_BLACK
	releaseall
	end

TidebellCave_BellChamber_Movement_PlayerNoticesHalvard:
	emote_exclamation_mark
	delay_16
	walk_in_place_faster_down
	step_end

TidebellCave_BellChamber_EventScript_Bell::
	msgbox TidebellCave_BellChamber_Text_Bell, MSGBOX_SIGN
	end

TidebellCave_BellChamber_Text_HushLeftIntro:
	.string "...Shh.$"

TidebellCave_BellChamber_Text_HushLeftDefeat:
	.string "...Too loud.$"

TidebellCave_BellChamber_Text_HushLeftPostBattle:
	.string "...The bell is quiet now. You could\n"
	.string "be, too.$"

TidebellCave_BellChamber_Text_HushRightIntro:
	.string "...Not one more step. Steps make\n"
	.string "noise.$"

TidebellCave_BellChamber_Text_HushRightDefeat:
	.string "...Noise. Nothing but noise.$"

TidebellCave_BellChamber_Text_HushRightPostBattle:
	.string "...Eight bells. Soon no bells.$"

TidebellCave_BellChamber_Text_VesperIntro:
	.string "Vesper: ...You walk loudly.\p"
	.string "Everyone in this region does. They\n"
	.string "shout, they ring, they never rest.\p"
	.string "We are the Hush. We bring them\n"
	.string "quiet.\p"
	.string "This bell has said enough. Now it’s\n"
	.string "your turn to be still.$"

TidebellCave_BellChamber_Text_VesperDefeat:
	.string "...So you won’t be still.$"

TidebellCave_BellChamber_Text_VesperAfter:
	.string "Vesper: ...It makes no difference.\p"
	.string "The clapper left with the tide. Our\n"
	.string "boat is already far to the east.\p"
	.string "Listen to how quiet it is. You’ll\n"
	.string "learn to like it.$"

TidebellCave_BellChamber_Text_HalvardArrives:
	.string "Halvard: Hey! Who’s there?\p"
	.string "...Gone. Slipped past me in the dark\n"
	.string "without a sound.\p"
	.string "I’m Halvard. I pilot the boats into\n"
	.string "Saltmere, and I run the Gym there.\p"
	.string "When the bell missed the turn of the\n"
	.string "tide, I knew that something was\l"
	.string "wrong.$"

TidebellCave_BellChamber_Text_HalvardBell:
	.string "And there it hangs, without its\n"
	.string "clapper.\p"
	.string "You stood up to three of them on\n"
	.string "your own? Saltmere owes you for\l"
	.string "that.\p"
	.string "I can’t give the town its bell back\n"
	.string "today. But I can read the water\l"
	.string "without it.\p"
	.string "I’m going home to open the Gym. Come\n"
	.string "and see me there. I want to know how\l"
	.string "you battle!$"

TidebellCave_BellChamber_Text_Bell:
	.string "A great bronze bell hangs in the gap\n"
	.string "in the rock. Salt has turned it\l"
	.string "green.\p"
	.string "Its clapper is missing.$"
