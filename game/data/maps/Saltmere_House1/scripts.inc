Saltmere_House1_MapScripts::
	.byte 0

Saltmere_House1_EventScript_Breeder::
	lock
	faceplayer
	goto_if_set FLAG_RECEIVED_SALTMERE_PARTNER_2, Saltmere_House1_EventScript_Thanks
	msgbox Saltmere_House1_Text_BreederIntro, MSGBOX_DEFAULT
	goto_if_set FLAG_RECEIVED_SALTMERE_PARTNER_1, Saltmere_House1_EventScript_SecondPartner
@ VAR_STARTER_MON is 0 for Turtwig, 1 for Chimchar and 2 for Piplup.
	call_if_eq VAR_STARTER_MON, 0, Saltmere_House1_EventScript_GiveChimchar
	call_if_ne VAR_STARTER_MON, 0, Saltmere_House1_EventScript_GiveTurtwig
	setflag FLAG_RECEIVED_SALTMERE_PARTNER_1
Saltmere_House1_EventScript_SecondPartner:
	call_if_eq VAR_STARTER_MON, 2, Saltmere_House1_EventScript_GiveChimchar
	call_if_ne VAR_STARTER_MON, 2, Saltmere_House1_EventScript_GivePiplup
	setflag FLAG_RECEIVED_SALTMERE_PARTNER_2
Saltmere_House1_EventScript_Thanks:
	msgbox Saltmere_House1_Text_BreederThanks, MSGBOX_DEFAULT
	release
	end

Saltmere_House1_EventScript_GiveTurtwig:
	givemon SPECIES_TURTWIG, 20
	bufferspeciesname STR_VAR_1, SPECIES_TURTWIG
	goto Saltmere_House1_EventScript_ReceivePartner

Saltmere_House1_EventScript_GiveChimchar:
	givemon SPECIES_CHIMCHAR, 20
	bufferspeciesname STR_VAR_1, SPECIES_CHIMCHAR
	goto Saltmere_House1_EventScript_ReceivePartner

Saltmere_House1_EventScript_GivePiplup:
	givemon SPECIES_PIPLUP, 20
	bufferspeciesname STR_VAR_1, SPECIES_PIPLUP
	goto Saltmere_House1_EventScript_ReceivePartner

@ Ends the talk if there is no room, before the flag of this Pokémon is set.
Saltmere_House1_EventScript_ReceivePartner:
	goto_if_eq VAR_RESULT, MON_CANT_GIVE, Saltmere_House1_EventScript_NoRoom
	playfanfare MUS_OBTAIN_ITEM
	message Saltmere_House1_Text_BreederReceived
	waitmessage
	waitfanfare
	return

Saltmere_House1_EventScript_NoRoom:
	msgbox Saltmere_House1_Text_BreederNoRoom, MSGBOX_DEFAULT
	release
	end

Saltmere_House1_EventScript_Child::
	msgbox Saltmere_House1_Text_Child, MSGBOX_NPC
	end

Saltmere_House1_Text_BreederIntro:
	.string "You have a Pokédex? Then Professor\n"
	.string "Rowan must have sent you off with\l"
	.string "your first partner.\p"
	.string "The Professor asked me to look after\n"
	.string "two more like it. They’ve grown\l"
	.string "restless here.\p"
	.string "They need a Trainer who travels.\n"
	.string "Please take them with you!$"

Saltmere_House1_Text_BreederReceived:
	.string "{PLAYER} received {STR_VAR_1}!$"

Saltmere_House1_Text_BreederNoRoom:
	.string "You have no room for another\n"
	.string "Pokémon, not even in your PC. I’ll\l"
	.string "keep it here until you do.$"

Saltmere_House1_Text_BreederThanks:
	.string "Three partners from one briefcase,\n"
	.string "together again. The Professor will\l"
	.string "be so pleased!$"

Saltmere_House1_Text_Child:
	.string "One of them set fire to Grandpa’s\n"
	.string "newspaper. Or soaked it. Or ate it.\l"
	.string "I forget which!$"
