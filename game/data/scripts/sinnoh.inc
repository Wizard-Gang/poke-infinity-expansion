@ The professor's assistant is the character that the player didn't choose.
Sinnoh_EventScript_BufferAssistantName::
	checkplayergender
	goto_if_eq VAR_RESULT, FEMALE, Sinnoh_EventScript_BufferLucas
	bufferstring STR_VAR_1, Sinnoh_Text_Dawn
	return

Sinnoh_EventScript_BufferLucas:
	bufferstring STR_VAR_1, Sinnoh_Text_Lucas
	return

Sinnoh_Text_Dawn:
	.string "Dawn$"

Sinnoh_Text_Lucas:
	.string "Lucas$"

@ The rival's Pokémon has the advantage over the player's first one, and the assistant has the third.
Sinnoh_EventScript_BufferRivalsStarter::
	switch VAR_STARTER_MON
	case 0, Sinnoh_EventScript_BufferChimchar
	case 1, Sinnoh_EventScript_BufferPiplup
	case 2, Sinnoh_EventScript_BufferTurtwig
	return

Sinnoh_EventScript_BufferAssistantsStarter::
	switch VAR_STARTER_MON
	case 0, Sinnoh_EventScript_BufferPiplup
	case 1, Sinnoh_EventScript_BufferTurtwig
	case 2, Sinnoh_EventScript_BufferChimchar
	return

Sinnoh_EventScript_BufferTurtwig:
	bufferspeciesname STR_VAR_2, SPECIES_TURTWIG
	return

Sinnoh_EventScript_BufferChimchar:
	bufferspeciesname STR_VAR_2, SPECIES_CHIMCHAR
	return

Sinnoh_EventScript_BufferPiplup:
	bufferspeciesname STR_VAR_2, SPECIES_PIPLUP
	return

@ The player lost a battle and wakes up at home.
Sinnoh_EventScript_AfterWhiteOutMomHeal::
	lockall
	applymovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_MOM, Common_Movement_WalkInPlaceFasterDown
	waitmovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_MOM
	msgbox Sinnoh_Text_YouHadQuiteTheExperience, MSGBOX_DEFAULT
	call Common_EventScript_OutOfCenterPartyHeal
	call_if_set FLAG_SYS_POKEDEX_GET, Sinnoh_EventScript_MomHeardFromRowan
	call_if_unset FLAG_SYS_POKEDEX_GET, Sinnoh_EventScript_MomTellsToRest
	closemessage
	fadedefaultbgm
	releaseall
	end

Sinnoh_EventScript_MomHeardFromRowan:
	msgbox Sinnoh_Text_MomHeardFromRowan, MSGBOX_DEFAULT
	return

Sinnoh_EventScript_MomTellsToRest:
	msgbox Sinnoh_Text_MomTellsToRest, MSGBOX_DEFAULT
	return

Sinnoh_Text_YouHadQuiteTheExperience:
	.string "Mom: {PLAYER}!\n"
	.string "Welcome home.\p"
	.string "It sounds like you had quite the\n"
	.string "experience out there.\p"
	.string "Maybe you should take a quick\n"
	.string "rest so you can relax.\p"
	.string "...\n"
	.string "...$"

Sinnoh_Text_MomHeardFromRowan:
	.string "Mom: Oh, good! You and your\n"
	.string "Pokémon are looking great.\p"
	.string "Oh, yes, I heard from Professor\n"
	.string "Rowan.\p"
	.string "He said that a Pokémon’s energy is\n"
	.string "measured in HP (Hit Points).\p"
	.string "If your Pokémon lose their HP,\n"
	.string "you can restore it at any\l"
	.string "Pokémon Center.\p"
	.string "If you’re going to travel far away,\n"
	.string "the smart Trainer stocks up on\l"
	.string "Potions at the Pokémon Mart.\p"
	.string "Make me proud, honey!\n"
	.string "Take care!$"

Sinnoh_Text_MomTellsToRest:
	.string "Mom: Oh, good! You and your\n"
	.string "Pokémon are looking great.\p"
	.string "Oh yes, {PLAYER}, your Pokémon\n"
	.string "will faint if it runs out of HP.\p"
	.string "If your Pokémon loses its HP, come\n"
	.string "home before it faints.\p"
	.string "It will be healed to full health by\n"
	.string "taking a rest.\p"
	.string "Well, honey, make me proud!\n"
	.string "Take care!$"
