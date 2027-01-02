Slatehaven_Mart_MapScripts::
	.byte 0

Slatehaven_Mart_EventScript_Shopper::
	msgbox Slatehaven_Mart_Text_Shopper, MSGBOX_NPC
	end

Slatehaven_Mart_Text_Shopper:
	.string "Never go below without a rope.\n"
	.string "My father told me that, and his did.$"

Slatehaven_Mart_EventScript_Clerk::
	lock
	faceplayer
	message gText_HowMayIServeYou
	waitmessage
	pokemart Slatehaven_Mart_Stock
	msgbox gText_PleaseComeAgain, MSGBOX_DEFAULT
	release
	end

	.align 2
Slatehaven_Mart_Stock:
	.2byte ITEM_POKE_BALL
	.2byte ITEM_POTION
	.2byte ITEM_ANTIDOTE
	.2byte ITEM_PARALYZE_HEAL
	.2byte ITEM_ESCAPE_ROPE
	pokemartlistend
