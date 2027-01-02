Route30_MrPokemonsHouse_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, Route30_MrPokemonsHouse_OnTransition
	map_script MAP_SCRIPT_ON_FRAME_TABLE, Route30_MrPokemonsHouse_OnFrame
	.byte 0

Route30_MrPokemonsHouse_OnTransition:
	call_if_ge VAR_ELMS_LAB_STATE, 4, Route30_MrPokemonsHouse_EventScript_OakIsGone
	end

Route30_MrPokemonsHouse_EventScript_OakIsGone:
	setflag FLAG_TEMP_11
	return

Route30_MrPokemonsHouse_OnFrame:
	map_script_2 VAR_ELMS_LAB_STATE, 3, Route30_MrPokemonsHouse_EventScript_Errand
	.2byte 0

Route30_MrPokemonsHouse_EventScript_Errand::
	lockall
	startfollowerscene
	applymovement LOCALID_MR_POKEMON, Route30_MrPokemonsHouse_Movement_Notices
	waitmovement 0
	applymovement LOCALID_MR_POKEMONS_HOUSE_OAK, Route30_MrPokemonsHouse_Movement_LookLeft
	applymovement LOCALID_MR_POKEMON, Route30_MrPokemonsHouse_Movement_MeetPlayer
	waitmovement LOCALID_MR_POKEMON
	waitmovement LOCALID_MR_POKEMONS_HOUSE_OAK
	msgbox Route30_MrPokemonsHouse_Text_YouMustBe, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_MR_POKEMON, Route30_MrPokemonsHouse_Movement_LeadIn
	applymovement LOCALID_PLAYER, Route30_MrPokemonsHouse_Movement_PlayerFollows
	waitmovement LOCALID_MR_POKEMON
	waitmovement LOCALID_PLAYER
	applymovement LOCALID_MR_POKEMON, Route30_MrPokemonsHouse_Movement_FetchEgg
	waitmovement 0
	msgbox Route30_MrPokemonsHouse_Text_ThisIsIt, MSGBOX_DEFAULT
	playfanfare MUS_OBTAIN_ITEM
	message Route30_MrPokemonsHouse_Text_ReceivedEgg
	waitmessage
	waitfanfare
	msgbox Route30_MrPokemonsHouse_Text_FromEcruteak, MSGBOX_DEFAULT
	msgbox Route30_MrPokemonsHouse_Text_Rest, MSGBOX_DEFAULT
	closemessage
	call Common_EventScript_OutOfCenterPartyHeal
	playbgm MUS_RG_OAK, FALSE
	applymovement LOCALID_MR_POKEMONS_HOUSE_OAK, Route30_MrPokemonsHouse_Movement_OakComes
	waitmovement 0
	applymovement LOCALID_PLAYER, Route30_MrPokemonsHouse_Movement_LookLeft
	waitmovement 0
	msgbox Route30_MrPokemonsHouse_Text_Oak, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_MR_POKEMONS_HOUSE_OAK, Route30_MrPokemonsHouse_Movement_OakLooks
	waitmovement 0
	msgbox Route30_MrPokemonsHouse_Text_RarePokemon, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_MR_POKEMONS_HOUSE_OAK, Route30_MrPokemonsHouse_Movement_OakStepsUp
	waitmovement 0
	msgbox Route30_MrPokemonsHouse_Text_HelpMe, MSGBOX_DEFAULT
	call Route30_MrPokemonsHouse_EventScript_GetPokedex
	msgbox Route30_MrPokemonsHouse_Text_CompleteIt, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_MR_POKEMONS_HOUSE_OAK, Route30_MrPokemonsHouse_Movement_OakLeaves
	waitmovement 0
	playse SE_EXIT
	removeobject LOCALID_MR_POKEMONS_HOUSE_OAK
	waitse
	fadedefaultbgm
	setvar VAR_ELMS_LAB_STATE, 4
	setvar VAR_ROUTE30_STATE, 2
	setvar VAR_CHERRYGROVE_CITY_STATE, 3
	endfollowerscene
	releaseall
	end

@ The Johto Pokédex. The National one comes after the League.
Route30_MrPokemonsHouse_EventScript_GetPokedex::
	playfanfare MUS_OBTAIN_ITEM
	message Route30_MrPokemonsHouse_Text_ReceivedPokedex
	waitmessage
	waitfanfare
	setflag FLAG_SYS_POKEDEX_GET
	return

Route30_MrPokemonsHouse_EventScript_MrPokemon::
	lock
	faceplayer
	goto_if_ge VAR_ELMS_LAB_STATE, 5, Route30_MrPokemonsHouse_EventScript_Delivered
	msgbox Route30_MrPokemonsHouse_Text_HandItOver, MSGBOX_DEFAULT
	release
	end

Route30_MrPokemonsHouse_EventScript_Delivered:
	msgbox Route30_MrPokemonsHouse_Text_Delightful, MSGBOX_DEFAULT
	release
	end

Route30_MrPokemonsHouse_Movement_Notices:
	emote_exclamation_mark
	step_end

