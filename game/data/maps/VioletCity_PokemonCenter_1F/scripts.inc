VioletCity_PokemonCenter_1F_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, VioletCity_PokemonCenter_1F_OnTransition
	.byte 0

VioletCity_PokemonCenter_1F_OnTransition:
	setrespawn HEAL_LOCATION_VIOLET_CITY
	end

VioletCity_PokemonCenter_1F_EventScript_Nurse::
	setvar VAR_0x800B, LOCALID_VIOLET_CITY_NURSE
	call Common_EventScript_PkmnCenterNurse
	waitmessage
	waitbuttonpress
	release
	end

VioletCity_PokemonCenter_1F_EventScript_Bill::
	msgbox VioletCity_PokemonCenter_1F_Text_Bill, MSGBOX_NPC
	end

VioletCity_PokemonCenter_1F_EventScript_TeamRocket::
	msgbox VioletCity_PokemonCenter_1F_Text_TeamRocket, MSGBOX_NPC
	end

VioletCity_PokemonCenter_1F_EventScript_TradedPokemon::
	msgbox VioletCity_PokemonCenter_1F_Text_TradedPokemon, MSGBOX_NPC
	end

VioletCity_PokemonCenter_1F_Text_Bill:
	.string "A guy named Bill made the Pokémon PC\n"
	.string "storage system.\p"
	.string "You can access the Pokémon storage\n"
	.string "system using the PC at the reception\l"
	.string "there. Why don’t you try it once?$"

VioletCity_PokemonCenter_1F_Text_TeamRocket:
	.string "It was about three years ago. This\n"
	.string "group of thugs called Team Rocket was\l"
	.string "involved in wrongdoing. They were\l"
	.string "abusing Pokémon.\p"
	.string "But! Bad things never last!\p"
	.string "A boy did a wonderful job and Team\n"
	.string "Rocket was disbanded!$"

VioletCity_PokemonCenter_1F_Text_TradedPokemon:
	.string "Pokémon are really smart. Traded\n"
	.string "Pokémon might not listen to you right\l"
	.string "away. For example, high-level Pokémon\l"
	.string "sometimes refuse to obey when you\l"
	.string "don’t have enough Gym Badges.$"
