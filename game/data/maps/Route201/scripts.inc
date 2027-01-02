Route201_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, Route201_OnTransition
	.byte 0

Route201_OnTransition:
	checkplayergender
	call_if_eq VAR_RESULT, MALE, Route201_EventScript_AssistantIsDawn
	call_if_eq VAR_RESULT, FEMALE, Route201_EventScript_AssistantIsLucas
	end

Route201_EventScript_AssistantIsDawn:
	setvar VAR_OBJ_GFX_ID_0, OBJ_EVENT_GFX_RIVAL_MAY_NORMAL
	return

Route201_EventScript_AssistantIsLucas:
	setvar VAR_OBJ_GFX_ID_0, OBJ_EVENT_GFX_RIVAL_BRENDAN_NORMAL
	return

Route201_EventScript_BreederM::
	msgbox Route201_Text_PokemonLurkInGrass, MSGBOX_NPC
	end

Route201_EventScript_Cashier::
	lockall
	faceplayer
	goto_if_set FLAG_RECEIVED_ROUTE_201_POTION, Route201_EventScript_FindMartsInCitiesAndTowns
	msgbox Route201_Text_PotionAsFreeSample, MSGBOX_DEFAULT
	checkitemspace ITEM_POTION
	goto_if_eq VAR_RESULT, FALSE, Route201_EventScript_BagIsFull
	setflag FLAG_RECEIVED_ROUTE_201_POTION
	giveitem ITEM_POTION
	closemessage
	releaseall
	end

Route201_EventScript_FindMartsInCitiesAndTowns:
	msgbox Route201_Text_FindMartsInCitiesAndTowns, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

Route201_EventScript_BagIsFull:
	msgbox gText_TooBadBagIsFull, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

Route201_EventScript_Rival::
	msgbox Route201_Text_PickAPokemon, MSGBOX_NPC
	end

Route201_EventScript_ArrowSignpostTwinleafTown::
	msgbox Route201_Text_SignTwinleafTown, MSGBOX_SIGN
	end

Route201_EventScript_ArrowSignpostSandgemTown::
	msgbox Route201_Text_SignSandgemTown, MSGBOX_SIGN
	end

Route201_EventScript_ProfRowan::
	lockall
	faceplayer
	msgbox Route201_Text_RowanGoOnChooseAPokemon, MSGBOX_DEFAULT
	releaseall
	end

Route201_EventScript_SchoolKidM::
	msgbox Route201_Text_ThatLedgeIsOneWay, MSGBOX_NPC
	end

Route201_EventScript_TrainerTipsSignpost::
	msgbox Route201_Text_TrainerTipsTalkToAnyone, MSGBOX_SIGN
	end

Route201_EventScript_Lass::
	lockall
	faceplayer
	goto_if_set FLAG_SYS_POKEDEX_GET, Route201_EventScript_IfHPIsLowGoToAPokemonCenter
	msgbox Route201_Text_IfHPIsLowGoHome, MSGBOX_DEFAULT
	goto Route201_EventScript_LassCloseMessage

Route201_EventScript_IfHPIsLowGoToAPokemonCenter:
	msgbox Route201_Text_IfHPIsLowGoToAPokemonCenter, MSGBOX_DEFAULT
	goto Route201_EventScript_LassCloseMessage

Route201_EventScript_LassCloseMessage:
	closemessage
	releaseall
	end

Route201_EventScript_Briefcase::
	lockall
	fadescreen FADE_TO_BLACK
	callnative ChooseStarterInField, requests_effects=1
	waitstate
	setflag FLAG_HIDE_ROUTE_201_BRIEFCASE
	removeobject LOCALID_ROUTE201_BRIEFCASE
	setflag FLAG_SYS_POKEMON_GET
	goto Route201_EventScript_BothHavePokemon

Route201_EventScript_BothHavePokemon:
	applymovement LOCALID_ROUTE201_PROF_ROWAN, Route201_Movement_ProfRowanFacePlayerSouth
	applymovement LOCALID_ROUTE201_RIVAL, Route201_Movement_RivalFaceWest
	applymovement LOCALID_PLAYER, Route201_Movement_PlayerFaceProfRowanNorth
	waitmovement LOCALID_ROUTE201_PROF_ROWAN
	waitmovement LOCALID_ROUTE201_RIVAL
	waitmovement LOCALID_PLAYER
	call Sinnoh_EventScript_BufferRivalsStarter
	msgbox Route201_Text_ImPickingThisStarter, MSGBOX_DEFAULT
	msgbox Route201_Text_IHopeYoullDoWell, MSGBOX_DEFAULT
	msgbox Route201_Text_ComeSeeMeInSandgemTown, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_ROUTE201_PROF_ROWAN, Route201_Movement_ProfRowanLeave
	applymovement LOCALID_ROUTE201_RIVAL, Route201_Movement_RivalMoveAwayForProfRowan
	applymovement LOCALID_PLAYER, Route201_Movement_PlayerWatchProfRowanLeave
	waitmovement LOCALID_ROUTE201_PROF_ROWAN
	waitmovement LOCALID_ROUTE201_RIVAL
	waitmovement LOCALID_PLAYER
	setflag FLAG_HIDE_ROUTE_201_PROF_ROWAN
	removeobject LOCALID_ROUTE201_PROF_ROWAN
	checkplayergender
	goto_if_eq VAR_RESULT, MALE, Route201_EventScript_DawnLeave
	goto Route201_EventScript_LucasLeave

Route201_EventScript_DawnLeave:
	msgbox Route201_Text_DawnWaitForMe, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_ROUTE201_ASSISTANT, Route201_Movement_AssistantStartToLeave
	applymovement LOCALID_PLAYER, Route201_Movement_WatchAssistantStartToLeave
	waitmovement LOCALID_ROUTE201_ASSISTANT
	waitmovement LOCALID_PLAYER
	msgbox Route201_Text_DawnPleaseLetMePass, MSGBOX_DEFAULT
	closemessage
	goto Route201_EventScript_AssistantLeave

