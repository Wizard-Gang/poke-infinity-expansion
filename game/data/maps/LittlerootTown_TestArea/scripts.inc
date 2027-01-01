LittlerootTown_TestArea_MapScripts::
	.byte 0

LittlerootTown_TestArea_EventScript_Stylist::
	lock
	faceplayer
	message LittlerootTown_TestArea_Text_Look
	waitmessage
	special PushTrainerLooks
	dynmultistack 0, 0, FALSE, 6, FALSE, VAR_0x8004, DYN_MULTICHOICE_CB_TRAINER_LOOK
	goto_if_eq VAR_RESULT, MULTI_B_PRESSED, Plaza_Leave
	special SetTrainerLook
	goto Plaza_Leave

LittlerootTown_TestArea_Text_Look:
	.string "Which look would you like?$"

@ The item counters. The clerk's list, the party screen and back are all native
@ screens; B in the list returns here. PlazaKeep stores what the player changed.
LittlerootTown_TestArea_EventScript_Equipment::
	lock
	faceplayer
Plaza_Equipment:
	call Plaza_OpenDesk
	message Plaza_ItemsText
	waitmessage
	dynmultichoice 1, 1, FALSE, 6, 0, DYN_MULTICHOICE_CB_NONE, Plaza_AttackText, Plaza_SupportText, Plaza_TypeText, Plaza_SignatureText, gText_Cancel
	goto_if_ge VAR_RESULT, 4, Plaza_Leave
	setvar VAR_0x8004, PLAZA_DESK_GEAR
	call Plaza_Shop
	goto Plaza_Equipment

LittlerootTown_TestArea_EventScript_Berries::
	lock
	faceplayer
Plaza_Berries:
	call Plaza_OpenDesk
	message Plaza_ItemsText
	waitmessage
	dynmultichoice 1, 1, FALSE, 6, 0, DYN_MULTICHOICE_CB_NONE, Plaza_HealingText, Plaza_ResistText, Plaza_BoostText, gText_Cancel
	goto_if_ge VAR_RESULT, 3, Plaza_Leave
	setvar VAR_0x8004, PLAZA_DESK_BERRIES
	call Plaza_Shop
	goto Plaza_Berries

LittlerootTown_TestArea_EventScript_Supplies::
	lock
	faceplayer
Plaza_Supplies:
	call Plaza_OpenDesk
	message Plaza_ItemsText
	waitmessage
	dynmultichoice 1, 1, FALSE, 6, 0, DYN_MULTICHOICE_CB_NONE, Plaza_GemsText, Plaza_OneUseText, gText_Cancel
	goto_if_ge VAR_RESULT, 2, Plaza_Leave
	setvar VAR_0x8004, PLAZA_DESK_SUPPLIES
	call Plaza_Shop
	goto Plaza_Supplies

LittlerootTown_TestArea_EventScript_Stones::
	setvar VAR_0x8004, PLAZA_DESK_STONES
	goto Plaza_OneList

LittlerootTown_TestArea_EventScript_Crystals::
	setvar VAR_0x8004, PLAZA_DESK_CRYSTALS
	goto Plaza_OneList

LittlerootTown_TestArea_EventScript_TMs::
	setvar VAR_0x8004, PLAZA_DESK_TMS
	goto Plaza_OneList

LittlerootTown_TestArea_EventScript_Natures::
	setvar VAR_0x8004, PLAZA_DESK_NATURES
	goto Plaza_OneList

Plaza_OneList:
	lock
	faceplayer
	call Plaza_OpenDesk
	call Plaza_Shop
	release
	end

Plaza_Shop:
	copyvar VAR_0x8005, VAR_RESULT
	closemessage
	special PlazaShop
	special PlazaKeep
	return

@ Pick a rental, change it, then pick another or leave, as at a move tutor.
LittlerootTown_TestArea_EventScript_Moves::
	lock
	faceplayer
Plaza_Moves:
	call Plaza_OpenDesk
	special ChoosePartyMon
	goto_if_ge VAR_0x8004, PARTY_SIZE, Plaza_Leave
	special TeachMoveRelearnerMove
	special PlazaKeep
	goto Plaza_Moves

LittlerootTown_TestArea_EventScript_Abilities::
	lock
	faceplayer
Plaza_Abilities:
	call Plaza_OpenDesk
	special ChoosePartyMon
	goto_if_ge VAR_0x8004, PARTY_SIZE, Plaza_Leave
	special PlazaPushAbilities
	dynmultistack 1, 1, FALSE, 6, FALSE, VAR_RESULT, DYN_MULTICHOICE_CB_PLAZA_ABILITY
	closemessage
	goto_if_eq VAR_RESULT, MULTI_B_PRESSED, Plaza_Abilities
	special PlazaSetAbility
	goto Plaza_Abilities

