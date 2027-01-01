CherrygroveCity_Mart_MapScripts::
	.byte 0

CherrygroveCity_Mart_EventScript_Clerk::
	lock
	faceplayer
	message gText_HowMayIServeYou
	waitmessage
	pokemart CherrygroveCity_Mart_Stock
	msgbox gText_PleaseComeAgain, MSGBOX_DEFAULT
	release
	end

	.align 2
CherrygroveCity_Mart_Stock:
	.2byte ITEM_POTION
	.2byte ITEM_ANTIDOTE
	.2byte ITEM_PARALYZE_HEAL
	pokemartlistend

CherrygroveCity_Mart_EventScript_NoPokeBalls::
	msgbox CherrygroveCity_Mart_Text_NoPokeBalls, MSGBOX_NPC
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
