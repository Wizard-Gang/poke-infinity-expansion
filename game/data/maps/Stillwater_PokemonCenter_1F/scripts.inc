Stillwater_PokemonCenter_1F_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, Stillwater_PokemonCenter_1F_OnTransition
	map_script MAP_SCRIPT_ON_RESUME, CableClub_OnResume
	.byte 0

Stillwater_PokemonCenter_1F_OnTransition::
	setrespawn HEAL_LOCATION_STILLWATER
	end

Stillwater_PokemonCenter_1F_EventScript_Nurse::
	setvar VAR_0x800B, LOCALID_STILLWATER_POKEMON_CENTER_1F_NURSE
	call Common_EventScript_PkmnCenterNurse
	waitmessage
	waitbuttonpress
	release
	end

Stillwater_PokemonCenter_1F_EventScript_Gentleman::
	msgbox Stillwater_PokemonCenter_1F_Text_Gentleman, MSGBOX_NPC
	end

Stillwater_PokemonCenter_1F_EventScript_Woman::
	msgbox Stillwater_PokemonCenter_1F_Text_Woman, MSGBOX_NPC
	end

Stillwater_PokemonCenter_1F_Text_Gentleman:
	.string "They say that the lights over the\n"
	.string "marsh are people who never got home.\p"
	.string "The sensible explanation is gas, of\n"
	.string "course. I still wave to them.$"

Stillwater_PokemonCenter_1F_Text_Woman:
	.string "Normal and Fighting moves pass\n"
	.string "straight through a Ghost.\p"
	.string "Dark moves don’t. But Isolde’s last\n"
	.string "Pokémon is Dark itself, so bring\l"
	.string "something else for that one.$"
