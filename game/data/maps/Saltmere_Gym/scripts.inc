Saltmere_Gym_MapScripts::
	map_script MAP_SCRIPT_ON_LOAD, Saltmere_Gym_OnLoad
	.byte 0

Saltmere_Gym_OnLoad:
	call Saltmere_Gym_EventScript_SetBasins
	end

@ The Gym has two basins. The tide stones drain one and fill the other. VAR_SALTMERE_GYM_TIDE: 0 drains the
@ first, 1 the second. There is a stone wherever the water can cut the player off.
Saltmere_Gym_EventScript_SetBasins:
	goto_if_eq VAR_SALTMERE_GYM_TIDE, 1, Saltmere_Gym_EventScript_DrainSecondBasin
	setmetatile 4, 19, 0x19E, FALSE
	setmetatile 5, 19, 0x19E, FALSE
	setmetatile 4, 20, 0x19E, FALSE
	setmetatile 5, 20, 0x19E, FALSE
	setmetatile 4, 21, 0x19E, FALSE
	setmetatile 5, 21, 0x19E, FALSE
	setmetatile 4, 22, 0x19E, FALSE
	setmetatile 5, 22, 0x19E, FALSE
	setmetatile 17, 19, 0x19E, FALSE
	setmetatile 18, 19, 0x19E, FALSE
	setmetatile 17, 20, 0x19E, FALSE
	setmetatile 18, 20, 0x19E, FALSE
	setmetatile 17, 21, 0x19E, FALSE
	setmetatile 18, 21, 0x19E, FALSE
	setmetatile 17, 22, 0x19E, FALSE
	setmetatile 18, 22, 0x19E, FALSE
	setmetatile 12, 11, 0x19E, FALSE
	setmetatile 13, 11, 0x19E, FALSE
	setmetatile 12, 12, 0x19E, FALSE
	setmetatile 13, 12, 0x19E, FALSE
	setmetatile 12, 13, 0x19E, FALSE
	setmetatile 13, 13, 0x19E, FALSE
	setmetatile 12, 14, 0x19E, FALSE
	setmetatile 13, 14, 0x19E, FALSE
	setmetatile 7, 5, 0x19E, FALSE
	setmetatile 8, 5, 0x19E, FALSE
	setmetatile 7, 6, 0x19E, FALSE
	setmetatile 8, 6, 0x19E, FALSE
	setmetatile 7, 7, 0x19E, FALSE
	setmetatile 8, 7, 0x19E, FALSE
	setmetatile 6, 17, 0x125, TRUE
	setmetatile 7, 17, 0x170, TRUE
	setmetatile 8, 17, 0x123, TRUE
	setmetatile 6, 18, 0x125, TRUE
	setmetatile 7, 18, 0x170, TRUE
	setmetatile 8, 18, 0x123, TRUE
	setmetatile 14, 17, 0x125, TRUE
	setmetatile 15, 17, 0x170, TRUE
	setmetatile 16, 17, 0x123, TRUE
	setmetatile 14, 18, 0x125, TRUE
	setmetatile 15, 18, 0x170, TRUE
	setmetatile 16, 18, 0x123, TRUE
	setmetatile 9, 9, 0x125, TRUE
	setmetatile 10, 9, 0x170, TRUE
	setmetatile 11, 9, 0x123, TRUE
	setmetatile 9, 10, 0x125, TRUE
	setmetatile 10, 10, 0x170, TRUE
	setmetatile 11, 10, 0x123, TRUE
	return

