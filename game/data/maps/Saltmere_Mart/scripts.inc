Saltmere_Mart_MapScripts::
	.byte 0

Saltmere_Mart_EventScript_Clerk::
	lock
	faceplayer
	message gText_HowMayIServeYou
	waitmessage
	pokemart Saltmere_Mart_Stock
	msgbox gText_PleaseComeAgain, MSGBOX_DEFAULT
	release
	end

	.align 2
Saltmere_Mart_Stock:
	.2byte ITEM_POKE_BALL
	.2byte ITEM_GREAT_BALL
	.2byte ITEM_SUPER_POTION
	.2byte ITEM_ANTIDOTE
	.2byte ITEM_PARALYZE_HEAL
	.2byte ITEM_AWAKENING
	.2byte ITEM_REVIVE
	.2byte ITEM_SUPER_REPEL
	.2byte ITEM_ESCAPE_ROPE
	pokemartlistend

Saltmere_Mart_EventScript_Beauty::
	msgbox Saltmere_Mart_Text_Beauty, MSGBOX_NPC
	end

Saltmere_Mart_Text_Beauty:
	.string "Saltmere salt keeps for a hundred\n"
	.string "years. I only buy it for the pretty\l"
	.string "jar.$"