Route201_EventScript_AssistantLeave:
	applymovement LOCALID_PLAYER, Route201_Movement_WatchAssistantLeave
	applymovement LOCALID_ROUTE201_ASSISTANT, Route201_Movement_AssistantLeave
	waitmovement LOCALID_PLAYER
	waitmovement LOCALID_ROUTE201_ASSISTANT
	setflag FLAG_HIDE_ROUTE_201_ASSISTANT
	removeobject LOCALID_ROUTE201_ASSISTANT
	msgbox Route201_Text_ProfRowansReallyNice, MSGBOX_DEFAULT
	closemessage
	delay 80
	applymovement LOCALID_ROUTE201_RIVAL, Route201_Movement_RivalRunToPlayerForBattle
	applymovement LOCALID_PLAYER, Route201_Movement_PlayerFaceRivalForBattle
	waitmovement LOCALID_ROUTE201_RIVAL
	waitmovement LOCALID_PLAYER
	goto Route201_EventScript_AskUpForABattle

Route201_EventScript_AskUpForABattle:
	msgbox Route201_Text_OnlyOneThingToDo, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, YES, Route201_EventScript_StartRivalBattle
	goto_if_eq VAR_RESULT, NO, Route201_EventScript_DontBeThatWay
	end

Route201_EventScript_StartRivalBattle:
	msgbox Route201_Text_IChallengeYouToABattle, MSGBOX_DEFAULT
	closemessage
	setobjectmovementtype LOCALID_ROUTE201_RIVAL, MOVEMENT_TYPE_FACE_DOWN
	switch VAR_STARTER_MON
	case 0, Route201_EventScript_BattleChimchar
	case 1, Route201_EventScript_BattlePiplup
	case 2, Route201_EventScript_BattleTurtwig
	end

Route201_EventScript_BattleTurtwig:
	trainerbattle_earlyrival TRAINER_SINNOH_RIVAL_TURTWIG, RIVAL_BATTLE_HEAL_AFTER, Route201_Text_RivalDefeat, Route201_Text_RivalVictory
	goto Route201_EventScript_RivalBattleEnds

Route201_EventScript_BattleChimchar:
	trainerbattle_earlyrival TRAINER_SINNOH_RIVAL_CHIMCHAR, RIVAL_BATTLE_HEAL_AFTER, Route201_Text_RivalDefeat, Route201_Text_RivalVictory
	goto Route201_EventScript_RivalBattleEnds

Route201_EventScript_BattlePiplup:
	trainerbattle_earlyrival TRAINER_SINNOH_RIVAL_PIPLUP, RIVAL_BATTLE_HEAL_AFTER, Route201_Text_RivalDefeat, Route201_Text_RivalVictory
	goto Route201_EventScript_RivalBattleEnds

@ A lost battle goes on here too.
Route201_EventScript_RivalBattleEnds:
	goto_if_eq VAR_RESULT, TRUE, Route201_EventScript_RivalWonLetsGoHome
	msgbox Route201_Text_WhewLetsGoHome, MSGBOX_DEFAULT
	closemessage
	goto Route201_EventScript_EndChooseStarterSequenceAndWarpHome

Route201_EventScript_RivalWonLetsGoHome:
	msgbox Route201_Text_IWonLetsGoHome, MSGBOX_DEFAULT
	goto Route201_EventScript_EndChooseStarterSequenceAndWarpHome

Route201_EventScript_EndChooseStarterSequenceAndWarpHome:
	closemessage
	setvar VAR_ROUTE201_STATE, 2
	setvar VAR_TWINLEAF_HOME_STATE, 3
	delay 60
	fadescreen FADE_TO_BLACK
	special HealPlayerParty
	warp MAP_TWINLEAF_TOWN_PLAYERS_HOUSE_1F, 1, 6
	waitstate
	releaseall
	end

Route201_EventScript_DontBeThatWay:
	msgbox Route201_Text_DontBeThatWay, MSGBOX_DEFAULT
	goto Route201_EventScript_AskUpForABattle

Route201_EventScript_LucasLeave:
	msgbox Route201_Text_LucasWaitForMe, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_ROUTE201_ASSISTANT, Route201_Movement_AssistantStartToLeave
	applymovement LOCALID_PLAYER, Route201_Movement_WatchAssistantStartToLeave
	waitmovement LOCALID_ROUTE201_ASSISTANT
	waitmovement LOCALID_PLAYER
	msgbox Route201_Text_LucasSorryFolks, MSGBOX_DEFAULT
	closemessage
	goto Route201_EventScript_AssistantLeave

Route201_EventScript_ChooseStarterScene::
	lockall
	applymovement LOCALID_ROUTE201_RIVAL, Route201_Movement_RivalNoticePlayer
	waitmovement LOCALID_ROUTE201_RIVAL
	msgbox Route201_Text_TooSlow, MSGBOX_DEFAULT
	closemessage
	getplayerxy VAR_0x8004, VAR_0x8005
	goto_if_eq VAR_0x8004, 14, Route201_EventScript_LetsGetMovingX14
	goto_if_eq VAR_0x8004, 15, Route201_EventScript_LetsGetMovingX15
	goto_if_eq VAR_0x8004, 16, Route201_EventScript_LetsGetMovingX16
	goto_if_eq VAR_0x8004, 17, Route201_EventScript_LetsGetMovingX17
	end

Route201_EventScript_LetsGetMovingX14:
	applymovement LOCALID_ROUTE201_RIVAL, Route201_Movement_RivalRunToPlayerX14
	waitmovement LOCALID_ROUTE201_RIVAL
	msgbox Route201_Text_LetsGetMoving, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_ROUTE201_RIVAL, Route201_Movement_RivalWalkToGrassX14
	applymovement LOCALID_PLAYER, Route201_Movement_PlayerWalkToGrassX14
	waitmovement LOCALID_ROUTE201_RIVAL
	waitmovement LOCALID_PLAYER
	goto Route201_EventScript_GoIntoTallGrass

