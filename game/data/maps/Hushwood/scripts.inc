Hushwood_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, Hushwood_OnTransition
	.byte 0

Hushwood_OnTransition:
	call_if_lt VAR_FERNHOLLOW_STATE, 3, Hushwood_EventScript_Gloom
	call_if_ge VAR_HUSHWOOD_STATE, 1, Hushwood_EventScript_HideHushNorth
	call_if_ne VAR_FERNHOLLOW_STATE, 1, Hushwood_EventScript_HideHollow
	call_if_ge VAR_FERNHOLLOW_STATE, 1, Hushwood_EventScript_HideGuard
	end

@ The wood is dim until the Dusk Bell rings again.
Hushwood_EventScript_Gloom:
	setweather WEATHER_SHADE
	return

Hushwood_EventScript_HideHushNorth:
	setflag FLAG_TEMP_11
	return

Hushwood_EventScript_HideHollow:
	setflag FLAG_TEMP_12
	return

Hushwood_EventScript_HideGuard:
	setflag FLAG_TEMP_13
	return

Hushwood_EventScript_Milo::
	trainerbattle_single TRAINER_SINNOH_BUG_CATCHER_MILO, Hushwood_Text_MiloIntro, Hushwood_Text_MiloDefeat
	msgbox Hushwood_Text_MiloAfter, MSGBOX_AUTOCLOSE
	end

Hushwood_EventScript_Aldous::
	trainerbattle_single TRAINER_SINNOH_BUG_MANIAC_ALDOUS, Hushwood_Text_AldousIntro, Hushwood_Text_AldousDefeat
	msgbox Hushwood_Text_AldousAfter, MSGBOX_AUTOCLOSE
	end

Hushwood_EventScript_Clover::
	trainerbattle_single TRAINER_SINNOH_LASS_CLOVER, Hushwood_Text_CloverIntro, Hushwood_Text_CloverDefeat
	msgbox Hushwood_Text_CloverAfter, MSGBOX_AUTOCLOSE
	end

Hushwood_EventScript_HushGuard::
	msgbox Hushwood_Text_HushGuard, MSGBOX_NPC
	end

Hushwood_EventScript_SouthSign::
	msgbox Hushwood_Text_SouthSign, MSGBOX_SIGN
	end

Hushwood_EventScript_NorthSign::
	msgbox Hushwood_Text_NorthSign, MSGBOX_SIGN
	end


@ One of the Hush waits at the way to Fernhollow. A lost battle leaves the scene as it was.
Hushwood_EventScript_HushNorthLeft::
	lockall
	applymovement LOCALID_HUSHWOOD_HUSH_NORTH, Hushwood_Movement_NorthLeft
	waitmovement 0
	goto Hushwood_EventScript_HushNorth

Hushwood_EventScript_HushNorthRight::
	lockall
	applymovement LOCALID_HUSHWOOD_HUSH_NORTH, Hushwood_Movement_NorthRight
	waitmovement 0
	goto Hushwood_EventScript_HushNorth

Hushwood_EventScript_HushNorth:
	playbgm MUS_ENCOUNTER_SUSPICIOUS, FALSE
	msgbox Hushwood_Text_HushNorthIntro, MSGBOX_DEFAULT
	trainerbattle_no_intro TRAINER_SINNOH_HUSH_HUSHWOOD, Hushwood_Text_HushNorthDefeat
	setvar VAR_HUSHWOOD_STATE, 1
	msgbox Hushwood_Text_HushNorthAfter, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_HUSHWOOD_HUSH_NORTH
	fadescreen FADE_FROM_BLACK
	fadedefaultbgm
	releaseall
	end

@ The hollow. Whoever loses to Sorrel does not have to beat the other one again.
Hushwood_EventScript_HollowLeft::
	lockall
	call Hushwood_EventScript_HollowMeet
	goto_if_defeated TRAINER_SINNOH_HUSH_HOLLOW, Hushwood_EventScript_HollowSorrel
	applymovement LOCALID_HUSHWOOD_HUSH_HOLLOW, Hushwood_Movement_HollowLeft
	waitmovement 0
	goto Hushwood_EventScript_HollowBattle

Hushwood_EventScript_HollowRight::
	lockall
	call Hushwood_EventScript_HollowMeet
	goto_if_defeated TRAINER_SINNOH_HUSH_HOLLOW, Hushwood_EventScript_HollowSorrel
	applymovement LOCALID_HUSHWOOD_HUSH_HOLLOW, Hushwood_Movement_HollowRight
	waitmovement 0
	goto Hushwood_EventScript_HollowBattle

Hushwood_EventScript_HollowMeet:
	applymovement LOCALID_PLAYER, Hushwood_Movement_WalkUp2
	waitmovement 0
	playbgm MUS_ENCOUNTER_SUSPICIOUS, FALSE
	msgbox Hushwood_Text_TamsinStayBack, MSGBOX_DEFAULT
	closemessage
	return

Hushwood_EventScript_HollowBattle:
	msgbox Hushwood_Text_HushHollowIntro, MSGBOX_DEFAULT
	trainerbattle_no_intro TRAINER_SINNOH_HUSH_HOLLOW, Hushwood_Text_HushHollowDefeat
