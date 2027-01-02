NewBarkTown_House1_2F_MapScripts::
	.byte 0

NewBarkTown_House1_2F_EventScript_PC::
	lockall
	playse SE_PC_ON
	msgbox NewBarkTown_House1_2F_Text_Mailbox, MSGBOX_DEFAULT
	checkplayergender
	goto_if_eq VAR_RESULT, FEMALE, NewBarkTown_House1_2F_EventScript_MailFromEthan
	msgbox NewBarkTown_House1_2F_Text_ReadLyra, MSGBOX_YESNO
	goto_if_ne VAR_RESULT, YES, NewBarkTown_House1_2F_EventScript_PCOff
	msgbox NewBarkTown_House1_2F_Text_MailFromLyra, MSGBOX_DEFAULT
	goto NewBarkTown_House1_2F_EventScript_PCOff

NewBarkTown_House1_2F_EventScript_MailFromEthan:
	msgbox NewBarkTown_House1_2F_Text_ReadEthan, MSGBOX_YESNO
	goto_if_ne VAR_RESULT, YES, NewBarkTown_House1_2F_EventScript_PCOff
	msgbox NewBarkTown_House1_2F_Text_MailFromEthan, MSGBOX_DEFAULT
NewBarkTown_House1_2F_EventScript_PCOff:
	closemessage
	playse SE_PC_OFF
	releaseall
	end

NewBarkTown_House1_2F_EventScript_Wii::
	msgbox NewBarkTown_House1_2F_Text_Wii, MSGBOX_SIGN
	end

NewBarkTown_House1_2F_Text_Mailbox:
	.string "{PLAYER} booted up the PC and\n"
	.string "checked the Mailbox!$"

NewBarkTown_House1_2F_Text_ReadLyra:
	.string "There is one Mail, from Lyra.\n"
	.string "Do you want to read it?$"

NewBarkTown_House1_2F_Text_ReadEthan:
	.string "There is one Mail, from Ethan.\n"
	.string "Do you want to read it?$"

NewBarkTown_House1_2F_Text_MailFromLyra:
	.string "Hi, {PLAYER}!\p"
	.string "Marill and I were out the whole day\n"
	.string "again. Being with Pokémon is the best!\p"
	.string "I hope you get a partner soon, too.\n"
	.string "Then we can all play together!\p"
	.string "From Lyra$"

NewBarkTown_House1_2F_Text_MailFromEthan:
	.string "Hey, {PLAYER}!\p"
	.string "Marill and I ran around outside all\n"
	.string "day. I just love Pokémon!\p"
	.string "You should get a partner, too. Then\n"
	.string "we can go out together!\p"
	.string "From Ethan$"

NewBarkTown_House1_2F_Text_Wii:
	.string "It’s a Wii!\p"
	.string "Wii is huge in Johto, too!$"
