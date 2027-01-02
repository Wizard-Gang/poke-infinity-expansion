SandgemTown_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, SandgemTown_OnTransition
	map_script MAP_SCRIPT_ON_FRAME_TABLE, SandgemTown_OnFrame
	.byte 0

SandgemTown_OnTransition:
	checkplayergender
	call_if_eq VAR_RESULT, MALE, SandgemTown_EventScript_AssistantIsDawn
	call_if_eq VAR_RESULT, FEMALE, SandgemTown_EventScript_AssistantIsLucas
	call_if_eq VAR_SANDGEM_TOWN_STATE, 1, SandgemTown_EventScript_SetAssistantPositionExitLab
	end

SandgemTown_EventScript_AssistantIsDawn:
	setvar VAR_OBJ_GFX_ID_0, OBJ_EVENT_GFX_RIVAL_MAY_NORMAL
	return

SandgemTown_EventScript_AssistantIsLucas:
	setvar VAR_OBJ_GFX_ID_0, OBJ_EVENT_GFX_RIVAL_BRENDAN_NORMAL
	return

SandgemTown_OnFrame:
	map_script_2 VAR_SANDGEM_TOWN_STATE, 1, SandgemTown_EventScript_ExitLab
	.2byte 0

SandgemTown_EventScript_Youngster::
	msgbox SandgemTown_Text_PokemonAreSoCool, MSGBOX_NPC
	end

SandgemTown_EventScript_PokemonBreederM::
	msgbox SandgemTown_Text_ItsAPokedexIsntIt, MSGBOX_NPC
	end

SandgemTown_EventScript_PokemonBreederF::
	msgbox SandgemTown_Text_IdBetterSaveThis, MSGBOX_NPC
	end

SandgemTown_EventScript_SignboardPokemonResearchLab::
	msgbox SandgemTown_Text_SignPokemonResearchLab, MSGBOX_SIGN
	end

SandgemTown_EventScript_SignboardAssistantsHouse::
	call Sinnoh_EventScript_BufferAssistantName
	msgbox SandgemTown_Text_SignAssistantsHouse, MSGBOX_SIGN
	end

SandgemTown_EventScript_MapSignpost::
	msgbox SandgemTown_Text_MapSign, MSGBOX_SIGN
	end

SandgemTown_EventScript_SignboardPokemonCenter::
	msgbox SandgemTown_Text_SignPokemonCenter, MSGBOX_SIGN
	end

SandgemTown_EventScript_SignboardPokeMart::
	msgbox SandgemTown_Text_SignPokeMart, MSGBOX_SIGN
	end

SandgemTown_EventScript_AssistantLeadToLab::
	lockall
	applymovement LOCALID_SANDGEM_TOWN_ASSISTANT, SandgemTown_Movement_AssistantNoticePlayer
	waitmovement LOCALID_SANDGEM_TOWN_ASSISTANT
	getplayerxy VAR_0x8004, VAR_0x8005
	goto_if_eq VAR_0x8005, 11, SandgemTown_EventScript_AssistantWalkToPlayerY11
	goto_if_eq VAR_0x8005, 12, SandgemTown_EventScript_AssistantWalkToPlayerY12
	goto_if_eq VAR_0x8005, 13, SandgemTown_EventScript_AssistantWalkToPlayerY13
	goto_if_eq VAR_0x8005, 14, SandgemTown_EventScript_AssistantWalkToPlayerY14
	goto_if_eq VAR_0x8005, 15, SandgemTown_EventScript_AssistantWalkToPlayerY15
	goto_if_eq VAR_0x8005, 16, SandgemTown_EventScript_AssistantWalkToPlayerY16
	end

SandgemTown_EventScript_AssistantWalkToPlayerY11:
	applymovement LOCALID_SANDGEM_TOWN_ASSISTANT, SandgemTown_Movement_AssistantWalkToPlayerY11
	applymovement LOCALID_PLAYER, SandgemTown_Movement_PlayerFaceAssistantY11
	waitmovement LOCALID_SANDGEM_TOWN_ASSISTANT
	waitmovement LOCALID_PLAYER
	goto SandgemTown_EventScript_TheProfessorIsWaiting

SandgemTown_EventScript_TheProfessorIsWaiting:
	checkplayergender
	goto_if_eq VAR_RESULT, MALE, SandgemTown_EventScript_DawnTheProfessorIsWaiting
	goto_if_eq VAR_RESULT, FEMALE, SandgemTown_EventScript_LucasTheProfsWaitingToSeeYou
	end

SandgemTown_EventScript_DawnTheProfessorIsWaiting:
	msgbox SandgemTown_Text_DawnTheProfessorIsWaiting, MSGBOX_DEFAULT
	goto SandgemTown_EventScript_WalkToLab

