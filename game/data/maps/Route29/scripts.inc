Route29_MapScripts::
	.byte 0

Route29_EventScript_TimeOfDay::
	lock
	faceplayer
	gettimeofday
	goto_if_eq VAR_0x8000, TIME_MORNING, Route29_EventScript_WaitsForDay
	goto_if_eq VAR_0x8000, TIME_DAY, Route29_EventScript_WaitsForNight
	msgbox Route29_Text_WaitsForMorning, MSGBOX_DEFAULT
	release
	end

Route29_EventScript_WaitsForDay:
	msgbox Route29_Text_WaitsForDay, MSGBOX_DEFAULT
	release
	end

Route29_EventScript_WaitsForNight:
	msgbox Route29_Text_WaitsForNight, MSGBOX_DEFAULT
	release
	end

Route29_EventScript_TallGrass::
	msgbox Route29_Text_TallGrass, MSGBOX_NPC
	end

Route29_EventScript_Saved::
	msgbox Route29_Text_Saved, MSGBOX_NPC
	end

Route29_EventScript_Ledges::
	msgbox Route29_Text_Ledges, MSGBOX_NPC
	end

Route29_EventScript_WestSign::
	msgbox Route29_Text_WestSign, MSGBOX_SIGN
	end

Route29_EventScript_EastSign::
	msgbox Route29_Text_EastSign, MSGBOX_SIGN
	end

Route29_Text_WaitsForDay:
	.string "I’m waiting for Pokémon that appear\n"
	.string "only in the daytime.$"

Route29_Text_WaitsForNight:
	.string "I’m waiting for Pokémon that appear\n"
	.string "only at night.$"

Route29_Text_WaitsForMorning:
	.string "I’m waiting for Pokémon that appear\n"
	.string "only in the morning.$"

Route29_Text_TallGrass:
	.string "Hey, how are your Pokémon?\p"
	.string "If they’re weak and not ready for\n"
	.string "battle, keep out of the tall grass.$"

Route29_Text_Saved:
	.string "I wanted to take a break, so I saved to\n"
	.string "record my progress.$"

Route29_Text_Ledges:
	.string "Do you see those ledges? It’s scary to\n"
	.string "jump off them.\p"
	.string "But you can go to New Bark Town\n"
	.string "without walking through tall grass.$"

Route29_Text_WestSign:
	.string "Rt. 29\n"
	.string "East to New Bark Town$"

Route29_Text_EastSign:
	.string "Rt. 29\n"
	.string "West to Cherrygrove City$"
