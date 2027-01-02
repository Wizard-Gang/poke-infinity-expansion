SandgemTown_Lab_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, SandgemTown_Lab_OnTransition
	map_script MAP_SCRIPT_ON_FRAME_TABLE, SandgemTown_Lab_OnFrame
	map_script MAP_SCRIPT_ON_WARP_INTO_MAP_TABLE, SandgemTown_Lab_OnWarp
	.byte 0

SandgemTown_Lab_OnTransition:
	checkplayergender
	call_if_eq VAR_RESULT, MALE, SandgemTown_Lab_EventScript_AssistantIsDawn
	call_if_eq VAR_RESULT, FEMALE, SandgemTown_Lab_EventScript_AssistantIsLucas
	end

SandgemTown_Lab_EventScript_AssistantIsDawn:
	setvar VAR_OBJ_GFX_ID_0, OBJ_EVENT_GFX_RIVAL_MAY_NORMAL
	return

SandgemTown_Lab_EventScript_AssistantIsLucas:
	setvar VAR_OBJ_GFX_ID_0, OBJ_EVENT_GFX_RIVAL_BRENDAN_NORMAL
	return

SandgemTown_Lab_OnFrame:
	map_script_2 VAR_SANDGEM_LAB_STATE, 0, SandgemTown_Lab_EventScript_GetPokedex
	.2byte 0

SandgemTown_Lab_OnWarp:
	map_script_2 VAR_SANDGEM_LAB_STATE, 0, SandgemTown_Lab_EventScript_PlayerLooksUp
	.2byte 0

SandgemTown_Lab_EventScript_PlayerLooksUp::
	turnobject LOCALID_PLAYER, DIR_NORTH
	end

SandgemTown_Lab_EventScript_ProfRowan::
	lockall
	faceplayer
	msgbox SandgemTown_Lab_Text_GrandAdventureAwaitsYou, MSGBOX_DEFAULT
	releaseall
	end

SandgemTown_Lab_EventScript_ScientistM::
	lockall
	faceplayer
	call Sinnoh_EventScript_BufferAssistantName
	msgbox SandgemTown_Lab_Text_ImAssistantsFather, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

SandgemTown_Lab_EventScript_ScientistF::
	lockall
	faceplayer
	msgbox SandgemTown_Lab_Text_HonorToBeAnAssistant, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

SandgemTown_Lab_EventScript_BookshelfAdventureRuleNo1::
	msgbox SandgemTown_Lab_Text_AdventureRuleNo1, MSGBOX_SIGN
	end

SandgemTown_Lab_EventScript_BookshelfAdventureRuleNo2::
	msgbox SandgemTown_Lab_Text_AdventureRuleNo2, MSGBOX_SIGN
	end

SandgemTown_Lab_EventScript_BookshelfBooks::
	msgbox SandgemTown_Lab_Text_CrammedFullOfBooks, MSGBOX_SIGN
	end

SandgemTown_Lab_EventScript_BookshelfReferenceMaterial::
	msgbox SandgemTown_Lab_Text_ReferenceMaterial, MSGBOX_SIGN
	end

SandgemTown_Lab_EventScript_PC::
	msgbox SandgemTown_Lab_Text_PlayerCheckedThePC, MSGBOX_SIGN
	end

SandgemTown_Lab_EventScript_Refrigerator::
	msgbox SandgemTown_Lab_Text_FilledWithTastySweets, MSGBOX_SIGN
	end

SandgemTown_Lab_EventScript_GetPokedex::
	lockall
	applymovement LOCALID_SANDGEM_TOWN_LAB_ASSISTANT, SandgemTown_Lab_Movement_AssistantWalkToProfRowan
	applymovement LOCALID_PLAYER, SandgemTown_Lab_Movement_PlayerWalkToProfRowan
	waitmovement LOCALID_SANDGEM_TOWN_LAB_ASSISTANT
	waitmovement LOCALID_PLAYER
	msgbox SandgemTown_Lab_Text_LookAtYourPokemon, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PLAYER, SandgemTown_Lab_Movement_PlayerGive
	waitmovement LOCALID_PLAYER
	setvar VAR_0x8004, 0
	specialvar VAR_RESULT, ScriptGetPartyMonSpecies
	goto_if_eq VAR_RESULT, SPECIES_TURTWIG, SandgemTown_Lab_EventScript_PokemonSeemsRatherHappy
	goto_if_eq VAR_RESULT, SPECIES_CHIMCHAR, SandgemTown_Lab_EventScript_PokemonSeemsRatherHappy
	goto_if_eq VAR_RESULT, SPECIES_PIPLUP, SandgemTown_Lab_EventScript_PokemonSeemsRatherHappy
	goto SandgemTown_Lab_EventScript_PokemonEvolvedAlready

