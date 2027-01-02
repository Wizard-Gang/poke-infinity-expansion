Stillwater_Mart_MapScripts::
	.byte 0

Stillwater_Mart_EventScript_Clerk::
	lock
	faceplayer
	message gText_HowMayIServeYou
	waitmessage
	pokemart Stillwater_Mart_Stock
	msgbox gText_PleaseComeAgain, MSGBOX_DEFAULT
	release
	end

	.align 2
Stillwater_Mart_Stock:
	.2byte ITEM_GREAT_BALL
	.2byte ITEM_ULTRA_BALL
	.2byte ITEM_DUSK_BALL
	.2byte ITEM_SUPER_POTION
	.2byte ITEM_HYPER_POTION
	.2byte ITEM_FULL_HEAL
	.2byte ITEM_REVIVE
	.2byte ITEM_SUPER_REPEL
	.2byte ITEM_ESCAPE_ROPE
	pokemartlistend

Stillwater_Mart_EventScript_Boy::
	msgbox Stillwater_Mart_Text_Boy, MSGBOX_NPC
	end

Stillwater_Mart_Text_Boy:
	.string "Dusk Balls work best where it’s\n"
	.string "dark. Inside the Bell House, for\l"
	.string "example!$"
