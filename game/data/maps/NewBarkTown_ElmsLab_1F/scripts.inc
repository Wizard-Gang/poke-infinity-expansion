NewBarkTown_ElmsLab_1F_MapScripts::
	.byte 0

NewBarkTown_ElmsLab_1F_EventScript_Welcome::
	lockall
	getplayerxy VAR_0x8004, VAR_0x8005
	call_if_eq VAR_0x8004, 2, NewBarkTown_ElmsLab_1F_EventScript_WalkUpFrom2
	call_if_eq VAR_0x8004, 3, NewBarkTown_ElmsLab_1F_EventScript_WalkUpFrom3
	call_if_eq VAR_0x8004, 4, NewBarkTown_ElmsLab_1F_EventScript_WalkUpFrom4
	call_if_eq VAR_0x8004, 5, NewBarkTown_ElmsLab_1F_EventScript_WalkUpFrom5
	waitmovement 0
	checkplayergender
	call_if_eq VAR_RESULT, MALE, NewBarkTown_ElmsLab_1F_EventScript_WelcomeLyra
	call_if_eq VAR_RESULT, FEMALE, NewBarkTown_ElmsLab_1F_EventScript_WelcomeEthan
	closemessage
	applymovement LOCALID_ELM, NewBarkTown_ElmsLab_1F_Movement_LookRight
	waitmovement 0
	delay 30
	playse SE_PC_LOGIN
	applymovement LOCALID_ELM, NewBarkTown_ElmsLab_1F_Movement_ElmReadsMail
	waitmovement 0
	msgbox NewBarkTown_ElmsLab_1F_Text_GotMail, MSGBOX_DEFAULT
	msgbox NewBarkTown_ElmsLab_1F_Text_ReadsMail, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_ELM, NewBarkTown_ElmsLab_1F_Movement_ElmComesBack
	waitmovement 0
	msgbox NewBarkTown_ElmsLab_1F_Text_Errand, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_ELM, NewBarkTown_ElmsLab_1F_Movement_LookRight
	waitmovement 0
	setvar VAR_ELMS_LAB_STATE, 1
	releaseall
	end

NewBarkTown_ElmsLab_1F_EventScript_WalkUpFrom2:
	applymovement LOCALID_PLAYER, NewBarkTown_ElmsLab_1F_Movement_WalkUpFrom2
	return

NewBarkTown_ElmsLab_1F_EventScript_WalkUpFrom3:
	applymovement LOCALID_PLAYER, NewBarkTown_ElmsLab_1F_Movement_WalkUpFrom3
	return

NewBarkTown_ElmsLab_1F_EventScript_WalkUpFrom4:
	applymovement LOCALID_PLAYER, NewBarkTown_ElmsLab_1F_Movement_WalkUpFrom4
	return

NewBarkTown_ElmsLab_1F_EventScript_WalkUpFrom5:
	applymovement LOCALID_PLAYER, NewBarkTown_ElmsLab_1F_Movement_WalkUpFrom5
	return

NewBarkTown_ElmsLab_1F_EventScript_WelcomeLyra:
	msgbox NewBarkTown_ElmsLab_1F_Text_WelcomeLyra, MSGBOX_DEFAULT
	return

NewBarkTown_ElmsLab_1F_EventScript_WelcomeEthan:
	msgbox NewBarkTown_ElmsLab_1F_Text_WelcomeEthan, MSGBOX_DEFAULT
	return

NewBarkTown_ElmsLab_1F_EventScript_ChooseFirst::
	lockall
	applymovement LOCALID_ELM, NewBarkTown_ElmsLab_1F_Movement_ElmNotices
	waitmovement 0
	msgbox NewBarkTown_ElmsLab_1F_Text_WhereAreYouGoing, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_ELM, NewBarkTown_ElmsLab_1F_Movement_LookRight
	applymovement LOCALID_PLAYER, NewBarkTown_ElmsLab_1F_Movement_StepBack
	waitmovement 0
	releaseall
	end

