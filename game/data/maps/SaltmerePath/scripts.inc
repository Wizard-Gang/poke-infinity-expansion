SaltmerePath_MapScripts::
	.byte 0

SaltmerePath_EventScript_Junie::
	trainerbattle_single TRAINER_SINNOH_LASS_JUNIE, SaltmerePath_Text_JunieIntro, SaltmerePath_Text_JunieDefeat
	msgbox SaltmerePath_Text_JuniePostBattle, MSGBOX_AUTOCLOSE
	end

SaltmerePath_EventScript_Reed::
	trainerbattle_single TRAINER_SINNOH_CAMPER_REED, SaltmerePath_Text_ReedIntro, SaltmerePath_Text_ReedDefeat
	msgbox SaltmerePath_Text_ReedPostBattle, MSGBOX_AUTOCLOSE
	end

SaltmerePath_EventScript_Tarn::
	trainerbattle_single TRAINER_SINNOH_BIRD_KEEPER_TARN, SaltmerePath_Text_TarnIntro, SaltmerePath_Text_TarnDefeat
	msgbox SaltmerePath_Text_TarnPostBattle, MSGBOX_AUTOCLOSE
	end

SaltmerePath_EventScript_Pell::
	trainerbattle_single TRAINER_SINNOH_FISHERMAN_PELL, SaltmerePath_Text_PellIntro, SaltmerePath_Text_PellDefeat
	msgbox SaltmerePath_Text_PellPostBattle, MSGBOX_AUTOCLOSE
	end

SaltmerePath_EventScript_Coralie::
	trainerbattle_single TRAINER_SINNOH_BEAUTY_CORALIE, SaltmerePath_Text_CoralieIntro, SaltmerePath_Text_CoralieDefeat
	msgbox SaltmerePath_Text_CoraliePostBattle, MSGBOX_AUTOCLOSE
	end

SaltmerePath_EventScript_SaltRaker::
	msgbox SaltmerePath_Text_SaltRaker, MSGBOX_NPC
	end

SaltmerePath_EventScript_RouteSign::
	msgbox SaltmerePath_Text_RouteSign, MSGBOX_SIGN
	end

SaltmerePath_Text_JunieIntro:
	.string "Shh! Listen. You can hear the sea\n"
	.string "from here!$"

SaltmerePath_Text_JunieDefeat:
	.string "Oh, I was listening to the waves\n"
	.string "instead of you.$"

SaltmerePath_Text_JuniePostBattle:
	.string "Most days you can hear a bell with\n"
	.string "the waves. Not today, though.$"

SaltmerePath_Text_ReedIntro:
	.string "I’ve camped here three nights and\n"
	.string "nobody has given me a good battle!$"

SaltmerePath_Text_ReedDefeat:
	.string "That was a good battle. Ow.$"

SaltmerePath_Text_ReedPostBattle:
	.string "The grass up here hides Pachirisu.\n"
	.string "They steal my snacks.$"

SaltmerePath_Text_TarnIntro:
	.string "The gulls are circling low. They\n"
	.string "want to see us battle!$"

SaltmerePath_Text_TarnDefeat:
	.string "My birds have had their feathers\n"
	.string "ruffled!$"

SaltmerePath_Text_TarnPostBattle:
	.string "Sea birds rest on the salt pans when\n"
	.string "the tide is out.$"

SaltmerePath_Text_PellIntro:
	.string "No bites all morning. I’ll take a\n"
	.string "battle instead!$"

SaltmerePath_Text_PellDefeat:
	.string "Well, that one got away.$"

SaltmerePath_Text_PellPostBattle:
	.string "Without the bell I never know when\n"
	.string "the tide turns. I’ve lost two hats\l"
	.string "to it.$"

SaltmerePath_Text_CoralieIntro:
	.string "Have you come for the view or for a\n"
	.string "battle? You can have both!$"

SaltmerePath_Text_CoralieDefeat:
	.string "The view is still on my side.$"

SaltmerePath_Text_CoraliePostBattle:
	.string "The cave in this headland leads to\n"
	.string "Saltmere. Keep to the east side of\l"
	.string "it.$"

SaltmerePath_Text_SaltRaker:
	.string "We let the sea into these pans,\n"
	.string "close them and let the sun do the\l"
	.string "rest.\p"
	.string "What stays behind is salt. Saltmere\n"
	.string "has lived on it for three hundred\l"
	.string "years.$"

SaltmerePath_Text_RouteSign:
	.string "Saltmere Path\p"
	.string "South: Saltmere, through Tidebell\n"
	.string "Cave$"
