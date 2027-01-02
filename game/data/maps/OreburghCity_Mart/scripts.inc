OreburghCity_Mart_MapScripts::
	.byte 0

OreburghCity_Mart_EventScript_Shopper::
	msgbox OreburghCity_Mart_Text_Shopper, MSGBOX_NPC
	end

OreburghCity_Mart_Text_Shopper:
	.string "Never go below without a rope.\n"
	.string "My father told me that, and his did.$"

OreburghCity_Mart_EventScript_Clerk::
	lock
	faceplayer
	message gText_HowMayIServeYou
	waitmessage
	pokemart OreburghCity_Mart_Stock
	msgbox gText_PleaseComeAgain, MSGBOX_DEFAULT
	release
	end

	.align 2
OreburghCity_Mart_Stock:
	.2byte ITEM_POKE_BALL
	.2byte ITEM_POTION
	.2byte ITEM_ANTIDOTE
	.2byte ITEM_PARALYZE_HEAL
	.2byte ITEM_ESCAPE_ROPE
	pokemartlistend
