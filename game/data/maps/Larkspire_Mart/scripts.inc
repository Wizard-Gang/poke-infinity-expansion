Larkspire_Mart_MapScripts::
	.byte 0

Larkspire_Mart_EventScript_Clerk::
	lock
	faceplayer
	message gText_HowMayIServeYou
	waitmessage
	pokemart Larkspire_Mart_Stock
	msgbox gText_PleaseComeAgain, MSGBOX_DEFAULT
	release
	end

	.align 2
Larkspire_Mart_Stock:
	.2byte ITEM_POKE_BALL
	.2byte ITEM_GREAT_BALL
	.2byte ITEM_POTION
	.2byte ITEM_SUPER_POTION
	.2byte ITEM_ANTIDOTE
	.2byte ITEM_PARALYZE_HEAL
	.2byte ITEM_AWAKENING
	.2byte ITEM_REPEL
	.2byte ITEM_ESCAPE_ROPE
	.2byte ITEM_THUNDER_STONE
	pokemartlistend

Larkspire_Mart_EventScript_Woman::
	msgbox Larkspire_Mart_Text_Woman, MSGBOX_NPC
	end

Larkspire_Mart_EventScript_Hiker::
	msgbox Larkspire_Mart_Text_Hiker, MSGBOX_NPC
	end

Larkspire_Mart_Text_Woman:
	.string "Everything in here was carried up\n"
	.string "the mountain. Please be kind to the\l"
	.string "clerk’s knees.$"

Larkspire_Mart_Text_Hiker:
	.string "An Escape Rope brings you back out\n"
	.string "of Windrow Tunnel in a flash. I\l"
	.string "never go in without one.$"
