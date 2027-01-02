Route31_MapScripts::
	.byte 0

Route31_EventScript_Sleepy::
	msgbox Route31_Text_Sleepy, MSGBOX_NPC
	end

Route31_EventScript_DarkCave::
	msgbox Route31_Text_DarkCave, MSGBOX_NPC
	end

Route31_EventScript_WantsFalkner::
	msgbox Route31_Text_WantsFalkner, MSGBOX_NPC
	end

Route31_EventScript_WestSign::
	msgbox Route31_Text_WestSign, MSGBOX_SIGN
	end

Route31_EventScript_DarkCaveSign::
	msgbox Route31_Text_DarkCaveSign, MSGBOX_SIGN
	end

Route31_EventScript_Wade::
	trainerbattle_single TRAINER_JOHTO_BUG_CATCHER_WADE, Route31_Text_WadeIntro, Route31_Text_WadeDefeat, Route31_EventScript_WadeAfterBattle
	goto_if_unset FLAG_HAS_MATCH_CALL, Route31_EventScript_WadePost
	goto_if_unset FLAG_REGISTERED_WADE, Route31_EventScript_WadeAsksForNumber
Route31_EventScript_WadePost:
	msgbox Route31_Text_WadePost, MSGBOX_AUTOCLOSE
	end

Route31_EventScript_WadeAfterBattle::
	special PlayerFaceTrainerAfterBattle
	waitmovement 0
	goto_if_set FLAG_HAS_MATCH_CALL, Route31_EventScript_WadeAsksForNumber
	release
	end

Route31_EventScript_WadeAsksForNumber:
	msgbox Route31_Text_WadeAsksForNumber, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Route31_EventScript_WadeNoNumber
	setvar VAR_0x8004, TRAINER_JOHTO_BUG_CATCHER_WADE
	special SetMatchCallRegisteredFlag
	playfanfare MUS_REGISTER_MATCH_CALL
	message Route31_Text_WadeRegistered
	waitmessage
	waitfanfare
	msgbox Route31_Text_WadeWillCall, MSGBOX_DEFAULT
	release
	end

Route31_EventScript_WadeNoNumber:
	msgbox Route31_Text_WadeNoNumber, MSGBOX_DEFAULT
	release
	end

Route31_Text_Sleepy:
	.string "...Hnuurg ...Huh?\p"
	.string "I walked too far today looking for\n"
	.string "Pokémon.\p"
	.string "My feet hurt and I’m sleepy...\p"
	.string "If I were a wild Pokémon, I’d be easy to\n"
	.string "catch...\p"
	.string "...Zzzz...$"

Route31_Text_DarkCave:
	.string "Dark Cave...\p"
	.string "If a Pokémon could light it up, I’d\n"
	.string "explore it.$"

Route31_Text_WantsFalkner:
	.string "I found a good Pokémon in Dark Cave.\n"
	.string "I’m going to raise it to take on Falkner.\p"
	.string "He’s the leader of Violet City’s Gym.$"

Route31_Text_WestSign:
	.string "Rt. 31\n"
	.string "West to Violet City$"

Route31_Text_DarkCaveSign:
	.string "Dark Cave$"

Route31_Text_WadeIntro:
	.string "I caught a bunch of Pokémon. Let me\n"
	.string "battle with you!$"

Route31_Text_WadeDefeat:
	.string "Awwwww...$"

Route31_Text_WadePost:
	.string "You can catch Pokémon even if you have\n"
	.string "six with you.\p"
	.string "If you catch one, it’ll go to your Box\n"
	.string "automatically.$"

Route31_Text_WadeAsksForNumber:
	.string "That was fun! I see all kinds of Pokémon\n"
	.string "around here, and I like to talk about\l"
	.string "them.\p"
	.string "Can I have your phone number?$"

Route31_Text_WadeRegistered:
	.string "{PLAYER} saved Wade’s number in the\n"
	.string "Pokégear!$"

Route31_Text_WadeWillCall:
	.string "Thank you! I’ll call when something\n"
	.string "exciting crawls by.$"

Route31_Text_WadeNoNumber:
	.string "I see... I’ll be right here if you want\n"
	.string "to trade numbers later.$"