SandgemTown_EventScript_WalkToLab:
	closemessage
	goto_if_eq VAR_0x8005, 11, SandgemTown_EventScript_WalkToLabY11
	goto_if_eq VAR_0x8005, 12, SandgemTown_EventScript_WalkToLabY12
	goto_if_eq VAR_0x8005, 13, SandgemTown_EventScript_WalkToLabY13
	goto_if_eq VAR_0x8005, 14, SandgemTown_EventScript_WalkToLabY14
	goto_if_eq VAR_0x8005, 15, SandgemTown_EventScript_WalkToLabY15
	goto_if_eq VAR_0x8005, 16, SandgemTown_EventScript_WalkToLabY16
	end

SandgemTown_EventScript_WalkToLabY11:
	applymovement LOCALID_SANDGEM_TOWN_ASSISTANT, SandgemTown_Movement_AssistantWalkToLabY11
	applymovement LOCALID_PLAYER, SandgemTown_Movement_PlayerWalkToLabY11
	waitmovement LOCALID_SANDGEM_TOWN_ASSISTANT
	waitmovement LOCALID_PLAYER
	goto SandgemTown_EventScript_ThisIsOurPokemonResearchLab

SandgemTown_EventScript_ThisIsOurPokemonResearchLab:
	checkplayergender
	goto_if_eq VAR_RESULT, MALE, SandgemTown_EventScript_DawnThisIsItOurLab
	goto_if_eq VAR_RESULT, FEMALE, SandgemTown_EventScript_LucasThisIsItOurLab
	end

SandgemTown_EventScript_DawnThisIsItOurLab:
	msgbox SandgemTown_Text_DawnThisIsItOurLab, MSGBOX_DEFAULT
	goto SandgemTown_EventScript_RivalExitLab

SandgemTown_EventScript_RivalExitLab:
	playse SE_DOOR
	clearflag FLAG_HIDE_SANDGEM_TOWN_RIVAL
	addobject LOCALID_SANDGEM_TOWN_RIVAL
	applymovement LOCALID_SANDGEM_TOWN_RIVAL, SandgemTown_Movement_RivalExitLab
	waitmovement LOCALID_SANDGEM_TOWN_RIVAL
	applymovement LOCALID_SANDGEM_TOWN_RIVAL, SandgemTown_Movement_RivalWalkOnSpotFastSouth
	waitmovement LOCALID_SANDGEM_TOWN_RIVAL
	playse SE_WALL_HIT
	msgbox SandgemTown_Text_BigThud, MSGBOX_DEFAULT
	applymovement LOCALID_SANDGEM_TOWN_RIVAL, SandgemTown_Movement_RivalNoticePlayer
	waitmovement LOCALID_SANDGEM_TOWN_RIVAL
	playbgm MUS_RG_ENCOUNTER_RIVAL, FALSE
	msgbox SandgemTown_Text_OhItsYouPlayer, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PLAYER, SandgemTown_Movement_PlayerWatchRivalLeave
	applymovement LOCALID_SANDGEM_TOWN_ASSISTANT, SandgemTown_Movement_AssistantWatchRivalLeave
	applymovement LOCALID_SANDGEM_TOWN_RIVAL, SandgemTown_Movement_RivalLeave
	waitmovement LOCALID_PLAYER
	waitmovement LOCALID_SANDGEM_TOWN_ASSISTANT
	waitmovement LOCALID_SANDGEM_TOWN_RIVAL
	removeobject LOCALID_SANDGEM_TOWN_RIVAL
	fadedefaultbgm
	checkplayergender
	goto_if_eq VAR_RESULT, MALE, SandgemTown_EventScript_DawnLetsGoInside
	goto_if_eq VAR_RESULT, FEMALE, SandgemTown_EventScript_LucasLetsGoIn
	end

SandgemTown_EventScript_DawnLetsGoInside:
	msgbox SandgemTown_Text_DawnLetsGoInside, MSGBOX_DEFAULT
	goto SandgemTown_EventScript_EnterPokemonResearchLab

SandgemTown_EventScript_EnterPokemonResearchLab:
	closemessage
	applymovement LOCALID_SANDGEM_TOWN_ASSISTANT, SandgemTown_Movement_AssistantEnterLab
	applymovement LOCALID_PLAYER, SandgemTown_Movement_PlayerEnterLab
	waitmovement LOCALID_SANDGEM_TOWN_ASSISTANT
	waitmovement LOCALID_PLAYER
	removeobject LOCALID_SANDGEM_TOWN_ASSISTANT
	setvar VAR_SANDGEM_TOWN_STATE, 1
	fadescreen FADE_TO_BLACK
	warp MAP_SANDGEM_TOWN_LAB, 6, 16
	waitstate
	releaseall
	end

