Route30_House_MapScripts::
	.byte 0

Route30_House_EventScript_ApricornMan::
	lock
	faceplayer
	goto_if_ne VAR_ROUTE30_STATE, 0, Route30_House_EventScript_ApricornColors
	msgbox Route30_House_Text_Apricorns, MSGBOX_DEFAULT
	call Johto_EventScript_ReceiveApricornBox
	msgbox Route30_House_Text_Collector, MSGBOX_DEFAULT
	release
	end

Route30_House_EventScript_ApricornColors:
	msgbox Route30_House_Text_Colors, MSGBOX_DEFAULT
	release
	end

@ The Apricorn Box isn't an item yet, so that the item numbers stay the same in every game.
Johto_EventScript_ReceiveApricornBox::
	setflag FLAG_RECEIVED_APRICORN_BOX
	playfanfare MUS_OBTAIN_ITEM
	message Route30_House_Text_ReceivedBox
	waitmessage
	waitfanfare
	goto_if_ne VAR_ROUTE30_STATE, 0, Route30_House_EventScript_KeepRouteState
	setvar VAR_ROUTE30_STATE, 1
Route30_House_EventScript_KeepRouteState:
	return

Route30_House_Text_Apricorns:
	.string "People usually come to my house looking\n"
	.string "for Mr. Pokémon’s house. You did mean to\l"
	.string "visit my house, right?\p"
	.string "How kind of you! Do you...have any\n"
	.string "Apricorns? Apricorn trees bear fruit\l"
	.string "once a day. I have one of those trees,\l"
	.string "too!\p"
	.string "Apricorns are really something. You can\n"
	.string "make Poké Balls and other things.\p"
	.string "They are quite useful.\p"
	.string "I have a feeling this is meant to be. I’m\n"
	.string "so happy that I’ll give you this!$"

Route30_House_Text_Collector:
	.string "With that Apricorn Box, you can carry\n"
	.string "so many Apricorns. You’ll be a decent\l"
	.string "Apricorn collector!$"

Route30_House_Text_Colors:
	.string "Hey, collector of Apricorns!\p"
	.string "Have you noticed that Apricorn colors\n"
	.string "are different from tree to tree?\p"
	.string "Try to remember what color Apricorn you\n"
	.string "get from each tree!$"

Route30_House_Text_ReceivedBox:
	.string "{PLAYER} received the Apricorn Box!$"
