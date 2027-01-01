VioletCity_TrainerSchool_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, VioletCity_TrainerSchool_OnTransition
	.byte 0

VioletCity_TrainerSchool_OnTransition:
	call_if_unset FLAG_VIOLET_CITY_EARL_AT_SCHOOL, VioletCity_TrainerSchool_EventScript_HideEarl
	end

VioletCity_TrainerSchool_EventScript_HideEarl:
	setflag FLAG_TEMP_11
	return

VioletCity_TrainerSchool_EventScript_Earl::
	lockall
	applymovement LOCALID_VIOLET_CITY_SCHOOL_EARL, VioletCity_TrainerSchool_Movement_Spin
	waitmovement 0
	faceplayer
	msgbox VioletCity_TrainerSchool_Text_WantToBeWinner, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, VioletCity_TrainerSchool_EventScript_EarlRaising
	msgbox VioletCity_TrainerSchool_Text_FirstPokemon, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, VioletCity_TrainerSchool_EventScript_EarlDone
VioletCity_TrainerSchool_EventScript_EarlRaising:
	msgbox VioletCity_TrainerSchool_Text_HowToRaise, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, VioletCity_TrainerSchool_EventScript_EarlBattling
	msgbox VioletCity_TrainerSchool_Text_SwitchIn, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, VioletCity_TrainerSchool_EventScript_EarlDone
VioletCity_TrainerSchool_EventScript_EarlBattling:
	msgbox VioletCity_TrainerSchool_Text_HowToBattle, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, VioletCity_TrainerSchool_EventScript_EarlDone
	msgbox VioletCity_TrainerSchool_Text_Types, MSGBOX_DEFAULT
VioletCity_TrainerSchool_EventScript_EarlDone:
	msgbox VioletCity_TrainerSchool_Text_SmartStudent, MSGBOX_DEFAULT
	releaseall
	end

VioletCity_TrainerSchool_EventScript_Blackboard::
	lockall
	msgbox VioletCity_TrainerSchool_Text_Blackboard, MSGBOX_DEFAULT
VioletCity_TrainerSchool_EventScript_BlackboardTopics:
	message VioletCity_TrainerSchool_Text_WhichTopic
	waitmessage
	dynmultichoice 0, 0, FALSE, 6, 0, DYN_MULTICHOICE_CB_NONE, VioletCity_TrainerSchool_Text_TopicPoison, VioletCity_TrainerSchool_Text_TopicParalysis, VioletCity_TrainerSchool_Text_TopicSleep, VioletCity_TrainerSchool_Text_TopicBurn, VioletCity_TrainerSchool_Text_TopicFrozen, VioletCity_TrainerSchool_Text_TopicExit
	goto_if_eq VAR_RESULT, 0, VioletCity_TrainerSchool_EventScript_BlackboardPoison
	goto_if_eq VAR_RESULT, 1, VioletCity_TrainerSchool_EventScript_BlackboardParalysis
	goto_if_eq VAR_RESULT, 2, VioletCity_TrainerSchool_EventScript_BlackboardSleep
	goto_if_eq VAR_RESULT, 3, VioletCity_TrainerSchool_EventScript_BlackboardBurn
	goto_if_eq VAR_RESULT, 4, VioletCity_TrainerSchool_EventScript_BlackboardFrozen
	releaseall
	end

VioletCity_TrainerSchool_EventScript_BlackboardPoison:
	msgbox VioletCity_TrainerSchool_Text_Poison, MSGBOX_DEFAULT
	goto VioletCity_TrainerSchool_EventScript_BlackboardTopics

VioletCity_TrainerSchool_EventScript_BlackboardParalysis:
	msgbox VioletCity_TrainerSchool_Text_Paralysis, MSGBOX_DEFAULT
	goto VioletCity_TrainerSchool_EventScript_BlackboardTopics

VioletCity_TrainerSchool_EventScript_BlackboardSleep:
	msgbox VioletCity_TrainerSchool_Text_Sleep, MSGBOX_DEFAULT
	goto VioletCity_TrainerSchool_EventScript_BlackboardTopics

VioletCity_TrainerSchool_EventScript_BlackboardBurn:
	msgbox VioletCity_TrainerSchool_Text_Burn, MSGBOX_DEFAULT
	goto VioletCity_TrainerSchool_EventScript_BlackboardTopics