Route201_EventScript_GoIntoTallGrass:
	msgbox Route201_Text_IveGotAnIdea, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_ROUTE201_RIVAL, Route201_Movement_RivalWalkToPlayer
	applymovement LOCALID_PLAYER, Route201_Movement_PlayerWatchRivalWalkUp
	waitmovement LOCALID_ROUTE201_RIVAL
	waitmovement LOCALID_PLAYER
	msgbox Route201_Text_JustKeepDashing, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_ROUTE201_RIVAL, Route201_Movement_RivalWalkBackToRun
	applymovement LOCALID_PLAYER, Route201_Movement_PlayerWatchRivalWalkBackToRun
	waitmovement LOCALID_ROUTE201_RIVAL
	waitmovement LOCALID_PLAYER
	msgbox Route201_Text_HereGoes, MSGBOX_DEFAULT
	closemessage
	delay 30
	applymovement LOCALID_ROUTE201_RIVAL, Route201_Movement_RivalRunTowardsGrass
	applymovement LOCALID_PLAYER, Route201_Movement_PlayerWatchRivalRunTowardsGrass
	waitmovement LOCALID_ROUTE201_RIVAL
	waitmovement LOCALID_PLAYER
	msgbox Route201_Text_HoldIt, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PLAYER, Route201_Movement_NoticeProfRowan
	applymovement LOCALID_ROUTE201_RIVAL, Route201_Movement_NoticeProfRowan
	waitmovement LOCALID_PLAYER
	waitmovement LOCALID_ROUTE201_RIVAL
	playbgm MUS_RG_OAK, FALSE
	clearflag FLAG_HIDE_ROUTE_201_PROF_ROWAN
	addobject LOCALID_ROUTE201_PROF_ROWAN
	applymovement LOCALID_ROUTE201_PROF_ROWAN, Route201_Movement_ProfRowanEnter
	waitmovement LOCALID_ROUTE201_PROF_ROWAN
	msgbox Route201_Text_YouHaveNoPokemon, MSGBOX_DEFAULT
	msgbox Route201_Text_RivalEllipsis, MSGBOX_DEFAULT
	msgbox Route201_Text_ProfessorEllipsis, MSGBOX_DEFAULT
	applymovement LOCALID_ROUTE201_RIVAL, Route201_Movement_RivalFacePlayerThisIsProfRowan
	waitmovement LOCALID_ROUTE201_RIVAL
	msgbox Route201_Text_ThisIsProfRowan, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_ROUTE201_RIVAL, Route201_Movement_RivalFaceProfRowanThisIsProfRowan
	applymovement LOCALID_ROUTE201_PROF_ROWAN, Route201_Movement_ProfRowanWalkAway
	waitmovement LOCALID_ROUTE201_RIVAL
	waitmovement LOCALID_ROUTE201_PROF_ROWAN
	msgbox Route201_Text_HmmWhatToDo, MSGBOX_DEFAULT
	closemessage
	delay 40
	applymovement LOCALID_ROUTE201_PROF_ROWAN, Route201_Movement_ProfRowanWalkBack
	waitmovement LOCALID_ROUTE201_PROF_ROWAN
	msgbox Route201_Text_YouLovePokemonDoYou, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, YES, Route201_EventScript_WeLovePokemon
	goto_if_eq VAR_RESULT, NO, Route201_EventScript_WeDontLovePokemon
	end

Route201_EventScript_WeLovePokemon:
	applymovement LOCALID_ROUTE201_RIVAL, Route201_Movement_RivalWalkOnSpotNormalLeft
	waitmovement LOCALID_ROUTE201_RIVAL
	msgbox Route201_Text_ILovePokemonToo, MSGBOX_DEFAULT
	msgbox Route201_Text_IWillAskOnceAgain, MSGBOX_DEFAULT
	goto Route201_EventScript_TheAnswerWillNeverChangeRight

Route201_EventScript_TheAnswerWillNeverChangeRight:
	applymovement LOCALID_ROUTE201_RIVAL, Route201_Movement_RivalWalkOnSpotFastLeft
	waitmovement LOCALID_ROUTE201_RIVAL
	msgbox Route201_Text_TheAnswerWillNeverChange, MSGBOX_DEFAULT
	applymovement LOCALID_ROUTE201_RIVAL, Route201_Movement_RivalFacePlayerRightPlayer
	waitmovement LOCALID_ROUTE201_RIVAL
	applymovement LOCALID_PLAYER, Route201_Movement_PlayerFaceRivalRightPlayer
	waitmovement LOCALID_PLAYER
	msgbox Route201_Text_RightPlayer, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, YES, Route201_EventScript_WeStillLovePokemon
	goto_if_eq VAR_RESULT, NO, Route201_EventScript_ThatJokesGettingOld
	end

Route201_EventScript_WeStillLovePokemon:
	msgbox Route201_Text_ItWorriesMe, MSGBOX_DEFAULT
	applymovement LOCALID_ROUTE201_RIVAL, Route201_Movement_RivalWalkOnSpotFastLeft
	applymovement LOCALID_PLAYER, Route201_Movement_PlayerFaceProfRowanWest
	waitmovement LOCALID_ROUTE201_RIVAL
	waitmovement LOCALID_PLAYER
	msgbox Route201_Text_GiveAPokemonToMyFriend, MSGBOX_DEFAULT
	msgbox Route201_Text_EntrustYouWithPokemon, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_ROUTE201_PROF_ROWAN, Route201_Movement_ProfRowanLookAround
	waitmovement LOCALID_ROUTE201_PROF_ROWAN
	delay 50
	clearflag FLAG_HIDE_ROUTE_201_ASSISTANT
	addobject LOCALID_ROUTE201_ASSISTANT
	playbgm MUS_RG_FOLLOW_ME, FALSE
	applymovement LOCALID_ROUTE201_ASSISTANT, Route201_Movement_AssistantEnter
	waitmovement LOCALID_ROUTE201_ASSISTANT
	checkplayergender
	goto_if_eq VAR_RESULT, MALE, Route201_EventScript_DawnBringBriefcase
	goto Route201_EventScript_LucasBringBriefcase

