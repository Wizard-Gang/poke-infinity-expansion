Stillwater_Gym_MapScripts::
	map_script MAP_SCRIPT_ON_LOAD, Stillwater_Gym_OnLoad
	map_script MAP_SCRIPT_ON_TRANSITION, Stillwater_Gym_OnTransition
	.byte 0

Stillwater_Gym_OnLoad::
	call_if_ge VAR_STILLWATER_GYM_BELLS, 1, Stillwater_Gym_EventScript_LightLowBell
	call_if_ge VAR_STILLWATER_GYM_BELLS, 2, Stillwater_Gym_EventScript_LightHighBell
	call_if_ge VAR_STILLWATER_GYM_BELLS, 3, Stillwater_Gym_EventScript_LightMiddleBell
	end

Stillwater_Gym_OnTransition::
	call Stillwater_Gym_EventScript_SetLight
	end

@ VAR_STILLWATER_GYM_BELLS counts the bells that ring: first the low one, then the high one, then the middle one.
@ Every bell makes the Gym brighter. All three open the way to Isolde.
Stillwater_Gym_EventScript_LightLowBell:
	setmetatile 2, 15, METATILE_SinnohStillwaterGym_BellRings, TRUE
	return

Stillwater_Gym_EventScript_LightHighBell:
	setmetatile 20, 10, METATILE_SinnohStillwaterGym_BellRings, TRUE
	return

Stillwater_Gym_EventScript_LightMiddleBell:
	setmetatile 11, 13, METATILE_SinnohStillwaterGym_BellRings, TRUE
	setmetatile 10, 7, METATILE_SinnohStillwaterGym_Floor_ShadeLeft, FALSE
	setmetatile 11, 7, METATILE_SinnohStillwaterGym_Floor, FALSE
	setmetatile 12, 7, METATILE_SinnohStillwaterGym_Floor, FALSE
	return

Stillwater_Gym_EventScript_SetLight:
	goto_if_eq VAR_STILLWATER_GYM_BELLS, 0, Stillwater_Gym_EventScript_SetLight0
	goto_if_eq VAR_STILLWATER_GYM_BELLS, 1, Stillwater_Gym_EventScript_SetLight1
	goto_if_eq VAR_STILLWATER_GYM_BELLS, 2, Stillwater_Gym_EventScript_SetLight2
	setflashlevel 0
	return

Stillwater_Gym_EventScript_SetLight0:
	setflashlevel 5
	return

Stillwater_Gym_EventScript_SetLight1:
	setflashlevel 3
	return

Stillwater_Gym_EventScript_SetLight2:
	setflashlevel 1
	return

Stillwater_Gym_EventScript_LowBell::
	lockall
	msgbox Stillwater_Gym_Text_LowBell, MSGBOX_DEFAULT
	goto_if_ge VAR_STILLWATER_GYM_BELLS, 1, Stillwater_Gym_EventScript_StillRings
	msgbox Stillwater_Gym_Text_RingIt, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Stillwater_Gym_EventScript_LeaveBell
	closemessage
	playse SE_M_HEAL_BELL
	waitse
	setvar VAR_STILLWATER_GYM_BELLS, 1
	call Stillwater_Gym_EventScript_LightLowBell
	special DrawWholeMapView
	animateflash 3
	call Stillwater_Gym_EventScript_SetLight
	msgbox Stillwater_Gym_Text_BellAnswers, MSGBOX_DEFAULT
	releaseall
	end

Stillwater_Gym_EventScript_HighBell::
	lockall
	msgbox Stillwater_Gym_Text_HighBell, MSGBOX_DEFAULT
	goto_if_ge VAR_STILLWATER_GYM_BELLS, 2, Stillwater_Gym_EventScript_StillRings
	msgbox Stillwater_Gym_Text_RingIt, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Stillwater_Gym_EventScript_LeaveBell
	closemessage
	playse SE_M_HEAL_BELL
	waitse
	goto_if_ne VAR_STILLWATER_GYM_BELLS, 1, Stillwater_Gym_EventScript_NotesClash
	setvar VAR_STILLWATER_GYM_BELLS, 2
	call Stillwater_Gym_EventScript_LightHighBell
	special DrawWholeMapView
	animateflash 1
	call Stillwater_Gym_EventScript_SetLight
	msgbox Stillwater_Gym_Text_BellAnswers, MSGBOX_DEFAULT
	releaseall
	end

