TwinleafTown_PlayersHouse_1F_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, TwinleafTown_PlayersHouse_1F_OnTransition
	map_script MAP_SCRIPT_ON_FRAME_TABLE, TwinleafTown_PlayersHouse_1F_OnFrame
	map_script MAP_SCRIPT_ON_WARP_INTO_MAP_TABLE, TwinleafTown_PlayersHouse_1F_OnWarp
	.byte 0

TwinleafTown_PlayersHouse_1F_OnTransition:
	call_if_eq VAR_TWINLEAF_HOME_STATE, 3, TwinleafTown_PlayersHouse_1F_EventScript_SetMomPositionForCutsceneAfterRivalBattle
	end

TwinleafTown_PlayersHouse_1F_OnFrame:
	map_script_2 VAR_TWINLEAF_HOME_STATE, 0, TwinleafTown_PlayersHouse_1F_EventScript_RivalAlreadyLeft
	map_script_2 VAR_TWINLEAF_HOME_STATE, 3, TwinleafTown_PlayersHouse_1F_EventScript_CutsceneAfterRivalBattle
	.2byte 0

TwinleafTown_PlayersHouse_1F_OnWarp:
	map_script_2 VAR_TWINLEAF_HOME_STATE, 3, TwinleafTown_PlayersHouse_1F_EventScript_PlayerLooksUp
	.2byte 0

TwinleafTown_PlayersHouse_1F_EventScript_PlayerLooksUp::
	turnobject LOCALID_PLAYER, DIR_NORTH
	end

TwinleafTown_PlayersHouse_1F_EventScript_Mom::
	lockall
	faceplayer
	goto_if_set FLAG_TEMP_2, TwinleafTown_PlayersHouse_1F_EventScript_DoMomMessage
	goto_if_ge VAR_TWINLEAF_HOME_STATE, 7, TwinleafTown_PlayersHouse_1F_EventScript_CallTakeAQuickRest2
	goto_if_eq VAR_TWINLEAF_HOME_STATE, 6, TwinleafTown_PlayersHouse_1F_EventScript_EnjoyYourAdventure
	goto_if_set FLAG_SYS_POKEDEX_GET, TwinleafTown_PlayersHouse_1F_EventScript_MomGiveJournal
	goto_if_ge VAR_TWINLEAF_HOME_STATE, 5, TwinleafTown_PlayersHouse_1F_EventScript_CallTakeAQuickRest
	goto_if_ge VAR_TWINLEAF_HOME_STATE, 4, TwinleafTown_PlayersHouse_1F_EventScript_IllReadTheInstructions
	goto_if_set FLAG_TWINLEAF_MOM_WARNED_PLAYER, TwinleafTown_PlayersHouse_1F_EventScript_IsntRivalWaiting
	goto_if_ge VAR_TWINLEAF_HOME_STATE, 2, TwinleafTown_PlayersHouse_1F_EventScript_YouTakeCareNow
	goto_if_set FLAG_TWINLEAF_TALKED_TO_MOM, TwinleafTown_PlayersHouse_1F_EventScript_KnowHowImpatientRivalIs
	setflag FLAG_TWINLEAF_TALKED_TO_MOM
	msgbox TwinleafTown_PlayersHouse_1F_Text_RivalAlreadyLeft, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

TwinleafTown_PlayersHouse_1F_EventScript_DoMomMessage:
	goto TwinleafTown_PlayersHouse_1F_EventScript_DoMomRandomMessage

TwinleafTown_PlayersHouse_1F_EventScript_DoMomRandomMessage:
	random 4
	goto_if_eq VAR_RESULT, 0, TwinleafTown_PlayersHouse_1F_EventScript_PokemonAreLookingGood
	goto_if_eq VAR_RESULT, 1, TwinleafTown_PlayersHouse_1F_EventScript_TreatPokemonWithKindness
	goto_if_eq VAR_RESULT, 2, TwinleafTown_PlayersHouse_1F_EventScript_RemindsMeOfYourFather
	goto_if_eq VAR_RESULT, 3, TwinleafTown_PlayersHouse_1F_EventScript_IVisitRivalsMom
	end

TwinleafTown_PlayersHouse_1F_EventScript_PokemonAreLookingGood:
	msgbox TwinleafTown_PlayersHouse_1F_Text_PokemonAreLookingGood, MSGBOX_DEFAULT
	goto TwinleafTown_PlayersHouse_1F_EventScript_CloseMessage

TwinleafTown_PlayersHouse_1F_EventScript_CloseMessage:
	closemessage
	releaseall
	end

TwinleafTown_PlayersHouse_1F_EventScript_TreatPokemonWithKindness:
	msgbox TwinleafTown_PlayersHouse_1F_Text_TreatPokemonWithKindness, MSGBOX_DEFAULT
	goto TwinleafTown_PlayersHouse_1F_EventScript_CloseMessage

TwinleafTown_PlayersHouse_1F_EventScript_RemindsMeOfYourFather:
	msgbox TwinleafTown_PlayersHouse_1F_Text_RemindsMeOfYourFather, MSGBOX_DEFAULT
	goto TwinleafTown_PlayersHouse_1F_EventScript_CloseMessage

TwinleafTown_PlayersHouse_1F_EventScript_IVisitRivalsMom:
	msgbox TwinleafTown_PlayersHouse_1F_Text_IVisitRivalsMom, MSGBOX_DEFAULT
	goto TwinleafTown_PlayersHouse_1F_EventScript_CloseMessage

TwinleafTown_PlayersHouse_1F_EventScript_CallTakeAQuickRest2:
	call TwinleafTown_PlayersHouse_1F_EventScript_TakeAQuickRest
	releaseall
	end

