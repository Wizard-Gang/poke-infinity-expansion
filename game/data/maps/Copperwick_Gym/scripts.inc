@ The song of the town's bell has three notes: high, low, middle. Each right note silences one pair
@ of rods in VAR_COPPERWICK_GYM_SONG, and a wrong one starts the song again. All plates are in the
@ hall below the rods, so no note can shut the player in.
Copperwick_Gym_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, Copperwick_Gym_OnTransition
	map_script MAP_SCRIPT_ON_LOAD, Copperwick_Gym_OnLoad
	.byte 0

@ A song that was not finished starts again. A finished one stays.
Copperwick_Gym_OnTransition:
	call_if_lt VAR_COPPERWICK_GYM_SONG, 3, Copperwick_Gym_EventScript_ForgetSong
	end

Copperwick_Gym_EventScript_ForgetSong:
	setvar VAR_COPPERWICK_GYM_SONG, 0
	return

Copperwick_Gym_OnLoad:
	call Copperwick_Gym_EventScript_DrawSong
	end

Copperwick_Gym_EventScript_DrawSong:
	call_if_ge VAR_COPPERWICK_GYM_SONG, 1, Copperwick_Gym_EventScript_SilenceFirstRods
	call_if_ge VAR_COPPERWICK_GYM_SONG, 2, Copperwick_Gym_EventScript_SilenceSecondRods
	call_if_ge VAR_COPPERWICK_GYM_SONG, 3, Copperwick_Gym_EventScript_SilenceThirdRods
	return

Copperwick_Gym_EventScript_SilenceFirstRods:
	setmetatile 12, 17, METATILE_MauvilleGym_PressedSwitch, FALSE
	setmetatile 6, 13, METATILE_MauvilleGym_GreenBeamH1_Off, FALSE
	setmetatile 7, 13, METATILE_MauvilleGym_GreenBeamH2_Off, FALSE
	setmetatile 6, 14, METATILE_MauvilleGym_GreenBeamH3_Off, FALSE
	setmetatile 7, 14, METATILE_MauvilleGym_GreenBeamH4_Off, FALSE
	return

Copperwick_Gym_EventScript_SilenceSecondRods:
	setmetatile 1, 20, METATILE_MauvilleGym_PressedSwitch, FALSE
	setmetatile 6, 10, METATILE_MauvilleGym_GreenBeamH1_Off, FALSE
	setmetatile 7, 10, METATILE_MauvilleGym_GreenBeamH2_Off, FALSE
	setmetatile 6, 11, METATILE_MauvilleGym_GreenBeamH3_Off, FALSE
	setmetatile 7, 11, METATILE_MauvilleGym_GreenBeamH4_Off, FALSE
	return

Copperwick_Gym_EventScript_SilenceThirdRods:
	setmetatile 12, 22, METATILE_MauvilleGym_PressedSwitch, FALSE
	setmetatile 6, 6, METATILE_MauvilleGym_GreenBeamH1_Off, FALSE
	setmetatile 7, 6, METATILE_MauvilleGym_GreenBeamH2_Off, FALSE
	setmetatile 6, 7, METATILE_MauvilleGym_GreenBeamH3_Off, FALSE
	setmetatile 7, 7, METATILE_MauvilleGym_GreenBeamH4_Off, FALSE
	return

@ Only the first note can be taken back, because a wrong plate after the second one is down already.
Copperwick_Gym_EventScript_FirstRodsHumAgain:
	setmetatile 12, 17, METATILE_MauvilleGym_RaisedSwitch, FALSE
	setmetatile 6, 13, METATILE_MauvilleGym_GreenBeamH1_On, FALSE
	setmetatile 7, 13, METATILE_MauvilleGym_GreenBeamH2_On, FALSE
	setmetatile 6, 14, METATILE_MauvilleGym_GreenBeamH3_On, TRUE
	setmetatile 7, 14, METATILE_MauvilleGym_GreenBeamH4_On, TRUE
	return

Copperwick_Gym_EventScript_HighPlate::
	lockall
	goto_if_ge VAR_COPPERWICK_GYM_SONG, 1, Copperwick_Gym_EventScript_PlateIsDown
	setvar VAR_COPPERWICK_GYM_SONG, 1
	playse SE_NOTE_C_HIGH
	waitse
	msgbox Copperwick_Gym_Text_HighNote, MSGBOX_DEFAULT
	goto Copperwick_Gym_EventScript_RightNote

Copperwick_Gym_EventScript_LowPlate::
	lockall
	goto_if_ge VAR_COPPERWICK_GYM_SONG, 2, Copperwick_Gym_EventScript_PlateIsDown
	playse SE_NOTE_C
	waitse
	msgbox Copperwick_Gym_Text_LowNote, MSGBOX_DEFAULT
	goto_if_eq VAR_COPPERWICK_GYM_SONG, 0, Copperwick_Gym_EventScript_WrongNote
	setvar VAR_COPPERWICK_GYM_SONG, 2
	goto Copperwick_Gym_EventScript_RightNote

