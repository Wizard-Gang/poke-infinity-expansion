OreburghCity_Museum_MapScripts::
	.byte 0

OreburghCity_Museum_EventScript_Curator::
	msgbox OreburghCity_Museum_Text_Curator, MSGBOX_NPC
	end

OreburghCity_Museum_EventScript_Visitor::
	msgbox OreburghCity_Museum_Text_Visitor, MSGBOX_NPC
	end

OreburghCity_Museum_Text_Curator:
	.string "Every stone here has a label with the\n"
	.string "name of the miner who found it.$"

OreburghCity_Museum_Text_Visitor:
	.string "My grandmother found the gray one.\n"
	.string "They are all gray, but I know which.$"
