Saltmere_BellKeepersHouse_MapScripts::
	.byte 0

Saltmere_BellKeepersHouse_EventScript_Orla::
	lock
	faceplayer
	goto_if_set FLAG_RECEIVED_SALTMERE_SURF, Saltmere_BellKeepersHouse_EventScript_OrlaAfter
	goto_if_set FLAG_SINNOH_BADGE04_GET, Saltmere_BellKeepersHouse_EventScript_OrlaSurf
	goto_if_ge VAR_SALTMERE_STATE, 1, Saltmere_BellKeepersHouse_EventScript_OrlaStolen
	msgbox Saltmere_BellKeepersHouse_Text_OrlaSilent, MSGBOX_DEFAULT
	release
	end

Saltmere_BellKeepersHouse_EventScript_OrlaStolen:
	msgbox Saltmere_BellKeepersHouse_Text_OrlaStolen, MSGBOX_DEFAULT
	release
	end

Saltmere_BellKeepersHouse_EventScript_OrlaSurf:
	msgbox Saltmere_BellKeepersHouse_Text_OrlaSurf, MSGBOX_DEFAULT
	giveitem ITEM_HM03
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	setflag FLAG_RECEIVED_SALTMERE_SURF
Saltmere_BellKeepersHouse_EventScript_OrlaAfter:
	msgbox Saltmere_BellKeepersHouse_Text_OrlaAfter, MSGBOX_DEFAULT
	release
	end

Saltmere_BellKeepersHouse_Text_OrlaSilent:
	.string "Orla: My family has kept the tide\n"
	.string "bell for nine generations.\p"
	.string "It tells the workers when the sea\n"
	.string "turns, so that nobody is caught on\l"
	.string "the pans.\p"
	.string "It should have rung by now. My knees\n"
	.string "are too old for that cave. Would you\l"
	.string "look in on it?$"

Saltmere_BellKeepersHouse_Text_OrlaStolen:
	.string "Orla: So the clapper is gone. They\n"
	.string "took it over the water, to the\l"
	.string "east...\p"
	.string "My grandmother used to say that the\n"
	.string "eight bells sing together, and that\l"
	.string "something listens.\p"
	.string "I thought it was only a story to\n"
	.string "make me practice.\p"
	.string "Go and see Halvard. If you can win\n"
	.string "the Tide Badge, come back to me.$"

Saltmere_BellKeepersHouse_Text_OrlaSurf:
	.string "Orla: That’s the Tide Badge! Then\n"
	.string "the sea will carry you.\p"
	.string "I can’t go after our clapper, but\n"
	.string "you can. Take this with you.$"

Saltmere_BellKeepersHouse_Text_OrlaAfter:
	.string "Orla: That’s HM03, Surf. With the\n"
	.string "Tide Badge, your Pokémon can carry\l"
	.string "you over the water.\p"
	.string "The gray boat went east, over the\n"
	.string "Gullwater. Please bring our bell its\l"
	.string "voice back.$"
