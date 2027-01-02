TwinleafTown_House2_MapScripts::
	.byte 0

TwinleafTown_House2_EventScript_ExpertF::
	lockall
	faceplayer
	goto_if_set FLAG_SYS_POKEDEX_GET, TwinleafTown_House2_EventScript_ProfRowanGavePokedex
	msgbox TwinleafTown_House2_Text_PokemonProfessorReturned, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

TwinleafTown_House2_EventScript_ProfRowanGavePokedex:
	msgbox TwinleafTown_House2_Text_ProfRowanGavePokedex, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

TwinleafTown_House2_EventScript_Twin::
	lockall
	faceplayer
	goto_if_set FLAG_SYS_POKEDEX_GET, TwinleafTown_House2_EventScript_CanIBeFriendsWithPokemon
	msgbox TwinleafTown_House2_Text_IWantACutePokemon, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

TwinleafTown_House2_EventScript_CanIBeFriendsWithPokemon:
	msgbox TwinleafTown_House2_Text_CanIBeFriendsWithPokemon, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

TwinleafTown_House2_Text_PokemonProfessorReturned:
	.string "Did you hear?\p"
	.string "The Pokémon Professor returned\n"
	.string "to the next town over.\p"
	.string "They say he was gone for four long\n"
	.string "years.\p"
	.string "I wonder if he found some amazing\n"
	.string "Pokémon while he was gone?$"

TwinleafTown_House2_Text_ProfRowanGavePokedex:
	.string "Well! Professor Rowan gave you a\n"
	.string "Pokédex, did he?$"

TwinleafTown_House2_Text_IWantACutePokemon:
	.string "Listen, listen, {PLAYER}.\n"
	.string "I want a cute Pokémon!$"

TwinleafTown_House2_Text_CanIBeFriendsWithPokemon:
	.string "Listen, listen, {PLAYER}.\p"
	.string "Do you think I can be friends with\n"
	.string "Pokémon like you are?$"