SandgemTown_Lab_EventScript_PokemonSeemsRatherHappy:
	msgbox SandgemTown_Lab_Text_PokemonSeemsRatherHappy, MSGBOX_DEFAULT
	goto SandgemTown_Lab_EventScript_GiveItANickname

SandgemTown_Lab_EventScript_GiveItANickname:
	closemessage
	applymovement LOCALID_PLAYER, SandgemTown_Lab_Movement_PlayerReceive
	waitmovement LOCALID_PLAYER
	bufferleadmonspeciesname STR_VAR_1
	msgbox SandgemTown_Lab_Text_EntrustingWasNoMistake, MSGBOX_DEFAULT
	msgbox SandgemTown_Lab_Text_GiveItANickname, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, SandgemTown_Lab_EventScript_CherishThatStarter
	goto SandgemTown_Lab_EventScript_NicknameStarter

SandgemTown_Lab_EventScript_CherishThatStarter:
	bufferleadmonspeciesname STR_VAR_1
	msgbox SandgemTown_Lab_Text_CherishThatStarter, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_SANDGEM_TOWN_LAB_ASSISTANT, SandgemTown_Lab_Movement_AssistantWalkOnSpotWest
	waitmovement LOCALID_SANDGEM_TOWN_LAB_ASSISTANT
	applymovement LOCALID_PLAYER, SandgemTown_Lab_Movement_PlayerFaceAssistant
	waitmovement LOCALID_PLAYER
	delay 30
	checkplayergender
	goto_if_eq VAR_RESULT, MALE, SandgemTown_Lab_EventScript_DawnImGladYourKind
	goto SandgemTown_Lab_EventScript_LucasImGladYourKind

SandgemTown_Lab_EventScript_DawnImGladYourKind:
	msgbox SandgemTown_Lab_Text_DawnImGladYourKind, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_SANDGEM_TOWN_LAB_ASSISTANT, SandgemTown_Lab_Movement_AssistantWalkOnSpotWest2
	waitmovement LOCALID_SANDGEM_TOWN_LAB_ASSISTANT
	goto SandgemTown_Lab_EventScript_RecordDataOnAllPokemon

SandgemTown_Lab_EventScript_RecordDataOnAllPokemon:
	fadeoutbgm 4
	applymovement LOCALID_SANDGEM_TOWN_LAB_PROF_ROWAN, SandgemTown_Lab_Movement_ProfRowanWalkOnSpotSouth
	applymovement LOCALID_PLAYER, SandgemTown_Lab_Movement_PlayerFaceProfRowan
	waitmovement LOCALID_SANDGEM_TOWN_LAB_PROF_ROWAN
	waitmovement LOCALID_PLAYER
	delay 70
	playbgm MUS_RG_OAK, FALSE
	msgbox SandgemTown_Lab_Text_SomethingIWantYouToDo, MSGBOX_DEFAULT
	msgbox SandgemTown_Lab_Text_RecordDataOnAllPokemon, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, SandgemTown_Lab_EventScript_LetMeAskYouAgain
	goto SandgemTown_Lab_EventScript_ObtainPokedex

SandgemTown_Lab_EventScript_LetMeAskYouAgain:
	msgbox SandgemTown_Lab_Text_LetMeAskYouAgain, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, SandgemTown_Lab_EventScript_LetMeAskYouAgain
	goto SandgemTown_Lab_EventScript_ObtainPokedex

SandgemTown_Lab_EventScript_ObtainPokedex:
	msgbox SandgemTown_Lab_Text_GoodAnswer, MSGBOX_DEFAULT
	special EnableNationalPokedex
	setflag FLAG_SYS_POKEDEX_GET
	playfanfare MUS_OBTAIN_ITEM
	message SandgemTown_Lab_Text_PlayerObtainedThePokedex
	waitmessage
	waitfanfare
	msgbox SandgemTown_Lab_Text_MeetEveryKindOfPokemon, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_SANDGEM_TOWN_LAB_ASSISTANT, SandgemTown_Lab_Movement_AssistantWalkOnSpotWest3
	waitmovement LOCALID_SANDGEM_TOWN_LAB_ASSISTANT
	delay 30
	checkplayergender
	goto_if_eq VAR_RESULT, MALE, SandgemTown_Lab_EventScript_DawnIveGotOneToo
	goto SandgemTown_Lab_EventScript_LucasIveGotTheSamePokedex