SandgemTown_EventScript_LucasLetsGoIn:
	msgbox SandgemTown_Text_LucasLetsGoIn, MSGBOX_DEFAULT
	goto SandgemTown_EventScript_EnterPokemonResearchLab

SandgemTown_EventScript_LucasThisIsItOurLab:
	msgbox SandgemTown_Text_LucasThisIsItOurLab, MSGBOX_DEFAULT
	goto SandgemTown_EventScript_RivalExitLab

SandgemTown_EventScript_WalkToLabY12:
	applymovement LOCALID_SANDGEM_TOWN_ASSISTANT, SandgemTown_Movement_AssistantWalkToLabY12
	applymovement LOCALID_PLAYER, SandgemTown_Movement_PlayerWalkToLabY12
	waitmovement LOCALID_SANDGEM_TOWN_ASSISTANT
	waitmovement LOCALID_PLAYER
	goto SandgemTown_EventScript_ThisIsOurPokemonResearchLab

SandgemTown_EventScript_WalkToLabY13:
	applymovement LOCALID_SANDGEM_TOWN_ASSISTANT, SandgemTown_Movement_AssistantWalkToLabY13
	applymovement LOCALID_PLAYER, SandgemTown_Movement_PlayerWalkToLabY13
	waitmovement LOCALID_SANDGEM_TOWN_ASSISTANT
	waitmovement LOCALID_PLAYER
	goto SandgemTown_EventScript_ThisIsOurPokemonResearchLab

SandgemTown_EventScript_WalkToLabY14:
	applymovement LOCALID_SANDGEM_TOWN_ASSISTANT, SandgemTown_Movement_AssistantWalkToLabY14
	applymovement LOCALID_PLAYER, SandgemTown_Movement_PlayerWalkToLabY14
	waitmovement LOCALID_SANDGEM_TOWN_ASSISTANT
	waitmovement LOCALID_PLAYER
	goto SandgemTown_EventScript_ThisIsOurPokemonResearchLab

SandgemTown_EventScript_WalkToLabY15:
	applymovement LOCALID_SANDGEM_TOWN_ASSISTANT, SandgemTown_Movement_AssistantWalkToLabY15
	applymovement LOCALID_PLAYER, SandgemTown_Movement_PlayerWalkToLabY15
	waitmovement LOCALID_SANDGEM_TOWN_ASSISTANT
	waitmovement LOCALID_PLAYER
	goto SandgemTown_EventScript_ThisIsOurPokemonResearchLab

SandgemTown_EventScript_WalkToLabY16:
	applymovement LOCALID_SANDGEM_TOWN_ASSISTANT, SandgemTown_Movement_AssistantWalkToLabY16
	applymovement LOCALID_PLAYER, SandgemTown_Movement_PlayerWalkToLabY16
	waitmovement LOCALID_SANDGEM_TOWN_ASSISTANT
	waitmovement LOCALID_PLAYER
	goto SandgemTown_EventScript_ThisIsOurPokemonResearchLab

SandgemTown_EventScript_LucasTheProfsWaitingToSeeYou:
	msgbox SandgemTown_Text_LucasTheProfsWaitingToSeeYou, MSGBOX_DEFAULT
	goto SandgemTown_EventScript_WalkToLab

SandgemTown_EventScript_AssistantWalkToPlayerY12:
	applymovement LOCALID_SANDGEM_TOWN_ASSISTANT, SandgemTown_Movement_AssistantWalkToPlayerY12
	waitmovement LOCALID_SANDGEM_TOWN_ASSISTANT
	goto SandgemTown_EventScript_TheProfessorIsWaiting

SandgemTown_EventScript_AssistantWalkToPlayerY13:
	applymovement LOCALID_SANDGEM_TOWN_ASSISTANT, SandgemTown_Movement_AssistantWalkToPlayerY13
	waitmovement LOCALID_SANDGEM_TOWN_ASSISTANT
	goto SandgemTown_EventScript_TheProfessorIsWaiting

SandgemTown_EventScript_AssistantWalkToPlayerY14:
	applymovement LOCALID_SANDGEM_TOWN_ASSISTANT, SandgemTown_Movement_AssistantWalkToPlayerY14
	applymovement LOCALID_PLAYER, SandgemTown_Movement_PlayerFaceAssistantY14
	waitmovement LOCALID_SANDGEM_TOWN_ASSISTANT
	waitmovement LOCALID_PLAYER
	goto SandgemTown_EventScript_TheProfessorIsWaiting