TwinleafTown_PlayersHouse_1F_EventScript_TakeAQuickRest:
	gettimeofday
	copyvar VAR_RESULT, VAR_0x8000
	call_if_eq VAR_RESULT, TIME_MORNING, TwinleafTown_PlayersHouse_1F_EventScript_MorningTakeAQuickRest
	call_if_eq VAR_RESULT, TIME_DAY, TwinleafTown_PlayersHouse_1F_EventScript_DayTakeAQuickRest
	call_if_eq VAR_RESULT, TIME_EVENING, TwinleafTown_PlayersHouse_1F_EventScript_TwilightTakeAQuickRest
	call_if_eq VAR_RESULT, TIME_NIGHT, TwinleafTown_PlayersHouse_1F_EventScript_NightTakeAQuickRest
	closemessage
	fadescreen FADE_TO_BLACK
	playfanfare MUS_HEAL
	waitfanfare
	special HealPlayerParty
	fadescreen FADE_FROM_BLACK
	setflag FLAG_TEMP_2
	return

TwinleafTown_PlayersHouse_1F_EventScript_MorningTakeAQuickRest:
	msgbox TwinleafTown_PlayersHouse_1F_Text_MorningTakeAQuickRest, MSGBOX_DEFAULT
	return

TwinleafTown_PlayersHouse_1F_EventScript_DayTakeAQuickRest:
	msgbox TwinleafTown_PlayersHouse_1F_Text_DayTakeAQuickRest, MSGBOX_DEFAULT
	return

TwinleafTown_PlayersHouse_1F_EventScript_TwilightTakeAQuickRest:
	msgbox TwinleafTown_PlayersHouse_1F_Text_DayTakeAQuickRest, MSGBOX_DEFAULT
	return

TwinleafTown_PlayersHouse_1F_EventScript_NightTakeAQuickRest:
	msgbox TwinleafTown_PlayersHouse_1F_Text_NightTakeAQuickRest, MSGBOX_DEFAULT
	return

TwinleafTown_PlayersHouse_1F_EventScript_EnjoyYourAdventure:
	msgbox TwinleafTown_PlayersHouse_1F_Text_EnjoyYourAdventure2, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

TwinleafTown_PlayersHouse_1F_EventScript_MomGiveJournal:
	call TwinleafTown_PlayersHouse_1F_EventScript_TakeAQuickRest
	msgbox TwinleafTown_PlayersHouse_1F_Text_YourMomsGotYourBack, MSGBOX_DEFAULT
	playfanfare MUS_OBTAIN_ITEM
	message TwinleafTown_PlayersHouse_1F_Text_ReceivedJournal
	waitmessage
	waitfanfare
	msgbox TwinleafTown_PlayersHouse_1F_Text_ThatsAJournal, MSGBOX_DEFAULT
	specialvar VAR_TEMP_3, GetPlayerFacingDirection
	goto_if_eq VAR_TEMP_3, DIR_SOUTH, TwinleafTown_PlayersHouse_1F_EventScript_MotherTurnAwaySouth
	goto TwinleafTown_PlayersHouse_1F_EventScript_MotherTurnAwayNorth

TwinleafTown_PlayersHouse_1F_EventScript_MotherTurnAwaySouth:
	applymovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_MOM, TwinleafTown_PlayersHouse_1F_Movement_MotherTurnAwaySouth
	waitmovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_MOM
	goto TwinleafTown_PlayersHouse_1F_EventScript_RivalsMomEnters

TwinleafTown_PlayersHouse_1F_EventScript_RivalsMomEnters:
	msgbox TwinleafTown_PlayersHouse_1F_Text_IWishICouldGoInstead, MSGBOX_DEFAULT
	faceplayer
	msgbox TwinleafTown_PlayersHouse_1F_Text_GoEnjoyYourAdventure, MSGBOX_DEFAULT
	closemessage
	playse SE_DOOR
	clearflag FLAG_HIDE_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_RIVALS_MOM
	addobject LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_RIVALS_MOM
	waitse
	applymovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_MOM, TwinleafTown_PlayersHouse_1F_Movement_MomNoticeRivalsMom
	applymovement LOCALID_PLAYER, TwinleafTown_PlayersHouse_1F_Movement_PlayerFaceRivalsMom
	waitmovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_MOM
	waitmovement LOCALID_PLAYER
	applymovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_RIVALS_MOM, TwinleafTown_PlayersHouse_1F_Movement_RivalsMomEnter
	waitmovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_RIVALS_MOM
	call_if_eq VAR_TEMP_3, DIR_NORTH, TwinleafTown_PlayersHouse_1F_EventScript_PlayerTurnWestToRivalsMom
	msgbox TwinleafTown_PlayersHouse_1F_Text_AskIsRivalHere, MSGBOX_DEFAULT
	applymovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_MOM, TwinleafTown_PlayersHouse_1F_Movement_MomWalkOnSpotSouth
	waitmovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_MOM
	msgbox TwinleafTown_PlayersHouse_1F_Text_NoHesNot, MSGBOX_DEFAULT
	msgbox TwinleafTown_PlayersHouse_1F_Text_HeMustHaveLeftAlready, MSGBOX_DEFAULT
	msgbox TwinleafTown_PlayersHouse_1F_Text_PlayerWillDeliverThat, MSGBOX_DEFAULT
	goto_if_eq VAR_TEMP_3, DIR_NORTH, TwinleafTown_PlayersHouse_1F_EventScript_PlayerAndMomFaceEachOtherNorth
	goto_if_eq VAR_TEMP_3, DIR_SOUTH, TwinleafTown_PlayersHouse_1F_EventScript_PlayerAndMomFaceEachOtherSouth
	goto_if_eq VAR_TEMP_3, DIR_WEST, TwinleafTown_PlayersHouse_1F_EventScript_PlayerAndMomFaceEachOtherWest
	goto_if_eq VAR_TEMP_3, DIR_EAST, TwinleafTown_PlayersHouse_1F_EventScript_PlayerAndMomFaceEachOtherEast
	end

