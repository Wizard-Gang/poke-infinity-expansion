NewBarkTown_House1_2F_MapScripts::
	.byte 0

NewBarkTown_House1_2F_EventScript_PC::
	lockall
	playse SE_PC_ON
	msgbox NewBarkTown_House1_2F_Text_Mailbox, MSGBOX_DEFAULT
	msgbox NewBarkTown_House1_2F_Text_NoMail, MSGBOX_DEFAULT
	releaseall
	end

NewBarkTown_House1_2F_EventScript_Wii::
	msgbox NewBarkTown_House1_2F_Text_Wii, MSGBOX_SIGN
	end

NewBarkTown_House1_2F_Text_Mailbox:
	.string "{PLAYER} booted up the PC and\n"
	.string "checked the Mailbox!$"

NewBarkTown_House1_2F_Text_NoMail:
	.string "There is no Mail...$"

NewBarkTown_House1_2F_Text_Wii:
	.string "It’s a Wii!\p"
	.string "Wii is huge in Johto, too!$"