Route201_EventScript_DawnBringBriefcase:
	msgbox Route201_Text_DawnYouLeftYourBriefcase, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_ROUTE201_PROF_ROWAN, Route201_Movement_ProfRowanFaceAssistant
	waitmovement LOCALID_ROUTE201_PROF_ROWAN
	clearflag FLAG_HIDE_ROUTE_201_BRIEFCASE
	addobject LOCALID_ROUTE201_BRIEFCASE
	delay 30
	msgbox Route201_Text_OhIsSomethingWrong, MSGBOX_DEFAULT
	msgbox Route201_Text_NiceWorkDawn, MSGBOX_DEFAULT
	applymovement LOCALID_ROUTE201_ASSISTANT, Route201_Movement_AssistantWalkOnSpotEast
	waitmovement LOCALID_ROUTE201_ASSISTANT
	msgbox Route201_Text_DawnPokemonHardToReplace, MSGBOX_DEFAULT
	goto Route201_EventScript_GoOnChoosePokemon

Route201_EventScript_GoOnChoosePokemon:
	msgbox Route201_Text_PeopleShouldMeetPokemon, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_ROUTE201_PROF_ROWAN, Route201_Movement_ProfRowanFacePlayerEast
	waitmovement LOCALID_ROUTE201_PROF_ROWAN
	delay 30
	msgbox Route201_Text_GoOnChooseAPokemon, MSGBOX_DEFAULT
	applymovement LOCALID_ROUTE201_RIVAL, Route201_Movement_RivalFacePlayerICantBelieveIt
	waitmovement LOCALID_ROUTE201_RIVAL
	msgbox Route201_Text_ICantBelieveIt, MSGBOX_DEFAULT
	applymovement LOCALID_ROUTE201_RIVAL, Route201_Movement_RivalWalkOnSpotSouth
	waitmovement LOCALID_ROUTE201_RIVAL
	msgbox Route201_Text_YouCanChooseFirst, MSGBOX_DEFAULT
	closemessage
	fadedefaultbgm
	setobjectmovementtype LOCALID_ROUTE201_RIVAL, MOVEMENT_TYPE_FACE_LEFT
	setvar VAR_ROUTE201_STATE, 1
	releaseall
	end

Route201_EventScript_LucasBringBriefcase:
	msgbox Route201_Text_LucasYouLeftYourBriefcase, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_ROUTE201_PROF_ROWAN, Route201_Movement_ProfRowanFaceAssistant
	waitmovement LOCALID_ROUTE201_PROF_ROWAN
	clearflag FLAG_HIDE_ROUTE_201_BRIEFCASE
	addobject LOCALID_ROUTE201_BRIEFCASE
	delay 30
	msgbox Route201_Text_IsSomethingWrong, MSGBOX_DEFAULT
	msgbox Route201_Text_NiceWorkLucas, MSGBOX_DEFAULT
	applymovement LOCALID_ROUTE201_ASSISTANT, Route201_Movement_AssistantWalkOnSpotEast
	waitmovement LOCALID_ROUTE201_ASSISTANT
	msgbox Route201_Text_LucasThosePokemonAreCrucial, MSGBOX_DEFAULT
	goto Route201_EventScript_GoOnChoosePokemon

Route201_EventScript_ThatJokesGettingOld:
	msgbox Route201_Text_ThatJokesGettingOld, MSGBOX_DEFAULT
	goto Route201_EventScript_TheAnswerWillNeverChangeRight

Route201_EventScript_WeDontLovePokemon:
	applymovement LOCALID_ROUTE201_RIVAL, Route201_Movement_RivalFacePlayerDontLovePokemon
	waitmovement LOCALID_ROUTE201_RIVAL
	msgbox Route201_Text_YoureNotMakingSense, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_ROUTE201_RIVAL, Route201_Movement_RivalWalkOnSpotNormalLeft
	waitmovement LOCALID_ROUTE201_RIVAL
	msgbox Route201_Text_IDidntCatchThat, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, YES, Route201_EventScript_WeLovePokemon
	goto_if_eq VAR_RESULT, NO, Route201_EventScript_WeDontLovePokemon
	end

Route201_EventScript_LetsGetMovingX15:
	applymovement LOCALID_ROUTE201_RIVAL, Route201_Movement_RivalRunToPlayerX15
	waitmovement LOCALID_ROUTE201_RIVAL
	msgbox Route201_Text_LetsGetMoving, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_ROUTE201_RIVAL, Route201_Movement_RivalWalkToGrassX15
	applymovement LOCALID_PLAYER, Route201_Movement_PlayerWalkToGrassX15
	waitmovement LOCALID_ROUTE201_RIVAL
	waitmovement LOCALID_PLAYER
	goto Route201_EventScript_GoIntoTallGrass

Route201_EventScript_LetsGetMovingX16:
	applymovement LOCALID_ROUTE201_RIVAL, Route201_Movement_RivalRunToPlayerX16
	waitmovement LOCALID_ROUTE201_RIVAL
	msgbox Route201_Text_LetsGetMoving, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_ROUTE201_RIVAL, Route201_Movement_RivalWalkToGrassX16
	applymovement LOCALID_PLAYER, Route201_Movement_PlayerWalkToGrassX16
	waitmovement LOCALID_ROUTE201_RIVAL
	waitmovement LOCALID_PLAYER
	goto Route201_EventScript_GoIntoTallGrass

Route201_EventScript_LetsGetMovingX17:
	applymovement LOCALID_ROUTE201_RIVAL, Route201_Movement_RivalRunToPlayerX17
	waitmovement LOCALID_ROUTE201_RIVAL
	msgbox Route201_Text_LetsGetMoving, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_ROUTE201_RIVAL, Route201_Movement_RivalWalkToGrassX17
	applymovement LOCALID_PLAYER, Route201_Movement_PlayerWalkToGrassX17
	waitmovement LOCALID_ROUTE201_RIVAL
	waitmovement LOCALID_PLAYER
	goto Route201_EventScript_GoIntoTallGrass

