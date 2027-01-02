SproutTower_3F_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, SproutTower_3F_OnTransition
	.byte 0

SproutTower_3F_OnTransition:
	call_if_ne VAR_SPROUT_TOWER_STATE, 0, SproutTower_3F_EventScript_HideRival
	end

SproutTower_3F_EventScript_HideRival:
	setflag FLAG_TEMP_11
	return

SproutTower_3F_EventScript_RivalAndElder::
	lockall
	setvar VAR_SPROUT_TOWER_STATE, 1
	applymovement LOCALID_PLAYER, SproutTower_3F_Movement_Notices
	waitmovement 0
	applymovement LOCALID_SPROUT_TOWER_ELDER, SproutTower_3F_Movement_ElderNods
	waitmovement 0
	msgbox SproutTower_3F_Text_ElderToRival, MSGBOX_DEFAULT
	closemessage
	delay 30
	playbgm MUS_RG_RIVAL_EXIT, FALSE
	applymovement LOCALID_SPROUT_TOWER_RIVAL, SproutTower_3F_Movement_RivalTurns
	waitmovement 0
	msgbox SproutTower_3F_Text_RivalNoMatch, MSGBOX_DEFAULT
	closemessage
	delay 30
	msgbox SproutTower_3F_Text_RivalEscapeRope, MSGBOX_DEFAULT
	closemessage
	playse SE_EXIT
	applymovement LOCALID_SPROUT_TOWER_RIVAL, SproutTower_3F_Movement_RivalSpins
	waitmovement 0
	removeobject LOCALID_SPROUT_TOWER_RIVAL
	fadedefaultbgm
	releaseall
	end

SproutTower_3F_EventScript_Elder::
	lock
	faceplayer
	goto_if_defeated TRAINER_JOHTO_ELDER_LI, SproutTower_3F_EventScript_ElderBeaten
	msgbox SproutTower_3F_Text_ElderIntro, MSGBOX_DEFAULT
	trainerbattle_no_intro TRAINER_JOHTO_ELDER_LI, SproutTower_3F_Text_ElderDefeat
	msgbox SproutTower_3F_Text_ElderWin, MSGBOX_DEFAULT
SproutTower_3F_EventScript_ElderBeaten:
	msgbox SproutTower_3F_Text_ElderFarewell, MSGBOX_DEFAULT
	release
	end

SproutTower_3F_EventScript_Jin::
	trainerbattle_single TRAINER_JOHTO_SAGE_JIN, SproutTower_3F_Text_JinIntro, SproutTower_3F_Text_JinDefeat
	msgbox SproutTower_3F_Text_JinPost, MSGBOX_AUTOCLOSE
	end

SproutTower_3F_EventScript_Neal::
	trainerbattle_single TRAINER_JOHTO_SAGE_NEAL, SproutTower_3F_Text_NealIntro, SproutTower_3F_Text_NealDefeat
	msgbox SproutTower_3F_Text_NealPost, MSGBOX_AUTOCLOSE
	end

SproutTower_3F_EventScript_Troy::
	trainerbattle_single TRAINER_JOHTO_SAGE_TROY, SproutTower_3F_Text_TroyIntro, SproutTower_3F_Text_TroyDefeat
	msgbox SproutTower_3F_Text_TroyPost, MSGBOX_AUTOCLOSE
	end

SproutTower_3F_Movement_Notices:
	emote_exclamation_mark
	delay_16
	step_end

SproutTower_3F_Movement_ElderNods:
	walk_in_place_down
	walk_in_place_down
	step_end

SproutTower_3F_Movement_RivalTurns:
	walk_down
	step_end

SproutTower_3F_Movement_RivalSpins:
	face_left
	face_left
	face_left
	face_left
	face_up
	face_up
	face_up
	face_up
	face_right
	face_right
	face_right
	face_right
	face_down
	face_down
	face_down
	face_down
	face_left
	face_left
	face_up
	face_up
	face_right
	face_right
	face_down
	face_down
	face_left
	face_left
	face_up
	face_up
	face_right
	face_right
	face_down
	face_down
	face_left
	face_up
	face_right
	face_down
	face_left
	face_up
	face_right
	face_down
	face_left
	face_up
	step_end

SproutTower_3F_Text_ElderToRival:
	.string "Elder: You showed us what you’ve got,\n"
	.string "and it is indeed good...\p"
	.string "Take this Technical Machine.\p"
	.string "However, you should care more about\n"
	.string "your Pokémon.\p"
	.string "The way you treat your Pokémon can be\n"
	.string "too harsh...\p"
	.string "Remember, Pokémon are not tools of\n"
	.string "war...$"

SproutTower_3F_Text_RivalNoMatch:
	.string "{RIVAL}: ...\p"
	.string "...Humph! He calls himself the Elder, but\n"
	.string "he was no match for me.\p"
	.string "Sure enough, those who lecture how you\n"
	.string "should be “nice” to Pokémon... They\l"
	.string "cannot defeat me.\p"
	.string "All I care about are strong Pokémon\n"
	.string "that win every time.\p"
	.string "The rest of them don’t mean anything\n"
	.string "to me.$"

SproutTower_3F_Text_RivalEscapeRope:
	.string "{RIVAL} used an Escape Rope!$"

SproutTower_3F_Text_ElderIntro:
	.string "So good of you to come here!\p"
	.string "Sprout Tower is a place of training.\n"
	.string "People and Pokémon test their bonds to\l"
	.string "build a bright future together. I am\l"
	.string "the final test.\p"
	.string "Allow me to check the ties between you\n"
	.string "and your Pokémon!$"

SproutTower_3F_Text_ElderDefeat:
	.string "Ah, excellent!$"

SproutTower_3F_Text_ElderWin:
	.string "Hmmm... The way you battle is quite\n"
	.string "elegant.\p"
	.string "You should be able to stand up to\n"
	.string "Falkner.$"

SproutTower_3F_Text_ElderFarewell:
	.string "I hope you learn and grow from your\n"
	.string "journey.$"

SproutTower_3F_Text_JinIntro:
	.string "I train to find enlightenment in\n"
	.string "Pokémon!$"

SproutTower_3F_Text_JinDefeat:
	.string "This little squirt sure made me hurt!$"

SproutTower_3F_Text_JinPost:
	.string "As Pokémon grow stronger, so does the\n"
	.string "Trainer.\p"
	.string "No, wait. As the Trainer grows stronger,\n"
	.string "so do the Pokémon.$"

SproutTower_3F_Text_NealIntro:
	.string "The Elder’s TM lights even pitch-black\n"
	.string "darkness.$"

SproutTower_3F_Text_NealDefeat:
	.string "It is my head that is bright!$"

SproutTower_3F_Text_NealPost:
	.string "Let there be light on your journey.$"

SproutTower_3F_Text_TroyIntro:
	.string "Let me see how much you trust your\n"
	.string "Pokémon.$"

SproutTower_3F_Text_TroyDefeat:
	.string "Yes, your trust is real!$"

SproutTower_3F_Text_TroyPost:
	.string "It is not far to the Elder.$"