SandgemTown_EventScript_AssistantWalkToPlayerY15:
	applymovement LOCALID_SANDGEM_TOWN_ASSISTANT, SandgemTown_Movement_AssistantWalkToPlayerY15
	applymovement LOCALID_PLAYER, SandgemTown_Movement_PlayerFaceAssistantY15
	waitmovement LOCALID_SANDGEM_TOWN_ASSISTANT
	waitmovement LOCALID_PLAYER
	goto SandgemTown_EventScript_TheProfessorIsWaiting

SandgemTown_EventScript_AssistantWalkToPlayerY16:
	applymovement LOCALID_SANDGEM_TOWN_ASSISTANT, SandgemTown_Movement_AssistantWalkToPlayerY16
	applymovement LOCALID_PLAYER, SandgemTown_Movement_PlayerFaceAssistantY16
	waitmovement LOCALID_SANDGEM_TOWN_ASSISTANT
	waitmovement LOCALID_PLAYER
	goto SandgemTown_EventScript_TheProfessorIsWaiting

SandgemTown_EventScript_SetAssistantPositionExitLab:
	setobjectxyperm LOCALID_SANDGEM_TOWN_ASSISTANT, 8, 13
	setobjectmovementtype LOCALID_SANDGEM_TOWN_ASSISTANT, MOVEMENT_TYPE_FACE_UP
	return

SandgemTown_EventScript_ExitLab::
	lockall
	playse SE_DOOR
	clearflag FLAG_HIDE_SANDGEM_TOWN_PROF_ROWAN
	addobject LOCALID_SANDGEM_TOWN_PROF_ROWAN
	applymovement LOCALID_SANDGEM_TOWN_PROF_ROWAN, SandgemTown_Movement_ProfRowanExitLab
	waitmovement LOCALID_SANDGEM_TOWN_PROF_ROWAN
	msgbox SandgemTown_Text_BigPlayer, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PLAYER, SandgemTown_Movement_PlayerNoticeProfRowan
	applymovement LOCALID_SANDGEM_TOWN_ASSISTANT, SandgemTown_Movement_AssistantNoticeProfRowan
	waitmovement LOCALID_PLAYER
	waitmovement LOCALID_SANDGEM_TOWN_ASSISTANT
	msgbox SandgemTown_Text_TakeThisAsWell, MSGBOX_DEFAULT
	giveitem ITEM_TM27
	msgbox SandgemTown_Text_ContainsTheMoveReturn, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_SANDGEM_TOWN_PROF_ROWAN, SandgemTown_Movement_ProfRowanEnterLab
	waitmovement LOCALID_SANDGEM_TOWN_PROF_ROWAN
	removeobject LOCALID_SANDGEM_TOWN_PROF_ROWAN
	delay 60
	checkplayergender
	goto_if_eq VAR_RESULT, MALE, SandgemTown_EventScript_DawnIDidntKnowProfessorHadTMs
	goto_if_eq VAR_RESULT, FEMALE, SandgemTown_EventScript_LucasWellIllBeProfessorHadTMs
	end

SandgemTown_EventScript_DawnIDidntKnowProfessorHadTMs:
	msgbox SandgemTown_Text_DawnIDidntKnowProfessorHadTMs, MSGBOX_DEFAULT
	closemessage
	goto SandgemTown_EventScript_AssistantWillShowYouAround

SandgemTown_EventScript_AssistantWillShowYouAround:
	applymovement LOCALID_PLAYER, SandgemTown_Movement_PlayerFaceAssistantSouth
	applymovement LOCALID_SANDGEM_TOWN_ASSISTANT, SandgemTown_Movement_AssistantWalkNorthToPlayer
	waitmovement LOCALID_PLAYER
	waitmovement LOCALID_SANDGEM_TOWN_ASSISTANT
	checkplayergender
	goto_if_eq VAR_RESULT, MALE, SandgemTown_EventScript_DawnIllActAsYourMentor
	goto_if_eq VAR_RESULT, FEMALE, SandgemTown_EventScript_LucasShowYouAFewThings
	end

SandgemTown_EventScript_DawnIllActAsYourMentor:
	msgbox SandgemTown_Text_DawnIllActAsYourMentor, MSGBOX_DEFAULT
	goto SandgemTown_EventScript_WalkToPokemonCenter