TwinleafTown_PlayersHouse_1F_EventScript_PlayerTurnWestToRivalsMom:
	applymovement LOCALID_PLAYER, TwinleafTown_PlayersHouse_1F_Movement_PlayerTurnWestToFaceRivalsMom
	waitmovement LOCALID_PLAYER
	return

TwinleafTown_PlayersHouse_1F_EventScript_PlayerAndMomFaceEachOtherNorth:
	applymovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_MOM, TwinleafTown_PlayersHouse_1F_Movement_MomTurnSouthToPlayer
	applymovement LOCALID_PLAYER, TwinleafTown_PlayersHouse_1F_Movement_PlayerTurnNorthToMom
	waitmovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_MOM
	waitmovement LOCALID_PLAYER
	goto TwinleafTown_PlayersHouse_1F_EventScript_WontYouPlayer

TwinleafTown_PlayersHouse_1F_EventScript_WontYouPlayer:
	msgbox TwinleafTown_PlayersHouse_1F_Text_WontYouPlayer, MSGBOX_DEFAULT
	closemessage
	goto_if_eq VAR_TEMP_3, DIR_NORTH, TwinleafTown_PlayersHouse_1F_EventScript_PlayerAndRivalsMomFaceEachOtherNorth
	goto_if_eq VAR_TEMP_3, DIR_SOUTH, TwinleafTown_PlayersHouse_1F_EventScript_PlayerAndRivalsMomFaceEachOtherSouth
	goto_if_eq VAR_TEMP_3, DIR_WEST, TwinleafTown_PlayersHouse_1F_EventScript_PlayerAndRivalsMomFaceEachOtherWest
	goto_if_eq VAR_TEMP_3, DIR_EAST, TwinleafTown_PlayersHouse_1F_EventScript_PlayerAndRivalsMomFaceEachOtherEast
	end

TwinleafTown_PlayersHouse_1F_EventScript_PlayerAndRivalsMomFaceEachOtherNorth:
	applymovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_RIVALS_MOM, TwinleafTown_PlayersHouse_1F_Movement_RivalsMomTurnEastToPlayer
	applymovement LOCALID_PLAYER, TwinleafTown_PlayersHouse_1F_Movement_PlayerTurnWestToRivalsMom
	waitmovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_RIVALS_MOM
	waitmovement LOCALID_PLAYER
	goto TwinleafTown_PlayersHouse_1F_EventScript_TakeThisToRival

TwinleafTown_PlayersHouse_1F_EventScript_TakeThisToRival:
	checkplayergender
	goto_if_eq VAR_RESULT, MALE, TwinleafTown_PlayersHouse_1F_EventScript_TakeThisToRivalMale
	goto TwinleafTown_PlayersHouse_1F_EventScript_TakeThisToRivalFemale

TwinleafTown_PlayersHouse_1F_EventScript_TakeThisToRivalMale:
	msgbox TwinleafTown_PlayersHouse_1F_Text_TakeThisToRivalMale, MSGBOX_DEFAULT
	goto TwinleafTown_PlayersHouse_1F_EventScript_ReceiveParcel

TwinleafTown_PlayersHouse_1F_EventScript_ReceiveParcel:
	giveitem ITEM_PARCEL
	setflag FLAG_RECEIVED_RIVALS_PARCEL
	msgbox TwinleafTown_PlayersHouse_1F_Text_EnjoyYourAdventure, MSGBOX_DEFAULT
	msgbox TwinleafTown_PlayersHouse_1F_Text_ProbablyStraightToJubilife, MSGBOX_DEFAULT
	closemessage
	goto_if_eq VAR_TEMP_3, DIR_NORTH, TwinleafTown_PlayersHouse_1F_EventScript_RivalsMomLeaveNorth
	goto_if_eq VAR_TEMP_3, DIR_SOUTH, TwinleafTown_PlayersHouse_1F_EventScript_RivalsMomLeaveSouth
	goto_if_eq VAR_TEMP_3, DIR_WEST, TwinleafTown_PlayersHouse_1F_EventScript_RivalsMomLeaveWest
	goto_if_eq VAR_TEMP_3, DIR_EAST, TwinleafTown_PlayersHouse_1F_EventScript_RivalsMomLeaveEast
	end

TwinleafTown_PlayersHouse_1F_EventScript_RivalsMomLeaveNorth:
	applymovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_RIVALS_MOM, TwinleafTown_PlayersHouse_1F_Movement_RivalsMomLeaveNorth
	applymovement LOCALID_PLAYER, TwinleafTown_PlayersHouse_1F_Movement_PlayerWatchRivalsMomLeaveNorth
	waitmovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_RIVALS_MOM
	waitmovement LOCALID_PLAYER
	goto TwinleafTown_PlayersHouse_1F_EventScript_RemoveRivalsMom

TwinleafTown_PlayersHouse_1F_EventScript_RemoveRivalsMom:
	playse SE_EXIT
	removeobject LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_RIVALS_MOM
	setvar VAR_TWINLEAF_HOME_STATE, 6
	releaseall
	end

TwinleafTown_PlayersHouse_1F_EventScript_RivalsMomLeaveSouth:
	applymovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_RIVALS_MOM, TwinleafTown_PlayersHouse_1F_Movement_RivalsMomLeaveSouth
	applymovement LOCALID_PLAYER, TwinleafTown_PlayersHouse_1F_Movement_PlayerWatchRivalsMomLeaveSouth
	applymovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_MOM, TwinleafTown_PlayersHouse_1F_Movement_MomWatchRivalsMomLeaveSouth
	waitmovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_RIVALS_MOM
	waitmovement LOCALID_PLAYER
	waitmovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_MOM
	goto TwinleafTown_PlayersHouse_1F_EventScript_RemoveRivalsMom

