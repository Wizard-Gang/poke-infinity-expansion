Larkspire_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, Larkspire_OnTransition
	map_script MAP_SCRIPT_ON_LOAD, Larkspire_OnLoad
	.byte 0

@ The two people on the south stairs leave once the player has the Updraft Badge.
Larkspire_OnTransition::
	call_if_lt VAR_LARKSPIRE_STATE, 2, Larkspire_EventScript_Clouds
	call_if_set FLAG_SINNOH_BADGE03_GET, Larkspire_EventScript_OpenSouthPath
	end

Larkspire_EventScript_OpenSouthPath:
	setflag FLAG_TEMP_11
	return

@ Without its bell the town stays in the clouds.
Larkspire_EventScript_Clouds:
	setweather WEATHER_FOG_HORIZONTAL
	return

Larkspire_OnLoad:
	call_if_eq VAR_LARKSPIRE_STATE, 2, Larkspire_EventScript_HangClapper
	end

Larkspire_EventScript_HangClapper:
	setmetatile 22, 5, METATILE_SinnohLarkspire_BellLeft, TRUE
	setmetatile 23, 5, METATILE_SinnohLarkspire_BellRight, TRUE
	setmetatile 22, 6, METATILE_SinnohLarkspire_ClapperLeft, TRUE
	setmetatile 23, 6, METATILE_SinnohLarkspire_ClapperRight, TRUE
	return

Larkspire_EventScript_Ansel::
	lock
	faceplayer
	goto_if_set FLAG_RECEIVED_LARKSPIRE_CLAPPER, Larkspire_EventScript_RingBell
	goto_if_eq VAR_LARKSPIRE_STATE, 1, Larkspire_EventScript_AnselWaits
	msgbox Larkspire_Text_AnselIntro, MSGBOX_DEFAULT
	setvar VAR_LARKSPIRE_STATE, 1
	release
	end

Larkspire_EventScript_AnselWaits:
	msgbox Larkspire_Text_AnselWaits, MSGBOX_DEFAULT
	release
	end

@ The player brings the clapper back, whether or not Ansel has told them about it.
Larkspire_EventScript_RingBell:
	call_if_eq VAR_LARKSPIRE_STATE, 0, Larkspire_EventScript_AnselSurprised
	call_if_eq VAR_LARKSPIRE_STATE, 1, Larkspire_EventScript_AnselThanks
	closemessage
	fadescreen FADE_TO_BLACK
	call Larkspire_EventScript_HangClapper
	special DrawWholeMapView
	delay 30
	fadescreen FADE_FROM_BLACK
	delay 20
	playse SE_M_HEAL_BELL
	waitse
	delay 30
	playse SE_M_HEAL_BELL
	waitse
	setweather WEATHER_SUNNY
	doweather
	delay 60
	msgbox Larkspire_Text_CloudsPart, MSGBOX_DEFAULT
	closemessage
	clearflag FLAG_HIDE_LARKSPIRE_FLOCK
	addobject LOCALID_LARKSPIRE_SWABLU
	addobject LOCALID_LARKSPIRE_STARAVIA
	playse SE_M_WING_ATTACK
	waitse
	delay 30
	msgbox Larkspire_Text_AnselInvites, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	setvar VAR_LARKSPIRE_STATE, 2
	setflag FLAG_HIDE_LARKSPIRE_ANSEL
	removeobject LOCALID_LARKSPIRE_ANSEL
	removeobject LOCALID_LARKSPIRE_GYM_GUIDE
	playse SE_EXIT
	waitse
	fadescreen FADE_FROM_BLACK
	releaseall
	end

Larkspire_EventScript_AnselSurprised:
	msgbox Larkspire_Text_AnselSurprised, MSGBOX_DEFAULT
	return

Larkspire_EventScript_AnselThanks:
	msgbox Larkspire_Text_AnselThanks, MSGBOX_DEFAULT
	return

Larkspire_EventScript_Bell::
	lockall
	goto_if_eq VAR_LARKSPIRE_STATE, 2, Larkspire_EventScript_BellHums
	msgbox Larkspire_Text_BellSilent, MSGBOX_DEFAULT
	releaseall
	end

