CherrygroveCity_House3_MapScripts::
	.byte 0

CherrygroveCity_House3_EventScript_Experience::
	msgbox CherrygroveCity_House3_Text_Experience, MSGBOX_NPC
	end

CherrygroveCity_House3_EventScript_Nature::
	msgbox CherrygroveCity_House3_Text_Nature, MSGBOX_NPC
	end

CherrygroveCity_House3_Text_Experience:
	.string "Pokémon gain experience in battle and\n"
	.string "change their form.$"

CherrygroveCity_House3_Text_Nature:
	.string "I heard that each Pokémon has its own\n"
	.string "nature, and it has something to do with\l"
	.string "Pokémon stats!$"