TwinleafTown_PlayersHouse_1F_EventScript_RivalsMomLeaveWest:
	applymovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_RIVALS_MOM, TwinleafTown_PlayersHouse_1F_Movement_RivalsMomLeaveWest
	applymovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_MOM, TwinleafTown_PlayersHouse_1F_Movement_MomWatchRivalsMomLeaveWest
	waitmovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_RIVALS_MOM
	waitmovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_MOM
	goto TwinleafTown_PlayersHouse_1F_EventScript_RemoveRivalsMom

TwinleafTown_PlayersHouse_1F_EventScript_RivalsMomLeaveEast:
	applymovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_RIVALS_MOM, TwinleafTown_PlayersHouse_1F_Movement_RivalsMomLeaveEast
	applymovement LOCALID_PLAYER, TwinleafTown_PlayersHouse_1F_Movement_PlayerWatchRivalsMomLeaveEast
	waitmovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_RIVALS_MOM
	waitmovement LOCALID_PLAYER
	goto TwinleafTown_PlayersHouse_1F_EventScript_RemoveRivalsMom

TwinleafTown_PlayersHouse_1F_EventScript_TakeThisToRivalFemale:
	msgbox TwinleafTown_PlayersHouse_1F_Text_TakeThisToRivalFemale, MSGBOX_DEFAULT
	goto TwinleafTown_PlayersHouse_1F_EventScript_ReceiveParcel

TwinleafTown_PlayersHouse_1F_EventScript_PlayerAndRivalsMomFaceEachOtherSouth:
	applymovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_RIVALS_MOM, TwinleafTown_PlayersHouse_1F_Movement_RivalsMomWalkNorthToPlayer
	applymovement LOCALID_PLAYER, TwinleafTown_PlayersHouse_1F_Movement_PlayerTurnWestToRivalsMomWithDelay
	waitmovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_RIVALS_MOM
	waitmovement LOCALID_PLAYER
	goto TwinleafTown_PlayersHouse_1F_EventScript_TakeThisToRival

TwinleafTown_PlayersHouse_1F_EventScript_PlayerAndRivalsMomFaceEachOtherWest:
	applymovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_RIVALS_MOM, TwinleafTown_PlayersHouse_1F_Movement_RivalsMomWalkEastToPlayer
	applymovement LOCALID_PLAYER, TwinleafTown_PlayersHouse_1F_Movement_PlayerTurnSouthToRivalsMomWithDelay
	waitmovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_RIVALS_MOM
	waitmovement LOCALID_PLAYER
	goto TwinleafTown_PlayersHouse_1F_EventScript_TakeThisToRival

TwinleafTown_PlayersHouse_1F_EventScript_PlayerAndRivalsMomFaceEachOtherEast:
	applymovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_RIVALS_MOM, TwinleafTown_PlayersHouse_1F_Movement_RivalsMomTurnNorthToPlayer
	applymovement LOCALID_PLAYER, TwinleafTown_PlayersHouse_1F_Movement_PlayerTurnSouthToRivalsMom
	waitmovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_RIVALS_MOM
	waitmovement LOCALID_PLAYER
	goto TwinleafTown_PlayersHouse_1F_EventScript_TakeThisToRival

TwinleafTown_PlayersHouse_1F_EventScript_PlayerAndMomFaceEachOtherSouth:
	applymovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_MOM, TwinleafTown_PlayersHouse_1F_Movement_MomTurnNorthToPlayer
	applymovement LOCALID_PLAYER, TwinleafTown_PlayersHouse_1F_Movement_PlayerTurnSouthToMom
	waitmovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_MOM
	waitmovement LOCALID_PLAYER
	goto TwinleafTown_PlayersHouse_1F_EventScript_WontYouPlayer

TwinleafTown_PlayersHouse_1F_EventScript_PlayerAndMomFaceEachOtherWest:
	applymovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_MOM, TwinleafTown_PlayersHouse_1F_Movement_MomTurnEastToPlayer
	applymovement LOCALID_PLAYER, TwinleafTown_PlayersHouse_1F_Movement_PlayerTurnWestToMom
	waitmovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_MOM
	waitmovement LOCALID_PLAYER
	goto TwinleafTown_PlayersHouse_1F_EventScript_WontYouPlayer

TwinleafTown_PlayersHouse_1F_EventScript_PlayerAndMomFaceEachOtherEast:
	applymovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_MOM, TwinleafTown_PlayersHouse_1F_Movement_MomTurnWestToPlayer
	applymovement LOCALID_PLAYER, TwinleafTown_PlayersHouse_1F_Movement_PlayerTurnEastToMom
	waitmovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_MOM
	waitmovement LOCALID_PLAYER
	goto TwinleafTown_PlayersHouse_1F_EventScript_WontYouPlayer

TwinleafTown_PlayersHouse_1F_EventScript_MotherTurnAwayNorth:
	applymovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_MOM, TwinleafTown_PlayersHouse_1F_Movement_MotherTurnAwayNorth
	waitmovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_MOM
	goto TwinleafTown_PlayersHouse_1F_EventScript_RivalsMomEnters

TwinleafTown_PlayersHouse_1F_EventScript_CallTakeAQuickRest:
	call TwinleafTown_PlayersHouse_1F_EventScript_TakeAQuickRest
	releaseall
	end

TwinleafTown_PlayersHouse_1F_EventScript_IllReadTheInstructions:
	msgbox TwinleafTown_PlayersHouse_1F_Text_IllReadTheInstructions, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

TwinleafTown_PlayersHouse_1F_EventScript_IsntRivalWaiting:
	msgbox TwinleafTown_PlayersHouse_1F_Text_IsntRivalWaiting, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

TwinleafTown_PlayersHouse_1F_EventScript_YouTakeCareNow:
	setflag FLAG_TWINLEAF_MOM_WARNED_PLAYER
	msgbox TwinleafTown_PlayersHouse_1F_Text_YouTakeCareNow, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

TwinleafTown_PlayersHouse_1F_EventScript_KnowHowImpatientRivalIs:
	msgbox TwinleafTown_PlayersHouse_1F_Text_KnowHowImpatientRivalIs, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