Saltmere_Gym_EventScript_DrainSecondBasin:
	setmetatile 4, 19, 0x12C, TRUE
	setmetatile 5, 19, 0x12C, TRUE
	setmetatile 4, 20, 0x170, TRUE
	setmetatile 5, 20, 0x170, TRUE
	setmetatile 4, 21, 0x170, TRUE
	setmetatile 5, 21, 0x170, TRUE
	setmetatile 4, 22, 0x170, TRUE
	setmetatile 5, 22, 0x170, TRUE
	setmetatile 17, 19, 0x12C, TRUE
	setmetatile 18, 19, 0x12C, TRUE
	setmetatile 17, 20, 0x170, TRUE
	setmetatile 18, 20, 0x170, TRUE
	setmetatile 17, 21, 0x170, TRUE
	setmetatile 18, 21, 0x170, TRUE
	setmetatile 17, 22, 0x170, TRUE
	setmetatile 18, 22, 0x170, TRUE
	setmetatile 12, 11, 0x12C, TRUE
	setmetatile 13, 11, 0x12C, TRUE
	setmetatile 12, 12, 0x170, TRUE
	setmetatile 13, 12, 0x170, TRUE
	setmetatile 12, 13, 0x170, TRUE
	setmetatile 13, 13, 0x170, TRUE
	setmetatile 12, 14, 0x170, TRUE
	setmetatile 13, 14, 0x170, TRUE
	setmetatile 7, 5, 0x12C, TRUE
	setmetatile 8, 5, 0x12C, TRUE
	setmetatile 7, 6, 0x170, TRUE
	setmetatile 8, 6, 0x170, TRUE
	setmetatile 7, 7, 0x170, TRUE
	setmetatile 8, 7, 0x170, TRUE
	setmetatile 6, 17, 0x19E, FALSE
	setmetatile 7, 17, 0x19E, FALSE
	setmetatile 8, 17, 0x19E, FALSE
	setmetatile 6, 18, 0x19E, FALSE
	setmetatile 7, 18, 0x19E, FALSE
	setmetatile 8, 18, 0x19E, FALSE
	setmetatile 14, 17, 0x19E, FALSE
	setmetatile 15, 17, 0x19E, FALSE
	setmetatile 16, 17, 0x19E, FALSE
	setmetatile 14, 18, 0x19E, FALSE
	setmetatile 15, 18, 0x19E, FALSE
	setmetatile 16, 18, 0x19E, FALSE
	setmetatile 9, 9, 0x19E, FALSE
	setmetatile 10, 9, 0x19E, FALSE
	setmetatile 11, 9, 0x19E, FALSE
	setmetatile 9, 10, 0x19E, FALSE
	setmetatile 10, 10, 0x19E, FALSE
	setmetatile 11, 10, 0x19E, FALSE
	return

Saltmere_Gym_EventScript_TideStone::
	lockall
	msgbox Saltmere_Gym_Text_TouchStone, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Saltmere_Gym_EventScript_LeaveStone
	closemessage
	goto_if_eq VAR_SALTMERE_GYM_TIDE, 1, Saltmere_Gym_EventScript_TurnTideBack
	setvar VAR_SALTMERE_GYM_TIDE, 1
	goto Saltmere_Gym_EventScript_TideTurns

Saltmere_Gym_EventScript_TurnTideBack:
	setvar VAR_SALTMERE_GYM_TIDE, 0
Saltmere_Gym_EventScript_TideTurns:
	playse SE_UNLOCK
	call Saltmere_Gym_EventScript_SetBasins
	special DrawWholeMapView
	waitse
	msgbox Saltmere_Gym_Text_TideTurns, MSGBOX_DEFAULT
Saltmere_Gym_EventScript_LeaveStone:
	releaseall
	end

Saltmere_Gym_EventScript_Halvard::
	lock
	faceplayer
	goto_if_set FLAG_SINNOH_BADGE04_GET, Saltmere_Gym_EventScript_HalvardBeaten
	msgbox Saltmere_Gym_Text_HalvardIntro, MSGBOX_DEFAULT
	trainerbattle_no_intro TRAINER_SINNOH_LEADER_HALVARD, Saltmere_Gym_Text_HalvardDefeat
	setflag FLAG_SINNOH_BADGE04_GET
	settrainerflag TRAINER_SINNOH_SAILOR_DIRK
	settrainerflag TRAINER_SINNOH_FISHERMAN_LOWELL
	settrainerflag TRAINER_SINNOH_BEAUTY_SHELBY
	settrainerflag TRAINER_SINNOH_SAILOR_GAGE
	setvar VAR_SALTMERE_STATE, 2
	msgbox Saltmere_Gym_Text_HalvardBadge, MSGBOX_DEFAULT
	playfanfare MUS_OBTAIN_BADGE
	message Saltmere_Gym_Text_ReceivedBadge
	waitmessage
	waitfanfare
	msgbox Saltmere_Gym_Text_BadgeInfo, MSGBOX_DEFAULT
