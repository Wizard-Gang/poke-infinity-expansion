Larkmoor_Mart_MapScripts::
	.byte 0

Larkmoor_Mart_EventScript_Shopper::
	msgbox Larkmoor_Mart_Text_Shopper, MSGBOX_NPC
	end

Larkmoor_Mart_Text_Shopper:
	.string "I came for one thing and have a full\n"
	.string "basket. It happens every week.$"

Larkmoor_Mart_EventScript_Clerk::
	lock
	faceplayer
	message gText_HowMayIServeYou
	waitmessage
	pokemart Larkmoor_Mart_Stock
	msgbox gText_PleaseComeAgain, MSGBOX_DEFAULT
	release
	end

	.align 2
Larkmoor_Mart_Stock:
	.2byte ITEM_POKE_BALL
	.2byte ITEM_POTION
	.2byte ITEM_ANTIDOTE
	.2byte ITEM_PARALYZE_HEAL
	pokemartlistend