TwinleafTown_PlayersHouse_1F_EventScript_RivalsMom::
	msgbox TwinleafTown_PlayersHouse_1F_Text_ProbablyStraightToJubilife, MSGBOX_NPC
	end

TwinleafTown_PlayersHouse_1F_EventScript_TV::
	gettimeofday
	copyvar VAR_RESULT, VAR_0x8000
	goto_if_eq VAR_RESULT, TIME_MORNING, TwinleafTown_PlayersHouse_1F_EventScript_CuteContestDigest
	goto_if_eq VAR_RESULT, TIME_DAY, TwinleafTown_PlayersHouse_1F_EventScript_SmartContestDigest
	goto_if_eq VAR_RESULT, TIME_EVENING, TwinleafTown_PlayersHouse_1F_EventScript_SmartContestDigest
	goto_if_eq VAR_RESULT, TIME_NIGHT, TwinleafTown_PlayersHouse_1F_EventScript_ToughContestDigest
	end

TwinleafTown_PlayersHouse_1F_EventScript_CuteContestDigest:
	msgbox TwinleafTown_PlayersHouse_1F_Text_CuteContestDigest, MSGBOX_SIGN
	end

TwinleafTown_PlayersHouse_1F_EventScript_SmartContestDigest:
	msgbox TwinleafTown_PlayersHouse_1F_Text_SmartContestDigest, MSGBOX_SIGN
	end

TwinleafTown_PlayersHouse_1F_EventScript_ToughContestDigest:
	msgbox TwinleafTown_PlayersHouse_1F_Text_ToughContestDigest, MSGBOX_SIGN
	end

TwinleafTown_PlayersHouse_1F_EventScript_Refrigerator::
	msgbox TwinleafTown_PlayersHouse_1F_Text_MomsFavoriteDessert, MSGBOX_SIGN
	end

TwinleafTown_PlayersHouse_1F_EventScript_KitchenSink::
	msgbox TwinleafTown_PlayersHouse_1F_Text_MomsKitchenIsSpotless, MSGBOX_SIGN
	end

TwinleafTown_PlayersHouse_1F_EventScript_KitchenCounter::
	msgbox TwinleafTown_PlayersHouse_1F_Text_WhereMomDoesDeliciousCooking, MSGBOX_SIGN
	end

TwinleafTown_PlayersHouse_1F_EventScript_DontGoIntoTallGrassTrigger::
	lockall
	goto TwinleafTown_PlayersHouse_1F_EventScript_PlayerAndMomFaceEachOther

TwinleafTown_PlayersHouse_1F_EventScript_PlayerAndMomFaceEachOther:
	applymovement LOCALID_PLAYER, TwinleafTown_PlayersHouse_1F_Movement_PlayerAtDoorFaceMom
	applymovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_MOM, TwinleafTown_PlayersHouse_1F_Movement_MomFacePlayerAtDoor
	waitmovement LOCALID_PLAYER
	waitmovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_MOM
	goto TwinleafTown_PlayersHouse_1F_EventScript_DontGoIntoTallGrass

TwinleafTown_PlayersHouse_1F_EventScript_DontGoIntoTallGrass:
	setvar VAR_TWINLEAF_HOME_STATE, 2
	msgbox TwinleafTown_PlayersHouse_1F_Text_DontGoIntoTallGrass, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

TwinleafTown_PlayersHouse_1F_EventScript_SetMomPositionForCutsceneAfterRivalBattle:
	setobjectxyperm LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_MOM, 1, 4
	setobjectmovementtype LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_MOM, MOVEMENT_TYPE_FACE_UP
	return

TwinleafTown_PlayersHouse_1F_EventScript_RivalAlreadyLeft::
	lockall
	applymovement LOCALID_PLAYER, TwinleafTown_PlayersHouse_1F_Movement_PlayerFaceMom
	applymovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_MOM, TwinleafTown_PlayersHouse_1F_Movement_MomWalkFromCouchToPlayer
	waitmovement LOCALID_PLAYER
	waitmovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_MOM
	setflag FLAG_TWINLEAF_TALKED_TO_MOM
	msgbox TwinleafTown_PlayersHouse_1F_Text_RivalAlreadyLeft, MSGBOX_DEFAULT
	closemessage
	delay 30
	applymovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_MOM, TwinleafTown_PlayersHouse_1F_Movement_MomWalkFromPlayerToCouch
	waitmovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_MOM
	setvar VAR_TWINLEAF_HOME_STATE, 1
	releaseall
	end

TwinleafTown_PlayersHouse_1F_EventScript_CutsceneAfterRivalBattle::
	lockall
	delay 60
	applymovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_MOM, TwinleafTown_PlayersHouse_1F_Movement_MomWalkFromKitchenToCouch
	applymovement LOCALID_PLAYER, TwinleafTown_PlayersHouse_1F_Movement_PlayerFollowMomToCouch
	waitmovement LOCALID_TWINLEAF_TOWN_PLAYERS_HOUSE_1F_MOM
	waitmovement LOCALID_PLAYER
	delay 60
	msgbox TwinleafTown_PlayersHouse_1F_Text_WowThatHappenedToYou, MSGBOX_DEFAULT
	closemessage
	delay 60
	msgbox TwinleafTown_PlayersHouse_1F_Text_PutTheseOn, MSGBOX_DEFAULT
	setflag FLAG_RECEIVED_RUNNING_SHOES
	setflag FLAG_SYS_B_DASH
	playfanfare MUS_OBTAIN_ITEM
	message TwinleafTown_PlayersHouse_1F_Text_PlayerReceivedRunningShoes
	waitmessage
	waitfanfare
	msgbox TwinleafTown_PlayersHouse_1F_Text_LetMeReadTheInstructions, MSGBOX_DEFAULT
	closemessage
	setvar VAR_TWINLEAF_HOME_STATE, 4
	releaseall
	end

