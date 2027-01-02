Fernhollow_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, Fernhollow_OnTransition
	.byte 0

Fernhollow_OnTransition::
	call_if_ge VAR_FERNHOLLOW_STATE, 3, Fernhollow_EventScript_OpenGym
	call_if_set FLAG_SINNOH_BADGE02_GET, Fernhollow_EventScript_OpenEastRoad
	end

@ VAR_TEMP_1 is 0 while the woodcutter stops the player on the road east.
Fernhollow_EventScript_OpenEastRoad:
	setvar VAR_TEMP_1, 1
	return

Fernhollow_EventScript_OpenGym:
	setflag FLAG_TEMP_11
	return

Fernhollow_EventScript_GymGuard::
	msgbox Fernhollow_Text_GymGuard, MSGBOX_NPC
	end

Fernhollow_EventScript_Gardener::
	lock
	faceplayer
	goto_if_ge VAR_FERNHOLLOW_STATE, 3, Fernhollow_EventScript_GardenerBell
	msgbox Fernhollow_Text_GardenerQuiet, MSGBOX_DEFAULT
	release
	end

Fernhollow_EventScript_GardenerBell:
	msgbox Fernhollow_Text_GardenerBell, MSGBOX_DEFAULT
	release
	end

Fernhollow_EventScript_Boy::
	lock
	faceplayer
	goto_if_ge VAR_FERNHOLLOW_STATE, 3, Fernhollow_EventScript_BoyBell
	msgbox Fernhollow_Text_BoyQuiet, MSGBOX_DEFAULT
	release
	end

Fernhollow_EventScript_BoyBell:
	msgbox Fernhollow_Text_BoyBell, MSGBOX_DEFAULT
	release
	end

Fernhollow_EventScript_Woodcutter::
	lock
	faceplayer
	goto_if_set FLAG_SINNOH_BADGE02_GET, Fernhollow_EventScript_WoodcutterRoadOpen
	msgbox Fernhollow_Text_WoodcutterRoadShut, MSGBOX_DEFAULT
	release
	end

Fernhollow_EventScript_WoodcutterRoadOpen:
	msgbox Fernhollow_Text_Woodcutter, MSGBOX_DEFAULT
	release
	end

Fernhollow_EventScript_EastRoad::
	lockall
	applymovement LOCALID_FERNHOLLOW_WOODCUTTER, Common_Movement_WalkInPlaceFasterRight
	waitmovement LOCALID_FERNHOLLOW_WOODCUTTER
	msgbox Fernhollow_Text_WoodcutterRoadShut, MSGBOX_DEFAULT
	applymovement LOCALID_PLAYER, Fernhollow_Movement_StepBack
	waitmovement LOCALID_PLAYER
	releaseall
	end

Fernhollow_Movement_StepBack:
	walk_left
	step_end

Fernhollow_EventScript_TownSign::
	msgbox Fernhollow_Text_TownSign, MSGBOX_SIGN
	end

Fernhollow_EventScript_GymSign::
	msgbox Fernhollow_Text_GymSign, MSGBOX_SIGN
	end

Fernhollow_EventScript_BelfrySign::
	msgbox Fernhollow_Text_BelfrySign, MSGBOX_SIGN
	end

Fernhollow_EventScript_HouseSign::
	msgbox Fernhollow_Text_HouseSign, MSGBOX_SIGN
	end

Fernhollow_Text_GymGuard:
	.string "The Gym is closed. Tamsin went into\n"
	.string "Hushwood to look for a missing\l"
	.string "child.\p"
	.string "Alder up in the belfry knows more.$"

Fernhollow_Text_GardenerQuiet:
	.string "The ferns here used to open when the\n"
	.string "Dusk Bell rang.\p"
	.string "They’ve been closed for days, the\n"
	.string "poor things.$"

Fernhollow_Text_GardenerBell:
	.string "Look at them! Every single fern is\n"
	.string "open again.$"

Fernhollow_Text_BoyQuiet:
	.string "My brother went to pick berries and\n"
	.string "came back a day later!\p"
	.string "He says he walked past the same tree\n"
	.string "nine times.$"

Fernhollow_Text_BoyBell:
	.string "The bell’s back! Now everybody can\n"
	.string "find the way home.\p"
	.string "One man has been lost for three\n"
	.string "days, but he wants to stay with the\l"
	.string "bugs!$"

Fernhollow_Text_WoodcutterRoadShut:
	.string "Stop! A tree is down on the road to\n"
	.string "Larkspire, and I’m still cutting.\p"
	.string "Past it the wind is rough. Only\n"
	.string "people with Tamsin’s Frond Badge may\l"
	.string "climb over.$"

Fernhollow_Text_Woodcutter:
	.string "The road east goes over Windrow Pass\n"
	.string "to Larkspire.\p"
	.string "A tree came down across it, a very\n"
	.string "big one, and my axe is very small.\p"
	.string "But it’s done! Mind the wind up there.$"

Fernhollow_Text_TownSign:
	.string "Fernhollow\p"
	.string "The town that calls you home$"

Fernhollow_Text_GymSign:
	.string "Fernhollow Pokémon Gym\p"
	.string "Leader: Tamsin\p"
	.string "Listen first, then step!$"

Fernhollow_Text_BelfrySign:
	.string "Belfry of the Dusk Bell\p"
	.string "Rung every evening for all who are\n"
	.string "still in the wood$"

Fernhollow_Text_HouseSign:
	.string "The mapmaker’s house$"