Route201_EventScript_PickAPokemon::
	lockall
	applymovement LOCALID_ROUTE201_RIVAL, Route201_Movement_RivalWalkOnSpotNormalSouth
	waitmovement LOCALID_ROUTE201_RIVAL
	msgbox Route201_Text_PickAPokemon, MSGBOX_DEFAULT
	closemessage
	specialvar VAR_RESULT, GetPlayerFacingDirection
	goto_if_eq VAR_RESULT, DIR_EAST, Route201_EventScript_PlayerWalkBackWestToBriefcase
	goto Route201_EventScript_PlayerWalkBackNorthToBriefcase

Route201_EventScript_PlayerWalkBackWestToBriefcase:
	applymovement LOCALID_PLAYER, Route201_Movement_PlayerWalkBackWestToBriefcase
	waitmovement LOCALID_PLAYER
	goto Route201_EventScript_Release

Route201_EventScript_Release:
	releaseall
	end

Route201_EventScript_PlayerWalkBackNorthToBriefcase:
	applymovement LOCALID_PLAYER, Route201_Movement_PlayerWalkBackNorthToBriefcase
	waitmovement LOCALID_PLAYER
	goto Route201_EventScript_Release

Route201_EventScript_FollowingRivalStopPlayerSouth::
	lockall
	msgbox Route201_Text_TheLakesNotThatWay, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PLAYER, Route201_Movement_PlayerWalkNorthWithRival
	waitmovement LOCALID_PLAYER
	releaseall
	end

Route201_EventScript_FollowingRivalStopPlayerEast::
	lockall
	msgbox Route201_Text_ISaidTheLakesNotThatWay, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PLAYER, Route201_Movement_PlayerWalkBackWest
	waitmovement LOCALID_PLAYER
	releaseall
	end

Route201_EventScript_RivalStartFollowing::
	lockall
	applymovement LOCALID_ROUTE201_RIVAL, Route201_Movement_RivalNoticePlayer
	waitmovement LOCALID_ROUTE201_RIVAL
	msgbox Route201_Text_LetsCatchThatLegendary, MSGBOX_DEFAULT
	msgbox Route201_Text_NothingToFear, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_ROUTE201_RIVAL, Route201_Movement_RivalRunsAheadToLake
	waitmovement LOCALID_ROUTE201_RIVAL
	removeobject LOCALID_ROUTE201_RIVAL
	setvar VAR_ROUTE201_STATE, 3
	releaseall
	end

Route201_Movement_ProfRowanFacePlayerSouth:
	walk_in_place_down
	step_end

Route201_Movement_RivalFaceWest:
	face_left
	step_end

Route201_Movement_PlayerFaceProfRowanNorth:
	walk_in_place_up
	step_end

Route201_Movement_ProfRowanLeave:
	delay_16
	delay_16
	delay_8
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	step_end

Route201_Movement_RivalMoveAwayForProfRowan:
	walk_up
	walk_in_place_down
	delay_16
	delay_16
	walk_in_place_right
	step_end

Route201_Movement_PlayerWatchProfRowanLeave:
	delay_16
	walk_in_place_right
	step_end

Route201_Movement_AssistantStartToLeave:
	walk_right
	step_end

Route201_Movement_WatchAssistantStartToLeave:
	walk_in_place_up
	step_end

Route201_Movement_WatchAssistantLeave:
	delay_16
	walk_in_place_right
	step_end

Route201_Movement_AssistantLeave:
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	step_end

Route201_Movement_RivalRunToPlayerForBattle:
	walk_in_place_down
	delay_16
	delay_16
	delay_16
	walk_in_place_fast_down
	walk_in_place_fast_down
	walk_in_place_fast_down
	walk_in_place_fast_down
	walk_in_place_fast_down
	walk_in_place_fast_down
	walk_in_place_fast_down
	walk_in_place_fast_down
	walk_fast_left
	walk_fast_down
	step_end

Route201_Movement_PlayerFaceRivalForBattle:
	delay_16
	walk_in_place_up
	step_end

Route201_Movement_RivalNoticePlayer:
	walk_in_place_fast_down
	emote_exclamation_mark
	step_end

Route201_Movement_RivalRunToPlayerX14:
	walk_fast_down
	walk_fast_left
	walk_fast_left
	walk_in_place_down
	step_end

Route201_Movement_RivalWalkToGrassX14:
	walk_up
	walk_right
	walk_right
	walk_right
	walk_right
	walk_up
	walk_up
	walk_right
	walk_in_place_left
	step_end

Route201_Movement_PlayerWalkToGrassX14:
	walk_up
	walk_up
	walk_right
	walk_right
	walk_right
	walk_right
	walk_up
	walk_in_place_right
	step_end

Route201_Movement_RivalWalkToPlayer:
	walk_left
	walk_in_place_down
	step_end

Route201_Movement_PlayerWatchRivalWalkUp:
	delay_8
	walk_in_place_up
	step_end

Route201_Movement_RivalWalkBackToRun:
	walk_left
	walk_left
	walk_left
	walk_in_place_right
	step_end

Route201_Movement_PlayerWatchRivalWalkBackToRun:
	delay_16
	walk_in_place_left
	step_end

Route201_Movement_RivalRunTowardsGrass:
	walk_fast_right
	walk_fast_right
	walk_fast_right
	step_end

Route201_Movement_PlayerWatchRivalRunTowardsGrass:
	delay_16
	walk_in_place_fast_up
	step_end

Route201_Movement_NoticeProfRowan:
	emote_exclamation_mark
	delay_16
	delay_16
	walk_in_place_left
	step_end

Route201_Movement_ProfRowanEnter:
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	step_end