NewBarkTown_ElmsLab_1F_EventScript_StarterMachine::
	lockall
	goto_if_eq VAR_ELMS_LAB_STATE, 0, NewBarkTown_ElmsLab_1F_EventScript_StarterMachineLocked
	goto_if_set FLAG_SYS_POKEMON_GET, NewBarkTown_ElmsLab_1F_EventScript_StarterMachineLocked
	message NewBarkTown_ElmsLab_1F_Text_WhichPokemon
	waitmessage
	dynmultichoice 1, 1, TRUE, 3, 0, DYN_MULTICHOICE_CB_NONE, NewBarkTown_ElmsLab_1F_Text_Chikorita, NewBarkTown_ElmsLab_1F_Text_Cyndaquil, NewBarkTown_ElmsLab_1F_Text_Totodile
	copyvar VAR_STARTER_MON, VAR_RESULT
	call_if_eq VAR_STARTER_MON, 0, NewBarkTown_ElmsLab_1F_EventScript_OfferChikorita
	call_if_eq VAR_STARTER_MON, 1, NewBarkTown_ElmsLab_1F_EventScript_OfferCyndaquil
	call_if_eq VAR_STARTER_MON, 2, NewBarkTown_ElmsLab_1F_EventScript_OfferTotodile
	hidemonpic
	goto_if_eq VAR_RESULT, NO, NewBarkTown_ElmsLab_1F_EventScript_StarterMachine
	closemessage
	givemon VAR_0x8009, 5
	setflag FLAG_SYS_POKEMON_GET
	bufferspeciesname STR_VAR_2, VAR_0x8009
	playfanfare MUS_OBTAIN_ITEM
	message NewBarkTown_ElmsLab_1F_Text_ReceivedStarter
	waitmessage
	waitfanfare
	msgbox NewBarkTown_ElmsLab_1F_Text_Nickname, MSGBOX_YESNO
	closemessage
	call_if_eq VAR_RESULT, YES, NewBarkTown_ElmsLab_1F_EventScript_Nickname
	applymovement LOCALID_PLAYER, NewBarkTown_ElmsLab_1F_Movement_BackToElm
	applymovement LOCALID_ELM, NewBarkTown_ElmsLab_1F_Movement_LookDown
	waitmovement 0
	msgbox NewBarkTown_ElmsLab_1F_Text_HowDoYouLikeIt, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_ELM, NewBarkTown_ElmsLab_1F_Movement_LookUp
	waitmovement 0
	msgbox NewBarkTown_ElmsLab_1F_Text_HealHere, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_ELM, NewBarkTown_ElmsLab_1F_Movement_ElmTurnsBack
	waitmovement 0
	msgbox NewBarkTown_ElmsLab_1F_Text_MrPokemon, MSGBOX_DEFAULT
	closemessage
	setvar VAR_ELMS_LAB_STATE, 2
	setvar VAR_NEW_BARK_TOWN_STATE, 3
	releaseall
	end

NewBarkTown_ElmsLab_1F_EventScript_StarterMachineLocked:
	msgbox NewBarkTown_ElmsLab_1F_Text_TwoLeft, MSGBOX_DEFAULT
	releaseall
	end

NewBarkTown_ElmsLab_1F_EventScript_OfferChikorita:
	setvar VAR_0x8009, SPECIES_CHIKORITA
	showmonpic SPECIES_CHIKORITA, 10, 3
	msgbox NewBarkTown_ElmsLab_1F_Text_TakeChikorita, MSGBOX_YESNO
	return

NewBarkTown_ElmsLab_1F_EventScript_OfferCyndaquil:
	setvar VAR_0x8009, SPECIES_CYNDAQUIL
	showmonpic SPECIES_CYNDAQUIL, 10, 3
	msgbox NewBarkTown_ElmsLab_1F_Text_TakeCyndaquil, MSGBOX_YESNO
	return

