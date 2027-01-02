Stillwater_House2_MapScripts::
	.byte 0

Stillwater_House2_EventScript_LanternMaker::
	lock
	faceplayer
	goto_if_ge VAR_STILLWATER_STATE, 1, Stillwater_House2_EventScript_LanternMakerGymOpen
	msgbox Stillwater_House2_Text_LanternMakerBellSilent, MSGBOX_DEFAULT
	release
	end

Stillwater_House2_EventScript_LanternMakerGymOpen:
	msgbox Stillwater_House2_Text_LanternMakerGymOpen, MSGBOX_DEFAULT
	release
	end

Stillwater_House2_EventScript_Son::
	msgbox Stillwater_House2_Text_Son, MSGBOX_NPC
	end

Stillwater_House2_Text_LanternMakerBellSilent:
	.string "I make lanterns. Business has never\n"
	.string "been better, and I’ve never liked it\l"
	.string "less.\p"
	.string "Isolde has taken my brightest one\n"
	.string "into the marsh. Nine nights, and she\l"
	.string "hasn’t slept.$"

Stillwater_House2_Text_LanternMakerGymOpen:
	.string "Nobody has bought a lantern since\n"
	.string "the bell came back. Wonderful!$"

Stillwater_House2_Text_Son:
	.string "There’s a pile of stones by the big\n"
	.string "mere. Grandpa says that one stone is\l"
	.string "missing.\p"
	.string "Somebody took it across the sea so\n"
	.string "that it would stay quiet.$"