LittlerootTown_TestArea_EventScript_Training::
	lock
	faceplayer
Plaza_Training:
	call Plaza_OpenDesk
	special ChoosePartyMon
	goto_if_ge VAR_0x8004, PARTY_SIZE, Plaza_Leave
Plaza_TrainWhat:
	message Plaza_TrainText
	waitmessage
	dynmultichoice 1, 1, FALSE, 6, 0, DYN_MULTICHOICE_CB_NONE, Plaza_EVsText, Plaza_IVsText, gText_Cancel
	goto_if_ge VAR_RESULT, 2, Plaza_Trained
	special PlazaTrain
	goto Plaza_TrainWhat
Plaza_Trained:
	closemessage
	goto Plaza_Training

LittlerootTown_TestArea_EventScript_Teams::
	lock
	faceplayer
Plaza_Teams:
	call Plaza_OpenDesk
	message Plaza_TeamsText
	waitmessage
	dynmultichoice 1, 1, FALSE, 6, 0, DYN_MULTICHOICE_CB_NONE, Plaza_ChangeTeamText, Plaza_SwapText, Plaza_SaveTeamText, gText_Cancel
	switch VAR_RESULT
	case 0, Plaza_ChangeTeam
	case 1, Plaza_Swap
	case 2, Plaza_TerminalSave
	goto Plaza_Leave

Plaza_ChangeTeam:
	message Plaza_WhichTeamText
	waitmessage
	special PlazaPushTeams
	dynmultistack 0, 0, FALSE, 6, FALSE, 0, DYN_MULTICHOICE_CB_PLAZA_TEAM
	goto_if_eq VAR_RESULT, MULTI_B_PRESSED, Plaza_Teams
	copyvar VAR_TEMP_1, VAR_RESULT
	special PlazaGate
	goto_if_ne VAR_RESULT, 2, Plaza_TakeTeam
	msgbox Plaza_UnsavedText, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Plaza_ChangeTeam
Plaza_TakeTeam:
	copyvar VAR_RESULT, VAR_TEMP_1
	special PlazaTakeTeam
	goto_if_eq VAR_RESULT, FALSE, Plaza_ChangeTeam
	playse SE_EXP_MAX
	goto Plaza_Leave

Plaza_Swap:
	closemessage
	special ChoosePartyMon
	goto_if_ge VAR_0x8004, PARTY_SIZE, Plaza_Teams
	message Plaza_SwapForText
	waitmessage
	special PlazaPushRentals
	dynmultistack 0, 0, FALSE, 6, FALSE, 0, DYN_MULTICHOICE_CB_SHOW_PKMN
	goto_if_eq VAR_RESULT, MULTI_B_PRESSED, Plaza_Swap
	special PlazaSwapRental
	goto Plaza_Swap

Plaza_TerminalSave:
	call Plaza_SaveTeam
	goto Plaza_Teams

@ VAR_RESULT is FALSE when the player backs out.
Plaza_SaveTeam:
	message Plaza_WhereText
	waitmessage
	special PlazaPushSlots
	dynmultistack 1, 1, FALSE, 6, FALSE, 0, DYN_MULTICHOICE_CB_NONE
	goto_if_eq VAR_RESULT, MULTI_B_PRESSED, Plaza_NotSaved
	copyvar VAR_0x8005, VAR_RESULT
	special PlazaSlotTaken
	goto_if_eq VAR_RESULT, FALSE, Plaza_NameTeam
	msgbox Plaza_ReplaceText, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Plaza_SaveTeam
Plaza_NameTeam:
	closemessage
	fadescreen FADE_TO_BLACK
	special PlazaNameTeam
	special PlazaSaveTeam
	playse SE_SAVE
	msgbox Plaza_SavedText, MSGBOX_DEFAULT
	setvar VAR_RESULT, TRUE
	return
Plaza_NotSaved:
	setvar VAR_RESULT, FALSE
	return

Plaza_Leave:
	closemessage
	release
	end

@ A staged lineup or a match holds the party until FINISH or ABORT (PlazaGate 3).
Plaza_OpenDesk:
#if HOST_INTERFACE || TESTING
	copyvar VAR_TEMP_1, VAR_RESULT
	special PlazaGate
	goto_if_eq VAR_RESULT, 3, Plaza_DeskBusy
	copyvar VAR_RESULT, VAR_TEMP_1
#endif
	return

#if HOST_INTERFACE || TESTING
Plaza_DeskBusy:
	msgbox Plaza_BusyText, MSGBOX_DEFAULT
	release
	end
#endif