NewBarkTown_ElmsLab_1F_EventScript_OfferTotodile:
	setvar VAR_0x8009, SPECIES_TOTODILE
	showmonpic SPECIES_TOTODILE, 10, 3
	msgbox NewBarkTown_ElmsLab_1F_Text_TakeTotodile, MSGBOX_YESNO
	return

NewBarkTown_ElmsLab_1F_EventScript_Nickname:
	setvar VAR_0x8004, 0
	call Common_EventScript_NameReceivedPartyMon
	return

NewBarkTown_ElmsLab_1F_EventScript_Potions::
	lockall
	applymovement LOCALID_ELMS_ASSISTANT, NewBarkTown_ElmsLab_1F_Movement_Notices
	waitmovement 0
	getplayerxy VAR_0x8004, VAR_0x8005
	setvar VAR_0x8006, 8
	subvar VAR_0x8006, VAR_0x8004
	copyvar VAR_0x8007, VAR_0x8006
NewBarkTown_ElmsLab_1F_EventScript_AssistantComes:
	applymovement LOCALID_ELMS_ASSISTANT, NewBarkTown_ElmsLab_1F_Movement_RunLeft
	waitmovement 0
	subvar VAR_0x8006, 1
	goto_if_ne VAR_0x8006, 0, NewBarkTown_ElmsLab_1F_EventScript_AssistantComes
	applymovement LOCALID_ELMS_ASSISTANT, NewBarkTown_ElmsLab_1F_Movement_LookUp
	applymovement LOCALID_PLAYER, NewBarkTown_ElmsLab_1F_Movement_LookDown
	waitmovement 0
	msgbox NewBarkTown_ElmsLab_1F_Text_TakeThese, MSGBOX_DEFAULT
	giveitem ITEM_POTION, 5
	msgbox NewBarkTown_ElmsLab_1F_Text_PotionAdvice, MSGBOX_DEFAULT
	closemessage
NewBarkTown_ElmsLab_1F_EventScript_AssistantLeaves:
	applymovement LOCALID_ELMS_ASSISTANT, NewBarkTown_ElmsLab_1F_Movement_RunRight
	waitmovement 0
	subvar VAR_0x8007, 1
	goto_if_ne VAR_0x8007, 0, NewBarkTown_ElmsLab_1F_EventScript_AssistantLeaves
	applymovement LOCALID_ELMS_ASSISTANT, NewBarkTown_ElmsLab_1F_Movement_LookLeft
	waitmovement 0
	setvar VAR_ELMS_LAB_STATE, 3
	releaseall
	end

NewBarkTown_ElmsLab_1F_EventScript_Elm::
	lock
	faceplayer
	goto_if_ge VAR_ELMS_LAB_STATE, 2, NewBarkTown_ElmsLab_1F_EventScript_ElmMrPokemon
	msgbox NewBarkTown_ElmsLab_1F_Text_WhereAreYouGoing, MSGBOX_DEFAULT
	release
	end

NewBarkTown_ElmsLab_1F_EventScript_ElmMrPokemon:
	msgbox NewBarkTown_ElmsLab_1F_Text_MrPokemon, MSGBOX_DEFAULT
	release
	end

NewBarkTown_ElmsLab_1F_EventScript_Assistant::
	lock
	faceplayer
	goto_if_ge VAR_ELMS_LAB_STATE, 3, NewBarkTown_ElmsLab_1F_EventScript_AssistantAdvice
	msgbox NewBarkTown_ElmsLab_1F_Text_NotTheProfessor, MSGBOX_DEFAULT
	release
	end

NewBarkTown_ElmsLab_1F_EventScript_AssistantAdvice:
	msgbox NewBarkTown_ElmsLab_1F_Text_PotionAdvice, MSGBOX_DEFAULT
	release
	end

