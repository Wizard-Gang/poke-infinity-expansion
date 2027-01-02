Fernhollow_House_MapScripts::
	.byte 0

Fernhollow_House_EventScript_Mapmaker::
	msgbox Fernhollow_House_Text_Mapmaker, MSGBOX_NPC
	end

Fernhollow_House_EventScript_Child::
	msgbox Fernhollow_House_Text_Child, MSGBOX_NPC
	end

Fernhollow_House_Text_Mapmaker:
	.string "I have drawn Hushwood eleven times,\n"
	.string "and every map came out different.\p"
	.string "The oak in the eastern hollow is on\n"
	.string "all of them. Something green\l"
	.string "glitters at its roots.$"

Fernhollow_House_Text_Child:
	.string "Mister says I may color in the\n"
	.string "trees. There are so many trees.$"
