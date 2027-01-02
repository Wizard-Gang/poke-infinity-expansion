Fernhollow_Gym_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, Fernhollow_Gym_OnTransition
	.byte 0

Fernhollow_Gym_OnTransition:
	call_if_set FLAG_SINNOH_BADGE02_GET, Fernhollow_Gym_EventScript_HideCocoons
	end

Fernhollow_Gym_EventScript_HideCocoons:
	setflag FLAG_TEMP_11
	setflag FLAG_TEMP_12
	setflag FLAG_TEMP_13
	return

@ Each bell wakes one kind of cocoon and lets the two others fall asleep again.
Fernhollow_Gym_EventScript_HighBell::
	lock
	faceplayer
	playse SE_M_HEAL_BELL
	msgbox Fernhollow_Gym_Text_HighBell, MSGBOX_DEFAULT
	goto_if_set FLAG_SINNOH_BADGE02_GET, Fernhollow_Gym_EventScript_BellRang
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_FERNHOLLOW_GYM_SILCOON_WEST
	removeobject LOCALID_FERNHOLLOW_GYM_SILCOON_NORTH
	setflag FLAG_TEMP_11
	clearflag FLAG_TEMP_12
	addobject LOCALID_FERNHOLLOW_GYM_CASCOON_WEST
	addobject LOCALID_FERNHOLLOW_GYM_CASCOON_EAST
	clearflag FLAG_TEMP_13
	addobject LOCALID_FERNHOLLOW_GYM_KAKUNA
	fadescreen FADE_FROM_BLACK
	msgbox Fernhollow_Gym_Text_SilcoonWakes, MSGBOX_DEFAULT
	release
	end

Fernhollow_Gym_EventScript_MiddleBell::
	lock
	faceplayer
	playse SE_M_HEAL_BELL
	msgbox Fernhollow_Gym_Text_MiddleBell, MSGBOX_DEFAULT
	goto_if_set FLAG_SINNOH_BADGE02_GET, Fernhollow_Gym_EventScript_BellRang
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_FERNHOLLOW_GYM_CASCOON_WEST
	removeobject LOCALID_FERNHOLLOW_GYM_CASCOON_EAST
	setflag FLAG_TEMP_12
	clearflag FLAG_TEMP_11
	addobject LOCALID_FERNHOLLOW_GYM_SILCOON_WEST
	addobject LOCALID_FERNHOLLOW_GYM_SILCOON_NORTH
	clearflag FLAG_TEMP_13
	addobject LOCALID_FERNHOLLOW_GYM_KAKUNA
	fadescreen FADE_FROM_BLACK
	msgbox Fernhollow_Gym_Text_CascoonWakes, MSGBOX_DEFAULT
	release
	end

Fernhollow_Gym_EventScript_LowBell::
	lock
	faceplayer
	playse SE_M_HEAL_BELL
	msgbox Fernhollow_Gym_Text_LowBell, MSGBOX_DEFAULT
	goto_if_set FLAG_SINNOH_BADGE02_GET, Fernhollow_Gym_EventScript_BellRang
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_FERNHOLLOW_GYM_KAKUNA
	setflag FLAG_TEMP_13
	clearflag FLAG_TEMP_11
	addobject LOCALID_FERNHOLLOW_GYM_SILCOON_WEST
	addobject LOCALID_FERNHOLLOW_GYM_SILCOON_NORTH
	clearflag FLAG_TEMP_12
	addobject LOCALID_FERNHOLLOW_GYM_CASCOON_WEST
	addobject LOCALID_FERNHOLLOW_GYM_CASCOON_EAST
	fadescreen FADE_FROM_BLACK
	msgbox Fernhollow_Gym_Text_KakunaWakes, MSGBOX_DEFAULT
	release
	end

Fernhollow_Gym_EventScript_BellRang:
	release
	end

Fernhollow_Gym_EventScript_Cocoon::
	lock
	msgbox Fernhollow_Gym_Text_Cocoon, MSGBOX_DEFAULT
	release
	end