NewBarkTown_ElmsLab_1F_EventScript_HealingMachine::
	lockall
	goto_if_unset FLAG_SYS_POKEMON_GET, NewBarkTown_ElmsLab_1F_EventScript_HealingMachineIdle
	msgbox NewBarkTown_ElmsLab_1F_Text_HealPokemon, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, NewBarkTown_ElmsLab_1F_EventScript_HealingMachineEnd
	closemessage
	call Common_EventScript_OutOfCenterPartyHeal
NewBarkTown_ElmsLab_1F_EventScript_HealingMachineEnd:
	releaseall
	end

NewBarkTown_ElmsLab_1F_EventScript_HealingMachineIdle:
	msgbox NewBarkTown_ElmsLab_1F_Text_Machine, MSGBOX_DEFAULT
	releaseall
	end

NewBarkTown_ElmsLab_1F_EventScript_Books1::
	msgbox NewBarkTown_ElmsLab_1F_Text_Books1, MSGBOX_SIGN
	end

NewBarkTown_ElmsLab_1F_EventScript_Books2::
	msgbox NewBarkTown_ElmsLab_1F_Text_Books2, MSGBOX_SIGN
	end

NewBarkTown_ElmsLab_1F_EventScript_Books3::
	msgbox NewBarkTown_ElmsLab_1F_Text_Books3, MSGBOX_SIGN
	end

NewBarkTown_ElmsLab_1F_EventScript_Books4::
	msgbox NewBarkTown_ElmsLab_1F_Text_Books4, MSGBOX_SIGN
	end

NewBarkTown_ElmsLab_1F_EventScript_Desk::
	msgbox NewBarkTown_ElmsLab_1F_Text_Desk, MSGBOX_SIGN
	end

NewBarkTown_ElmsLab_1F_Movement_WalkUpFrom2:
	walk_up
	walk_up
	walk_right
	walk_up
	step_end

NewBarkTown_ElmsLab_1F_Movement_WalkUpFrom3:
	walk_up
	walk_up
	walk_up
	step_end

NewBarkTown_ElmsLab_1F_Movement_WalkUpFrom4:
	walk_up
	walk_up
	walk_left
	walk_up
	step_end

NewBarkTown_ElmsLab_1F_Movement_WalkUpFrom5:
	walk_up
	walk_up
	walk_left
	walk_left
	walk_up
	step_end

NewBarkTown_ElmsLab_1F_Movement_LookRight:
	face_right
	step_end

NewBarkTown_ElmsLab_1F_Movement_LookLeft:
	walk_in_place_left
	step_end

NewBarkTown_ElmsLab_1F_Movement_LookUp:
	walk_in_place_up
	step_end

NewBarkTown_ElmsLab_1F_Movement_LookDown:
	walk_in_place_down
	step_end

NewBarkTown_ElmsLab_1F_Movement_ElmReadsMail:
	emote_exclamation_mark
	walk_up
	delay_16
	delay_16
	step_end

NewBarkTown_ElmsLab_1F_Movement_ElmComesBack:
	walk_down
	step_end

NewBarkTown_ElmsLab_1F_Movement_ElmNotices:
	face_down
	emote_exclamation_mark
	walk_in_place_down
	step_end

NewBarkTown_ElmsLab_1F_Movement_StepBack:
	walk_up
	step_end

NewBarkTown_ElmsLab_1F_Movement_BackToElm:
	walk_down
	walk_down
	walk_left
	walk_left
	walk_left
	walk_left
	walk_in_place_up
	step_end

NewBarkTown_ElmsLab_1F_Movement_ElmTurnsBack:
	delay_16
	delay_16
	walk_in_place_down
	step_end

NewBarkTown_ElmsLab_1F_Movement_Notices:
	emote_exclamation_mark
	step_end

NewBarkTown_ElmsLab_1F_Movement_RunLeft:
	walk_fast_left
	step_end

NewBarkTown_ElmsLab_1F_Movement_RunRight:
	walk_fast_right
	step_end

