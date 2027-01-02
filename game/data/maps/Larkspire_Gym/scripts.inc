@ The wind carries the player along the arrows between five floors. Each switch turns the streams of its color around.
@ VAR_TEMP_1 is 1 while the red streams are turned, and VAR_TEMP_2 while the blue one is. VAR_TEMP_F stays 0.
Larkspire_Gym_MapScripts::
	map_script MAP_SCRIPT_ON_LOAD, Larkspire_Gym_OnLoad
	.byte 0

Larkspire_Gym_OnLoad:
	call_if_set FLAG_SINNOH_BADGE03_GET, Larkspire_Gym_EventScript_OpenWay
	call_if_eq VAR_TEMP_1, 1, Larkspire_Gym_EventScript_RedTurned
	call_if_eq VAR_TEMP_2, 1, Larkspire_Gym_EventScript_BlueTurned
	end

@ With the Badge the way to Ansel is open from the start.
Larkspire_Gym_EventScript_OpenWay:
	setvar VAR_TEMP_2, 1
	return

Larkspire_Gym_EventScript_RedSwitch::
	lockall
	playse SE_CLICK
	goto_if_eq VAR_TEMP_1, 1, Larkspire_Gym_EventScript_RedBack
	setvar VAR_TEMP_1, 1
	call Larkspire_Gym_EventScript_RedTurned
	goto Larkspire_Gym_EventScript_WindTurns
	end

Larkspire_Gym_EventScript_RedBack:
	setvar VAR_TEMP_1, 0
	call Larkspire_Gym_EventScript_RedStraight
	goto Larkspire_Gym_EventScript_WindTurns
	end

Larkspire_Gym_EventScript_BlueSwitch::
	lockall
	playse SE_CLICK
	goto_if_eq VAR_TEMP_2, 1, Larkspire_Gym_EventScript_BlueBack
	setvar VAR_TEMP_2, 1
	call Larkspire_Gym_EventScript_BlueTurned
	goto Larkspire_Gym_EventScript_WindTurns
	end

Larkspire_Gym_EventScript_BlueBack:
	setvar VAR_TEMP_2, 0
	call Larkspire_Gym_EventScript_BlueStraight
	goto Larkspire_Gym_EventScript_WindTurns
	end

Larkspire_Gym_EventScript_WindTurns:
	special DrawWholeMapView
	waitse
	playse SE_M_GUST
	waitse
	releaseall
	end

Larkspire_Gym_EventScript_RedStraight:
	setmetatile 17, 18, METATILE_SinnohLarkspireGym_RedArrow_Down, FALSE
	setmetatile 17, 19, METATILE_SinnohLarkspireGym_RedArrow_Down, FALSE
	setmetatile 17, 20, METATILE_SinnohLarkspireGym_RedArrow_Down, FALSE
	setmetatile 17, 21, METATILE_SinnohLarkspireGym_RedArrow_Down, FALSE
	setmetatile 17, 22, METATILE_SinnohLarkspireGym_RedArrow_Left, FALSE
	setmetatile 16, 22, METATILE_SinnohLarkspireGym_RedArrow_Left, FALSE
	setmetatile 15, 22, METATILE_SinnohLarkspireGym_RedArrow_Left, FALSE
	setmetatile 8, 7, METATILE_SinnohLarkspireGym_RedArrow_Right, FALSE
	setmetatile 9, 7, METATILE_SinnohLarkspireGym_RedArrow_Right, FALSE
	setmetatile 10, 7, METATILE_SinnohLarkspireGym_RedArrow_Right, FALSE
	setmetatile 11, 7, METATILE_SinnohLarkspireGym_RedArrow_Right, FALSE
	setmetatile 12, 7, METATILE_SinnohLarkspireGym_RedArrow_Right, FALSE
	return

Larkspire_Gym_EventScript_RedTurned:
	setmetatile 17, 18, METATILE_SinnohLarkspireGym_RedArrow_Up, FALSE
	setmetatile 17, 19, METATILE_SinnohLarkspireGym_RedArrow_Up, FALSE
	setmetatile 17, 20, METATILE_SinnohLarkspireGym_RedArrow_Up, FALSE
	setmetatile 17, 21, METATILE_SinnohLarkspireGym_RedArrow_Up, FALSE
	setmetatile 17, 22, METATILE_SinnohLarkspireGym_RedArrow_Up, FALSE
	setmetatile 16, 22, METATILE_SinnohLarkspireGym_RedArrow_Right, FALSE
	setmetatile 15, 22, METATILE_SinnohLarkspireGym_RedArrow_Right, FALSE
	setmetatile 8, 7, METATILE_SinnohLarkspireGym_RedArrow_Left, FALSE
	setmetatile 9, 7, METATILE_SinnohLarkspireGym_RedArrow_Left, FALSE
	setmetatile 10, 7, METATILE_SinnohLarkspireGym_RedArrow_Left, FALSE
	setmetatile 11, 7, METATILE_SinnohLarkspireGym_RedArrow_Left, FALSE
	setmetatile 12, 7, METATILE_SinnohLarkspireGym_RedArrow_Left, FALSE
	return

