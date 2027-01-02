SandgemTown_Mart_MapScripts::
	.byte 0

SandgemTown_Mart_EventScript_CommonVendor::
	lock
	faceplayer
	message gText_HowMayIServeYou
	waitmessage
	pokemart SandgemTown_Mart_Stock
	msgbox gText_PleaseComeAgain, MSGBOX_DEFAULT
	release
	end

	.align 2
SandgemTown_Mart_Stock:
	.2byte ITEM_POKE_BALL
	.2byte ITEM_POTION
	.2byte ITEM_ANTIDOTE
	.2byte ITEM_PARALYZE_HEAL
	pokemartlistend

SandgemTown_Mart_EventScript_SchoolBoy::
	msgbox SandgemTown_Mart_Text_TossAPokeBall, MSGBOX_NPC
	end

SandgemTown_Mart_EventScript_Breeder::
	msgbox SandgemTown_Mart_Text_BuyLotsOfPotions, MSGBOX_NPC
	end

SandgemTown_Mart_Text_TossAPokeBall:
	.string "If you come across a Pokémon you’ve\n"
	.string "just gotta have, toss a Poké Ball!\p"
	.string "Never leave home without one!$"

SandgemTown_Mart_Text_BuyLotsOfPotions:
	.string "If a Pokémon loses all its HP,\n"
	.string "it can’t battle anymore.\p"
	.string "I’m buying lots of Potions to avoid\n"
	.string "having that happen!$"