Route30_MrPokemonsHouse_Movement_LookLeft:
	walk_in_place_left
	step_end

Route30_MrPokemonsHouse_Movement_MeetPlayer:
	walk_fast_down
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_in_place_down
	step_end

Route30_MrPokemonsHouse_Movement_LeadIn:
	walk_right
	walk_up
	walk_up
	walk_up
	walk_in_place_down
	step_end

Route30_MrPokemonsHouse_Movement_PlayerFollows:
	walk_up
	walk_right
	walk_up
	walk_up
	step_end

Route30_MrPokemonsHouse_Movement_FetchEgg:
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_up
	delay_16
	walk_in_place_slow_up
	walk_slow_down
	walk_slow_right
	walk_slow_right
	walk_slow_right
	walk_in_place_slow_down
	step_end

Route30_MrPokemonsHouse_Movement_OakComes:
	walk_slow_down
	walk_slow_left
	walk_slow_left
	walk_slow_left
	walk_slow_left
	walk_slow_up
	walk_slow_up
	walk_in_place_slow_right
	step_end

Route30_MrPokemonsHouse_Movement_OakLooks:
	walk_slow_down
	walk_in_place_slow_right
	step_end

Route30_MrPokemonsHouse_Movement_OakStepsUp:
	walk_slow_up
	walk_in_place_slow_right
	step_end

Route30_MrPokemonsHouse_Movement_OakLeaves:
	walk_slow_down
	walk_slow_down
	walk_slow_down
	delay_16
	step_end

Route30_MrPokemonsHouse_Text_YouMustBe:
	.string "You must be {PLAYER}.\p"
	.string "It was I who sent an email to Professor\n"
	.string "Elm earlier.$"

Route30_MrPokemonsHouse_Text_ThisIsIt:
	.string "This is what I want Professor Elm to\n"
	.string "examine.$"

Route30_MrPokemonsHouse_Text_ReceivedEgg:
	.string "{PLAYER} received the Mystery Egg!$"

Route30_MrPokemonsHouse_Text_FromEcruteak:
	.string "A friend of mine from Ecruteak gave it\n"
	.string "to me.\p"
	.string "I bet you can’t find this kind of Egg in\n"
	.string "Johto.\p"
	.string "I thought Professor Elm might be able\n"
	.string "to tell what this is.\p"
	.string "“He’s the best when it comes to the\n"
	.string "research of Pokémon evolution.”\p"
	.string "That’s a quote from the famous\n"
	.string "Professor Oak.$"

Route30_MrPokemonsHouse_Text_Rest:
	.string "You are returning to Professor Elm?\p"
	.string "Here. Your Pokémon should have some\n"
	.string "rest.$"

Route30_MrPokemonsHouse_Text_Oak:
	.string "Professor Oak: And with that...\p"
	.string "I’m Professor Oak, a Pokémon\n"
	.string "researcher!\p"
	.string "So you’re {PLAYER}!\p"
	.string "I was just visiting my friend Mr.\n"
	.string "Pokémon.\p"
	.string "I heard you were running an errand for\n"
	.string "Professor Elm, so I waited here.$"

Route30_MrPokemonsHouse_Text_RarePokemon:
	.string "Professor Oak: Oh! What’s this? A rare\n"
	.string "Pokémon!\p"
	.string "I see! You must be helping Professor\n"
	.string "Elm’s research! I think I understand\l"
	.string "why Professor Elm gave you that\l"
	.string "Pokémon.\p"
	.string "You will treat your Pokémon with love\n"
	.string "and care, it seems.$"

Route30_MrPokemonsHouse_Text_HelpMe:
	.string "Professor Oak: ...Ah!\p"
	.string "You seem to be dependable. How would\n"
	.string "you like to help me out?\p"
	.string "See? This is the latest version of the\n"
	.string "Pokédex.\p"
	.string "It automatically records data on\n"
	.string "Pokémon you’ve seen or caught.\p"
	.string "It’s a high-tech encyclopedia! I’d like\n"
	.string "you to have it.$"

Route30_MrPokemonsHouse_Text_ReceivedPokedex:
	.string "{PLAYER} received the Pokédex from\n"
	.string "Professor Oak!$"

Route30_MrPokemonsHouse_Text_CompleteIt:
	.string "Go meet many kinds of Pokémon and\n"
	.string "complete that Pokédex! But I’ve stayed\l"
	.string "too long.\p"
	.string "I have to get to Goldenrod for my usual\n"
	.string "radio show.\p"
	.string "{PLAYER}, I have a feeling that this\n"
	.string "is not the last time we’ll meet...$"

Route30_MrPokemonsHouse_Text_HandItOver:
	.string "Sorry to trouble you, having you go\n"
	.string "back and forth.\p"
	.string "But please make sure to hand it to\n"
	.string "Professor Elm!$"

Route30_MrPokemonsHouse_Text_Delightful:
	.string "Life is delightful! Always, new\n"
	.string "discoveries to be made!$"