Larkspire_Gym_EventScript_BlueStraight:
	setmetatile 3, 10, METATILE_SinnohLarkspireGym_BlueArrow_Down, FALSE
	setmetatile 3, 11, METATILE_SinnohLarkspireGym_BlueArrow_Down, FALSE
	setmetatile 3, 12, METATILE_SinnohLarkspireGym_BlueArrow_Down, FALSE
	return

Larkspire_Gym_EventScript_BlueTurned:
	setmetatile 3, 10, METATILE_SinnohLarkspireGym_BlueArrow_Up, FALSE
	setmetatile 3, 11, METATILE_SinnohLarkspireGym_BlueArrow_Up, FALSE
	setmetatile 3, 12, METATILE_SinnohLarkspireGym_BlueArrow_Up, FALSE
	return

Larkspire_Gym_EventScript_Ansel::
	lock
	faceplayer
	goto_if_set FLAG_SINNOH_BADGE03_GET, Larkspire_Gym_EventScript_AnselBeaten
	msgbox Larkspire_Gym_Text_AnselIntro, MSGBOX_DEFAULT
	trainerbattle_no_intro TRAINER_SINNOH_LEADER_ANSEL, Larkspire_Gym_Text_AnselDefeat
	setflag FLAG_SINNOH_BADGE03_GET
	settrainerflag TRAINER_SINNOH_GYM_COLM
	settrainerflag TRAINER_SINNOH_GYM_WILDA
	settrainerflag TRAINER_SINNOH_GYM_ROOK
	msgbox Larkspire_Gym_Text_TakeBadge, MSGBOX_DEFAULT
	playfanfare MUS_OBTAIN_BADGE
	message Larkspire_Gym_Text_ReceivedBadge
	waitmessage
	waitfanfare
	msgbox Larkspire_Gym_Text_BadgeInfo, MSGBOX_DEFAULT
@ He offers the TM again until the player has room for it.
Larkspire_Gym_EventScript_GiveAerialAce:
	giveitem ITEM_TM_AERIAL_ACE
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	setflag FLAG_RECEIVED_TM_LARKSPIRE_GYM
	msgbox Larkspire_Gym_Text_ExplainAerialAce, MSGBOX_DEFAULT
	release
	end

Larkspire_Gym_EventScript_AnselBeaten:
	goto_if_unset FLAG_RECEIVED_TM_LARKSPIRE_GYM, Larkspire_Gym_EventScript_GiveAerialAce
	msgbox Larkspire_Gym_Text_AnselNext, MSGBOX_DEFAULT
	release
	end

Larkspire_Gym_EventScript_Colm::
	trainerbattle_single TRAINER_SINNOH_GYM_COLM, Larkspire_Gym_Text_ColmIntro, Larkspire_Gym_Text_ColmDefeat
	msgbox Larkspire_Gym_Text_ColmPost, MSGBOX_AUTOCLOSE
	end

Larkspire_Gym_EventScript_Wilda::
	trainerbattle_single TRAINER_SINNOH_GYM_WILDA, Larkspire_Gym_Text_WildaIntro, Larkspire_Gym_Text_WildaDefeat
	msgbox Larkspire_Gym_Text_WildaPost, MSGBOX_AUTOCLOSE
	end

Larkspire_Gym_EventScript_Rook::
	trainerbattle_single TRAINER_SINNOH_GYM_ROOK, Larkspire_Gym_Text_RookIntro, Larkspire_Gym_Text_RookDefeat
	msgbox Larkspire_Gym_Text_RookPost, MSGBOX_AUTOCLOSE
	end

Larkspire_Gym_EventScript_Guide::
	lock
	faceplayer
	goto_if_set FLAG_SINNOH_BADGE03_GET, Larkspire_Gym_EventScript_GuideCheers
	msgbox Larkspire_Gym_Text_GuideAdvice, MSGBOX_DEFAULT
	release
	end

Larkspire_Gym_EventScript_GuideCheers:
	msgbox Larkspire_Gym_Text_GuideCheers, MSGBOX_DEFAULT
	release
	end