Larkspire_EventScript_BellHums:
	msgbox Larkspire_Text_BellHums, MSGBOX_DEFAULT
	releaseall
	end

Larkspire_EventScript_GymGuideWaits::
	msgbox Larkspire_Text_GymGuideWaits, MSGBOX_NPC
	end

Larkspire_EventScript_Woman::
	lock
	faceplayer
	goto_if_eq VAR_LARKSPIRE_STATE, 2, Larkspire_EventScript_WomanHappy
	msgbox Larkspire_Text_Woman, MSGBOX_DEFAULT
	release
	end

Larkspire_EventScript_WomanHappy:
	msgbox Larkspire_Text_WomanHappy, MSGBOX_DEFAULT
	release
	end

Larkspire_EventScript_Boy::
	lock
	faceplayer
	goto_if_eq VAR_LARKSPIRE_STATE, 2, Larkspire_EventScript_BoyHappy
	msgbox Larkspire_Text_Boy, MSGBOX_DEFAULT
	release
	end

Larkspire_EventScript_BoyHappy:
	msgbox Larkspire_Text_BoyHappy, MSGBOX_DEFAULT
	release
	end

Larkspire_EventScript_OldWoman::
	lock
	faceplayer
	goto_if_eq VAR_LARKSPIRE_STATE, 2, Larkspire_EventScript_OldWomanHappy
	msgbox Larkspire_Text_OldWoman, MSGBOX_DEFAULT
	release
	end

Larkspire_EventScript_OldWomanHappy:
	msgbox Larkspire_Text_OldWomanHappy, MSGBOX_DEFAULT
	release
	end

Larkspire_EventScript_Sailor::
	msgbox Larkspire_Text_Sailor, MSGBOX_NPC
	end

Larkspire_EventScript_PathKeeper::
	msgbox Larkspire_Text_PathKeeper, MSGBOX_NPC
	end

Larkspire_EventScript_Swablu::
	msgbox Larkspire_Text_Swablu, MSGBOX_NPC
	end

Larkspire_EventScript_Staravia::
	msgbox Larkspire_Text_Staravia, MSGBOX_NPC
	end

Larkspire_EventScript_Starly::
	msgbox Larkspire_Text_Starly, MSGBOX_NPC
	end

Larkspire_EventScript_TownSign::
	msgbox Larkspire_Text_TownSign, MSGBOX_SIGN
	end

Larkspire_EventScript_KeeperSign::
	msgbox Larkspire_Text_KeeperSign, MSGBOX_SIGN
	end

Larkspire_EventScript_BellSign::
	msgbox Larkspire_Text_BellSign, MSGBOX_SIGN
	end

Larkspire_EventScript_GymSign::
	msgbox Larkspire_Text_GymSign, MSGBOX_SIGN
	end

Larkspire_EventScript_CenterSign::
	msgbox Larkspire_Text_CenterSign, MSGBOX_SIGN
	end

Larkspire_Text_AnselIntro:
	.string "Careful, the edge is closer than it\n"
	.string "looks in these clouds.\p"
	.string "I’m Ansel. I lead the Gym here, when\n"
	.string "I’m not waiting for my flock.\p"
	.string "This is the Wind Bell. When clouds\n"
	.string "cover the town, we ring it, and\l"
	.string "everyone with wings finds the way\l"
	.string "home. People, too.\p"
	.string "Last night somebody took its\n"
	.string "clapper. A bell without one is only\l"
	.string "a big cup.\p"
	.string "Folks in gray went into Windrow\n"
	.string "Tunnel before dawn. I can’t leave.\l"
	.string "If my Pokémon call from up there,\l"
	.string "somebody has to answer.\p"
	.string "If you find that clapper, bring it\n"
	.string "to me. Until then the Gym stays\l"
	.string "closed.$"

Larkspire_Text_AnselWaits:
	.string "Ansel: The people in gray went into\n"
	.string "Windrow Tunnel. It has a hall in the\l"
	.string "north that hardly anyone visits.\p"
	.string "I’ll stay here and keep calling.$"

