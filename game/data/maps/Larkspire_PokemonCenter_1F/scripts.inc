Larkspire_PokemonCenter_1F_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, Larkspire_PokemonCenter_1F_OnTransition
	map_script MAP_SCRIPT_ON_RESUME, CableClub_OnResume
	.byte 0

Larkspire_PokemonCenter_1F_OnTransition:
	setrespawn HEAL_LOCATION_LARKSPIRE
	end

Larkspire_PokemonCenter_1F_EventScript_Nurse::
	setvar VAR_0x800B, LOCALID_LARKSPIRE_POKEMON_CENTER_1F_NURSE
	call Common_EventScript_PkmnCenterNurse
	waitmessage
	waitbuttonpress
	release
	end

Larkspire_PokemonCenter_1F_EventScript_Gentleman::
	msgbox Larkspire_PokemonCenter_1F_Text_Gentleman, MSGBOX_NPC
	end

Larkspire_PokemonCenter_1F_EventScript_Girl::
	msgbox Larkspire_PokemonCenter_1F_Text_Girl, MSGBOX_NPC
	end

Larkspire_PokemonCenter_1F_Text_Gentleman:
	.string "Flying-type Pokémon don’t care what\n"
	.string "the ground is like. But they dislike\l"
	.string "ice, rocks and lightning.\p"
	.string "I learned that from Ansel, one lost\n"
	.string "battle at a time.$"

Larkspire_PokemonCenter_1F_Text_Girl:
	.string "In the Gym, the wind carries you\n"
	.string "from floor to floor. You can turn it\l"
	.string "around, too!\p"
	.string "Step on a switch twice, and it blows\n"
	.string "the way it did before.$"
