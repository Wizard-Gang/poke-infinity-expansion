Larkmoor_PokemonCenter_1F_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, Larkmoor_PokemonCenter_1F_OnTransition
	map_script MAP_SCRIPT_ON_RESUME, CableClub_OnResume
	.byte 0

Larkmoor_PokemonCenter_1F_OnTransition:
	setrespawn HEAL_LOCATION_LARKMOOR
	end

Larkmoor_PokemonCenter_1F_EventScript_Traveler::
	msgbox Larkmoor_PokemonCenter_1F_Text_Traveler, MSGBOX_NPC
	end

Larkmoor_PokemonCenter_1F_Text_Traveler:
	.string "Three roads, one bed. I stop here\n"
	.string "every time I pass through.$"

Larkmoor_PokemonCenter_1F_EventScript_Nurse::
	setvar VAR_0x800B, LOCALID_LARKMOOR_POKEMON_CENTER_1F_NURSE
	call Common_EventScript_PkmnCenterNurse
	waitmessage
	waitbuttonpress
	release
	end
