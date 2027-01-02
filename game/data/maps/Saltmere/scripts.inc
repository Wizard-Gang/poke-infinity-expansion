Saltmere_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, Saltmere_OnTransition
	.byte 0

Saltmere_OnTransition:
	call_if_ge VAR_SALTMERE_STATE, 1, Saltmere_EventScript_OpenGym
	end

@ The salt worker stands in the doorway until Halvard is home.
Saltmere_EventScript_OpenGym:
	setobjectxyperm LOCALID_SALTMERE_GYM_WORKER, 27, 12
	return

Saltmere_EventScript_GymWorker::
	lock
	faceplayer
	goto_if_ge VAR_SALTMERE_STATE, 1, Saltmere_EventScript_GymWorkerGymOpen
	msgbox Saltmere_Text_GymWorkerBellSilent, MSGBOX_DEFAULT
	release
	end

Saltmere_EventScript_GymWorkerGymOpen:
	msgbox Saltmere_Text_GymWorkerGymOpen, MSGBOX_DEFAULT
	release
	end

Saltmere_EventScript_OldMan::
	lock
	faceplayer
	goto_if_ge VAR_SALTMERE_STATE, 1, Saltmere_EventScript_OldManGymOpen
	msgbox Saltmere_Text_OldManBellSilent, MSGBOX_DEFAULT
	release
	end

Saltmere_EventScript_OldManGymOpen:
	msgbox Saltmere_Text_OldManGymOpen, MSGBOX_DEFAULT
	release
	end

Saltmere_EventScript_Woman::
	lock
	faceplayer
	goto_if_ge VAR_SALTMERE_STATE, 1, Saltmere_EventScript_WomanGymOpen
	msgbox Saltmere_Text_WomanBellSilent, MSGBOX_DEFAULT
	release
	end

Saltmere_EventScript_WomanGymOpen:
	msgbox Saltmere_Text_WomanGymOpen, MSGBOX_DEFAULT
	release
	end

Saltmere_EventScript_SaltWorker::
	msgbox Saltmere_Text_SaltWorker, MSGBOX_NPC
	end

Saltmere_EventScript_Boy::
	msgbox Saltmere_Text_Boy, MSGBOX_NPC
	end

Saltmere_EventScript_TownSign::
	msgbox Saltmere_Text_TownSign, MSGBOX_SIGN
	end

Saltmere_Text_GymWorkerBellSilent:
	.string "The Gym is closed. Halvard opens it\n"
	.string "at the turn of the tide, and nobody\l"
	.string "has heard the bell today.\p"
	.string "The bell hangs in Tidebell Cave, in\n"
	.string "a chamber at the north end. Somebody\l"
	.string "should go and look.$"

Saltmere_Text_GymWorkerGymOpen:
	.string "Halvard is back, and the Gym is\n"
	.string "open!\p"
	.string "Watch your feet in there. The floor\n"
	.string "comes and goes with the tide.$"

Saltmere_Text_OldManBellSilent:
	.string "Seventy years I’ve set my watch by\n"
	.string "that bell. Today I missed lunch!$"

Saltmere_Text_OldManGymOpen:
	.string "The Hush, you say? In my day thieves\n"
	.string "took things that you could sell.$"

Saltmere_Text_WomanBellSilent:
	.string "I can’t send the children down to\n"
	.string "the beach. Without the bell, the\l"
	.string "tide could catch them.$"

Saltmere_Text_WomanGymOpen:
	.string "Halvard rings a hand bell for the\n"
	.string "children now. It’s not the same, but\l"
	.string "it helps.$"

Saltmere_Text_SaltWorker:
	.string "Rake, rest, rake. The sun and the\n"
	.string "sea do most of the work.$"

Saltmere_Text_Boy:
	.string "A gray boat went out this morning.\n"
	.string "It didn’t have a light, and nobody\l"
	.string "on it waved back!\p"
	.string "It went that way, east, over the\n"
	.string "Gullwater.$"

Saltmere_Text_TownSign:
	.string "Saltmere Pokémon Gym\n"
	.string "Leader: Halvard\p"
	.string "The pilot who reads every tide!$"