Copperwick_Gym_EventScript_MiddlePlate::
	lockall
	goto_if_ge VAR_COPPERWICK_GYM_SONG, 3, Copperwick_Gym_EventScript_PlateIsDown
	playse SE_NOTE_F
	waitse
	msgbox Copperwick_Gym_Text_MiddleNote, MSGBOX_DEFAULT
	goto_if_lt VAR_COPPERWICK_GYM_SONG, 2, Copperwick_Gym_EventScript_WrongNote
	setvar VAR_COPPERWICK_GYM_SONG, 3
	goto Copperwick_Gym_EventScript_RightNote

Copperwick_Gym_EventScript_RightNote:
	call Copperwick_Gym_EventScript_DrawSong
	special DrawWholeMapView
	playse SE_UNLOCK
	waitse
	call_if_lt VAR_COPPERWICK_GYM_SONG, 3, Copperwick_Gym_EventScript_RodsFellSilent
	call_if_eq VAR_COPPERWICK_GYM_SONG, 3, Copperwick_Gym_EventScript_SongIsComplete
	closemessage
	releaseall
	end

Copperwick_Gym_EventScript_RodsFellSilent:
	msgbox Copperwick_Gym_Text_RodsFellSilent, MSGBOX_DEFAULT
	return

Copperwick_Gym_EventScript_SongIsComplete:
	msgbox Copperwick_Gym_Text_SongIsComplete, MSGBOX_DEFAULT
	return

Copperwick_Gym_EventScript_WrongNote:
	call Copperwick_Gym_EventScript_StartSongAgain
	special DrawWholeMapView
	playse SE_FAILURE
	waitse
	msgbox Copperwick_Gym_Text_WrongNote, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

Copperwick_Gym_EventScript_StartSongAgain::
	call_if_eq VAR_COPPERWICK_GYM_SONG, 1, Copperwick_Gym_EventScript_FirstRodsHumAgain
	setvar VAR_COPPERWICK_GYM_SONG, 0
	return

Copperwick_Gym_EventScript_PlateIsDown:
	releaseall
	end

Copperwick_Gym_Text_HighNote:
	.string "The plate sinks.\n"
	.string "A high note rings out!$"

Copperwick_Gym_Text_LowNote:
	.string "The plate sinks.\n"
	.string "A low note rings out!$"

Copperwick_Gym_Text_MiddleNote:
	.string "The plate sinks.\n"
	.string "A middle note rings out!$"

Copperwick_Gym_Text_RodsFellSilent:
	.string "A pair of rods falls silent.$"

Copperwick_Gym_Text_SongIsComplete:
	.string "The bell’s song is complete!\n"
	.string "The last rods fall silent.$"

Copperwick_Gym_Text_WrongNote:
	.string "The note clashes with the song.\n"
	.string "All the rods are humming.$"

Copperwick_Gym_EventScript_Guide::
	msgbox Copperwick_Gym_Text_Guide, MSGBOX_NPC
	end

Copperwick_Gym_Text_Guide:
	.string "Steel shrugs off most blows. Fire\n"
	.string "is how we shape it here.\p"
	.string "Those rods only fall silent for the\n"
	.string "song of our bell.\p"
	.string "Three plates, three notes, each one\n"
	.string "once. Ask the two in the hall.$"

Copperwick_Gym_EventScript_Bram::
	trainerbattle_single TRAINER_SINNOH_WORKER_BRAM, Copperwick_Gym_Text_BramIntro, Copperwick_Gym_Text_BramLose
	msgbox Copperwick_Gym_Text_BramAfter, MSGBOX_AUTOCLOSE
	end

Copperwick_Gym_Text_BramIntro:
	.string "Mind the plates! And mind my Aron,\n"
	.string "it eats the scraps!$"

Copperwick_Gym_Text_BramLose:
	.string "It swallowed its pride.$"

Copperwick_Gym_Text_BramAfter:
	.string "The plates play the song of our\n"
	.string "bell. It starts on the high note.$"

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
	.string "I hum the bell’s song all day. It\n"
	.string "ends on the middle note.$"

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
	msgbox Copperwick_Gym_Text_GarrickRope, MSGBOX_DEFAULT
	call_if_lt VAR_FERNHOLLOW_STATE, 3, Copperwick_Gym_EventScript_GarrickFernhollow
	msgbox Copperwick_Gym_Text_GarrickAfter, MSGBOX_DEFAULT
	release
	end

@ A player with a full Bag may come back for the TM after the bell of Fernhollow rings again.
Copperwick_Gym_EventScript_GarrickFernhollow:
	msgbox Copperwick_Gym_Text_GarrickFernhollow, MSGBOX_DEFAULT
	return

Copperwick_Gym_Text_GarrickIntro:
	.string "I am Garrick. Maren cast our bell,\n"
	.string "and I poured the bronze for it.\p"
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

Copperwick_Gym_Text_GarrickRope:
	.string "One more thing. Pip blames his knot,\n"
	.string "but I saw the rope on that cart.\p"
	.string "It did not slip. It was cut.$"

Copperwick_Gym_Text_GarrickFernhollow:
	.string "And when the wind is right, I can\n"
	.string "hear the bell of Fernhollow.\p"
	.string "It has gone quiet, too.$"

Copperwick_Gym_Text_GarrickAfter:
	.string "Seven more towns keep a bell. Listen\n"
	.string "for them on your way.$"