Larkspire_Gym_EventScript_Statue::
	lockall
	goto_if_set FLAG_SINNOH_BADGE03_GET, Larkspire_Gym_EventScript_StatueCertified
	msgbox Larkspire_Gym_Text_Statue, MSGBOX_DEFAULT
	releaseall
	end

Larkspire_Gym_EventScript_StatueCertified:
	msgbox Larkspire_Gym_Text_StatueCertified, MSGBOX_DEFAULT
	releaseall
	end

Larkspire_Gym_Text_AnselIntro:
	.string "Ansel: You found your way up. Most\n"
	.string "people give up on the wind before it\l"
	.string "gives up on them.\p"
	.string "I owe you my whole flock. So I’ll\n"
	.string "thank you the only way a Leader can.\p"
	.string "No holding back. Spread your wings!$"

Larkspire_Gym_Text_AnselDefeat:
	.string "Ha! Blown clean out of the sky!$"

Larkspire_Gym_Text_TakeBadge:
	.string "Ansel: You don’t fight the wind. You\n"
	.string "turn it. That’s all I ever try to\l"
	.string "teach in here.\p"
	.string "This belongs to you. It’s the\n"
	.string "Updraft Badge!$"

Larkspire_Gym_Text_ReceivedBadge:
	.string "{PLAYER} received the Updraft Badge\n"
	.string "from Ansel!$"

Larkspire_Gym_Text_BadgeInfo:
	.string "Ansel: That makes you a friend of\n"
	.string "every wing in Larkspire.\p"
	.string "And take this, too. My flock\n"
	.string "insists.$"

Larkspire_Gym_Text_ExplainAerialAce:
	.string "Ansel: That TM contains Aerial Ace.\n"
	.string "It’s so fast that it hardly ever\l"
	.string "misses.\p"
	.string "Now listen. On clear evenings I used\n"
	.string "to hear another bell, far down in\l"
	.string "the south. That’s Saltmere’s. It has\l"
	.string "been silent for days.\p"
	.string "If the people in gray went there,\n"
	.string "somebody should follow them.$"

Larkspire_Gym_Text_AnselNext:
	.string "Ansel: Saltmere lies south of here,\n"
	.string "by the sea. I still can’t hear its\l"
	.string "bell.\p"
	.string "Fly well, {PLAYER}.$"

Larkspire_Gym_Text_ColmIntro:
	.string "The wind brought you here, and I’ll\n"
	.string "send you back with it!$"

Larkspire_Gym_Text_ColmDefeat:
	.string "Whoa! Headwind!$"

Larkspire_Gym_Text_ColmPost:
	.string "The red switch turns all the red\n"
	.string "streams. That means the one up\l"
	.string "there, too.$"

Larkspire_Gym_Text_WildaIntro:
	.string "I’ve been riding in circles all\n"
	.string "morning. You’re a nice change!$"

Larkspire_Gym_Text_WildaDefeat:
	.string "And round I go again!$"

Larkspire_Gym_Text_WildaPost:
	.string "The blue wind blows between the two\n"
	.string "floors in the west. From here, green\l"
	.string "takes you there.$"

Larkspire_Gym_Text_RookIntro:
	.string "Last floor before Ansel. Did you\n"
	.string "leave the red wind the way you found\l"
	.string "it?$"

Larkspire_Gym_Text_RookDefeat:
	.string "You read the wind well.$"

Larkspire_Gym_Text_RookPost:
	.string "If the red wind pushes you back, go\n"
	.string "down and turn it once more.$"

Larkspire_Gym_Text_GuideAdvice:
	.string "Hey there, future Champion! Thanks\n"
	.string "for bringing the flock home!\p"
	.string "Walk onto an arrow, and the wind\n"
	.string "carries you to the end of it. Green\l"
	.string "never changes. Red and blue turn\l"
	.string "around when you step on their\l"
	.string "switch.\p"
	.string "Ansel uses Flying-type Pokémon.\n"
	.string "Electric, Ice and Rock moves bring\l"
	.string "them down to earth!$"

Larkspire_Gym_Text_GuideCheers:
	.string "You rode that wind like you were\n"
	.string "born up here!$"

Larkspire_Gym_Text_Statue:
	.string "Larkspire Pokémon Gym\p"
	.string "Leader: Ansel$"

Larkspire_Gym_Text_StatueCertified:
	.string "Larkspire Pokémon Gym\p"
	.string "Leader: Ansel\p"
	.string "Certified Trainers: {PLAYER}$"
