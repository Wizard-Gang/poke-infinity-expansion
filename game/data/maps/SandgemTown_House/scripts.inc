SandgemTown_House_MapScripts::
	.byte 0

SandgemTown_House_EventScript_BreederM::
	msgbox SandgemTown_House_Text_GrowStrongerFromBattling, MSGBOX_NPC
	end

SandgemTown_House_EventScript_BreederF::
	msgbox SandgemTown_House_Text_GoodTrainerTakesCare, MSGBOX_NPC
	end

SandgemTown_House_Text_GrowStrongerFromBattling:
	.string "Pokémon grow steadily stronger from\n"
	.string "battling against other Pokémon.\p"
	.string "At first, you should take it easy,\n"
	.string "though.\p"
	.string "Heal your Pokémon regularly at Pokémon\n"
	.string "Centers while you’re leveling them up.$"

SandgemTown_House_Text_GoodTrainerTakesCare:
	.string "A good Trainer is one that takes care\n"
	.string "not to let their Pokémon faint from\l"
	.string "losing HP.$"