Route201_Movement_RivalFacePlayerThisIsProfRowan:
	walk_in_place_down
	step_end

Route201_Movement_RivalFaceProfRowanThisIsProfRowan:
	walk_in_place_left
	step_end

Route201_Movement_ProfRowanWalkAway:
	walk_left
	walk_left
	walk_left
	step_end

Route201_Movement_ProfRowanWalkBack:
	walk_right
	walk_right
	walk_right
	step_end

Route201_Movement_RivalWalkOnSpotNormalLeft:
	walk_in_place_left
	step_end

Route201_Movement_RivalWalkOnSpotFastLeft:
	walk_in_place_fast_left
	step_end

Route201_Movement_RivalFacePlayerRightPlayer:
	walk_in_place_fast_down
	step_end

Route201_Movement_PlayerFaceRivalRightPlayer:
	face_up
	step_end

Route201_Movement_PlayerFaceProfRowanWest:
	walk_in_place_left
	step_end

Route201_Movement_ProfRowanLookAround:
	walk_in_place_left
	delay_16
	delay_16
	walk_in_place_right
	step_end

Route201_Movement_AssistantEnter:
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	step_end

Route201_Movement_ProfRowanFaceAssistant:
	walk_in_place_left
	step_end

Route201_Movement_AssistantWalkOnSpotEast:
	walk_in_place_right
	step_end

Route201_Movement_ProfRowanFacePlayerEast:
	walk_in_place_right
	step_end

Route201_Movement_RivalFacePlayerICantBelieveIt:
	walk_in_place_fast_left
	step_end

Route201_Movement_RivalWalkOnSpotSouth:
	walk_in_place_down
	step_end

Route201_Movement_RivalFacePlayerDontLovePokemon:
	walk_in_place_fast_down
	step_end

Route201_Movement_RivalRunToPlayerX15:
	walk_fast_down
	walk_fast_left
	walk_in_place_down
	step_end

Route201_Movement_RivalWalkToGrassX15:
	walk_up
	walk_right
	walk_right
	walk_right
	walk_up
	walk_up
	walk_right
	walk_in_place_left
	step_end

Route201_Movement_PlayerWalkToGrassX15:
	walk_up
	walk_up
	walk_right
	walk_right
	walk_right
	walk_up
	walk_in_place_right
	step_end

Route201_Movement_RivalRunToPlayerX16:
	walk_fast_down
	step_end

Route201_Movement_RivalWalkToGrassX16:
	walk_up
	walk_right
	walk_right
	walk_up
	walk_up
	walk_right
	walk_in_place_left
	step_end

Route201_Movement_PlayerWalkToGrassX16:
	walk_up
	walk_up
	walk_right
	walk_right
	walk_up
	walk_in_place_right
	step_end

Route201_Movement_RivalRunToPlayerX17:
	walk_fast_down
	walk_fast_right
	walk_in_place_down
	step_end

Route201_Movement_RivalWalkToGrassX17:
	walk_up
	walk_right
	walk_up
	walk_up
	walk_right
	walk_in_place_left
	step_end

Route201_Movement_PlayerWalkToGrassX17:
	walk_up
	walk_up
	walk_right
	walk_up
	walk_in_place_right
	step_end

Route201_Movement_RivalWalkOnSpotNormalSouth:
	walk_in_place_down
	step_end

Route201_Movement_PlayerWalkBackWestToBriefcase:
	walk_left
	step_end

Route201_Movement_PlayerWalkBackNorthToBriefcase:
	walk_up
	step_end

Route201_Movement_PlayerWalkNorthWithRival:
	walk_up
	step_end

Route201_Movement_PlayerWalkBackWest:
	walk_left
	step_end

Route201_Movement_RivalRunsAheadToLake:
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	step_end

Route201_Text_PokemonLurkInGrass:
	.string "Wild Pokémon lurk in tall grass. They\n"
	.string "can come bursting out at any time.\p"
	.string "So, if you’re wanting to battle wild\n"
	.string "Pokémon, just walk in tall grass.\p"
	.string "If you want to avoid wild Pokémon,\n"
	.string "then stay out of the tall grass.$"

Route201_Text_PotionAsFreeSample:
	.string "Hi!\n"
	.string "I work at a Pokémon Mart.\p"
	.string "Did you know that a Pokémon’s health\n"
	.string "is measured by Hit Points (HP)?\p"
	.string "If a Pokémon runs out of HP, it\n"
	.string "faints and can’t battle anymore.\p"
	.string "If a Pokémon’s HP gets low, you\n"
	.string "should heal it with a Potion.\p"
	.string "Here, let me give you a Potion as\n"
	.string "a free sample. First one’s free!\p"
	.string "It will automatically go in the\n"
	.string "Medicine Pocket of your Bag.$"

Route201_Text_FindMartsInCitiesAndTowns:
	.string "You can find a Pokémon Mart in cities\n"
	.string "and most major towns.$"

Route201_Text_PickAPokemon:
	.string "{RIVAL}: What’s up with you?\n"
	.string "Open the briefcase and pick a Pokémon!$"

Route201_Text_SignTwinleafTown:
	.string "Rt. 201\n"
	.string "Twinleaf Town$"

Route201_Text_SignSandgemTown:
	.string "Rt. 201\n"
	.string "Sandgem Town$"

Route201_Text_RowanGoOnChooseAPokemon:
	.string "Rowan: Go on! Open the briefcase and\n"
	.string "choose a Pokémon!$"

Route201_Text_ThatLedgeIsOneWay:
	.string "That ledge is one way. Jump down\n"
	.string "for a shortcut to Twinleaf Town!$"

Route201_Text_TrainerTipsTalkToAnyone:
	.string "Trainer Tips!\p"
	.string "Don’t be shy! Talk to anyone and\n"
	.string "everyone you happen to see.\p"
	.string "By talking to people, you will get\n"
	.string "invaluable information and advice.$"

Route201_Text_IfHPIsLowGoHome:
	.string "If your Pokémon’s health--that’s its\n"
	.string "HP--is getting low, you should go home\l"
	.string "and get some rest.$"