NewBarkTown_ElmsLab_1F_Text_WelcomeLyra:
	.string "Professor Elm: Hi, {PLAYER}! I’ve been\n"
	.string "waiting for you!\p"
	.string "Do you know anything about my\n"
	.string "research?\p"
	.string "As you know, Pokémon are carried in\n"
	.string "Poké Balls these days.\p"
	.string "But before the Poké Ball was invented,\n"
	.string "people used to walk with Pokémon. Just\l"
	.string "like your friend Lyra does!\p"
	.string "Poké Balls are great because you can\n"
	.string "carry many Pokémon.\p"
	.string "But walking with Pokémon must have\n"
	.string "some advantages.\p"
	.string "It could have something to do with how\n"
	.string "Pokémon grow or evolve...\p"
	.string "So I’m going to give you a Pokémon!\p"
	.string "Can you walk beside this Pokémon,\n"
	.string "outside of its Poké Ball, to see if this\l"
	.string "brings any special feelings or bonds\l"
	.string "between Pokémon and people?\p"
	.string "The device over there has some Pokémon\n"
	.string "you could choose from...$"

NewBarkTown_ElmsLab_1F_Text_WelcomeEthan:
	.string "Professor Elm: Hi, {PLAYER}! I’ve been\n"
	.string "waiting for you!\p"
	.string "Do you know anything about my\n"
	.string "research?\p"
	.string "As you know, Pokémon are carried in\n"
	.string "Poké Balls these days.\p"
	.string "But before the Poké Ball was invented,\n"
	.string "people used to walk with Pokémon. Just\l"
	.string "like your friend Ethan does!\p"
	.string "Poké Balls are great because you can\n"
	.string "carry many Pokémon.\p"
	.string "But walking with Pokémon must have\n"
	.string "some advantages.\p"
	.string "It could have something to do with how\n"
	.string "Pokémon grow or evolve...\p"
	.string "So I’m going to give you a Pokémon!\p"
	.string "Can you walk beside this Pokémon,\n"
	.string "outside of its Poké Ball, to see if this\l"
	.string "brings any special feelings or bonds\l"
	.string "between Pokémon and people?\p"
	.string "The device over there has some Pokémon\n"
	.string "you could choose from...$"

NewBarkTown_ElmsLab_1F_Text_GotMail:
	.string "Professor Elm: Oh, hey! I got an email!$"

NewBarkTown_ElmsLab_1F_Text_ReadsMail:
	.string "Professor Elm: ... Hm... Uh-huh... OK...$"

NewBarkTown_ElmsLab_1F_Text_Errand:
	.string "Professor Elm: Hey, listen. I have this\n"
	.string "acquaintance that people call Mr.\l"
	.string "Pokémon.\p"
	.string "He keeps finding weird things and\n"
	.string "raving about his discoveries.\p"
	.string "Anyway, I just got an email from him\n"
	.string "saying that this time it’s real.\p"
	.string "It’s probably another Pokémon Egg, but\n"
	.string "we’re still so busy with our Pokémon\l"
	.string "research...\p"
	.string "Wait! I know!\p"
	.string "You can go in our place, right? Can we\n"
	.string "count on you?\p"
	.string "You can choose one of the Pokémon over\n"
	.string "there.$"

NewBarkTown_ElmsLab_1F_Text_WhereAreYouGoing:
	.string "Professor Elm: Where are you going? The\n"
	.string "Poké Balls are in that device.$"

NewBarkTown_ElmsLab_1F_Text_WhichPokemon:
	.string "Which Pokémon will you choose?$"

NewBarkTown_ElmsLab_1F_Text_Chikorita:
	.string "Chikorita$"

NewBarkTown_ElmsLab_1F_Text_Cyndaquil:
	.string "Cyndaquil$"

NewBarkTown_ElmsLab_1F_Text_Totodile:
	.string "Totodile$"

NewBarkTown_ElmsLab_1F_Text_TakeChikorita:
	.string "Professor Elm: You’ll take Chikorita,\n"
	.string "the Grass-type Pokémon?$"

