Saltmere_House2_MapScripts::
	.byte 0

Saltmere_House2_EventScript_Fisher::
	lock
	faceplayer
	goto_if_set FLAG_RECEIVED_SALTMERE_GOOD_ROD, Saltmere_House2_EventScript_FisherAfter
	msgbox Saltmere_House2_Text_FisherIntro, MSGBOX_DEFAULT
	giveitem ITEM_GOOD_ROD
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	setflag FLAG_RECEIVED_SALTMERE_GOOD_ROD
Saltmere_House2_EventScript_FisherAfter:
	msgbox Saltmere_House2_Text_FisherAfter, MSGBOX_DEFAULT
	release
	end

Saltmere_House2_Text_FisherIntro:
	.string "Everybody in Saltmere fishes. You\n"
	.string "can’t walk around here without a\l"
	.string "rod, it looks odd!\p"
	.string "Here, take my spare one.$"

Saltmere_House2_Text_FisherAfter:
	.string "Cast it from the beach. Finneon and\n"
	.string "Remoraid come close to the shore at\l"
	.string "Saltmere.$"