Stillwater_Gym_EventScript_MiddleBell::
	lockall
	msgbox Stillwater_Gym_Text_MiddleBell, MSGBOX_DEFAULT
	goto_if_ge VAR_STILLWATER_GYM_BELLS, 3, Stillwater_Gym_EventScript_StillRings
	msgbox Stillwater_Gym_Text_RingIt, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Stillwater_Gym_EventScript_LeaveBell
	closemessage
	playse SE_M_HEAL_BELL
	waitse
	goto_if_ne VAR_STILLWATER_GYM_BELLS, 2, Stillwater_Gym_EventScript_NotesClash
	setvar VAR_STILLWATER_GYM_BELLS, 3
	call Stillwater_Gym_EventScript_LightMiddleBell
	special DrawWholeMapView
	animateflash 0
	call Stillwater_Gym_EventScript_SetLight
	msgbox Stillwater_Gym_Text_WayOpens, MSGBOX_DEFAULT
	releaseall
	end

Stillwater_Gym_EventScript_StillRings:
	msgbox Stillwater_Gym_Text_StillRings, MSGBOX_DEFAULT
Stillwater_Gym_EventScript_LeaveBell:
	releaseall
	end

@ Only the first two bells can ring here, because the third one ends the puzzle.
Stillwater_Gym_EventScript_NotesClash:
	setvar VAR_STILLWATER_GYM_BELLS, 0
	setmetatile 2, 15, METATILE_SinnohStillwaterGym_BellSilent, TRUE
	setmetatile 20, 10, METATILE_SinnohStillwaterGym_BellSilent, TRUE
	special DrawWholeMapView
	playse SE_FAILURE
	animateflash 5
	call Stillwater_Gym_EventScript_SetLight
	msgbox Stillwater_Gym_Text_NotesClash, MSGBOX_DEFAULT
	releaseall
	end

Stillwater_Gym_EventScript_Inscription::
	msgbox Stillwater_Gym_Text_Inscription, MSGBOX_SIGN
	end

Stillwater_Gym_EventScript_Isolde::
	lock
	faceplayer
	goto_if_set FLAG_SINNOH_BADGE05_GET, Stillwater_Gym_EventScript_IsoldeBeaten
	msgbox Stillwater_Gym_Text_IsoldeIntro, MSGBOX_DEFAULT
	trainerbattle_no_intro TRAINER_SINNOH_LEADER_ISOLDE, Stillwater_Gym_Text_IsoldeDefeat
	setflag FLAG_SINNOH_BADGE05_GET
	settrainerflag TRAINER_SINNOH_GENTLEMAN_EDMUND
	settrainerflag TRAINER_SINNOH_LADY_SUNNIVA
	settrainerflag TRAINER_SINNOH_EXPERT_ALARIC
	settrainerflag TRAINER_SINNOH_PSYCHIC_CORA
	setvar VAR_STILLWATER_STATE, 2
	msgbox Stillwater_Gym_Text_IsoldeWon, MSGBOX_DEFAULT
	message Stillwater_Gym_Text_ReceivedBadge
	waitmessage
	call Common_EventScript_PlayGymBadgeFanfare
	msgbox Stillwater_Gym_Text_BadgeInfo, MSGBOX_DEFAULT
@ Isolde offers it again until the player has room for it.
Stillwater_Gym_EventScript_GiveShadowClaw:
	giveitem ITEM_TM65
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	setflag FLAG_RECEIVED_STILLWATER_TM65
	msgbox Stillwater_Gym_Text_ExplainTM, MSGBOX_DEFAULT
	release
	end

Stillwater_Gym_EventScript_IsoldeBeaten:
	goto_if_unset FLAG_RECEIVED_STILLWATER_TM65, Stillwater_Gym_EventScript_GiveShadowClaw
	msgbox Stillwater_Gym_Text_IsoldeAfter, MSGBOX_DEFAULT
	release
	end