Hushwood_EventScript_HollowSorrel:
	msgbox Hushwood_Text_SorrelIntro, MSGBOX_DEFAULT
	trainerbattle_no_intro TRAINER_SINNOH_HUSH_SORREL, Hushwood_Text_SorrelDefeat
	setvar VAR_FERNHOLLOW_STATE, 2
	msgbox Hushwood_Text_SorrelAfter, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_HUSHWOOD_SORREL
	removeobject LOCALID_HUSHWOOD_HUSH_HOLLOW
	fadescreen FADE_FROM_BLACK
	fadedefaultbgm
	playfanfare MUS_OBTAIN_ITEM
	message Hushwood_Text_GotClapper
	waitfanfare
	waitmessage
	waitbuttonpress
	msgbox Hushwood_Text_LinnetThanks, MSGBOX_DEFAULT
	msgbox Hushwood_Text_TamsinThanks, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_HUSHWOOD_TAMSIN
	removeobject LOCALID_HUSHWOOD_LINNET
	fadescreen FADE_FROM_BLACK
	releaseall
	end

Hushwood_Movement_WalkUp2:
	walk_up
	walk_up
	step_end

Hushwood_Movement_NorthLeft:
	walk_down
	walk_down
	step_end

Hushwood_Movement_NorthRight:
	walk_right
	walk_down
	walk_down
	step_end

Hushwood_Movement_HollowLeft:
	walk_down
	walk_left
	walk_left
	walk_left
	face_down
	step_end

Hushwood_Movement_HollowRight:
	walk_down
	walk_left
	walk_left
	face_down
	step_end

Hushwood_Text_MiloIntro:
	.string "Wurmple, Silcoon, Cascoon! I can’t\n"
	.string "tell which is which. Can you?$"

Hushwood_Text_MiloDefeat:
	.string "I still can’t tell!$"

Hushwood_Text_MiloAfter:
	.string "Silcoon is white and Cascoon is\n"
	.string "purple. At least I think so.$"

Hushwood_Text_AldousIntro:
	.string "I have been lost in here for three\n"
	.string "days, and I have never been happier!$"

Hushwood_Text_AldousDefeat:
	.string "My Pinsir!$"

Hushwood_Text_AldousAfter:
	.string "Scyther hunt by the path to the\n"
	.string "north, and Pinsir wait in the trees.\p"
	.string "You don’t find them. They find you.$"

Hushwood_Text_CloverIntro:
	.string "Combee always fly straight home. I\n"
	.string "followed one, and now I’m lost!$"

Hushwood_Text_CloverDefeat:
	.string "Lost again.$"

Hushwood_Text_CloverAfter:
	.string "When the bell rang at dusk, I always\n"
	.string "knew which way to walk.$"

Hushwood_Text_HushGuard:
	.string "…\p"
	.string "The stranger in gray holds a finger\n"
	.string "to their lips and doesn’t let you\l"
	.string "pass.$"

Hushwood_Text_HushNorthIntro:
	.string "…\p"
	.string "You walk loudly.$"

Hushwood_Text_HushNorthDefeat:
	.string "…Loud to the end.$"

Hushwood_Text_HushNorthAfter:
	.string "The bell is silent now. The wood can\n"
	.string "sleep.\p"
	.string "Let it sleep.$"

Hushwood_Text_TamsinStayBack:
	.string "Tamsin: Stay back! These two have\n"
	.string "taken our bell’s clapper.\p"
	.string "Linnet: I followed them all the way\n"
	.string "here! I can walk quietly, too.$"

Hushwood_Text_HushHollowIntro:
	.string "…\p"
	.string "The stranger in gray raises a finger\n"
	.string "to their lips, then a Poké Ball.$"

Hushwood_Text_HushHollowDefeat:
	.string "…!$"

Hushwood_Text_SorrelIntro:
	.string "Sorrel: Listen.\p"
	.string "You hear nothing. That is how this\n"
	.string "land should sound.\p"
	.string "It sleeps badly, and your bells are\n"
	.string "to blame.$"

Hushwood_Text_SorrelDefeat:
	.string "Sorrel: So much noise…$"

Hushwood_Text_SorrelAfter:
	.string "Sorrel: Keep your clapper. One bell\n"
	.string "makes no difference.\p"
	.string "There are others, and most of them\n"
	.string "are quiet already.$"

Hushwood_Text_GotClapper:
	.string "{PLAYER} picked up the iron clapper\n"
	.string "of the Dusk Bell!$"

Hushwood_Text_LinnetThanks:
	.string "Linnet: You did it! Grandpa will be\n"
	.string "so happy!$"

Hushwood_Text_TamsinThanks:
	.string "Tamsin: I’m Tamsin, the Leader of\n"
	.string "the Gym in Fernhollow.\p"
	.string "I’ll see Linnet home. Please bring\n"
	.string "the clapper to Alder at the belfry.\p"
	.string "Once the bell rings, everybody else\n"
	.string "who’s lost can follow it back.$"

Hushwood_Text_SouthSign:
	.string "Hushwood\p"
	.string "South: Tollgate Road\n"
	.string "North: Fernhollow$"

Hushwood_Text_NorthSign:
	.string "Fernhollow is close.\p"
	.string "At dusk, stand still and listen.$"
