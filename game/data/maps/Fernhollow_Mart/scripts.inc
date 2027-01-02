Fernhollow_Mart_MapScripts::
	.byte 0

Fernhollow_Mart_EventScript_Clerk::
	lock
	faceplayer
	message gText_HowMayIServeYou
	waitmessage
	pokemart Fernhollow_Mart_Stock
	msgbox gText_PleaseComeAgain, MSGBOX_DEFAULT
	release
	end

	.align 2
Fernhollow_Mart_Stock:
	.2byte ITEM_POKE_BALL
	.2byte ITEM_GREAT_BALL
	.2byte ITEM_POTION
	.2byte ITEM_SUPER_POTION
	.2byte ITEM_ANTIDOTE
	.2byte ITEM_PARALYZE_HEAL
	.2byte ITEM_AWAKENING
	.2byte ITEM_ESCAPE_ROPE
	.2byte ITEM_REPEL
	pokemartlistend

Fernhollow_Mart_EventScript_BugCatcher::
	msgbox Fernhollow_Mart_Text_BugCatcher, MSGBOX_NPC
	end

Fernhollow_Mart_Text_BugCatcher:
	.string "Bug-type Pokémon don’t like fire,\n"
	.string "rocks or beaks.\p"
	.string "I shouldn’t tell you that. My sister\n"
	.string "trains at the Gym!$"