SandgemTown_EventScript_WalkToPokemonCenter:
	closemessage
	playbgm MUS_RG_FOLLOW_ME, FALSE
	applymovement LOCALID_SANDGEM_TOWN_ASSISTANT, SandgemTown_Movement_AssistantWalkToPokemonCenter
	applymovement LOCALID_PLAYER, SandgemTown_Movement_PlayerWalkToPokemonCenter
	waitmovement LOCALID_SANDGEM_TOWN_ASSISTANT
	waitmovement LOCALID_PLAYER
	checkplayergender
	goto_if_eq VAR_RESULT, MALE, SandgemTown_EventScript_DawnThisIsThePokemonCenter
	goto_if_eq VAR_RESULT, FEMALE, SandgemTown_EventScript_LucasThisIsThePokemonCenter
	end

SandgemTown_EventScript_DawnThisIsThePokemonCenter:
	msgbox SandgemTown_Text_DawnThisIsThePokemonCenter, MSGBOX_DEFAULT
	goto SandgemTown_EventScript_WalkToPokeMart

SandgemTown_EventScript_WalkToPokeMart:
	closemessage
	applymovement LOCALID_SANDGEM_TOWN_ASSISTANT, SandgemTown_Movement_AssistantWalkToPokeMart
	applymovement LOCALID_PLAYER, SandgemTown_Movement_PlayerWalkToPokeMart
	waitmovement LOCALID_SANDGEM_TOWN_ASSISTANT
	waitmovement LOCALID_PLAYER
	checkplayergender
	goto_if_eq VAR_RESULT, MALE, SandgemTown_EventScript_DawnThisIsThePokeMart
	goto_if_eq VAR_RESULT, FEMALE, SandgemTown_EventScript_LucasThisIsThePokeMart
	end

SandgemTown_EventScript_DawnThisIsThePokeMart:
	msgbox SandgemTown_Text_DawnThisIsThePokeMart, MSGBOX_DEFAULT
	goto SandgemTown_EventScript_LetYourFamilyKnow

SandgemTown_EventScript_LetYourFamilyKnow:
	closemessage
	applymovement LOCALID_SANDGEM_TOWN_ASSISTANT, SandgemTown_Movement_AssistantFacePlayerWest
	applymovement LOCALID_PLAYER, SandgemTown_Movement_PlayerFaceAssistantEast
	waitmovement LOCALID_SANDGEM_TOWN_ASSISTANT
	waitmovement LOCALID_PLAYER
	applymovement LOCALID_SANDGEM_TOWN_ASSISTANT, SandgemTown_Movement_AssistantExclamationMark
	waitmovement LOCALID_SANDGEM_TOWN_ASSISTANT
	checkplayergender
	goto_if_eq VAR_RESULT, MALE, SandgemTown_EventScript_DawnLetYourFamilyKnow
	goto_if_eq VAR_RESULT, FEMALE, SandgemTown_EventScript_LucasLetYourFamilyKnow
	end

SandgemTown_EventScript_DawnLetYourFamilyKnow:
	msgbox SandgemTown_Text_DawnLetYourFamilyKnow, MSGBOX_DEFAULT
	goto SandgemTown_EventScript_AssistantLeave

SandgemTown_EventScript_AssistantLeave:
	closemessage
	applymovement LOCALID_SANDGEM_TOWN_ASSISTANT, SandgemTown_Movement_AssistantLeave
	applymovement LOCALID_PLAYER, SandgemTown_Movement_PlayerWatchAssistantLeave
	waitmovement LOCALID_SANDGEM_TOWN_ASSISTANT
	waitmovement LOCALID_PLAYER
	fadedefaultbgm
	removeobject LOCALID_SANDGEM_TOWN_ASSISTANT
	setvar VAR_SANDGEM_TOWN_STATE, 2
	releaseall
	end

SandgemTown_EventScript_LucasLetYourFamilyKnow:
	msgbox SandgemTown_Text_LucasLetYourFamilyKnow, MSGBOX_DEFAULT
	goto SandgemTown_EventScript_AssistantLeave

SandgemTown_EventScript_LucasThisIsThePokeMart:
	msgbox SandgemTown_Text_LucasThisIsThePokeMart, MSGBOX_DEFAULT
	goto SandgemTown_EventScript_LetYourFamilyKnow

SandgemTown_EventScript_LucasThisIsThePokemonCenter:
	msgbox SandgemTown_Text_LucasThisIsThePokemonCenter, MSGBOX_DEFAULT
	goto SandgemTown_EventScript_WalkToPokeMart

SandgemTown_EventScript_LucasShowYouAFewThings:
	msgbox SandgemTown_Text_LucasShowYouAFewThings, MSGBOX_DEFAULT
	goto SandgemTown_EventScript_WalkToPokemonCenter

SandgemTown_EventScript_LucasWellIllBeProfessorHadTMs:
	msgbox SandgemTown_Text_LucasWellIllBeProfessorHadTMs, MSGBOX_DEFAULT
	closemessage
	goto SandgemTown_EventScript_AssistantWillShowYouAround

