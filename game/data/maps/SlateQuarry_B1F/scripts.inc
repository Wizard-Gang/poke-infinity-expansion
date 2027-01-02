SlateQuarry_B1F_MapScripts::
	.byte 0

SlateQuarry_B1F_EventScript_Digger::
	msgbox SlateQuarry_B1F_Text_Digger, MSGBOX_NPC
	end

SlateQuarry_B1F_Text_Digger:
	.string "The good seam is one floor down.\n"
	.string "Mind the ladder.$"

SlateQuarry_B1F_EventScript_Bram::
	trainerbattle_single TRAINER_SINNOH_BRAM, SlateQuarry_B1F_Text_BramIntro, SlateQuarry_B1F_Text_BramLose
	msgbox SlateQuarry_B1F_Text_BramAfter, MSGBOX_AUTOCLOSE
	end

SlateQuarry_B1F_Text_BramIntro:
	.string "Lunch break! That means battles!$"

SlateQuarry_B1F_Text_BramLose:
	.string "And now I am hungry again.$"

SlateQuarry_B1F_Text_BramAfter:
	.string "Marl, our Gym Leader, used to dig\n"
	.string "right where you are standing.$"
