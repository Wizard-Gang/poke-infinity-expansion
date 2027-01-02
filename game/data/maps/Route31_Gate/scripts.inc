Route31_Gate_MapScripts::
	.byte 0

Route31_Gate_EventScript_Guard::
	msgbox Route31_Gate_Text_Guard, MSGBOX_NPC
	end

Route31_Gate_Text_Guard:
	.string "You must be an adventuring Trainer. Did\n"
	.string "you challenge the Pokémon Gym yet?$"
