CherrygroveCity_PokemonCenter_1F_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, CherrygroveCity_PokemonCenter_1F_OnTransition
	.byte 0

CherrygroveCity_PokemonCenter_1F_OnTransition:
	setrespawn HEAL_LOCATION_CHERRYGROVE_CITY
	end

CherrygroveCity_PokemonCenter_1F_EventScript_Nurse::
	setvar VAR_0x800B, LOCALID_CHERRYGROVE_CITY_NURSE
	call Common_EventScript_PkmnCenterNurse
	waitmessage
	waitbuttonpress
	release
	end

CherrygroveCity_PokemonCenter_1F_EventScript_FreeStorage::
	msgbox CherrygroveCity_PokemonCenter_1F_Text_FreeStorage, MSGBOX_NPC
	end

CherrygroveCity_PokemonCenter_1F_EventScript_FreePC::
	msgbox CherrygroveCity_PokemonCenter_1F_Text_FreePC, MSGBOX_NPC
	end

CherrygroveCity_PokemonCenter_1F_EventScript_Upstairs::
	msgbox CherrygroveCity_PokemonCenter_1F_Text_Upstairs, MSGBOX_NPC
	end

CherrygroveCity_PokemonCenter_1F_Text_FreeStorage:
	.string "It’s great. I can store any number of\n"
	.string "Pokémon, and it’s all free.$"

CherrygroveCity_PokemonCenter_1F_Text_FreePC:
	.string "That PC is free for any Trainer to use.$"

CherrygroveCity_PokemonCenter_1F_Text_Upstairs:
	.string "The Communication Center upstairs was\n"
	.string "just built.\p"
	.string "But they’re still finishing it up.$"