@ Halvard offers it again until the player has room for it.
Saltmere_Gym_EventScript_GiveBrine:
	giveitem ITEM_TM55
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	setflag FLAG_RECEIVED_SALTMERE_TM55
	msgbox Saltmere_Gym_Text_ExplainBrine, MSGBOX_DEFAULT
	release
	end

Saltmere_Gym_EventScript_HalvardBeaten:
	goto_if_unset FLAG_RECEIVED_SALTMERE_TM55, Saltmere_Gym_EventScript_GiveBrine
	msgbox Saltmere_Gym_Text_HalvardNext, MSGBOX_DEFAULT
	release
	end

Saltmere_Gym_EventScript_Guide::
	lock
	faceplayer
	goto_if_set FLAG_SINNOH_BADGE04_GET, Saltmere_Gym_EventScript_GuideWon
	msgbox Saltmere_Gym_Text_GuideAdvice, MSGBOX_DEFAULT
	release
	end

Saltmere_Gym_EventScript_GuideWon:
	msgbox Saltmere_Gym_Text_GuideWon, MSGBOX_DEFAULT
	release
	end

Saltmere_Gym_EventScript_Dirk::
	trainerbattle_single TRAINER_SINNOH_SAILOR_DIRK, Saltmere_Gym_Text_DirkIntro, Saltmere_Gym_Text_DirkDefeat
	msgbox Saltmere_Gym_Text_DirkPostBattle, MSGBOX_AUTOCLOSE
	end

Saltmere_Gym_EventScript_Lowell::
	trainerbattle_single TRAINER_SINNOH_FISHERMAN_LOWELL, Saltmere_Gym_Text_LowellIntro, Saltmere_Gym_Text_LowellDefeat
	msgbox Saltmere_Gym_Text_LowellPostBattle, MSGBOX_AUTOCLOSE
	end

Saltmere_Gym_EventScript_Shelby::
	trainerbattle_single TRAINER_SINNOH_BEAUTY_SHELBY, Saltmere_Gym_Text_ShelbyIntro, Saltmere_Gym_Text_ShelbyDefeat
	msgbox Saltmere_Gym_Text_ShelbyPostBattle, MSGBOX_AUTOCLOSE
	end

Saltmere_Gym_EventScript_Gage::
	trainerbattle_single TRAINER_SINNOH_SAILOR_GAGE, Saltmere_Gym_Text_GageIntro, Saltmere_Gym_Text_GageDefeat
	msgbox Saltmere_Gym_Text_GagePostBattle, MSGBOX_AUTOCLOSE
	end

Saltmere_Gym_EventScript_GymStatue::
	goto_if_set FLAG_SINNOH_BADGE04_GET, Saltmere_Gym_EventScript_GymStatueWon
	msgbox Saltmere_Gym_Text_GymStatue, MSGBOX_SIGN
	end

Saltmere_Gym_EventScript_GymStatueWon:
	msgbox Saltmere_Gym_Text_GymStatueWon, MSGBOX_SIGN
	end

Saltmere_Gym_Text_TouchStone:
	.string "A tide stone, cold and wet. Touch\n"
	.string "it?$"

Saltmere_Gym_Text_TideTurns:
	.string "The water rumbles. One basin drains\n"
	.string "and the other fills!$"

Saltmere_Gym_Text_HalvardIntro:
	.string "Halvard: You found your way through.\n"
	.string "Good! You watch the water, and you\l"
	.string "wait for the right moment.\p"
	.string "I’ve piloted boats past these rocks\n"
	.string "for thirty years, and the sea still\l"
	.string "surprises me.\p"
	.string "Let’s see if you can, too!$"