TwinleafTown_PlayersHouse_1F_Movement_MotherTurnAwaySouth:
	walk_in_place_down
	step_end

TwinleafTown_PlayersHouse_1F_Movement_MomNoticeRivalsMom:
	walk_in_place_down
	emote_exclamation_mark
	step_end

TwinleafTown_PlayersHouse_1F_Movement_PlayerFaceRivalsMom:
	walk_in_place_down
	step_end

TwinleafTown_PlayersHouse_1F_Movement_RivalsMomEnter:
	walk_up
	walk_in_place_right
	step_end

TwinleafTown_PlayersHouse_1F_Movement_MomWalkOnSpotSouth:
	walk_in_place_down
	step_end

TwinleafTown_PlayersHouse_1F_Movement_PlayerTurnWestToFaceRivalsMom:
	walk_in_place_left
	step_end

TwinleafTown_PlayersHouse_1F_Movement_MomTurnSouthToPlayer:
	walk_in_place_down
	step_end

TwinleafTown_PlayersHouse_1F_Movement_PlayerTurnNorthToMom:
	walk_in_place_up
	step_end

TwinleafTown_PlayersHouse_1F_Movement_RivalsMomTurnEastToPlayer:
	walk_in_place_right
	step_end

TwinleafTown_PlayersHouse_1F_Movement_PlayerTurnWestToRivalsMom:
	walk_in_place_left
	step_end

TwinleafTown_PlayersHouse_1F_Movement_RivalsMomLeaveNorth:
	walk_down
	walk_in_place_down
	step_end

TwinleafTown_PlayersHouse_1F_Movement_PlayerWatchRivalsMomLeaveNorth:
	walk_in_place_down
	step_end

TwinleafTown_PlayersHouse_1F_Movement_RivalsMomLeaveSouth:
	walk_down
	walk_down
	walk_down
	walk_in_place_down
	step_end

TwinleafTown_PlayersHouse_1F_Movement_PlayerWatchRivalsMomLeaveSouth:
	walk_in_place_down
	step_end

TwinleafTown_PlayersHouse_1F_Movement_MomWatchRivalsMomLeaveSouth:
	delay_16
	walk_in_place_down
	step_end

TwinleafTown_PlayersHouse_1F_Movement_RivalsMomLeaveWest:
	walk_left
	walk_left
	walk_down
	walk_in_place_down
	step_end

TwinleafTown_PlayersHouse_1F_Movement_MomWatchRivalsMomLeaveWest:
	walk_in_place_down
	step_end

TwinleafTown_PlayersHouse_1F_Movement_RivalsMomLeaveEast:
	walk_down
	walk_in_place_down
	step_end

TwinleafTown_PlayersHouse_1F_Movement_PlayerWatchRivalsMomLeaveEast:
	walk_in_place_down
	step_end

TwinleafTown_PlayersHouse_1F_Movement_RivalsMomWalkNorthToPlayer:
	walk_up
	walk_up
	walk_in_place_right
	step_end

TwinleafTown_PlayersHouse_1F_Movement_PlayerTurnWestToRivalsMomWithDelay:
	delay_16
	delay_16
	walk_in_place_left
	step_end

TwinleafTown_PlayersHouse_1F_Movement_RivalsMomWalkEastToPlayer:
	walk_right
	walk_right
	walk_in_place_up
	step_end

TwinleafTown_PlayersHouse_1F_Movement_PlayerTurnSouthToRivalsMomWithDelay:
	delay_16
	delay_16
	walk_in_place_down
	step_end

TwinleafTown_PlayersHouse_1F_Movement_RivalsMomTurnNorthToPlayer:
	walk_in_place_up
	step_end

TwinleafTown_PlayersHouse_1F_Movement_PlayerTurnSouthToRivalsMom:
	walk_in_place_down
	step_end

TwinleafTown_PlayersHouse_1F_Movement_MomTurnNorthToPlayer:
	walk_in_place_up
	step_end

TwinleafTown_PlayersHouse_1F_Movement_PlayerTurnSouthToMom:
	walk_in_place_down
	step_end

TwinleafTown_PlayersHouse_1F_Movement_MomTurnEastToPlayer:
	walk_in_place_right
	step_end

TwinleafTown_PlayersHouse_1F_Movement_PlayerTurnWestToMom:
	walk_in_place_left
	step_end

TwinleafTown_PlayersHouse_1F_Movement_MomTurnWestToPlayer:
	walk_in_place_left
	step_end

TwinleafTown_PlayersHouse_1F_Movement_PlayerTurnEastToMom:
	walk_in_place_right
	step_end

TwinleafTown_PlayersHouse_1F_Movement_MotherTurnAwayNorth:
	walk_in_place_up
	step_end

TwinleafTown_PlayersHouse_1F_Movement_PlayerAtDoorFaceMom:
	delay_16
	delay_16
	walk_in_place_up
	step_end

TwinleafTown_PlayersHouse_1F_Movement_MomFacePlayerAtDoor:
	walk_in_place_down
	step_end

TwinleafTown_PlayersHouse_1F_Movement_PlayerFaceMom:
	delay_8
	walk_in_place_down
	step_end

TwinleafTown_PlayersHouse_1F_Movement_MomWalkFromCouchToPlayer:
	walk_in_place_up
	emote_exclamation_mark
	delay_16
	walk_up
	walk_right
	walk_right
	walk_right
	walk_up
	walk_up
	walk_up
	step_end

TwinleafTown_PlayersHouse_1F_Movement_MomWalkFromPlayerToCouch:
	walk_down
	walk_down
	walk_left
	walk_left
	walk_left
	walk_down
	walk_down
	walk_in_place_up
	step_end

TwinleafTown_PlayersHouse_1F_Movement_MomWalkFromKitchenToCouch:
	walk_left
	face_up
	delay_16
	delay_16
	walk_right
	walk_right
	walk_right
	walk_down
	walk_down
	walk_right
	walk_right
	walk_right
	walk_down
	walk_down
	walk_in_place_left
	step_end

