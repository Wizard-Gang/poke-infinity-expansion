Fernhollow_PokemonCenter_1F_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, Fernhollow_PokemonCenter_1F_OnTransition
	map_script MAP_SCRIPT_ON_RESUME, CableClub_OnResume
	.byte 0

Fernhollow_PokemonCenter_1F_OnTransition:
	setrespawn HEAL_LOCATION_FERNHOLLOW
	end

Fernhollow_PokemonCenter_1F_EventScript_Nurse::
	setvar VAR_0x800B, LOCALID_FERNHOLLOW_POKEMON_CENTER_1F_NURSE
	call Common_EventScript_PkmnCenterNurse
	waitmessage
	waitbuttonpress
	release
	end

Fernhollow_PokemonCenter_1F_EventScript_Picnicker::
	msgbox Fernhollow_PokemonCenter_1F_Text_Picnicker, MSGBOX_NPC
	end

Fernhollow_PokemonCenter_1F_EventScript_OldWoman::
	lock
	faceplayer
	goto_if_ge VAR_FERNHOLLOW_STATE, 3, Fernhollow_PokemonCenter_1F_EventScript_OldWomanBell
	msgbox Fernhollow_PokemonCenter_1F_Text_OldWomanQuiet, MSGBOX_DEFAULT
	release
	end

Fernhollow_PokemonCenter_1F_EventScript_OldWomanBell:
	msgbox Fernhollow_PokemonCenter_1F_Text_OldWomanBell, MSGBOX_DEFAULT
	release
	end

Fernhollow_PokemonCenter_1F_Text_Picnicker:
	.string "The Gym’s Chingling are trained to\n"
	.string "ring one note each.\p"
	.string "I tried to hum along. It didn’t\n"
	.string "help.$"

Fernhollow_PokemonCenter_1F_Text_OldWomanQuiet:
	.string "I can’t sleep without the bell.\n"
	.string "Isn’t that silly? It’s the noise\l"
	.string "that lets me rest.$"

Fernhollow_PokemonCenter_1F_Text_OldWomanBell:
	.string "Ah, the Dusk Bell. I slept like a\n"
	.string "Snorlax last night.$"
