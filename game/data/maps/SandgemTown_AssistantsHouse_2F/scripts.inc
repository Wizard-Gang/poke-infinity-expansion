SandgemTown_AssistantsHouse_2F_MapScripts::
	.byte 0

SandgemTown_AssistantsHouse_2F_EventScript_PC::
	lockall
	msgbox SandgemTown_AssistantsHouse_2F_Text_PlayerCheckedPCScreen, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

SandgemTown_AssistantsHouse_2F_Text_PlayerCheckedPCScreen:
	.string "{PLAYER} checked the PC screen.\p"
	.string "Adventure Rule No. 1\n"
	.string "The START Button opens the menu!\p"
	.string "Adventure Rule No. 2\n"
	.string "Record your progress with SAVE.\p"
	.string "There is nothing else on here...$"
