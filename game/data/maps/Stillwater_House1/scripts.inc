Stillwater_House1_MapScripts::
	.byte 0

Stillwater_House1_EventScript_Weaver::
	lock
	faceplayer
	goto_if_set FLAG_RECEIVED_STILLWATER_REAPER_CLOTH, Stillwater_House1_EventScript_WeaverAfter
	msgbox Stillwater_House1_Text_WeaverIntro, MSGBOX_DEFAULT
	giveitem ITEM_REAPER_CLOTH
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	setflag FLAG_RECEIVED_STILLWATER_REAPER_CLOTH
Stillwater_House1_EventScript_WeaverAfter:
	msgbox Stillwater_House1_Text_WeaverAfter, MSGBOX_DEFAULT
	release
	end

Stillwater_House1_Text_WeaverIntro:
	.string "My grandmother wove this cloth for\n"
	.string "the keepers of the Bell House.\p"
	.string "Ghosts are fond of it. My needles\n"
	.string "start to float whenever I take it\l"
	.string "out.\p"
	.string "I’d sleep better if it traveled with\n"
	.string "you.$"

Stillwater_House1_Text_WeaverAfter:
	.string "That’s Reaper Cloth. Wrap it around\n"
	.string "a Dusclops, and it turns into\l"
	.string "something much bigger.$"