VioletCity_TrainerSchool_EventScript_BlackboardFrozen:
	msgbox VioletCity_TrainerSchool_Text_Frozen, MSGBOX_DEFAULT
	goto VioletCity_TrainerSchool_EventScript_BlackboardTopics

VioletCity_TrainerSchool_EventScript_Notebook::
	lockall
	msgbox VioletCity_TrainerSchool_Text_Notebook1, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, VioletCity_TrainerSchool_EventScript_NotebookEnd
	msgbox VioletCity_TrainerSchool_Text_Notebook2, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, VioletCity_TrainerSchool_EventScript_NotebookEnd
	msgbox VioletCity_TrainerSchool_Text_Notebook3, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, VioletCity_TrainerSchool_EventScript_NotebookEnd
	msgbox VioletCity_TrainerSchool_Text_Notebook4, MSGBOX_DEFAULT
	msgbox VioletCity_TrainerSchool_Text_NotebookBoy, MSGBOX_DEFAULT
VioletCity_TrainerSchool_EventScript_NotebookEnd:
	releaseall
	end

VioletCity_TrainerSchool_EventScript_TakingNotes::
	msgbox VioletCity_TrainerSchool_Text_TakingNotes, MSGBOX_NPC
	end

VioletCity_TrainerSchool_EventScript_Berries::
	msgbox VioletCity_TrainerSchool_Text_Berries, MSGBOX_NPC
	end

VioletCity_TrainerSchool_EventScript_HoldingSomething::
	msgbox VioletCity_TrainerSchool_Text_HoldingSomething, MSGBOX_NPC
	end

VioletCity_TrainerSchool_EventScript_TradedBest::
	msgbox VioletCity_TrainerSchool_Text_TradedBest, MSGBOX_NPC
	end

VioletCity_TrainerSchool_EventScript_Abilities::
	msgbox VioletCity_TrainerSchool_Text_Abilities, MSGBOX_NPC
	end

VioletCity_TrainerSchool_Movement_Spin:
	face_left
	face_up
	face_right
	face_down
	face_left
	face_up
	face_right
	face_down
	step_end

VioletCity_TrainerSchool_Text_WantToBeWinner:
	.string "Earl, I am! Wonderful are Pokémon, yes!\p"
	.string "Teach you I will to be a better Trainer!\p"
	.string "What you want to know? Want to be a\n"
	.string "winner is you?$"

VioletCity_TrainerSchool_Text_FirstPokemon:
	.string "Good! Teach you, I will! In battle,\n"
	.string "Pokémon top on list, the walking one,\l"
	.string "jump out first!\p"
	.string "Change order in list, make battle easy,\n"
	.string "maybe!\p"
	.string "More from me you want to hear?$"

VioletCity_TrainerSchool_Text_HowToRaise:
	.string "So, want to know how to raise Pokémon\n"
	.string "well?$"

VioletCity_TrainerSchool_Text_SwitchIn:
	.string "Fine! Teach you, I will! If Pokémon come\n"
	.string "out in battle even briefly, some Exp.\l"
	.string "Points it gets.\p"
	.string "Keep out weak Pokémon, switch in\n"
	.string "battle quick!\p"
	.string "This way, weak Pokémon very strong\n"
	.string "become! More from me you want to hear?$"

VioletCity_TrainerSchool_Text_HowToBattle:
	.string "So, want to know how to battle well?$"

VioletCity_TrainerSchool_Text_Types:
	.string "Fine! Teach you, I will! Pokémon have\n"
	.string "goods and bads because many types.\p"
	.string "High-level Pokémon not win always if\n"
	.string "bad types.\p"
	.string "Pokémon with good types for the foe,\n"
	.string "you choose. Smart battle, it is!$"

VioletCity_TrainerSchool_Text_SmartStudent:
	.string "Oh! Smart student you are! Nothing\n"
	.string "more do I teach!\p"
	.string "Good to Pokémon you must be!$"

VioletCity_TrainerSchool_Text_Blackboard:
	.string "The blackboard explains Pokémon\n"
	.string "status changes in battle.$"

VioletCity_TrainerSchool_Text_WhichTopic:
	.string "Read which topic?$"

