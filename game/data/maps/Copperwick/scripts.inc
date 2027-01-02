Copperwick_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, Copperwick_OnTransition
	.byte 0

@ The two road workers leave once the player has the Chime Badge.
Copperwick_OnTransition::
	call_if_set FLAG_SINNOH_BADGE01_GET, Copperwick_EventScript_OpenNorthRoad
	end

Copperwick_EventScript_OpenNorthRoad:
	setflag FLAG_TEMP_11
	return

Copperwick_EventScript_Gardener::
	lock
	faceplayer
	goto_if_eq VAR_COPPERWICK_BELL_STATE, 2, Copperwick_EventScript_GardenerAfterBell
	msgbox Copperwick_Text_GardenerQuiet, MSGBOX_DEFAULT
	release
	end

Copperwick_EventScript_GardenerAfterBell:
	msgbox Copperwick_Text_GardenerBell, MSGBOX_DEFAULT
	release
	end

Copperwick_EventScript_Boy::
	lock
	faceplayer
	goto_if_eq VAR_COPPERWICK_BELL_STATE, 2, Copperwick_EventScript_BoyAfterBell
	msgbox Copperwick_Text_BoyQuiet, MSGBOX_DEFAULT
	release
	end

Copperwick_EventScript_BoyAfterBell:
	msgbox Copperwick_Text_BoyBell, MSGBOX_DEFAULT
	release
	end

Copperwick_EventScript_Elder::
	msgbox Copperwick_Text_Elder, MSGBOX_NPC
	end

Copperwick_EventScript_TownSign::
	msgbox Copperwick_Text_TownSign, MSGBOX_SIGN
	end

Copperwick_EventScript_FoundrySign::
	msgbox Copperwick_Text_FoundrySign, MSGBOX_SIGN
	end

Copperwick_EventScript_RouteSign::
	msgbox Copperwick_Text_RouteSign, MSGBOX_SIGN
	end

Copperwick_EventScript_NorthSign::
	msgbox Copperwick_Text_NorthSign, MSGBOX_SIGN
	end

Copperwick_EventScript_RoadKit::
	msgbox Copperwick_Text_RoadKit, MSGBOX_NPC
	end

Copperwick_EventScript_RoadJody::
	msgbox Copperwick_Text_RoadJody, MSGBOX_NPC
	end

Copperwick_EventScript_HouseSign::
	msgbox Copperwick_Text_HouseSign, MSGBOX_SIGN
	end

Copperwick_Text_GardenerQuiet:
	.string "I water these flowers when the bell\n"
	.string "rings at noon.\p"
	.string "It’s been so quiet that I watered\n"
	.string "them four times today.$"

Copperwick_Text_GardenerBell:
	.string "There’s the bell again!\n"
	.string "The flowers and I thank you.$"

Copperwick_Text_BoyQuiet:
	.string "Pip at the foundry lost something\n"
	.string "big, and now nobody will say what.$"

Copperwick_Text_BoyBell:
	.string "Ding, dong! Ding, dong!\n"
	.string "I can do it louder than the bell!$"

Copperwick_Text_Elder:
	.string "Copperwick was a camp of copper\n"
	.string "smiths once.\p"
	.string "They hung a bell so that nobody\n"
	.string "got lost in the briars at night.$"

Copperwick_Text_TownSign:
	.string "Copperwick\n"
	.string "The town that keeps its own time$"

Copperwick_Text_FoundrySign:
	.string "Copperwick Bell Foundry\n"
	.string "Bells cast, tuned and mended$"

Copperwick_Text_RouteSign:
	.string "South: Briar Lane\n"
	.string "Mind the thorns!$"

Copperwick_Text_NorthSign:
	.string "North: Tollgate Road$"

Copperwick_Text_RoadKit:
	.string "We’re raking Tollgate Road, so it’s\n"
	.string "closed to beginners today.\p"
	.string "Garrick’s Chime Badge tells us that\n"
	.string "you can look after yourself.$"

Copperwick_Text_RoadJody:
	.string "Past the old tollgate the wood\n"
	.string "begins, and it’s easy to get lost.\p"
	.string "Win the Chime Badge first, and\n"
	.string "we’ll let you through.$"

Copperwick_Text_HouseSign:
	.string "A note is pinned to the sign.\p"
	.string "“Nap in progress.\n"
	.string "Please ring quietly.”$"

@ Barry waits for the Parcel. He battles for it, and a lost battle leaves him here.
Copperwick_EventScript_Rival::
	lock
	faceplayer
	checkitem ITEM_PARCEL
	goto_if_eq VAR_RESULT, FALSE, Copperwick_EventScript_RivalNoParcel
	msgbox Copperwick_Text_RivalIntro, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Copperwick_EventScript_RivalWaits
	closemessage
	switch VAR_STARTER_MON
	case 0, Copperwick_EventScript_BattleChimchar
	case 1, Copperwick_EventScript_BattlePiplup
	case 2, Copperwick_EventScript_BattleTurtwig
	release
	end

Copperwick_EventScript_RivalNoParcel:
	msgbox Copperwick_Text_RivalNoParcel, MSGBOX_DEFAULT
	release
	end

Copperwick_EventScript_RivalWaits:
	msgbox Copperwick_Text_RivalWaits, MSGBOX_DEFAULT
	release
	end

Copperwick_EventScript_BattleTurtwig:
	trainerbattle_no_intro TRAINER_SINNOH_RIVAL_2_TURTWIG, Copperwick_Text_RivalLose
	goto Copperwick_EventScript_RivalLeaves

Copperwick_EventScript_BattleChimchar:
	trainerbattle_no_intro TRAINER_SINNOH_RIVAL_2_CHIMCHAR, Copperwick_Text_RivalLose
	goto Copperwick_EventScript_RivalLeaves

Copperwick_EventScript_BattlePiplup:
	trainerbattle_no_intro TRAINER_SINNOH_RIVAL_2_PIPLUP, Copperwick_Text_RivalLose
	goto Copperwick_EventScript_RivalLeaves

Copperwick_EventScript_RivalLeaves:
	msgbox Copperwick_Text_RivalParcel, MSGBOX_DEFAULT
	closemessage
	removeitem ITEM_PARCEL
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_COPPERWICK_RIVAL
	fadescreen FADE_FROM_BLACK
	release
	end

Copperwick_EventScript_GymSign::
	msgbox Copperwick_Text_GymSign, MSGBOX_SIGN
	end

Copperwick_Text_RivalNoParcel:
	.string "{PLAYER}! Mom says she has something\n"
	.string "for me, and I left without it.\p"
	.string "If you pass through Twinleaf Town,\n"
	.string "please ask her for it.$"

Copperwick_Text_RivalIntro:
	.string "{PLAYER}! Is that parcel for me?\p"
	.string "Wait. Battle me first, so that I can\n"
	.string "say I earned it! Ready?$"

Copperwick_Text_RivalWaits:
	.string "Fine, but I am counting to a\n"
	.string "thousand. One, two…$"

Copperwick_Text_RivalLose:
	.string "I only got to twelve!$"

Copperwick_Text_RivalParcel:
	.string "{PLAYER} handed over the Parcel.\p"
	.string "Socks. She sent me socks. Well, the\n"
	.string "road is long, and now I am ready!$"

Copperwick_Text_GymSign:
	.string "COPPERWICK POKéMON GYM\n"
	.string "Leader: Garrick\p"
	.string "The man who poured the bell$"
