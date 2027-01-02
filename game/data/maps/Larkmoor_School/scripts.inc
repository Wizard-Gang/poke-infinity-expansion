Larkmoor_School_MapScripts::
	.byte 0

Larkmoor_School_EventScript_Teacher::
	msgbox Larkmoor_School_Text_Teacher, MSGBOX_NPC
	end

Larkmoor_School_EventScript_Pupil::
	msgbox Larkmoor_School_Text_Pupil, MSGBOX_NPC
	end

Larkmoor_School_Text_Teacher:
	.string "Today we learn that a sleeping Pokémon\n"
	.string "is not being lazy.$"

Larkmoor_School_Text_Pupil:
	.string "I wrote my type chart on my hand.\n"
	.string "Then I washed my hands.$"