Fernhollow_Gym_EventScript_Teddy::
	trainerbattle_single TRAINER_SINNOH_BUG_CATCHER_TEDDY, Fernhollow_Gym_Text_TeddyIntro, Fernhollow_Gym_Text_TeddyDefeat
	msgbox Fernhollow_Gym_Text_TeddyAfter, MSGBOX_AUTOCLOSE
	end

Fernhollow_Gym_EventScript_Meadow::
	trainerbattle_single TRAINER_SINNOH_LASS_MEADOW, Fernhollow_Gym_Text_MeadowIntro, Fernhollow_Gym_Text_MeadowDefeat
	msgbox Fernhollow_Gym_Text_MeadowAfter, MSGBOX_AUTOCLOSE
	end

Fernhollow_Gym_EventScript_Quill::
	trainerbattle_single TRAINER_SINNOH_BUG_MANIAC_QUILL, Fernhollow_Gym_Text_QuillIntro, Fernhollow_Gym_Text_QuillDefeat
	msgbox Fernhollow_Gym_Text_QuillAfter, MSGBOX_AUTOCLOSE
	end


Fernhollow_Gym_EventScript_Tamsin::
	lock
	faceplayer
	goto_if_set FLAG_SINNOH_BADGE02_GET, Fernhollow_Gym_EventScript_TamsinBeaten
	msgbox Fernhollow_Gym_Text_TamsinIntro, MSGBOX_DEFAULT
	trainerbattle_no_intro TRAINER_SINNOH_LEADER_TAMSIN, Fernhollow_Gym_Text_TamsinDefeat
	setflag FLAG_SINNOH_BADGE02_GET
	settrainerflag TRAINER_SINNOH_BUG_CATCHER_TEDDY
	settrainerflag TRAINER_SINNOH_LASS_MEADOW
	settrainerflag TRAINER_SINNOH_BUG_MANIAC_QUILL
	call Fernhollow_Gym_EventScript_AllAwake
	msgbox Fernhollow_Gym_Text_TakeBadge, MSGBOX_DEFAULT
	playfanfare MUS_OBTAIN_BADGE
	message Fernhollow_Gym_Text_ReceivedBadge
	waitmessage
	waitfanfare
@ She offers it again until the player has room for it.
Fernhollow_Gym_EventScript_GiveSilverWind:
	msgbox Fernhollow_Gym_Text_TakeThisTM, MSGBOX_DEFAULT
	giveitem ITEM_TM62
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	setflag FLAG_RECEIVED_TM62_FERNHOLLOW
	msgbox Fernhollow_Gym_Text_ExplainSilverWind, MSGBOX_DEFAULT
	msgbox Fernhollow_Gym_Text_TamsinNext, MSGBOX_DEFAULT
	release
	end

Fernhollow_Gym_EventScript_TamsinBeaten:
	goto_if_unset FLAG_RECEIVED_TM62_FERNHOLLOW, Fernhollow_Gym_EventScript_GiveSilverWind
	msgbox Fernhollow_Gym_Text_TamsinNext, MSGBOX_DEFAULT
	release
	end

@ With the Badge every way stays open.
Fernhollow_Gym_EventScript_AllAwake:
	removeobject LOCALID_FERNHOLLOW_GYM_SILCOON_WEST
	removeobject LOCALID_FERNHOLLOW_GYM_SILCOON_NORTH
	removeobject LOCALID_FERNHOLLOW_GYM_CASCOON_WEST
	removeobject LOCALID_FERNHOLLOW_GYM_CASCOON_EAST
	removeobject LOCALID_FERNHOLLOW_GYM_KAKUNA
	setflag FLAG_TEMP_11
	setflag FLAG_TEMP_12
	setflag FLAG_TEMP_13
	return

Fernhollow_Gym_EventScript_Guide::
	lock
	faceplayer
	goto_if_set FLAG_SINNOH_BADGE02_GET, Fernhollow_Gym_EventScript_GuideAfter
	msgbox Fernhollow_Gym_Text_Guide, MSGBOX_DEFAULT
	release
	end

Fernhollow_Gym_EventScript_GuideAfter:
	msgbox Fernhollow_Gym_Text_GuideAfter, MSGBOX_DEFAULT
	release
	end

Fernhollow_Gym_Text_HighBell:
	.string "The Chingling rings a high, clear\n"
	.string "note.$"

