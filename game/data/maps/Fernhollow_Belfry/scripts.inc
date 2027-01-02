Fernhollow_Belfry_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, Fernhollow_Belfry_OnTransition
	.byte 0

Fernhollow_Belfry_OnTransition:
	call_if_lt VAR_FERNHOLLOW_STATE, 2, Fernhollow_Belfry_EventScript_LinnetIsMissing
	end

Fernhollow_Belfry_EventScript_LinnetIsMissing:
	setflag FLAG_TEMP_11
	return

Fernhollow_Belfry_EventScript_Alder::
	lock
	faceplayer
	goto_if_eq VAR_FERNHOLLOW_STATE, 1, Fernhollow_Belfry_EventScript_AlderWaits
	goto_if_eq VAR_FERNHOLLOW_STATE, 2, Fernhollow_Belfry_EventScript_AlderRings
	goto_if_eq VAR_FERNHOLLOW_STATE, 3, Fernhollow_Belfry_EventScript_AlderThanks
	msgbox Fernhollow_Belfry_Text_AlderAsks, MSGBOX_DEFAULT
	setvar VAR_FERNHOLLOW_STATE, 1
	release
	end

Fernhollow_Belfry_EventScript_AlderWaits:
	msgbox Fernhollow_Belfry_Text_AlderWaits, MSGBOX_DEFAULT
	release
	end

Fernhollow_Belfry_EventScript_AlderRings:
	msgbox Fernhollow_Belfry_Text_AlderTakesClapper, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	playse SE_M_HEAL_BELL
	waitse
	playse SE_M_HEAL_BELL
	waitse
	playse SE_M_HEAL_BELL
	waitse
	setvar VAR_FERNHOLLOW_STATE, 3
	fadescreen FADE_FROM_BLACK
	msgbox Fernhollow_Belfry_Text_AlderBellRings, MSGBOX_DEFAULT
@ He offers it again until the player has room for it.
Fernhollow_Belfry_EventScript_AlderGift:
	msgbox Fernhollow_Belfry_Text_AlderGift, MSGBOX_DEFAULT
	giveitem ITEM_CLEANSE_TAG
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	setflag FLAG_RECEIVED_FERNHOLLOW_CLEANSE_TAG
Fernhollow_Belfry_EventScript_AlderThanks:
	goto_if_unset FLAG_RECEIVED_FERNHOLLOW_CLEANSE_TAG, Fernhollow_Belfry_EventScript_AlderGift
	msgbox Fernhollow_Belfry_Text_AlderTamsinIsBack, MSGBOX_DEFAULT
	release
	end

Fernhollow_Belfry_EventScript_Linnet::
	lock
	faceplayer
	goto_if_ge VAR_FERNHOLLOW_STATE, 3, Fernhollow_Belfry_EventScript_LinnetBell
	msgbox Fernhollow_Belfry_Text_LinnetHome, MSGBOX_DEFAULT
	release
	end

Fernhollow_Belfry_EventScript_LinnetBell:
	msgbox Fernhollow_Belfry_Text_LinnetBell, MSGBOX_DEFAULT
	release
	end

Fernhollow_Belfry_Text_AlderAsks:
	.string "Alder: I ring the Dusk Bell. At\n"
	.string "least I did, until somebody stole\l"
	.string "its clapper.\p"
	.string "Every evening its sound showed\n"
	.string "people the way home through\l"
	.string "Hushwood.\p"
	.string "Now they lose their way, and my\n"
	.string "grandchild Linnet has gone after the\l"
	.string "thieves!\p"
	.string "Tamsin, our Gym Leader, is searching\n"
	.string "in the east of the wood.\p"
	.string "Somebody in gray stood there and let\n"
	.string "nobody through. Perhaps they have\l"
	.string "moved on by now.\p"
	.string "Please, would you go and look?$"

Fernhollow_Belfry_Text_AlderWaits:
	.string "Alder: The path branches off to the\n"
	.string "east in the middle of Hushwood.\l"
	.string "Please find Linnet!$"

Fernhollow_Belfry_Text_AlderTakesClapper:
	.string "Alder: Linnet is home, and that’s\n"
	.string "our clapper in your hands!\p"
	.string "Give it here. It’s nearly dusk.$"

Fernhollow_Belfry_Text_AlderBellRings:
	.string "Alder: There! Do you hear how far it\n"
	.string "carries?\p"
	.string "Everybody who is still out there\n"
	.string "will turn around now and walk home.$"

Fernhollow_Belfry_Text_AlderGift:
	.string "Alder: Take this. It keeps the wild\n"
	.string "ones at a distance when the way is\l"
	.string "long.$"

Fernhollow_Belfry_Text_AlderTamsinIsBack:
	.string "Alder: Tamsin is back at the Gym.\n"
	.string "You should go and see her.\p"
	.string "One bell for the lost, my mother\n"
	.string "used to say, and seven more for\l"
	.string "other things.\p"
	.string "I never asked her what she meant.$"

Fernhollow_Belfry_Text_LinnetHome:
	.string "Linnet: I’m not in trouble! Well, a\n"
	.string "little.$"

Fernhollow_Belfry_Text_LinnetBell:
	.string "Linnet: Grandpa let me pull the\n"
	.string "rope!\p"
	.string "When I’m big, I’ll ring it every\n"
	.string "day.$"
