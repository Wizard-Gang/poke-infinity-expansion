CherrygroveCity_Mart_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, CherrygroveCity_Mart_OnTransition
	.byte 0

CherrygroveCity_Mart_OnTransition:
	call Johto_EventScript_ShowDeliveryMan
	end

CherrygroveCity_Mart_EventScript_Clerk::
	lock
	faceplayer
	message gText_HowMayIServeYou
	waitmessage
	goto_if_ge VAR_ELMS_LAB_STATE, 5, CherrygroveCity_Mart_EventScript_ClerkPokeBalls
	pokemart CherrygroveCity_Mart_Stock
	msgbox gText_PleaseComeAgain, MSGBOX_DEFAULT
	release
	end

CherrygroveCity_Mart_EventScript_ClerkPokeBalls:
	call Johto_EventScript_PokeMart
	msgbox gText_PleaseComeAgain, MSGBOX_DEFAULT
	release
	end

@ Poké Balls arrive once the player has brought the Egg to Professor Elm.
	.align 2
CherrygroveCity_Mart_Stock:
	.2byte ITEM_POTION
	.2byte ITEM_ANTIDOTE
	.2byte ITEM_PARALYZE_HEAL
	pokemartlistend

CherrygroveCity_Mart_EventScript_NoPokeBalls::
	lock
	faceplayer
	goto_if_ge VAR_ELMS_LAB_STATE, 5, CherrygroveCity_Mart_EventScript_PokeBallsInStock
	msgbox CherrygroveCity_Mart_Text_NoPokeBalls, MSGBOX_DEFAULT
	release
	end

CherrygroveCity_Mart_EventScript_PokeBallsInStock:
	msgbox CherrygroveCity_Mart_Text_PokeBallsInStock, MSGBOX_DEFAULT
	release
	end

CherrygroveCity_Mart_EventScript_Poison::
	msgbox CherrygroveCity_Mart_Text_Poison, MSGBOX_NPC
	end

CherrygroveCity_Mart_Text_NoPokeBalls:
	.string "They’re fresh out of Poké Balls! When\n"
	.string "will they get more of them?$"

CherrygroveCity_Mart_Text_Poison:
	.string "When I was walking in the tall grass, a\n"
	.string "Bug-type Pokémon poisoned my Pokémon!\p"
	.string "I just kept going, but my Pokémon\n"
	.string "nearly fainted.\p"
	.string "You should keep an Antidote with you.$"

CherrygroveCity_Mart_Text_PokeBallsInStock:
	.string "Poké Balls are in stock! Now I can\n"
	.string "catch Pokémon!$"