TwinleafTown_PlayersHouse_1F_Movement_PlayerFollowMomToCouch:
	delay_16
	delay_16
	delay_16
	delay_16
	walk_in_place_right
	delay_16
	delay_16
	delay_16
	delay_16
	walk_right
	walk_right
	walk_right
	walk_down
	walk_down
	walk_right
	step_end

TwinleafTown_PlayersHouse_1F_Text_RivalAlreadyLeft:
	.string "Mom: {PLAYER}!\p"
	.string "{RIVAL} already left.\p"
	.string "I don’t know what it was about, but\n"
	.string "he sure was in a hurry!$"

TwinleafTown_PlayersHouse_1F_Text_PokemonAreLookingGood:
	.string "Mom: {PLAYER}!\p"
	.string "You and your Pokémon are looking good!\n"
	.string "Nothing can stop you now!$"

TwinleafTown_PlayersHouse_1F_Text_TreatPokemonWithKindness:
	.string "Mom: {PLAYER}.\p"
	.string "Listen. Always treat your Pokémon\n"
	.string "with kindness.\p"
	.string "Your Pokémon work hard, not for\n"
	.string "themselves, but for you!$"

TwinleafTown_PlayersHouse_1F_Text_RemindsMeOfYourFather:
	.string "Mom: {PLAYER}.\p"
	.string "Seeing you reminds me so much of your\n"
	.string "father.\p"
	.string "You two are so alike!$"

TwinleafTown_PlayersHouse_1F_Text_IVisitRivalsMom:
	.string "Mom: While you’re gone, I go and\n"
	.string "visit {RIVAL}’s mom.\p"
	.string "We talk about this and that.\p"
	.string "Well, actually, all we do is talk about\n"
	.string "you two.$"

TwinleafTown_PlayersHouse_1F_Text_MorningTakeAQuickRest:
	.string "Mom: Welcome home, {PLAYER}.\n"
	.string "Are you and your Pokémon healthy?\p"
	.string "It’s still early in the morning.\n"
	.string "Take a quick rest, dear.$"

TwinleafTown_PlayersHouse_1F_Text_DayTakeAQuickRest:
	.string "Mom: Welcome home, {PLAYER}. Are you and\n"
	.string "your Pokémon healthy? Take a quick\l"
	.string "rest, dear.$"

TwinleafTown_PlayersHouse_1F_Text_NightTakeAQuickRest:
	.string "Mom: Welcome home, {PLAYER}.\n"
	.string "Are you and your Pokémon healthy?\p"
	.string "I just made dinner.\n"
	.string "Take a quick rest, dear.$"

TwinleafTown_PlayersHouse_1F_Text_EnjoyYourAdventure2:
	.string "Mom: Bye-bye, {PLAYER}!\n"
	.string "Enjoy your adventure!$"

TwinleafTown_PlayersHouse_1F_Text_YourMomsGotYourBack:
	.string "Mom: What is it, {PLAYER}?\p"
	.string "...\p"
	.string "Wow. Professor Rowan asked you\n"
	.string "to do something that big.\p"
	.string "OK, dear, go for it!\n"
	.string "Your mom’s got your back!\p"
	.string "Oh, I know! {PLAYER}, I’ve got\n"
	.string "something that you’ll find useful.$"

TwinleafTown_PlayersHouse_1F_Text_ThatsAJournal:
	.string "That’s a Journal. It keeps a record\n"
	.string "of your daily events.\p"
	.string "Check it, and you’ll be able to\n"
	.string "remember what you did last.$"

TwinleafTown_PlayersHouse_1F_Text_IWishICouldGoInstead:
	.string "Gee, a journey full of adventure...\n"
	.string "I envy you, kiddo.\p"
	.string "Plus, you’re not alone. You have your\n"
	.string "Pokémon with you. I wish I could go\l"
	.string "instead!$"

TwinleafTown_PlayersHouse_1F_Text_GoEnjoyYourAdventure:
	.string "I’m just joking, dear!\n"
	.string "Yup, {PLAYER}!\p"
	.string "I’ll be all right by myself, so you\n"
	.string "go and enjoy your adventure!\p"
	.string "When you’re exposed to new things, and\n"
	.string "experience new sensations... It makes\l"
	.string "your mother happy, too.\p"
	.string "...But come back sometimes.\p"
	.string "I would like to see the kinds of\n"
	.string "Pokémon you’ve caught, dear.$"

TwinleafTown_PlayersHouse_1F_Text_AskIsRivalHere:
	.string "{RIVAL}’s mom: Excuse me.\n"
	.string "Is my little {RIVAL} here?$"

TwinleafTown_PlayersHouse_1F_Text_NoHesNot:
	.string "Mom: Oh?\n"
	.string "No, he’s not...$"

TwinleafTown_PlayersHouse_1F_Text_HeMustHaveLeftAlready:
	.string "{RIVAL}’s mom: Oh... Then, he must have\n"
	.string "left already... What to do...\p"
	.string "That boy shouted about going on an\n"
	.string "adventure, then he bolted.\p"
	.string "He’s so headstrong and reckless...\n"
	.string "I at least wanted him to take this...$"

TwinleafTown_PlayersHouse_1F_Text_PlayerWillDeliverThat:
	.string "Mom: Not to worry, {PLAYER} will\n"
	.string "deliver that to him.$"

TwinleafTown_PlayersHouse_1F_Text_WontYouPlayer:
	.string "Won’t you, {PLAYER}?$"

TwinleafTown_PlayersHouse_1F_Text_TakeThisToRivalMale:
	.string "{RIVAL}’s mom: Oh, really?\n"
	.string "You’d do that for me?\p"
	.string "{PLAYER}, please take this to\n"
	.string "{RIVAL} for me.$"