Stillwater_Gym_EventScript_Guide::
	lock
	faceplayer
	goto_if_set FLAG_SINNOH_BADGE05_GET, Stillwater_Gym_EventScript_GuideWon
	msgbox Stillwater_Gym_Text_GuideAdvice, MSGBOX_DEFAULT
	release
	end

Stillwater_Gym_EventScript_GuideWon:
	msgbox Stillwater_Gym_Text_GuideWon, MSGBOX_DEFAULT
	release
	end

Stillwater_Gym_EventScript_Edmund::
	trainerbattle_single TRAINER_SINNOH_GENTLEMAN_EDMUND, Stillwater_Gym_Text_EdmundIntro, Stillwater_Gym_Text_EdmundDefeat
	msgbox Stillwater_Gym_Text_EdmundPostBattle, MSGBOX_AUTOCLOSE
	end

Stillwater_Gym_EventScript_Sunniva::
	trainerbattle_single TRAINER_SINNOH_LADY_SUNNIVA, Stillwater_Gym_Text_SunnivaIntro, Stillwater_Gym_Text_SunnivaDefeat
	msgbox Stillwater_Gym_Text_SunnivaPostBattle, MSGBOX_AUTOCLOSE
	end

Stillwater_Gym_EventScript_Alaric::
	trainerbattle_single TRAINER_SINNOH_EXPERT_ALARIC, Stillwater_Gym_Text_AlaricIntro, Stillwater_Gym_Text_AlaricDefeat
	msgbox Stillwater_Gym_Text_AlaricPostBattle, MSGBOX_AUTOCLOSE
	end

Stillwater_Gym_EventScript_Cora::
	trainerbattle_single TRAINER_SINNOH_PSYCHIC_CORA, Stillwater_Gym_Text_CoraIntro, Stillwater_Gym_Text_CoraDefeat
	msgbox Stillwater_Gym_Text_CoraPostBattle, MSGBOX_AUTOCLOSE
	end

Stillwater_Gym_EventScript_GymStatue::
	goto_if_set FLAG_SINNOH_BADGE05_GET, Stillwater_Gym_EventScript_GymStatueWon
	msgbox Stillwater_Gym_Text_GymStatue, MSGBOX_SIGN
	end

Stillwater_Gym_EventScript_GymStatueWon:
	msgbox Stillwater_Gym_Text_GymStatueWon, MSGBOX_SIGN
	end

Stillwater_Gym_Text_RingIt:
	.string "Ring it?$"

Stillwater_Gym_Text_StillRings:
	.string "It’s still humming.$"

Stillwater_Gym_Text_BellAnswers:
	.string "The note hangs in the air, and the\n"
	.string "dark draws back a little.$"

Stillwater_Gym_Text_WayOpens:
	.string "Three notes ring together. The\n"
	.string "stones before Isolde sink into the\l"
	.string "floor!$"

Stillwater_Gym_Text_NotesClash:
	.string "The note goes astray in the dark…\n"
	.string "Every bell falls silent.$"

Stillwater_Gym_Text_LowBell:
	.string "A small bell hangs on this stone.\n"
	.string "The word “low” is carved below it.$"

Stillwater_Gym_Text_HighBell:
	.string "A small bell hangs on this stone.\n"
	.string "The word “high” is carved below it.$"

Stillwater_Gym_Text_MiddleBell:
	.string "A small bell hangs on this stone.\n"
	.string "The word “middle” is carved below\l"
	.string "it.$"

Stillwater_Gym_Text_Inscription:
	.string "Words are cut into the stone.\p"
	.string "“The lost hear the low bell first.\n"
	.string "Then the high one calls.”\p"
	.string "“The one between them leads the way\n"
	.string "home.”$"

Stillwater_Gym_Text_IsoldeIntro:
	.string "Isolde: You listened your way here.\n"
	.string "Good. Most people run until they hit\l"
	.string "a stone.\p"
	.string "I grew up with ghosts. They aren’t\n"
	.string "wicked, you know. They’re travelers\l"
	.string "who missed the bell.\p"
	.string "So I ring for them, too, and some of\n"
	.string "them stay with me.\p"
	.string "Let me show you how brightly they\n"
	.string "burn!$"