Fernhollow_Gym_Text_MiddleBell:
	.string "The Chingling rings a soft, round\n"
	.string "note.$"

Fernhollow_Gym_Text_LowBell:
	.string "The Chingling rings a deep, slow\n"
	.string "note.$"

Fernhollow_Gym_Text_SilcoonWakes:
	.string "The Silcoon woke up and moved away!\n"
	.string "All the others are asleep.$"

Fernhollow_Gym_Text_CascoonWakes:
	.string "The Cascoon woke up and moved away!\n"
	.string "All the others are asleep.$"

Fernhollow_Gym_Text_KakunaWakes:
	.string "The Kakuna woke up and moved away!\n"
	.string "All the others are asleep.$"

Fernhollow_Gym_Text_Cocoon:
	.string "It is fast asleep and blocks the\n"
	.string "way.$"

Fernhollow_Gym_Text_TeddyIntro:
	.string "My Pokémon slept through the whole\n"
	.string "lesson. Now they’re wide awake!$"

Fernhollow_Gym_Text_TeddyDefeat:
	.string "Time for another nap.$"

Fernhollow_Gym_Text_TeddyAfter:
	.string "Every Chingling knows one note, and\n"
	.string "every note wakes one kind of cocoon.$"

Fernhollow_Gym_Text_MeadowIntro:
	.string "Shh. Hear that buzzing? That’s your\n"
	.string "challenge coming!$"

Fernhollow_Gym_Text_MeadowDefeat:
	.string "The buzzing stopped…$"

Fernhollow_Gym_Text_MeadowAfter:
	.string "If you get stuck, go back to the\n"
	.string "bell by the entrance.$"

Fernhollow_Gym_Text_QuillIntro:
	.string "Few come this far. Fewer still get\n"
	.string "past my Scyther!$"

Fernhollow_Gym_Text_QuillDefeat:
	.string "Cut short!$"

Fernhollow_Gym_Text_QuillAfter:
	.string "The ledge takes you back to the\n"
	.string "entrance. Only Silcoon sleep at\l"
	.string "Tamsin’s door.$"

Fernhollow_Gym_Text_TamsinIntro:
	.string "Tamsin: You helped us in the hollow,\n"
	.string "and now the bell calls us home.\p"
	.string "So let me thank you properly: by not\n"
	.string "holding back at all!$"

Fernhollow_Gym_Text_TamsinDefeat:
	.string "Tamsin: You listened all the way to\n"
	.string "the end.$"

Fernhollow_Gym_Text_TakeBadge:
	.string "Tamsin: You heard what my Pokémon\n"
	.string "were about to do. That’s rare. Take\l"
	.string "the Frond Badge!$"

Fernhollow_Gym_Text_ReceivedBadge:
	.string "{PLAYER} received the Frond Badge\n"
	.string "from Tamsin!$"

Fernhollow_Gym_Text_TakeThisTM:
	.string "Tamsin: And this goes with it.$"

Fernhollow_Gym_Text_ExplainSilverWind:
	.string "Tamsin: It holds Silver Wind. Now\n"
	.string "and then the wind lifts the one who\l"
	.string "uses it, too.$"

Fernhollow_Gym_Text_TamsinNext:
	.string "Tamsin: Those people call themselves\n"
	.string "the Hush. Ours isn’t the only bell\l"
	.string "they came for.\p"
	.string "Larkspire, east of here, has gone\n"
	.string "quiet as well. The road is clear\l"
	.string "now, so please look in on them.$"

Fernhollow_Gym_Text_Guide:
	.string "Welcome to Fernhollow’s Gym! The\n"
	.string "cocoons in the gaps are asleep, and\l"
	.string "only the right note wakes them.\p"
	.string "A Chingling’s note wakes one kind.\n"
	.string "The kinds that were awake doze off\l"
	.string "again!\p"
	.string "Tamsin uses Bug-type Pokémon. Fire,\n"
	.string "Flying and Rock moves work well. But\l"
	.string "mind her Heracross: it can fight\l"
	.string "back against Rock!$"

Fernhollow_Gym_Text_GuideAfter:
	.string "What a battle! Even the cocoons woke\n"
	.string "up to watch.$"