Route201_Text_IfHPIsLowGoToAPokemonCenter:
	.string "If your Pokémon’s health--that’s its\n"
	.string "HP--is getting low, you should go to a\l"
	.string "Pokémon Center!$"

Route201_Text_ImPickingThisStarter:
	.string "{RIVAL}: Then, I choose you!\n"
	.string "I’m picking this {STR_VAR_2}!$"

Route201_Text_IHopeYoullDoWell:
	.string "Rowan: Very well! Both of you have\n"
	.string "chosen a good Pokémon, it seems.\p"
	.string "Now, listen well!\p"
	.string "The Pokémon you have been entrusted\n"
	.string "with are unfamiliar with the world.\p"
	.string "In that regard, they’re much\n"
	.string "like you.\p"
	.string "As fellow newcomers to the world,\n"
	.string "I hope you’ll do well together.$"

Route201_Text_ComeSeeMeInSandgemTown:
	.string "If you have any trouble, come see me\n"
	.string "at my lab in Sandgem Town.\p"
	.string "And now, we’ll be on our way.$"

Route201_Text_DawnWaitForMe:
	.string "Dawn: Professor!\n"
	.string "Wait for me, please!$"

Route201_Text_DawnPleaseLetMePass:
	.string "I’m sorry...\n"
	.string "Please let me pass.$"

Route201_Text_ProfRowansReallyNice:
	.string "{RIVAL}: How do you like that?\n"
	.string "Prof. Rowan’s really nice.\p"
	.string "On TV, he seems so stern and scary.$"

Route201_Text_OnlyOneThingToDo:
	.string "Heheh, {PLAYER}!\n"
	.string "We’ve both got Pokémon now.\p"
	.string "There’s only one thing to do, right?\n"
	.string "Are you up for this?$"

Route201_Text_IChallengeYouToABattle:
	.string "{RIVAL}: I’ve always wanted to\n"
	.string "say this...\p"
	.string "The time has finally come!\p"
	.string "{PLAYER}!\n"
	.string "I challenge you to a battle!$"

Route201_Text_WhewLetsGoHome:
	.string "{RIVAL}: Whew!\n"
	.string "Let’s go home.\p"
	.string "I’m beat after that battle.\n"
	.string "My Pokémon needs rest, too.\p"
	.string "See ya, {PLAYER}!$"

Route201_Text_IWonLetsGoHome:
	.string "{RIVAL}: But that battle, it could’ve\n"
	.string "gone either way. It was that close!\p"
	.string "I can tell you one thing: battling is\n"
	.string "awesomely fun!\p"
	.string "OK, let’s go home.\p"
	.string "I’m beat after that battle.\n"
	.string "My Pokémon needs rest, too.\p"
	.string "See ya, {PLAYER}!$"

Route201_Text_DontBeThatWay:
	.string "{RIVAL}: What’s with that attitude?\n"
	.string "Don’t be that way!$"

Route201_Text_LucasWaitForMe:
	.string "Lucas: Professor!\n"
	.string "Wait for me!$"

Route201_Text_LucasSorryFolks:
	.string "Uh, sorry, folks.$"

Route201_Text_TooSlow:
	.string "Too slow!$"

Route201_Text_LetsGetMoving:
	.string "{RIVAL}: All right!\n"
	.string "Let’s get moving to Prof. Rowan’s lab.$"

Route201_Text_IveGotAnIdea:
	.string "{RIVAL}: ...\n"
	.string "...\p"
	.string "What? Don’t go into the grass, right? No\n"
	.string "worries! No problem!\p"
	.string "It doesn’t matter that we don’t have\n"
	.string "any Pokémon.\p"
	.string "Trust me on this one.\n"
	.string "I’ve got an idea!\p"
	.string "Now listen. You know how wild Pokémon\n"
	.string "jump out when you go into tall grass?$"

Route201_Text_JustKeepDashing:
	.string "So, what you do is, you scoot over to\n"
	.string "the next patch of grass before any wild\l"
	.string "Pokémon can appear!\p"
	.string "If we just keep dashing, we can get to\n"
	.string "Sandgem Town without running into wild\l"
	.string "Pokémon!\p"
	.string "OK, stick with me!$"

Route201_Text_HereGoes:
	.string "OK, here goes!\p"
	.string "On your marks...$"

Route201_Text_HoldIt:
	.string "Hold it!$"

Route201_Text_YouHaveNoPokemon:
	.string "Professor: You two don’t seem to have\n"
	.string "any Pokémon between you?\p"
	.string "Then, what is the meaning of going into\n"
	.string "the tall grass?!$"

Route201_Text_RivalEllipsis:
	.string "{RIVAL}: ...\n"
	.string "...$"

Route201_Text_ProfessorEllipsis:
	.string "Professor: ...\n"
	.string "...\p"
	.string "...\n"
	.string "...$"

Route201_Text_ThisIsProfRowan:
	.string "{RIVAL}: Hey, {PLAYER}.\n"
	.string "This old guy...\p"
	.string "It’s Prof. Rowan, isn’t it?\n"
	.string "What’s he doing here...?$"

Route201_Text_HmmWhatToDo:
	.string "Professor: ...\n"
	.string "...\p"
	.string "They tried to go into the tall grass\n"
	.string "because they wanted Pokémon...\p"
	.string "Hmm...\n"
	.string "What to do...?\p"
	.string "Their world would surely change if\n"
	.string "they were to meet Pokémon...\p"
	.string "Is it right for me to put them on that\n"
	.string "path...?\p"
	.string "...\n"
	.string "...$"

Route201_Text_YouLovePokemonDoYou:
	.string "You two.\n"
	.string "You truly love Pokémon, do you?$"

Route201_Text_ILovePokemonToo:
	.string "{RIVAL}: Me, too!\n"
	.string "I love Pokémon, too!$"