SandgemTown_Lab_EventScript_DawnIveGotOneToo:
	msgbox SandgemTown_Lab_Text_DawnIveGotOneToo, MSGBOX_DEFAULT
	goto SandgemTown_Lab_EventScript_GrandAdventureBeginsNow

SandgemTown_Lab_EventScript_GrandAdventureBeginsNow:
	msgbox SandgemTown_Lab_Text_GrandAdventureBeginsNow, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_SANDGEM_TOWN_LAB_ASSISTANT, SandgemTown_Lab_Movement_AssistantWalkOnSpotWest3
	waitmovement LOCALID_SANDGEM_TOWN_LAB_ASSISTANT
	applymovement LOCALID_PLAYER, SandgemTown_Lab_Movement_PlayerFaceAssistant
	waitmovement LOCALID_PLAYER
	checkplayergender
	goto_if_eq VAR_RESULT, MALE, SandgemTown_Lab_EventScript_DawnHappyToTeachYou
	goto SandgemTown_Lab_EventScript_LucasIllTeachYouStuff

SandgemTown_Lab_EventScript_DawnHappyToTeachYou:
	call Sinnoh_EventScript_BufferAssistantsStarter
	msgbox SandgemTown_Lab_Text_DawnHappyToTeachYou, MSGBOX_DEFAULT
	goto SandgemTown_Lab_EventScript_AssistantLeave

SandgemTown_Lab_EventScript_AssistantLeave:
	closemessage
	applymovement LOCALID_PLAYER, SandgemTown_Lab_Movement_PlayerWatchAssistantLeave
	applymovement LOCALID_SANDGEM_TOWN_LAB_ASSISTANT, SandgemTown_Lab_Movement_AssistantLeave
	waitmovement LOCALID_PLAYER
	waitmovement LOCALID_SANDGEM_TOWN_LAB_ASSISTANT
	removeobject LOCALID_SANDGEM_TOWN_LAB_ASSISTANT
	clearflag FLAG_HIDE_SANDGEM_TOWN_ASSISTANT
	setvar VAR_SANDGEM_LAB_STATE, 1
	releaseall
	end

SandgemTown_Lab_EventScript_LucasIllTeachYouStuff:
	msgbox SandgemTown_Lab_Text_LucasIllTeachYouStuff, MSGBOX_DEFAULT
	goto SandgemTown_Lab_EventScript_AssistantLeave

SandgemTown_Lab_EventScript_LucasIveGotTheSamePokedex:
	msgbox SandgemTown_Lab_Text_LucasIveGotTheSamePokedex, MSGBOX_DEFAULT
	goto SandgemTown_Lab_EventScript_GrandAdventureBeginsNow

SandgemTown_Lab_EventScript_LucasImGladYourKind:
	msgbox SandgemTown_Lab_Text_LucasImGladYourKind, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_SANDGEM_TOWN_LAB_ASSISTANT, SandgemTown_Lab_Movement_AssistantWalkOnSpotWest2
	waitmovement LOCALID_SANDGEM_TOWN_LAB_ASSISTANT
	goto SandgemTown_Lab_EventScript_RecordDataOnAllPokemon

SandgemTown_Lab_EventScript_NicknameStarter:
	closemessage
	setvar VAR_0x8004, 0
	call Common_EventScript_NameReceivedPartyMon
	msgbox SandgemTown_Lab_Text_YoureHappyWithNickname, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, SandgemTown_Lab_EventScript_NicknameStarter
	goto SandgemTown_Lab_EventScript_CherishThatStarter

SandgemTown_Lab_EventScript_PokemonEvolvedAlready:
	msgbox SandgemTown_Lab_Text_PokemonEvolvedAlready, MSGBOX_DEFAULT
	goto SandgemTown_Lab_EventScript_GiveItANickname

SandgemTown_Lab_Movement_AssistantWalkToProfRowan:
	delay_16
	delay_16
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_right
	walk_in_place_left
	step_end

SandgemTown_Lab_Movement_PlayerWalkToProfRowan:
	delay_16
	delay_16
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	step_end

SandgemTown_Lab_Movement_PlayerGive:
	delay_16
	step_end

SandgemTown_Lab_Movement_PlayerReceive:
	delay_16
	step_end

SandgemTown_Lab_Movement_AssistantWalkOnSpotWest:
	walk_in_place_left
	step_end

SandgemTown_Lab_Movement_PlayerFaceAssistant:
	walk_in_place_right
	step_end