SandgemTown_Movement_AssistantNoticePlayer:
	emote_exclamation_mark
	delay_16
	delay_16
	step_end

SandgemTown_Movement_AssistantWalkToPlayerY11:
	walk_left
	walk_left
	walk_left
	walk_left
	walk_up
	step_end

SandgemTown_Movement_PlayerFaceAssistantY11:
	delay_16
	delay_16
	delay_16
	face_down
	step_end

SandgemTown_Movement_AssistantWalkToLabY11:
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_in_place_up
	step_end

SandgemTown_Movement_PlayerWalkToLabY11:
	walk_down
	walk_right
	walk_right
	walk_right
	walk_right
	walk_in_place_up
	step_end

SandgemTown_Movement_RivalExitLab:
	walk_fast_down
	step_end

SandgemTown_Movement_RivalWalkOnSpotFastSouth:
	walk_in_place_fast_down
	walk_in_place_fast_down
	step_end

SandgemTown_Movement_RivalNoticePlayer:
	emote_exclamation_mark
	step_end

SandgemTown_Movement_PlayerWatchRivalLeave:
	delay_16
	walk_in_place_right
	step_end

SandgemTown_Movement_AssistantWatchRivalLeave:
	delay_8
	walk_in_place_right
	step_end

SandgemTown_Movement_RivalLeave:
	walk_fast_right
	walk_fast_right
	walk_fast_down
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	step_end

SandgemTown_Movement_AssistantEnterLab:
	walk_up
	walk_left
	walk_up
	set_invisible
	step_end

SandgemTown_Movement_PlayerEnterLab:
	delay_16
	walk_in_place_up
	delay_16
	delay_16
	walk_up
	walk_up
	set_invisible
	step_end

SandgemTown_Movement_AssistantWalkToLabY12:
	walk_right
	walk_right
	walk_right
	walk_right
	walk_in_place_up
	step_end

SandgemTown_Movement_PlayerWalkToLabY12:
	walk_right
	walk_right
	walk_right
	walk_right
	walk_in_place_up
	step_end

SandgemTown_Movement_AssistantWalkToLabY13:
	walk_up
	walk_right
	walk_right
	walk_right
	walk_right
	walk_in_place_up
	step_end

SandgemTown_Movement_PlayerWalkToLabY13:
	walk_right
	walk_up
	walk_right
	walk_right
	walk_right
	walk_in_place_up
	step_end

SandgemTown_Movement_AssistantWalkToLabY14:
	walk_right
	walk_right
	walk_up
	walk_right
	walk_right
	walk_right
	walk_in_place_up
	step_end

SandgemTown_Movement_PlayerWalkToLabY14:
	walk_up
	walk_right
	walk_right
	walk_up
	walk_right
	walk_right
	walk_in_place_up
	step_end

SandgemTown_Movement_AssistantWalkToLabY15:
	walk_up
	walk_up
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_in_place_up
	step_end

SandgemTown_Movement_PlayerWalkToLabY15:
	walk_up
	walk_up
	walk_up
	walk_right
	walk_right
	walk_right
	walk_right
	walk_in_place_up
	step_end

SandgemTown_Movement_AssistantWalkToLabY16:
	walk_up
	walk_up
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_in_place_up
	step_end

SandgemTown_Movement_PlayerWalkToLabY16:
	walk_up
	walk_up
	walk_up
	walk_up
	walk_right
	walk_right
	walk_right
	walk_right
	walk_in_place_up
	step_end

SandgemTown_Movement_AssistantWalkToPlayerY12:
	walk_left
	walk_left
	walk_up
	walk_left
	step_end

SandgemTown_Movement_AssistantWalkToPlayerY13:
	walk_left
	walk_left
	walk_left
	step_end

SandgemTown_Movement_AssistantWalkToPlayerY14:
	walk_left
	walk_left
	walk_left
	walk_left
	face_down
	step_end

SandgemTown_Movement_PlayerFaceAssistantY14:
	delay_16
	delay_16
	delay_16
	walk_in_place_up
	step_end

SandgemTown_Movement_AssistantWalkToPlayerY15:
	walk_left
	walk_left
	walk_left
	walk_left
	walk_down
	step_end

SandgemTown_Movement_PlayerFaceAssistantY15:
	delay_16
	delay_16
	delay_16
	walk_in_place_up
	step_end

SandgemTown_Movement_AssistantWalkToPlayerY16:
	walk_left
	walk_left
	walk_left
	walk_left
	walk_down
	walk_down
	step_end

SandgemTown_Movement_PlayerFaceAssistantY16:
	delay_16
	delay_16
	delay_16
	walk_in_place_up
	step_end

