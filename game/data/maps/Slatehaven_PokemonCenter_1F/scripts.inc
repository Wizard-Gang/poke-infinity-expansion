Slatehaven_PokemonCenter_1F_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, Slatehaven_PokemonCenter_1F_OnTransition
	map_script MAP_SCRIPT_ON_RESUME, CableClub_OnResume
	.byte 0

Slatehaven_PokemonCenter_1F_OnTransition:
	setrespawn HEAL_LOCATION_SLATEHAVEN
	end

Slatehaven_PokemonCenter_1F_EventScript_Traveler::
	msgbox Slatehaven_PokemonCenter_1F_Text_Traveler, MSGBOX_NPC
	end

Slatehaven_PokemonCenter_1F_Text_Traveler:
	.string "My team needed the rest more than\n"
	.string "I did. Mining dust gets everywhere.$"

Slatehaven_PokemonCenter_1F_EventScript_Nurse::
	setvar VAR_0x800B, LOCALID_SLATEHAVEN_POKEMON_CENTER_1F_NURSE
	call Common_EventScript_PkmnCenterNurse
	waitmessage
	waitbuttonpress
	release
	end