SandgemTown_Lab_Movement_AssistantWalkOnSpotWest2:
	walk_in_place_left
	step_end

SandgemTown_Lab_Movement_ProfRowanWalkOnSpotSouth:
	walk_in_place_down
	step_end

SandgemTown_Lab_Movement_PlayerFaceProfRowan:
	walk_in_place_up
	step_end

SandgemTown_Lab_Movement_AssistantWalkOnSpotWest3:
	walk_in_place_left
	step_end

SandgemTown_Lab_Movement_PlayerWatchAssistantLeave:
	delay_16
	walk_in_place_down
	step_end

SandgemTown_Lab_Movement_AssistantLeave:
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	step_end

SandgemTown_Lab_Text_GrandAdventureAwaitsYou:
	.string "Rowan: Go on!\p"
	.string "{PLAYER}, your grand adventure\n"
	.string "awaits you!$"

SandgemTown_Lab_Text_ImAssistantsFather:
	.string "I’m {STR_VAR_1}’s father.\p"
	.string "I’ll be happy to assist you on your\n"
	.string "quest for the professor.\p"
	.string "Hahaha. Eh...\n"
	.string "I’m sure we can count on you!$"

SandgemTown_Lab_Text_HonorToBeAnAssistant:
	.string "Professor Rowan invented a new\n"
	.string "Pokédex while working alongside a\l"
	.string "professor from the Kanto region.\p"
	.string "Oh, my name is Roseanne.\p"
	.string "It’s an honor to be an assistant to\n"
	.string "our professor!$"

SandgemTown_Lab_Text_AdventureRuleNo1:
	.string "Adventure Rule No. 1\n"
	.string "The START Button opens the menu.$"

SandgemTown_Lab_Text_AdventureRuleNo2:
	.string "Adventure Rule No. 2\n"
	.string "Record your progress with SAVE.$"

SandgemTown_Lab_Text_CrammedFullOfBooks:
	.string "It’s crammed full of books with all\n"
	.string "sorts of Pokémon information.$"

SandgemTown_Lab_Text_ReferenceMaterial:
	.string "There’s a lot of reference material\n"
	.string "and research reports on Pokémon.$"

SandgemTown_Lab_Text_PlayerCheckedThePC:
	.string "{PLAYER} checked the PC.\p"
	.string "The screen is filled with special terms\n"
	.string "and academic writing that is impossible\l"
	.string "to figure out.$"

SandgemTown_Lab_Text_FilledWithTastySweets:
	.string "The refrigerator is filled with\n"
	.string "tasty sweets! Mmm...$"

SandgemTown_Lab_Text_LookAtYourPokemon:
	.string "Professor: Well, well, look who’s here.\p"
	.string "{PLAYER}, was it?\n"
	.string "Let’s have a look at your Pokémon.$"

SandgemTown_Lab_Text_PokemonSeemsRatherHappy:
	.string "...\p"
	.string "Hmm...\n"
	.string "I see...\p"
	.string "This Pokémon seems to be rather\n"
	.string "happy.$"

SandgemTown_Lab_Text_EntrustingWasNoMistake:
	.string "Hm!\p"
	.string "Entrusting you with that {STR_VAR_1}\n"
	.string "was no mistake, it seems!$"

SandgemTown_Lab_Text_GiveItANickname:
	.string "Professor: Well, would you like to give\n"
	.string "it a nickname?$"

SandgemTown_Lab_Text_CherishThatStarter:
	.string "Professor: When I first saw you two\n"
	.string "about to step into the tall grass\l"
	.string "without Pokémon, I was shocked.\p"
	.string "I was astounded by these foolhardy\n"
	.string "children.\p"
	.string "But now, you’ve astounded me in an\n"
	.string "entirely different way.\p"
	.string "Already, there is a bond growing\n"
	.string "between you and that Pokémon.\p"
	.string "I feel privileged to have met you.\p"
	.string "I’m sure {STR_VAR_1} feels the same\n"
	.string "way about you.\p"
	.string "That’s why I’ll ask you to cherish that\n"
	.string "{STR_VAR_1} of yours.$"

SandgemTown_Lab_Text_DawnImGladYourKind:
	.string "Dawn: I’m so glad that you’re kind\n"
	.string "toward Pokémon!\p"
	.string "If you weren’t, I’d have to...\n"
	.string "Oh, I just can’t say it...$"

SandgemTown_Lab_Text_SomethingIWantYouToDo:
	.string "Professor: Er-hem!\n"
	.string "Let’s move on to the main topic.\p"
	.string "There is something I want you to do\n"
	.string "for me.$"