Stillwater_Gym_Text_IsoldeDefeat:
	.string "What a light you carry!$"

Stillwater_Gym_Text_IsoldeWon:
	.string "Isolde: You didn’t lose your way for\n"
	.string "a moment.\p"
	.string "Take this Badge. Anyone who wears it\n"
	.string "is welcome at every hearth in\l"
	.string "Stillwater.$"

Stillwater_Gym_Text_ReceivedBadge:
	.string "{PLAYER} received the Wisp Badge\n"
	.string "from Isolde.$"

Stillwater_Gym_Text_BadgeInfo:
	.string "Isolde: It gives off a faint glow\n"
	.string "when the Fog Bell rings. You’ll\l"
	.string "always find the way back.\p"
	.string "And this is for your Pokémon.$"

Stillwater_Gym_Text_ExplainTM:
	.string "Isolde: TM65 is Shadow Claw. It\n"
	.string "often finds the spot where it hurts\l"
	.string "the most.\p"
	.string "Ghosts are good at that, I’m afraid.$"

Stillwater_Gym_Text_IsoldeAfter:
	.string "Isolde: The Hush talked about other\n"
	.string "bells. The nearest one hangs in\l"
	.string "Emberdown, north of here.\p"
	.string "It calls the workers out when the\n"
	.string "hills heat up. If that bell falls\l"
	.string "silent, nobody gets a second\l"
	.string "warning.$"

Stillwater_Gym_Text_GuideAdvice:
	.string "Welcome to Stillwater Gym! Sorry\n"
	.string "about the dark. The bells give the\l"
	.string "light here.\p"
	.string "There are three of them. Ring them\n"
	.string "in the right order, or all of them\l"
	.string "fall silent.\p"
	.string "The old stones in the big hall know\n"
	.string "the order. Or ask the Trainers, once\l"
	.string "you’ve beaten them!$"

Stillwater_Gym_Text_GuideWon:
	.string "I saw the light from here!\n"
	.string "Congratulations!$"

Stillwater_Gym_Text_EdmundIntro:
	.string "Good evening! Or is it morning? One\n"
	.string "can’t tell in here.$"

Stillwater_Gym_Text_EdmundDefeat:
	.string "I do beg your pardon!$"

Stillwater_Gym_Text_EdmundPostBattle:
	.string "The low bell has always been the\n"
	.string "first to ring. It stands in the\l"
	.string "west.$"

Stillwater_Gym_Text_SunnivaIntro:
	.string "My Misdreavus screams when it’s\n"
	.string "happy. Cover your ears!$"

Stillwater_Gym_Text_SunnivaDefeat:
	.string "Oh, now it’s sobbing.$"

Stillwater_Gym_Text_SunnivaPostBattle:
	.string "The high bell hangs in the east. My\n"
	.string "Misdreavus sings along with it.$"

Stillwater_Gym_Text_AlaricIntro:
	.string "I’ve trained in the dark for forty\n"
	.string "years. I see you quite clearly!$"

Stillwater_Gym_Text_AlaricDefeat:
	.string "I didn’t see that coming.$"

Stillwater_Gym_Text_AlaricPostBattle:
	.string "Never ring the middle bell first. It\n"
	.string "only speaks when the other two have\l"
	.string "spoken.$"

Stillwater_Gym_Text_CoraIntro:
	.string "I can feel a light coming nearer.\n"
	.string "It’s you, isn’t it?$"

Stillwater_Gym_Text_CoraDefeat:
	.string "My light went out!$"

Stillwater_Gym_Text_CoraPostBattle:
	.string "When all three ring, even the stones\n"
	.string "make way.$"

Stillwater_Gym_Text_GymStatue:
	.string "Stillwater Pokémon Gym$"

Stillwater_Gym_Text_GymStatueWon:
	.string "Stillwater Pokémon Gym\p"
	.string "Isolde’s certified Trainers:\n"
	.string "{PLAYER}$"