@ The opening in the rail. Going north borrows a team; going south hands it back.
LittlerootTown_TestArea_EventScript_Gate::
	lockall
	special PlazaGate
#if HOST_INTERFACE || TESTING
	goto_if_eq VAR_RESULT, 3, Plaza_GateBusy
#endif
	goto_if_ne VAR_RESULT, 0, Plaza_GateOut
	call Plaza_PickTeam
	goto_if_eq VAR_RESULT, FALSE, Plaza_GateSouth
Plaza_GateNorth:
	applymovement LOCALID_PLAYER, Plaza_Movement_North
	goto Plaza_GateDone
Plaza_GateSouth:
	applymovement LOCALID_PLAYER, Plaza_Movement_South
Plaza_GateDone:
	waitmovement 0
	releaseall
	end

Plaza_GateOut:
	goto_if_ne VAR_RESULT, 2, Plaza_HandBack
	msgbox Plaza_SaveText, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Plaza_HandBack
	call Plaza_SaveTeam
	closemessage
	goto_if_eq VAR_RESULT, FALSE, Plaza_GateNorth
Plaza_HandBack:
	special PlazaLeave
	goto_if_ne VAR_RESULT, 0, Plaza_GateSouth
	msgbox Plaza_ErrorText, MSGBOX_DEFAULT
	goto Plaza_GateNorth

#if HOST_INTERFACE || TESTING
@ A staged lineup or a match holds the party until FINISH or ABORT (PlazaGate 3).
Plaza_GateBusy:
	msgbox Plaza_BusyText, MSGBOX_DEFAULT
	goto Plaza_GateNorth
#endif

Plaza_Movement_North:
	walk_up
	step_end

Plaza_Movement_South:
	walk_down
	step_end

@ She stands inside the rail and changes the team.
LittlerootTown_TestArea_EventScript_Attendant::
	lock
	faceplayer
	call Plaza_OpenDesk
	call Plaza_PickTeam
	release
	end

@ VAR_RESULT is FALSE when the player backs out.
Plaza_PickTeam:
	message Plaza_WhichTeamText
	waitmessage
	special PlazaPushTeams
	dynmultistack 0, 0, FALSE, 6, FALSE, 0, DYN_MULTICHOICE_CB_PLAZA_TEAM
	closemessage
	goto_if_eq VAR_RESULT, MULTI_B_PRESSED, Plaza_NoTeam
	special PlazaTakeTeam
	goto_if_eq VAR_RESULT, FALSE, Plaza_PickTeam
	playse SE_EXP_MAX
	return
Plaza_NoTeam:
	setvar VAR_RESULT, FALSE
	return

Plaza_ItemsText:
	.string "What are you looking for?$"
Plaza_AttackText:
	.string "Attack$"
Plaza_SupportText:
	.string "Support$"
Plaza_TypeText:
	.string "Type boosters$"
Plaza_SignatureText:
	.string "Signature$"
Plaza_HealingText:
	.string "Healing$"
Plaza_ResistText:
	.string "Weaken a hit$"
Plaza_BoostText:
	.string "Raise a stat$"
Plaza_GemsText:
	.string "Gems$"
Plaza_OneUseText:
	.string "One-use items$"
Plaza_TrainText:
	.string "What should we train?$"
Plaza_EVsText:
	.string "EVs$"
Plaza_IVsText:
	.string "IVs$"
Plaza_TeamsText:
	.string "What would you like to do?$"
Plaza_ChangeTeamText:
	.string "Change team$"
Plaza_SwapText:
	.string "Swap a POKéMON$"
Plaza_SaveTeamText:
	.string "Save team$"
Plaza_WhichTeamText:
	.string "Which team?$"
Plaza_UnsavedText:
	.string "This team isn't saved.\n"
	.string "Change it anyway?$"
Plaza_SwapForText:
	.string "Which POKéMON instead?$"
Plaza_WhereText:
	.string "Save it where?$"
Plaza_ReplaceText:
	.string "Replace {STR_VAR_1}?$"
Plaza_SavedText:
	.string "{STR_VAR_1} was saved.$"
Plaza_SaveText:
	.string "Save this team first?$"
Plaza_ErrorText:
	.string "Check-in Box error. Your backup\n"
	.string "has been kept. Exit is locked.$"
#if HOST_INTERFACE || TESTING
Plaza_BusyText:
	.string "A match is in progress.$"
#endif

@ The board in the lobby, as in the Ranking Hall.
LittlerootTown_TestArea_EventScript_Records::
	lockall
	setvar VAR_0x8005, RANKING_HALL_PLAZA
	special ShowRankingHallRecordsWindow
	waitbuttonpress
	special RemoveRecordsWindow
	releaseall
	end
