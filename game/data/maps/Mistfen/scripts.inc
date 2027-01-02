Mistfen_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, Mistfen_OnTransition
	.byte 0

Mistfen_OnTransition::
	call_if_eq VAR_STILLWATER_STATE, 0, Mistfen_EventScript_SetFog
	end

@ The fog lifts for good when the Fog Bell rings again.
Mistfen_EventScript_SetFog:
	setweather WEATHER_FOG_HORIZONTAL
	return

Mistfen_EventScript_Guide::
	lock
	faceplayer
	goto_if_ge VAR_STILLWATER_STATE, 1, Mistfen_EventScript_GuideGymOpen
	msgbox Mistfen_Text_GuideBellSilent, MSGBOX_DEFAULT
	release
	end

Mistfen_EventScript_GuideGymOpen:
	msgbox Mistfen_Text_GuideGymOpen, MSGBOX_DEFAULT
	release
	end

Mistfen_EventScript_FirstPost::
	msgbox Mistfen_Text_FirstPost, MSGBOX_SIGN
	end

Mistfen_EventScript_SecondPost::
	msgbox Mistfen_Text_SecondPost, MSGBOX_SIGN
	end

Mistfen_EventScript_ThirdPost::
	msgbox Mistfen_Text_ThirdPost, MSGBOX_SIGN
	end

Mistfen_EventScript_WestSign::
	msgbox Mistfen_Text_WestSign, MSGBOX_SIGN
	end

Mistfen_EventScript_EastSign::
	msgbox Mistfen_Text_EastSign, MSGBOX_SIGN
	end

Mistfen_EventScript_BellHouseSign::
	msgbox Mistfen_Text_BellHouseSign, MSGBOX_SIGN
	end

Mistfen_EventScript_LostInFog::
@ A wrong turn while the Fog Bell is silent
	lockall
	msgbox Mistfen_Text_LostInFog, MSGBOX_DEFAULT
	closemessage
	warp MAP_MISTFEN, 7, 20
	waitstate
	releaseall
	end

Mistfen_EventScript_Ansgar::
	trainerbattle_single TRAINER_SINNOH_BUG_MANIAC_ANSGAR, Mistfen_Text_AnsgarIntro, Mistfen_Text_AnsgarDefeat
	msgbox Mistfen_Text_AnsgarPostBattle, MSGBOX_AUTOCLOSE
	end

Mistfen_EventScript_Lisbet::
	trainerbattle_single TRAINER_SINNOH_POKEFAN_LISBET, Mistfen_Text_LisbetIntro, Mistfen_Text_LisbetDefeat
	msgbox Mistfen_Text_LisbetPostBattle, MSGBOX_AUTOCLOSE
	end

Mistfen_EventScript_Odo::
	trainerbattle_single TRAINER_SINNOH_FISHERMAN_ODO, Mistfen_Text_OdoIntro, Mistfen_Text_OdoDefeat
	msgbox Mistfen_Text_OdoPostBattle, MSGBOX_AUTOCLOSE
	end

Mistfen_EventScript_Isolde::
	msgbox Mistfen_Text_IsoldeIntro, MSGBOX_NPC
	end

Mistfen_EventScript_Cairn::
	lockall
	goto_if_set FLAG_CAUGHT_MISTFEN_SPIRITOMB, Mistfen_EventScript_CairnQuiet
	goto_if_set FLAG_MISTFEN_KEYSTONE_PLACED, Mistfen_EventScript_CairnAgain
	msgbox Mistfen_Text_CairnGap, MSGBOX_DEFAULT
	checkitem ITEM_ODD_KEYSTONE
	goto_if_eq VAR_RESULT, FALSE, Mistfen_EventScript_LeaveCairn
	msgbox Mistfen_Text_CairnAsk, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Mistfen_EventScript_LeaveCairn
	removeitem ITEM_ODD_KEYSTONE
	setflag FLAG_MISTFEN_KEYSTONE_PLACED
	msgbox Mistfen_Text_CairnVoices, MSGBOX_DEFAULT
	goto Mistfen_EventScript_BattleSpiritomb
	end

Mistfen_EventScript_CairnAgain:
	msgbox Mistfen_Text_CairnAgain, MSGBOX_DEFAULT
@ It comes back until the player catches it.
Mistfen_EventScript_BattleSpiritomb:
	closemessage
	playmoncry SPECIES_SPIRITOMB, CRY_MODE_ENCOUNTER
	delay 40
	waitmoncry
	setwildbattle SPECIES_SPIRITOMB, 32
	dowildbattle
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_eq VAR_RESULT, B_OUTCOME_CAUGHT, Mistfen_EventScript_CaughtSpiritomb
	msgbox Mistfen_Text_CairnSinks, MSGBOX_DEFAULT
	releaseall
	end

Mistfen_EventScript_CaughtSpiritomb:
	setflag FLAG_CAUGHT_MISTFEN_SPIRITOMB
	releaseall
	end