SandgemTown_Lab_Text_RecordDataOnAllPokemon:
	.string "Allow me to properly introduce myself\n"
	.string "first.\p"
	.string "My name, as you know, is Rowan.\n"
	.string "I study Pokémon.\p"
	.string "First of all, I want to know exactly\n"
	.string "what kinds of Pokémon live in the\l"
	.string "Sinnoh region.\p"
	.string "To do so, it is necessary to collect\n"
	.string "data using the Pokédex.\p"
	.string "This is what I wish to ask of you.\p"
	.string "I want to entrust you with this\n"
	.string "Pokédex.\p"
	.string "Will you use it to record data on all\n"
	.string "the Pokémon in Sinnoh for me?$"

SandgemTown_Lab_Text_LetMeAskYouAgain:
	.string "Rowan: ...\p"
	.string "...\p"
	.string "...\p"
	.string "...\p"
	.string "I can stand here without speaking for\n"
	.string "hours. I’m a very patient man.\p"
	.string "Let me ask you again, {PLAYER}.\p"
	.string "I want to entrust you with this\n"
	.string "Pokédex.\p"
	.string "Will you use it to record data on all\n"
	.string "the Pokémon in Sinnoh for me?$"

SandgemTown_Lab_Text_GoodAnswer:
	.string "Rowan: Hm!\p"
	.string "Good answer!$"

SandgemTown_Lab_Text_PlayerObtainedThePokedex:
	.string "{PLAYER} obtained\n"
	.string "the Pokédex!$"

SandgemTown_Lab_Text_MeetEveryKindOfPokemon:
	.string "Rowan: That Pokédex is a very\n"
	.string "high-tech device.\p"
	.string "It will automatically record data on\n"
	.string "every kind of Pokémon you encounter.\p"
	.string "{PLAYER}, I ask that you go everywhere\n"
	.string "and meet every kind of Pokémon in this\l"
	.string "region!$"

SandgemTown_Lab_Text_DawnIveGotOneToo:
	.string "Dawn: I’ve got one, too!$"

SandgemTown_Lab_Text_GrandAdventureBeginsNow:
	.string "Rowan: When you walked up Route 201\n"
	.string "with your Pokémon, what did you feel?\p"
	.string "I’ve lived for 60 long years.\n"
	.string "Even now, I get a thrill when\p"
	.string "I’m with a Pokémon.\p"
	.string "Now, you should know that there are\n"
	.string "countless Pokémon in this world.\p"
	.string "That means there are just as many\n"
	.string "thrills waiting for you out there!\p"
	.string "Now go!\p"
	.string "{PLAYER}, your grand adventure\n"
	.string "begins right now!$"

SandgemTown_Lab_Text_DawnHappyToTeachYou:
	.string "Dawn: The Pokémon that I met for\n"
	.string "the first time was a {STR_VAR_2}!\p"
	.string "If you would have chosen a {STR_VAR_2}\n"
	.string "on Route 201, we’d have the same\l"
	.string "Pokémon now!\p"
	.string "Not that it matters, but...\p"
	.string "Anyway, I’m Dawn.\p"
	.string "I also help the professor add pages\n"
	.string "to the Pokédex.\p"
	.string "So, in a sense, I’m just like you.\p"
	.string "I just got a little head start on you,\n"
	.string "that’s all.\p"
	.string "I’ll be happy to teach you things.\n"
	.string "Glad to meet you, {PLAYER}!$"

SandgemTown_Lab_Text_LucasIllTeachYouStuff:
	.string "Lucas: The professor asked me to help,\n"
	.string "so I’m filling the Pokédex pages, too.\p"
	.string "That makes us comrades working toward\n"
	.string "the same goal.\p"
	.string "I’ll teach you stuff later, OK?$"

SandgemTown_Lab_Text_LucasIveGotTheSamePokedex:
	.string "Lucas: I’ve got the same kind of\n"
	.string "Pokédex as you.$"

SandgemTown_Lab_Text_LucasImGladYourKind:
	.string "Lucas: Boy, am I glad you’re kind\n"
	.string "toward Pokémon.\p"
	.string "If you weren’t, well...\n"
	.string "I don’t even want to think about it.$"

SandgemTown_Lab_Text_YoureHappyWithNickname:
	.string "Professor: Hmm, OK, I see...\n"
	.string "And you’re happy with that nickname?$"

SandgemTown_Lab_Text_PokemonEvolvedAlready:
	.string "Well well!\p"
	.string "You’ve made your Pokémon evolve\n"
	.string "already?!$"