TwinleafTown_PlayersHouse_1F_Text_EnjoyYourAdventure:
	.string "Mom: Bye-bye, {PLAYER}!\n"
	.string "Enjoy your adventure!$"

TwinleafTown_PlayersHouse_1F_Text_ProbablyStraightToJubilife:
	.string "{RIVAL}’s mom: Let me think...\p"
	.string "Knowing my boy, he would probably\n"
	.string "head straight to Jubilife City...\p"
	.string "OK, please take that to my\n"
	.string "{RIVAL}.$"

TwinleafTown_PlayersHouse_1F_Text_TakeThisToRivalFemale:
	.string "{RIVAL}’s mom: Oh, really?\n"
	.string "You’d do that for me?\p"
	.string "{PLAYER}, please take this to\n"
	.string "{RIVAL} for me.$"

TwinleafTown_PlayersHouse_1F_Text_IllReadTheInstructions:
	.string "Mom: I’ll read you the instructions\n"
	.string "for the Running Shoes...\p"
	.string "“Press the B Button and dash\n"
	.string "about faster than ever before!\p"
	.string "“Put on the Running Shoes and\n"
	.string "blaze new trails of adventure!”\p"
	.string "Well, isn’t that just nifty!$"

TwinleafTown_PlayersHouse_1F_Text_IsntRivalWaiting:
	.string "Mom: What is it, dear?\n"
	.string "Isn’t {RIVAL} waiting for you?$"

TwinleafTown_PlayersHouse_1F_Text_YouTakeCareNow:
	.string "Mom: Bye-bye, {PLAYER}!\n"
	.string "You take care now!$"

TwinleafTown_PlayersHouse_1F_Text_KnowHowImpatientRivalIs:
	.string "Mom: You know how impatient\n"
	.string "{RIVAL} is.\p"
	.string "He took off before I could even\n"
	.string "ask what it was about.$"

TwinleafTown_PlayersHouse_1F_Text_CuteContestDigest:
	.string "MC: Here we are!\n"
	.string "It’s the Contest Digest!\p"
	.string "The winner of today’s Normal Rank\n"
	.string "Cute Contest is...\p"
	.string "Brooke, who entered a breathtakingly\n"
	.string "cute Pokémon!\p"
	.string "That’s all the time we have today!\n"
	.string "Until next time!$"

TwinleafTown_PlayersHouse_1F_Text_SmartContestDigest:
	.string "MC: Here we are!\n"
	.string "It’s the Contest Digest!\p"
	.string "The winner of today’s Normal Rank\n"
	.string "Smart Contest is...\p"
	.string "Westley, who won with his bright spark\n"
	.string "of a Pokémon!\p"
	.string "That’s all the time we have today!\n"
	.string "Let’s meet again!$"

TwinleafTown_PlayersHouse_1F_Text_ToughContestDigest:
	.string "MC: Here we are!\n"
	.string "It’s the Contest Digest!\p"
	.string "The winner of today’s Normal Rank\n"
	.string "Tough Contest is...\p"
	.string "Dominic, who overwhelmed with his\n"
	.string "awesomely buffed Pokémon!\p"
	.string "That’s all the time we have today!\n"
	.string "Let’s meet again!$"

TwinleafTown_PlayersHouse_1F_Text_MomsFavoriteDessert:
	.string "Mom’s favorite dessert is in\n"
	.string "the refrigerator.$"

TwinleafTown_PlayersHouse_1F_Text_MomsKitchenIsSpotless:
	.string "Mom’s kitchen is spotless!\n"
	.string "You can see your face on the floor!$"

TwinleafTown_PlayersHouse_1F_Text_WhereMomDoesDeliciousCooking:
	.string "This is where Mom does all her\n"
	.string "delicious cooking.$"

TwinleafTown_PlayersHouse_1F_Text_DontGoIntoTallGrass:
	.string "Mom: Oh, yes!\n"
	.string "{PLAYER}!\p"
	.string "Don’t go into the tall grass.\n"
	.string "Wild Pokémon might attack you.\p"
	.string "It would be OK if you had your own\n"
	.string "Pokémon, but you don’t, so...\p"
	.string "Well, take care, sweetie!$"

TwinleafTown_PlayersHouse_1F_Text_WowThatHappenedToYou:
	.string "Mom: What’s the matter, dear?\p"
	.string "...\p"
	.string "Wow.\n"
	.string "That’s what happened to you?\p"
	.string "You and {RIVAL} are lucky to have\n"
	.string "met Prof. Rowan.\p"
	.string "Imagine if you didn’t...\p"
	.string "I wouldn’t like to think what the wild\n"
	.string "Pokémon might have done to you two.\p"
	.string "{PLAYER}, go see Prof. Rowan, and\n"
	.string "thank him properly for your Pokémon.\p"
	.string "His lab is in Sandgem Town, isn’t it?\p"
	.string "Now that you have your own Pokémon,\n"
	.string "the tall grass won’t be so threatening.$"

TwinleafTown_PlayersHouse_1F_Text_PutTheseOn:
	.string "Oh, I know!\n"
	.string "{PLAYER}, put these on.$"

TwinleafTown_PlayersHouse_1F_Text_PlayerReceivedRunningShoes:
	.string "{PLAYER} received a pair of\n"
	.string "Running Shoes!$"

TwinleafTown_PlayersHouse_1F_Text_LetMeReadTheInstructions:
	.string "Going to Sandgem Town is like an\n"
	.string "adventure in itself, right?\p"
	.string "With those Running Shoes, you can\n"
	.string "get to faraway places much faster.\p"
	.string "OK...\n"
	.string "Let me read the instructions...\p"
	.string "“Press the B Button and dash\n"
	.string "about faster than ever before!\p"
	.string "“Put on the Running Shoes and\n"
	.string "blaze new trails of adventure!”\p"
	.string "Well, isn’t that just nifty!$"

TwinleafTown_PlayersHouse_1F_Text_ReceivedJournal:
	.string "{PLAYER} received the Journal.$"
