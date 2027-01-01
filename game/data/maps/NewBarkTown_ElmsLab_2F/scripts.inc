NewBarkTown_ElmsLab_2F_MapScripts::
	.byte 0

NewBarkTown_ElmsLab_2F_EventScript_ElmsWife::
	msgbox NewBarkTown_ElmsLab_2F_Text_ElmsWife, MSGBOX_NPC
	end

NewBarkTown_ElmsLab_2F_EventScript_ElmsSon::
	msgbox NewBarkTown_ElmsLab_2F_Text_ElmsSon, MSGBOX_NPC
	end

NewBarkTown_ElmsLab_2F_Text_ElmsWife:
	.string "Hi, {PLAYER}!\p"
	.string "My husband’s always so busy--I hope\n"
	.string "he’s OK.\p"
	.string "When he’s caught up in his Pokémon\n"
	.string "research, he even forgets to eat.$"

NewBarkTown_ElmsLab_2F_Text_ElmsSon:
	.string "When I grow up, I’m going to help my dad!\p"
	.string "I’m going to be a great Pokémon\n"
	.string "Professor!$"