Route201_Text_IWillAskOnceAgain:
	.string "Professor: I will ask you once again.\p"
	.string "You two.\n"
	.string "You truly love Pokémon, do you?$"

Route201_Text_TheAnswerWillNeverChange:
	.string "{RIVAL}: What?! You can ask a hundred\n"
	.string "times! The answer will never change!\p"
	.string "We’ll both answer a hundred times,\n"
	.string "we love Pokémon!$"

Route201_Text_RightPlayer:
	.string "Right, {PLAYER}?$"

Route201_Text_ItWorriesMe:
	.string "Professor: ...A pair of reckless kids who\n"
	.string "foolishly try to enter tall grass\l"
	.string "without Pokémon of their own...?\p"
	.string "It worries me what people like that\n"
	.string "would do with Pokémon.$"

Route201_Text_GiveAPokemonToMyFriend:
	.string "{RIVAL}: ...Uh...\n"
	.string "Well, I, uh...\p"
	.string "...\n"
	.string "...\p"
	.string "Well, then forget about me, but give\n"
	.string "a Pokémon to my friend here!\p"
	.string "I mean, it was me who tried to go into\n"
	.string "the tall grass and all...$"

Route201_Text_EntrustYouWithPokemon:
	.string "Professor: !\p"
	.string "How big of you...\p"
	.string "Very well, then!\n"
	.string "I will entrust you two with Pokémon!\p"
	.string "I apologize for putting you through\n"
	.string "that exercise.\p"
	.string "However!\p"
	.string "You must promise me that you will never\n"
	.string "recklessly endanger yourselves again.\p"
	.string "Now, then...\p"
	.string "Hm?\n"
	.string "Now, where...?$"

Route201_Text_DawnYouLeftYourBriefcase:
	.string "Dawn: Professor Rowan.\p"
	.string "You left your briefcase at the lake!$"

Route201_Text_OhIsSomethingWrong:
	.string "Oh?\n"
	.string "Is something wrong here?$"

Route201_Text_NiceWorkDawn:
	.string "Rowan: Ah! There it is!\n"
	.string "Dawn, nice work.\p"
	.string "What I was about to do was to entrust\n"
	.string "these two with their own Pokémon.$"

Route201_Text_DawnPokemonHardToReplace:
	.string "Dawn: Pardon?!\p"
	.string "Those Pokémon are hard to replace.\n"
	.string "Are you sure about giving them away?$"

Route201_Text_PeopleShouldMeetPokemon:
	.string "Rowan: Hm!\p"
	.string "We exist side by side with Pokémon.\p"
	.string "There comes a time when people should\n"
	.string "meet Pokémon.\p"
	.string "There is a world that should be\n"
	.string "explored together.\p"
	.string "For them, today is that time.\n"
	.string "The place, right here.$"

Route201_Text_GoOnChooseAPokemon:
	.string "Go on! Open the briefcase and choose\n"
	.string "a Pokémon!$"

Route201_Text_ICantBelieveIt:
	.string "{RIVAL}: Really?!\n"
	.string "Prof. Rowan!\p"
	.string "I can’t believe it! I’m so happy now\n"
	.string "that I can’t keep a straight face!$"

Route201_Text_YouCanChooseFirst:
	.string "Hey, {PLAYER}.\n"
	.string "You can choose first.\p"
	.string "Hey, I’m practically a grown-up.\n"
	.string "I have to show some class here.$"

Route201_Text_LucasYouLeftYourBriefcase:
	.string "Lucas: Professor Rowan!\p"
	.string "You left your briefcase behind at\n"
	.string "the lake.$"

Route201_Text_IsSomethingWrong:
	.string "Is something wrong here?$"

Route201_Text_NiceWorkLucas:
	.string "Rowan: Ah! There it is!\n"
	.string "Lucas, nice work.\p"
	.string "What I was about to do was to entrust\n"
	.string "these two with their own Pokémon.$"

Route201_Text_LucasThosePokemonAreCrucial:
	.string "Lucas: Wha...?!\p"
	.string "Those Pokémon are crucial.\n"
	.string "You’re giving them away?$"

Route201_Text_ThatJokesGettingOld:
	.string "{RIVAL}: ...\n"
	.string "That joke’s getting old!$"

Route201_Text_YoureNotMakingSense:
	.string "{RIVAL}: Whoa, hold up!\n"
	.string "You’re not making any sense here!$"

Route201_Text_IDidntCatchThat:
	.string "Professor: Er-hem!\p"
	.string "I didn’t quite catch that, so I will\n"
	.string "ask you again.\p"
	.string "You two.\n"
	.string "You truly love Pokémon, do you?$"

Route201_Text_TheLakesNotThatWay:
	.string "{RIVAL}: Heheh, {PLAYER}.\n"
	.string "The lake’s not that way!$"

Route201_Text_ISaidTheLakesNotThatWay:
	.string "{RIVAL}: Hey, {PLAYER}!\n"
	.string "I said, the lake’s not that way!$"

Route201_Text_LetsCatchThatLegendary:
	.string "{RIVAL}: Too slow!\n"
	.string "{PLAYER}, I’m sick of waiting!\p"
	.string "I’m going to go see Prof. Rowan, so I\n"
	.string "can thank him properly.\p"
	.string "So, I had this great idea.\n"
	.string "Listen up, OK?\p"
	.string "You know that lake where we always\n"
	.string "play at?\p"
	.string "You know how they say a legendary\n"
	.string "Pokémon lives there?\p"
	.string "You guessed it!\n"
	.string "Let’s catch that Pokémon.\p"
	.string "That’ll make Prof. Rowan happy.\n"
	.string "I’m sure of that!$"

Route201_Text_NothingToFear:
	.string "{RIVAL}: Me and you together,\n"
	.string "we’ve got nothing to fear!$"

Route201_Text_RivalDefeat:
	.string "What are you saying?!\n"
	.string "We ended up losing?!$"

Route201_Text_RivalVictory:
	.string "Aha...\n"
	.string "Ahaha... I won? I won!$"