Saltmere_Gym_Text_HalvardDefeat:
	.string "Ha! Swept clean off my feet!$"

Saltmere_Gym_Text_HalvardBadge:
	.string "Halvard: You battle like a spring\n"
	.string "tide. Nothing holds it back.\p"
	.string "Take this. It’s the Tide Badge, and\n"
	.string "you’ve earned it.$"

Saltmere_Gym_Text_ReceivedBadge:
	.string "{PLAYER} received the Tide Badge\n"
	.string "from Halvard!$"

Saltmere_Gym_Text_BadgeInfo:
	.string "Halvard: With that Badge, your\n"
	.string "Pokémon can use Surf outside of\l"
	.string "battle.\p"
	.string "Orla, our bell keeper, has the HM\n"
	.string "for it. Her house is down on the\l"
	.string "beach.\p"
	.string "This is from me.$"

Saltmere_Gym_Text_ExplainBrine:
	.string "Halvard: TM55 is Brine. It hits\n"
	.string "twice as hard once the other Pokémon\l"
	.string "is down to half its HP.\p"
	.string "The tide never lets go too early.\n"
	.string "Neither should you.$"

Saltmere_Gym_Text_HalvardNext:
	.string "Halvard: The gray boat went east\n"
	.string "over the Gullwater. I know those\l"
	.string "waters, and there’s only marsh\l"
	.string "behind them.\p"
	.string "If the Hush has our clapper there,\n"
	.string "go carefully. And go loudly!$"

Saltmere_Gym_Text_GuideAdvice:
	.string "Welcome to Saltmere Gym! The tide\n"
	.string "stones drain one basin and fill the\l"
	.string "other.\p"
	.string "If the water bars your way, look for\n"
	.string "a stone before you turn back.\p"
	.string "Halvard uses Water types. Grass and\n"
	.string "Electric moves work well, but mind\l"
	.string "Gastrodon: Electric moves do nothing\l"
	.string "to it!$"

Saltmere_Gym_Text_GuideWon:
	.string "You rode that tide all the way in!\n"
	.string "Congratulations!$"

Saltmere_Gym_Text_DirkIntro:
	.string "All hands on deck! A challenger!$"

Saltmere_Gym_Text_DirkDefeat:
	.string "Man overboard!$"

Saltmere_Gym_Text_DirkPostBattle:
	.string "Left or right, both ways lead to the\n"
	.string "middle.$"

Saltmere_Gym_Text_LowellIntro:
	.string "I cast my line and caught a\n"
	.string "challenger!$"

Saltmere_Gym_Text_LowellDefeat:
	.string "My line snapped!$"

Saltmere_Gym_Text_LowellPostBattle:
	.string "Halvard moves the stones to new\n"
	.string "spots every spring. It takes me\l"
	.string "until summer to learn them.$"

Saltmere_Gym_Text_ShelbyIntro:
	.string "The sea suits me, don’t you think?$"

Saltmere_Gym_Text_ShelbyDefeat:
	.string "You made waves!$"

Saltmere_Gym_Text_ShelbyPostBattle:
	.string "One more basin and you’re nearly\n"
	.string "there.$"

Saltmere_Gym_Text_GageIntro:
	.string "Nobody reaches the pilot without\n"
	.string "passing the first mate!$"

Saltmere_Gym_Text_GageDefeat:
	.string "The pilot’s all yours.$"

Saltmere_Gym_Text_GagePostBattle:
	.string "The stone in the corner opens the\n"
	.string "way to Halvard.$"

Saltmere_Gym_Text_GymStatue:
	.string "Saltmere Pokémon Gym$"

Saltmere_Gym_Text_GymStatueWon:
	.string "Saltmere Pokémon Gym\p"
	.string "Halvard’s certified Trainers:\n"
	.string "{PLAYER}$"