NewBarkTown_ElmsLab_1F_Text_TakeCyndaquil:
	.string "Professor Elm: You’ll take Cyndaquil,\n"
	.string "the Fire-type Pokémon?$"

NewBarkTown_ElmsLab_1F_Text_TakeTotodile:
	.string "Professor Elm: You’ll take Totodile,\n"
	.string "the Water-type Pokémon?$"

NewBarkTown_ElmsLab_1F_Text_ReceivedStarter:
	.string "{PLAYER} received {STR_VAR_2} from\n"
	.string "Professor Elm!$"

NewBarkTown_ElmsLab_1F_Text_Nickname:
	.string "Give a nickname to the {STR_VAR_2} you\n"
	.string "received?$"

NewBarkTown_ElmsLab_1F_Text_HowDoYouLikeIt:
	.string "Professor Elm: How do you like walking\n"
	.string "with your Pokémon? It’s not bad, is it?\p"
	.string "You can take it all the way to Mr.\n"
	.string "Pokémon’s house.\p"
	.string "If your Pokémon gets hurt...$"

NewBarkTown_ElmsLab_1F_Text_HealHere:
	.string "You should heal it with this machine.\p"
	.string "It’s so easy to use. Just check the PC\n"
	.string "on my desk!$"

NewBarkTown_ElmsLab_1F_Text_MrPokemon:
	.string "Professor Elm: Mr. Pokémon goes\n"
	.string "everywhere and finds rarities. His\l"
	.string "house is past Cherrygrove City.\p"
	.string "Go north a little past Cherrygrove. I’m\n"
	.string "counting on you, {PLAYER}!$"

NewBarkTown_ElmsLab_1F_Text_TwoLeft:
	.string "There are two valuable Pokémon left!\n"
	.string "...But they belong to Professor Elm.$"

NewBarkTown_ElmsLab_1F_Text_TakeThese:
	.string "{PLAYER}, I want you to have these to\n"
	.string "help you with your task.$"

NewBarkTown_ElmsLab_1F_Text_PotionAdvice:
	.string "Pokémon are weak in the beginning.\p"
	.string "Don’t hesitate to use a Potion if you\n"
	.string "think yours is in danger.$"

NewBarkTown_ElmsLab_1F_Text_NotTheProfessor:
	.string "Huh? Me? I’m not the professor.\p"
	.string "He’s at the back of the room.$"

NewBarkTown_ElmsLab_1F_Text_HealPokemon:
	.string "Would you like to heal your Pokémon?$"

NewBarkTown_ElmsLab_1F_Text_Machine:
	.string "This PC is connected to the healing\n"
	.string "machine!$"

NewBarkTown_ElmsLab_1F_Text_Books1:
	.string "{PLAYER} opened a book.\p"
	.string "Travel Tip 1: Touch the A Button icon on\n"
	.string "the Touch Screen.\p"
	.string "You can check things, talk to people,\n"
	.string "and so on.$"

NewBarkTown_ElmsLab_1F_Text_Books2:
	.string "{PLAYER} opened a book.\p"
	.string "Travel Tip 2: The Trainer Card is the\n"
	.string "identification card for you as a\l"
	.string "Trainer to travel with your Pokémon.\p"
	.string "Record your adventure with SAVE!$"

NewBarkTown_ElmsLab_1F_Text_Books3:
	.string "{PLAYER} opened a book.\p"
	.string "Travel Tip 3: Items in your Bag are\n"
	.string "sorted by their categories.$"

NewBarkTown_ElmsLab_1F_Text_Books4:
	.string "{PLAYER} opened a book.\p"
	.string "Travel Tip 4: The Pokégear is a useful\n"
	.string "tool.\p"
	.string "You can make a phone call, listen to the\n"
	.string "radio, check the map, and so on.$"

NewBarkTown_ElmsLab_1F_Text_Desk:
	.string "You found a memo... If a Pokémon is\n"
	.string "trying to evolve, you can stop it.\p"
	.string "Press the B Button during evolution.$"