VioletCity_TrainerSchool_Text_TopicPoison:
	.string "Poison$"

VioletCity_TrainerSchool_Text_TopicParalysis:
	.string "Paralysis$"

VioletCity_TrainerSchool_Text_TopicSleep:
	.string "Sleep$"

VioletCity_TrainerSchool_Text_TopicBurn:
	.string "Burn$"

VioletCity_TrainerSchool_Text_TopicFrozen:
	.string "Frozen$"

VioletCity_TrainerSchool_Text_TopicExit:
	.string "Exit$"

VioletCity_TrainerSchool_Text_Poison:
	.string "If poisoned, a Pokémon steadily loses\n"
	.string "HP.\p"
	.string "The poison lingers after the battle,\n"
	.string "and HP is lost as you walk. To cure it,\l"
	.string "use an Antidote.$"

VioletCity_TrainerSchool_Text_Paralysis:
	.string "Paralysis reduces speed and may\n"
	.string "prevent movement.\p"
	.string "It remains after battle, so use a\n"
	.string "Parlyz Heal.$"

VioletCity_TrainerSchool_Text_Sleep:
	.string "If asleep, your Pokémon can use only\n"
	.string "certain moves, such as Sleep Talk and\l"
	.string "Snore.\p"
	.string "A sleeping Pokémon doesn’t wake up\n"
	.string "after battle. Wake it up with an\l"
	.string "Awakening.$"

VioletCity_TrainerSchool_Text_Burn:
	.string "A burn consumes HP, little by little, and\n"
	.string "also reduces the Attack stat.\p"
	.string "A burn lingers after battle. Use a Burn\n"
	.string "Heal as the cure.$"

VioletCity_TrainerSchool_Text_Frozen:
	.string "If your Pokémon is frozen, it can’t do a\n"
	.string "thing.\p"
	.string "It remains frozen after battle. Thaw it\n"
	.string "out with an Ice Heal.$"

VioletCity_TrainerSchool_Text_Notebook1:
	.string "It’s this kid’s notebook...\p"
	.string "“Catch Pokémon using Poké Balls. Up to\n"
	.string "six can be in your party.”\p"
	.string "Keep reading?$"

VioletCity_TrainerSchool_Text_Notebook2:
	.string "“Before throwing a Poké Ball, weaken\n"
	.string "the target first.”\p"
	.string "“A poisoned or burned Pokémon is\n"
	.string "easier to catch.”\p"
	.string "Keep reading?$"

VioletCity_TrainerSchool_Text_Notebook3:
	.string "“Some moves may cause confusion.\n"
	.string "Confusion may make a Pokémon attack\l"
	.string "itself.”\p"
	.string "“Leaving battle clears up any\n"
	.string "confusion.”\p"
	.string "Keep reading?$"

VioletCity_TrainerSchool_Text_Notebook4:
	.string "“People who catch and use Pokémon in\n"
	.string "battle are called Pokémon Trainers.”\p"
	.string "“They are expected to visit Pokémon\n"
	.string "Gyms and defeat other Trainers.”\p"
	.string "The next page is... Blank!$"

VioletCity_TrainerSchool_Text_NotebookBoy:
	.string "Boy: E-he-he... I haven’t written any\n"
	.string "more...$"

VioletCity_TrainerSchool_Text_TakingNotes:
	.string "I’m taking notes of the teacher’s\n"
	.string "lecture.\p"
	.string "I’d better copy the stuff on the\n"
	.string "blackboard, too.$"

VioletCity_TrainerSchool_Text_Berries:
	.string "...Some Berries can restore a Pokémon’s\n"
	.string "health.\p"
	.string "Many other items can be held by\n"
	.string "Pokémon...\p"
	.string "It sure is tough taking notes...$"

VioletCity_TrainerSchool_Text_HoldingSomething:
	.string "Huh? The Pokémon I just got is holding\n"
	.string "something!$"

VioletCity_TrainerSchool_Text_TradedBest:
	.string "I traded my best Pokémon to the guy\n"
	.string "beside me.$"

VioletCity_TrainerSchool_Text_Abilities:
	.string "Pokémon have what are called abilities!\p"
	.string "It seems that each kind of Pokémon has\n"
	.string "distinct abilities.\p"
	.string "They say these abilities come in handy\n"
	.string "in battle!$"