SandgemTown_Movement_ProfRowanExitLab:
	walk_in_place_down
	step_end

SandgemTown_Movement_PlayerNoticeProfRowan:
	emote_exclamation_mark
	walk_in_place_up
	step_end

SandgemTown_Movement_AssistantNoticeProfRowan:
	emote_exclamation_mark
	step_end

SandgemTown_Movement_ProfRowanEnterLab:
	walk_in_place_up
	set_invisible
	step_end

SandgemTown_Movement_PlayerFaceAssistantSouth:
	walk_in_place_down
	step_end

SandgemTown_Movement_AssistantWalkNorthToPlayer:
	walk_up
	step_end

SandgemTown_Movement_AssistantWalkToPokemonCenter:
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_in_place_up
	step_end

SandgemTown_Movement_PlayerWalkToPokemonCenter:
	walk_down
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_in_place_up
	step_end

SandgemTown_Movement_AssistantWalkToPokeMart:
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_in_place_up
	step_end

SandgemTown_Movement_PlayerWalkToPokeMart:
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_in_place_up
	step_end

SandgemTown_Movement_AssistantFacePlayerWest:
	walk_in_place_left
	step_end

SandgemTown_Movement_PlayerFaceAssistantEast:
	walk_in_place_right
	step_end

SandgemTown_Movement_AssistantExclamationMark:
	emote_exclamation_mark
	step_end

SandgemTown_Movement_AssistantLeave:
	walk_down
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	step_end

SandgemTown_Movement_PlayerWatchAssistantLeave:
	delay_16
	walk_in_place_down
	delay_8
	walk_in_place_left
	step_end

SandgemTown_Text_PokemonAreSoCool:
	.string "Oh, wow!\n"
	.string "Pokémon are so cool!\p"
	.string "You can make yours battle and make\n"
	.string "them stronger!\p"
	.string "I wish I had some!\n"
	.string "It’s so cool!$"

SandgemTown_Text_ItsAPokedexIsntIt:
	.string "That thing you have!\p"
	.string "It’s a Pokédex, isn’t it?!\p"
	.string "You’re off to see all kinds of\n"
	.string "Pokémon now! Lucky you!$"

SandgemTown_Text_IdBetterSaveThis:
	.string "So I don’t forget what’s happened,\n"
	.string "till now, I’d better save this...\p"
	.string "There!\n"
	.string "Now I can take a break.$"

SandgemTown_Text_SignPokemonResearchLab:
	.string "Pokémon Research Lab$"

SandgemTown_Text_SignAssistantsHouse:
	.string "{STR_VAR_1}’s House$"

SandgemTown_Text_MapSign:
	.string "Sandgem Town\n"
	.string "Town of Sand!$"

SandgemTown_Text_SignPokemonCenter:
	.string "Heal Your Pokémon!\n"
	.string "Pokémon Center$"

SandgemTown_Text_SignPokeMart:
	.string "All Your Item Needs Fulfilled!\n"
	.string "Pokémon Mart$"

SandgemTown_Text_DawnTheProfessorIsWaiting:
	.string "Dawn: Oh! There you are! Please, come\n"
	.string "with me! The professor is waiting!$"

SandgemTown_Text_DawnThisIsItOurLab:
	.string "This is it!\n"
	.string "Our Pokémon Research Lab!\p"
	.string "Let’s go...$"

SandgemTown_Text_BigThud:
	.string "Thud!!$"

SandgemTown_Text_OhItsYouPlayer:
	.string "{RIVAL}: What the...\p"
	.string "Oh, it’s you, {PLAYER}!\p"
	.string "That old guy... He’s not scary so\n"
	.string "much as he is totally out there!\p"
	.string "Aww, it doesn’t matter, {PLAYER}.\n"
	.string "I’m out of here. See you later!$"

SandgemTown_Text_DawnLetsGoInside:
	.string "Dawn: Wow, what was that?\p"
	.string "Your friend sure seems to be really\n"
	.string "impatient.\p"
	.string "Well, anyway...\n"
	.string "Let’s go inside.$"

SandgemTown_Text_LucasLetsGoIn:
	.string "Lucas: What was that?!\p"
	.string "Your friend always seems to be\n"
	.string "in such a rush.\p"
	.string "Anyway...\n"
	.string "Let’s go in.$"

SandgemTown_Text_LucasThisIsItOurLab:
	.string "See? This is our Pokémon Research\n"
	.string "Lab.\p"
	.string "We’ll just go ahead and...$"

SandgemTown_Text_LucasTheProfsWaitingToSeeYou:
	.string "Lucas: Hi! I’ve been waiting for you!\n"
	.string "Please, come with me. The prof’s waiting\l"
	.string "to see you.$"

