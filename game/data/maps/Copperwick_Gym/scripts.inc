Copperwick_Gym_MapScripts::
	.byte 0

Copperwick_Gym_EventScript_Guide::
	msgbox Copperwick_Gym_Text_Guide, MSGBOX_NPC
	end

Copperwick_Gym_Text_Guide:
	.string "Steel shrugs off most blows. Fire\n"
	.string "is how we shape it here.$"

Copperwick_Gym_EventScript_Bram::
	trainerbattle_single TRAINER_SINNOH_WORKER_BRAM, Copperwick_Gym_Text_BramIntro, Copperwick_Gym_Text_BramLose
	msgbox Copperwick_Gym_Text_BramAfter, MSGBOX_AUTOCLOSE
	end

Copperwick_Gym_Text_BramIntro:
	.string "Mind the molds! And mind my Aron,\n"
	.string "it eats the scraps!$"

Copperwick_Gym_Text_BramLose:
	.string "It swallowed its pride.$"

Copperwick_Gym_Text_BramAfter:
	.string "Garrick poured his first bell on\n"
	.string "this floor.$"

Copperwick_Gym_EventScript_Wenna::
	trainerbattle_single TRAINER_SINNOH_PICNICKER_WENNA, Copperwick_Gym_Text_WennaIntro, Copperwick_Gym_Text_WennaLose
	msgbox Copperwick_Gym_Text_WennaAfter, MSGBOX_AUTOCLOSE
	end

Copperwick_Gym_Text_WennaIntro:
	.string "I came to hear the bell and stayed\n"
	.string "for the battles!$"

Copperwick_Gym_Text_WennaLose:
	.string "That rang hollow.$"

Copperwick_Gym_Text_WennaAfter:
	.string "Garrick is right behind me.$"

Copperwick_Gym_EventScript_Garrick::
	trainerbattle_single TRAINER_SINNOH_LEADER_GARRICK, Copperwick_Gym_Text_GarrickIntro, Copperwick_Gym_Text_GarrickLose, Copperwick_Gym_EventScript_GarrickDefeated, NO_MUSIC
	goto_if_unset FLAG_RECEIVED_COPPERWICK_GYM_TM, Copperwick_Gym_EventScript_GiveTM
	msgbox Copperwick_Gym_Text_GarrickAfter, MSGBOX_DEFAULT
	release
	end

Copperwick_Gym_EventScript_GarrickDefeated::
	message Copperwick_Gym_Text_ReceivedBadge
	waitmessage
	call Common_EventScript_PlayGymBadgeFanfare
	setflag FLAG_SINNOH_BADGE01_GET
	settrainerflag TRAINER_SINNOH_WORKER_BRAM
	settrainerflag TRAINER_SINNOH_PICNICKER_WENNA
	msgbox Copperwick_Gym_Text_BadgeInfo, MSGBOX_DEFAULT
	goto Copperwick_Gym_EventScript_GiveTM

Copperwick_Gym_EventScript_GiveTM:
	giveitem ITEM_TM_STEEL_WING
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	setflag FLAG_RECEIVED_COPPERWICK_GYM_TM
	msgbox Copperwick_Gym_Text_GarrickAfter, MSGBOX_DEFAULT
	release
	end

Copperwick_Gym_Text_GarrickIntro:
	.string "I am Garrick. I poured the bell that\n"
	.string "hangs over this town.\p"
	.string "Metal shows its flaws when you\n"
	.string "strike it. Let us strike yours.$"

Copperwick_Gym_Text_GarrickLose:
	.string "A clear note. Not one crack.$"

Copperwick_Gym_Text_ReceivedBadge:
	.string "{PLAYER} received the Chime Badge\n"
	.string "from Garrick.$"

Copperwick_Gym_Text_BadgeInfo:
	.string "Hold it to your ear and tap it. It\n"
	.string "has the same note as our bell.$"

Copperwick_Gym_Text_GarrickAfter:
	.string "Seven more towns keep a bell. Listen\n"
	.string "for them on your way.$"
