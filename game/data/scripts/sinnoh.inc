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
