Larkspire_House2_MapScripts::
	.byte 0

@ She gives her Eevee away once the bell rings again. Without room in the party it goes to the PC.
Larkspire_House2_EventScript_Breeder::
	lock
	faceplayer
	goto_if_set FLAG_RECEIVED_LARKSPIRE_EEVEE, Larkspire_House2_EventScript_BreederGaveEevee
	goto_if_eq VAR_LARKSPIRE_STATE, 2, Larkspire_House2_EventScript_BreederOffersEevee
	msgbox Larkspire_House2_Text_BreederWorried, MSGBOX_DEFAULT
	release
	end

Larkspire_House2_EventScript_BreederGaveEevee:
	msgbox Larkspire_House2_Text_BreederGaveEevee, MSGBOX_DEFAULT
	release
	end

Larkspire_House2_EventScript_BreederOffersEevee:
	msgbox Larkspire_House2_Text_BreederOffersEevee, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Larkspire_House2_EventScript_BreederLater
	setvar VAR_TEMP_TRANSFERRED_SPECIES, SPECIES_EEVEE
	givemon SPECIES_EEVEE, 18
	goto_if_eq VAR_RESULT, MON_CANT_GIVE, Common_EventScript_NoMoreRoomForPokemon
	copyvar VAR_TEMP_2, VAR_RESULT
	setflag FLAG_RECEIVED_LARKSPIRE_EEVEE
	removeobject LOCALID_LARKSPIRE_HOUSE2_EEVEE
	playfanfare MUS_OBTAIN_ITEM
	message Larkspire_House2_Text_ReceivedEevee
	waitmessage
	waitfanfare
	call_if_eq VAR_TEMP_2, MON_GIVEN_TO_PC, Larkspire_House2_EventScript_EeveeWentToPC
	msgbox Larkspire_House2_Text_BreederGaveEevee, MSGBOX_DEFAULT
	release
	end

Larkspire_House2_EventScript_EeveeWentToPC:
	msgbox Larkspire_House2_Text_EeveeWentToPC, MSGBOX_DEFAULT
	return

Larkspire_House2_EventScript_BreederLater:
	msgbox Larkspire_House2_Text_BreederLater, MSGBOX_DEFAULT
	release
	end

Larkspire_House2_EventScript_Eevee::
	msgbox Larkspire_House2_Text_Eevee, MSGBOX_NPC
	end

Larkspire_House2_Text_BreederWorried:
	.string "Eevee has been hiding under the\n"
	.string "table since the bell went quiet. It\l"
	.string "loved that sound.$"

Larkspire_House2_Text_BreederOffersEevee:
	.string "Look at it run! It hasn’t been this\n"
	.string "happy in days.\p"
	.string "Eevee wants to see what’s beyond the\n"
	.string "mountain, and I get dizzy on the\l"
	.string "steps. Would you take it with you?$"

Larkspire_House2_Text_ReceivedEevee:
	.string "{PLAYER} received Eevee!$"

Larkspire_House2_Text_EeveeWentToPC:
	.string "Your party is full, so Eevee was\n"
	.string "sent to your PC.$"

Larkspire_House2_Text_BreederGaveEevee:
	.string "They say an Eevee can become many\n"
	.string "things. A Thunder Stone from our\l"
	.string "shop would do it!$"

Larkspire_House2_Text_BreederLater:
	.string "Then we’ll look out the window\n"
	.string "together a while longer.$"

Larkspire_House2_Text_Eevee:
	.string "Eevee: Vee?$"
