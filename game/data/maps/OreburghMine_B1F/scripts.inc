OreburghMine_B1F_MapScripts::
	.byte 0

OreburghMine_B1F_EventScript_Digger::
	msgbox OreburghMine_B1F_Text_Digger, MSGBOX_NPC
	end

OreburghMine_B1F_Text_Digger:
	.string "The good seam is one floor down.\n"
	.string "Mind the ladder.$"

OreburghMine_B1F_EventScript_Bram::
	trainerbattle_single TRAINER_SINNOH_BRAM, OreburghMine_B1F_Text_BramIntro, OreburghMine_B1F_Text_BramLose
	msgbox OreburghMine_B1F_Text_BramAfter, MSGBOX_AUTOCLOSE
	end

OreburghMine_B1F_Text_BramIntro:
	.string "Lunch break! That means battles!$"

OreburghMine_B1F_Text_BramLose:
	.string "And now I am hungry again.$"

OreburghMine_B1F_Text_BramAfter:
	.string "Marl, our Gym Leader, used to dig\n"
	.string "right where you are standing.$"
