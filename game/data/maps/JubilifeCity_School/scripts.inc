JubilifeCity_School_MapScripts::
	.byte 0

JubilifeCity_School_EventScript_Teacher::
	msgbox JubilifeCity_School_Text_Teacher, MSGBOX_NPC
	end

JubilifeCity_School_EventScript_Pupil::
	msgbox JubilifeCity_School_Text_Pupil, MSGBOX_NPC
	end

JubilifeCity_School_Text_Teacher:
	.string "Today we learn that a sleeping Pokémon\n"
	.string "is not being lazy.$"

JubilifeCity_School_Text_Pupil:
	.string "I wrote my type chart on my hand.\n"
	.string "Then I washed my hands.$"
