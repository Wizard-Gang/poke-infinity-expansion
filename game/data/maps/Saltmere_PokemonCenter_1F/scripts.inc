Saltmere_PokemonCenter_1F_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, Saltmere_PokemonCenter_1F_OnTransition
	map_script MAP_SCRIPT_ON_RESUME, CableClub_OnResume
	.byte 0

Saltmere_PokemonCenter_1F_OnTransition:
	setrespawn HEAL_LOCATION_SALTMERE
	end

Saltmere_PokemonCenter_1F_EventScript_Nurse::
	setvar VAR_0x800B, LOCALID_SALTMERE_POKEMON_CENTER_1F_NURSE
	call Common_EventScript_PkmnCenterNurse
	waitmessage
	waitbuttonpress
	release
	end

Saltmere_PokemonCenter_1F_EventScript_Sailor::
	msgbox Saltmere_PokemonCenter_1F_Text_Sailor, MSGBOX_NPC
	end

Saltmere_PokemonCenter_1F_EventScript_Lass::
	msgbox Saltmere_PokemonCenter_1F_Text_Lass, MSGBOX_NPC
	end

Saltmere_PokemonCenter_1F_Text_Sailor:
	.string "Bells have gone quiet in other\n"
	.string "towns, too. Travelers bring me the\l"
	.string "same story from the north.\p"
	.string "Who would want a silent bell?$"

Saltmere_PokemonCenter_1F_Text_Lass:
	.string "Shellos from this side of the sea\n"
	.string "are pink. The ones that drift over\l"
	.string "from the east are blue.\p"
	.string "You can find both on Saltmere Path!$"