Mistfen_EventScript_CairnQuiet:
	msgbox Mistfen_Text_CairnQuiet, MSGBOX_DEFAULT
Mistfen_EventScript_LeaveCairn:
	releaseall
	end

Mistfen_Text_GuideBellSilent:
	.string "Stop a moment, dear. Without the Fog\n"
	.string "Bell, this marsh walks people in\l"
	.string "circles.\p"
	.string "But there are posts, older than the\n"
	.string "bell. Each has one notch, cut on the\l"
	.string "side where the safe path goes.\p"
	.string "Trust the notch and not your eyes.\n"
	.string "If you go wrong, you’ll only end up\l"
	.string "back here with me.$"

Mistfen_Text_GuideGymOpen:
	.string "I can hear it from here! Let the fog\n"
	.string "come, the bell will lead everyone\l"
	.string "home.\p"
	.string "You can walk wherever you like now.\n"
	.string "There are hollows out there that\l"
	.string "nobody has seen for weeks.$"

Mistfen_Text_FirstPost:
	.string "An old post, black with age.\p"
	.string "A notch is cut into its top.$"

Mistfen_Text_SecondPost:
	.string "An old post, black with age.\p"
	.string "A notch is cut into its right side.$"

Mistfen_Text_ThirdPost:
	.string "An old post, black with age.\p"
	.string "A notch is cut into its foot.$"

Mistfen_Text_WestSign:
	.string "Mistfen\p"
	.string "East: Stillwater\n"
	.string "Listen for the bell, and walk toward\l"
	.string "it.$"

Mistfen_Text_EastSign:
	.string "Mistfen\p"
	.string "West: Gullwater\n"
	.string "South: the Bell House$"

Mistfen_Text_BellHouseSign:
	.string "The Bell House\p"
	.string "One stroke for every traveler who\n"
	.string "has not come home.$"

Mistfen_Text_LostInFog:
	.string "The fog closes in, and every reed\n"
	.string "looks like the last one…\p"
	.string "You walk on and come out where you\n"
	.string "started.$"

Mistfen_Text_AnsgarIntro:
	.string "Shh! There’s a Yanma in those reeds!\n"
	.string "…And now it’s gone. You owe me a\l"
	.string "battle!$"

Mistfen_Text_AnsgarDefeat:
	.string "My concentration’s gone, too!$"

Mistfen_Text_AnsgarPostBattle:
	.string "The Yanma don’t mind the fog. They\n"
	.string "feel their way by the beat of their\l"
	.string "own wings.$"

Mistfen_Text_LisbetIntro:
	.string "I came to paint the marsh, but all\n"
	.string "I’ve got is a gray canvas. Cheer me\l"
	.string "up!$"

Mistfen_Text_LisbetDefeat:
	.string "That was the most colorful thing\n"
	.string "I’ve seen all day.$"

Mistfen_Text_LisbetPostBattle:
	.string "My Carnivine ate my green paint. It\n"
	.string "hasn’t looked this healthy in years.$"

Mistfen_Text_OdoIntro:
	.string "I’ve fished this mere for thirty\n"
	.string "years. The fish know me by name!$"

Mistfen_Text_OdoDefeat:
	.string "They’ll be laughing at me down\n"
	.string "there.$"

Mistfen_Text_OdoPostBattle:
	.string "There’s an ugly little fish in here\n"
	.string "called Feebas. Let it have a Prism\l"
	.string "Scale, and you won’t believe your\l"
	.string "eyes.$"

Mistfen_Text_IsoldeIntro:
	.string "Isolde: Oh! You came through the fog\n"
	.string "on your own? You must have read the\l"
	.string "posts.\p"
	.string "I’m Isolde. I run the Gym in\n"
	.string "Stillwater. But I can’t open it\l"
	.string "while people are lost out here.\p"
	.string "I walk the marsh with my lantern and\n"
	.string "bring them home, one after another.\p"
	.string "The Fog Bell used to do that by\n"
	.string "itself. It hangs in the Bell House,\l"
	.string "just south of here.\p"
	.string "Gray people went in there, and it\n"
	.string "hasn’t rung since. Would you look in\l"
	.string "on it for me?$"

Mistfen_Text_CairnGap:
	.string "A cairn of flat stones. Near its\n"
	.string "foot is a gap as big as a fist.$"

Mistfen_Text_CairnAsk:
	.string "The Odd Keystone would fit into the\n"
	.string "gap. Put it in?$"

Mistfen_Text_CairnVoices:
	.string "The keystone slides in, and the\n"
	.string "stones begin to whisper. There are\l"
	.string "many voices.$"

Mistfen_Text_CairnAgain:
	.string "The voices in the cairn are still\n"
	.string "restless.$"

Mistfen_Text_CairnSinks:
	.string "The voices sink back into the cairn.$"

Mistfen_Text_CairnQuiet:
	.string "A cairn of flat stones. It’s only a\n"
	.string "cairn now.$"