SandgemTown_Text_BigPlayer:
	.string "{PLAYER}!$"

SandgemTown_Text_TakeThisAsWell:
	.string "Rowan: I have something good here.\n"
	.string "You should take this as well.$"

SandgemTown_Text_ContainsTheMoveReturn:
	.string "Rowan: That is a Technical Machine.\n"
	.string "That one contains the move Return.\p"
	.string "Using a Technical Machine, or TM for\n"
	.string "short, teaches a move instantly to a\l"
	.string "Pokémon.\p"
	.string "Bear in mind, however, that a TM is\n"
	.string "single-use only.\p"
	.string "The move Return gains power the more\n"
	.string "friendly your Pokémon is with you.\p"
	.string "It’s up to you, of course, if you want\n"
	.string "to use that TM or not.\p"
	.string "I’ll send you off with the wish that\n"
	.string "your journey will be fun.$"

SandgemTown_Text_DawnIDidntKnowProfessorHadTMs:
	.string "Dawn: Oh, wow.\n"
	.string "I didn’t know the professor had TMs.\p"
	.string "Was he a Trainer when he was\n"
	.string "young...?$"

SandgemTown_Text_DawnIllActAsYourMentor:
	.string "OK, {PLAYER}, I’ll act as\n"
	.string "your mentor.\p"
	.string "I’ve got a bit more experience than you\n"
	.string "as a Trainer and as the professor’s\l"
	.string "assistant.\p"
	.string "OK, follow me!$"

SandgemTown_Text_DawnThisIsThePokemonCenter:
	.string "This building with the red roof is\n"
	.string "the Pokémon Center.\p"
	.string "It’s the place that heals Pokémon\n"
	.string "that have been hurt in battle.\p"
	.string "You can find a Pokémon Center in\n"
	.string "most towns.$"

SandgemTown_Text_DawnThisIsThePokeMart:
	.string "The building with the blue roof over\n"
	.string "here is the Poké Mart.\p"
	.string "It’s a shop where you can buy and\n"
	.string "sell items and medicine.\p"
	.string "{PLAYER}, since you’re a novice Trainer,\n"
	.string "you won’t be able to buy many kinds of\l"
	.string "merchandise.\p"
	.string "Don’t let it bother you!$"

SandgemTown_Text_DawnLetYourFamilyKnow:
	.string "Oh, that’s right!\n"
	.string "{PLAYER}...\p"
	.string "Don’t you need to let your family know\n"
	.string "that you’re going to be helping Prof.\l"
	.string "Rowan with the Pokédex?\p"
	.string "You may need to go far away, so I\n"
	.string "think you should let someone know.\p"
	.string "Oh, but before you go, heal up your\n"
	.string "Pokémon at the Pokémon Center.\p"
	.string "It will be a lot less scary that way.\n"
	.string "OK, bye now!$"

SandgemTown_Text_LucasLetYourFamilyKnow:
	.string "Oh, yeah, right!\n"
	.string "{PLAYER}...\p"
	.string "You should let your family know you’re\n"
	.string "helping Prof. Rowan put together his\l"
	.string "Pokédex.\p"
	.string "Sometimes, you have to go far away,\n"
	.string "so you should let someone know.\p"
	.string "Oh, but first, go heal up your\n"
	.string "Pokémon at the Pokémon Center.\p"
	.string "You’ll be safe then.\n"
	.string "OK, be seeing you!$"

SandgemTown_Text_LucasThisIsThePokeMart:
	.string "Over here, the building with the blue\n"
	.string "roof is the Poké Mart.\p"
	.string "It’s a shop where you can buy and\n"
	.string "sell all sorts of items.\p"
	.string "{PLAYER}, since you’re a rookie Trainer,\n"
	.string "you won’t be able to buy very much\l"
	.string "stuff.\p"
	.string "Don’t worry about it, OK?$"

SandgemTown_Text_LucasThisIsThePokemonCenter:
	.string "This building with the red roof is\n"
	.string "the Pokémon Center.\p"
	.string "You can get your Pokémon healed if\n"
	.string "it’s been hurt in battle.\p"
	.string "You’ll find a Pokémon Center in most\n"
	.string "towns.$"

SandgemTown_Text_LucasShowYouAFewThings:
	.string "Hey, {PLAYER}! I want to show you a few\n"
	.string "things. So, follow me!$"

SandgemTown_Text_LucasWellIllBeProfessorHadTMs:
	.string "Lucas: Well, I’ll be...\n"
	.string "The professor had TMs...?\p"
	.string "Next thing, he’ll tell me he battled\n"
	.string "when he was young.$"
