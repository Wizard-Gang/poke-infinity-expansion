Gullwater_MapScripts::
	.byte 0

Gullwater_EventScript_Nils::
	trainerbattle_single TRAINER_SINNOH_SWIMMER_NILS, Gullwater_Text_NilsIntro, Gullwater_Text_NilsDefeat
	msgbox Gullwater_Text_NilsPostBattle, MSGBOX_AUTOCLOSE
	end

Gullwater_EventScript_Maris::
	trainerbattle_single TRAINER_SINNOH_SWIMMER_MARIS, Gullwater_Text_MarisIntro, Gullwater_Text_MarisDefeat
	msgbox Gullwater_Text_MarisPostBattle, MSGBOX_AUTOCLOSE
	end

Gullwater_EventScript_Tobiah::
	trainerbattle_single TRAINER_SINNOH_SAILOR_TOBIAH, Gullwater_Text_TobiahIntro, Gullwater_Text_TobiahDefeat
	msgbox Gullwater_Text_TobiahPostBattle, MSGBOX_AUTOCLOSE
	end

Gullwater_EventScript_Wendel::
	trainerbattle_single TRAINER_SINNOH_FISHERMAN_WENDEL, Gullwater_Text_WendelIntro, Gullwater_Text_WendelDefeat
	msgbox Gullwater_Text_WendelPostBattle, MSGBOX_AUTOCLOSE
	end

Gullwater_EventScript_Watcher::
	msgbox Gullwater_Text_Watcher, MSGBOX_NPC
	end

Gullwater_EventScript_Sign::
	msgbox Gullwater_Text_Sign, MSGBOX_SIGN
	end

Gullwater_Text_NilsIntro:
	.string "I’m swimming to the marsh and back\n"
	.string "before lunch!$"

Gullwater_Text_NilsDefeat:
	.string "Well, there goes my lead.$"

Gullwater_Text_NilsPostBattle:
	.string "The Pelipper on the big islet have\n"
	.string "stopped calling. It’s as if somebody\l"
	.string "told them to hush.$"

Gullwater_Text_MarisIntro:
	.string "The water’s warm where the marsh\n"
	.string "runs into it. Come in!$"

Gullwater_Text_MarisDefeat:
	.string "Brrr! Now I’ve got cold feet.$"

Gullwater_Text_MarisPostBattle:
	.string "Something silver flashed past me\n"
	.string "near the shore. It had the saddest\l"
	.string "face!$"

Gullwater_Text_TobiahIntro:
	.string "I ran aground here in the dark.\n"
	.string "Battle me while I wait for the tide!$"

Gullwater_Text_TobiahDefeat:
	.string "Sunk on dry land!$"

Gullwater_Text_TobiahPostBattle:
	.string "A gray boat without a lamp cut right\n"
	.string "across my bow. I dodged it and hit\l"
	.string "this bank.$"

Gullwater_Text_WendelIntro:
	.string "The best fish bite where the salt\n"
	.string "water ends. So do the best Trainers!$"

Gullwater_Text_WendelDefeat:
	.string "You’ve cut my line!$"

Gullwater_Text_WendelPostBattle:
	.string "In the marsh there’s a mere so still\n"
	.string "that you could mistake it for glass.\l"
	.string "That’s the place to fish.$"

Gullwater_Text_Watcher:
	.string "See that gray wall ahead? That’s\n"
	.string "Mistfen. It’s been like that since\l"
	.string "the Fog Bell fell silent.\p"
	.string "A gray boat landed here at night.\n"
	.string "Its crew walked into the fog and\l"
	.string "never lit a lamp.$"

Gullwater_Text_Sign:
	.string "Gullwater\p"
	.string "East: Mistfen and Stillwater\n"
	.string "West: Saltmere, by sea$"