Larkspire_Text_AnselSurprised:
	.string "Ansel: Careful, the edge... Wait.\n"
	.string "What is that you’re carrying?\p"
	.string "That’s the clapper of our Wind Bell!\n"
	.string "Somebody took it last night, and my\l"
	.string "whole flock is lost in these clouds!\p"
	.string "Quick, help me lift it!$"

Larkspire_Text_AnselThanks:
	.string "Ansel: You found it! And not a\n"
	.string "scratch on it!\p"
	.string "Quick, help me lift it!$"

Larkspire_Text_CloudsPart:
	.string "The bell rings out over the\n"
	.string "mountain, and the clouds begin to\l"
	.string "part...$"

Larkspire_Text_AnselInvites:
	.string "Ansel: There! There they are, all of\n"
	.string "them!\p"
	.string "I called until I had no voice left.\n"
	.string "One stroke of the bell, and they\l"
	.string "come straight home.\p"
	.string "You have no idea what you’ve done\n"
	.string "for this town.\p"
	.string "The Gym is open. Come and see me\n"
	.string "there, and bring your best. My flock\l"
	.string "is wide awake now!$"

Larkspire_Text_BellSilent:
	.string "A great bronze bell hangs in the\n"
	.string "tower. There is nothing inside it\l"
	.string "that could strike it.$"

Larkspire_Text_BellHums:
	.string "The Wind Bell still hums a little,\n"
	.string "long after the last stroke.$"

Larkspire_Text_GymGuideWaits:
	.string "The Gym is closed. Ansel, our\n"
	.string "Leader, is up at the Wind Bell,\l"
	.string "north of here.\p"
	.string "Nobody battles today while the flock\n"
	.string "is missing.$"

Larkspire_Text_Woman:
	.string "I hung my laundry out yesterday. I\n"
	.string "can’t see it anymore. I can’t see\l"
	.string "the line, either!$"

Larkspire_Text_WomanHappy:
	.string "The clouds are gone, and my laundry\n"
	.string "is dry. What a fine day!$"

Larkspire_Text_Boy:
	.string "My Starly flew out to play and\n"
	.string "didn’t come back. Mom says to wait\l"
	.string "for the bell. But it doesn’t ring!$"

Larkspire_Text_BoyHappy:
	.string "Starly came back! I heard the bell,\n"
	.string "and then there it was!$"

Larkspire_Text_OldWoman:
	.string "People lived up here long before\n"
	.string "there were lamps. In the clouds you\l"
	.string "can’t trust your eyes. You trust\l"
	.string "your ears.$"

Larkspire_Text_OldWomanHappy:
	.string "Ah, that note. My grandmother rang\n"
	.string "it on the day I was born.$"

Larkspire_Text_Sailor:
	.string "I want to go home to Saltmere, but\n"
	.string "the path isn’t safe to walk alone.\p"
	.string "Our town has a bell for the tides.\n"
	.string "On still evenings I could hear it up\l"
	.string "here. Not this week.$"

Larkspire_Text_PathKeeper:
	.string "The Hush was seen on the way south.\n"
	.string "Ansel lets nobody down there without\l"
	.string "the Updraft Badge.\p"
	.string "Win it in our Gym, and this sailor\n"
	.string "and I will clear the stairs.$"

Larkspire_Text_Swablu:
	.string "Swablu: Swaa!\p"
	.string "It looks very pleased to be home.$"

Larkspire_Text_Staravia:
	.string "Staravia: Raaavi!\p"
	.string "It tilts its head toward the bell.$"

Larkspire_Text_Starly:
	.string "Starly: Star!$"

Larkspire_Text_TownSign:
	.string "Larkspire\p"
	.string "The town that listens to the wind$"

Larkspire_Text_KeeperSign:
	.string "The bell keeper’s house$"

Larkspire_Text_BellSign:
	.string "The Wind Bell\p"
	.string "One stroke: a traveler is on the\n"
	.string "way. Two strokes: come home.$"

Larkspire_Text_GymSign:
	.string "Larkspire Pokémon Gym\p"
	.string "Leader: Ansel\p"
	.string "He rides every wind and minds every\n"
	.string "wing.$"

Larkspire_Text_CenterSign:
	.string "Pokémon Center\p"
	.string "Warm beds above the clouds$"
