SandgemTown_AssistantsHouse_1F_MapScripts::
	.byte 0

SandgemTown_AssistantsHouse_1F_EventScript_ExpertM::
	lockall
	faceplayer
	msgbox SandgemTown_AssistantsHouse_1F_Text_RowanIsBack, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

SandgemTown_AssistantsHouse_1F_EventScript_Twin::
	lockall
	faceplayer
	goto SandgemTown_AssistantsHouse_1F_EventScript_SameAsMyBigSibling

SandgemTown_AssistantsHouse_1F_EventScript_SameAsMyBigSibling:
	checkplayergender
	goto_if_eq VAR_RESULT, MALE, SandgemTown_AssistantsHouse_1F_EventScript_SameAsMyBigSister
	goto_if_eq VAR_RESULT, FEMALE, SandgemTown_AssistantsHouse_1F_EventScript_SameAsMyBigBrother
	end

SandgemTown_AssistantsHouse_1F_EventScript_SameAsMyBigSister:
	msgbox SandgemTown_AssistantsHouse_1F_Text_SameAsMyBigSister, MSGBOX_DEFAULT
	goto SandgemTown_AssistantsHouse_1F_EventScript_CloseMessageSameAsMyBigSibling

SandgemTown_AssistantsHouse_1F_EventScript_CloseMessageSameAsMyBigSibling:
	closemessage
	releaseall
	end

SandgemTown_AssistantsHouse_1F_EventScript_SameAsMyBigBrother:
	msgbox SandgemTown_AssistantsHouse_1F_Text_SameAsMyBigBrother, MSGBOX_DEFAULT
	goto SandgemTown_AssistantsHouse_1F_EventScript_CloseMessageSameAsMyBigSibling

SandgemTown_AssistantsHouse_1F_Text_RowanIsBack:
	.string "Ah, so that Rowan fellow is back?\n"
	.string "He’s quite the remarkable man.\p"
	.string "He’s been studying Pokémon since way,\n"
	.string "way back.\p"
	.string "My son and grandchild help Rowan\n"
	.string "with his studies now.$"

SandgemTown_AssistantsHouse_1F_Text_SameAsMyBigSister:
	.string "Who are you?\p"
	.string "...\p"
	.string "Oh...\n"
	.string "You’re {PLAYER}?\p"
	.string "Hey, you’re doing that Pokédex thingy\n"
	.string "for the professor!\p"
	.string "Wow! That’s the same as my big\n"
	.string "sister! Go for it!$"

SandgemTown_AssistantsHouse_1F_Text_SameAsMyBigBrother:
	.string "Who are you?\p"
	.string "...\p"
	.string "Oh...\n"
	.string "You’re {PLAYER}?\p"
	.string "You’re doing that Pokédex thingy\n"
	.string "for the professor!\p"
	.string "Wow! That’s the same as my big\n"
	.string "brother! Go for it!$"
