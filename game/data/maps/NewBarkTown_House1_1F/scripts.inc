NewBarkTown_House1_1F_MapScripts::
	map_script MAP_SCRIPT_ON_FRAME_TABLE, NewBarkTown_House1_1F_OnFrame
	.byte 0

NewBarkTown_House1_1F_OnFrame:
	map_script_2 VAR_NEW_BARK_TOWN_STATE, 0, NewBarkTown_House1_1F_EventScript_GoodMorning
	.2byte 0

NewBarkTown_House1_1F_EventScript_GoodMorning::
	lockall
	applymovement LOCALID_PLAYER, NewBarkTown_House1_1F_Movement_PlayerLooksDown
	applymovement LOCALID_NEW_BARK_TOWN_MOM, NewBarkTown_House1_1F_Movement_MomLooksUp
	waitmovement 0
	playbgm MUS_RG_FOLLOW_ME, FALSE
	delay 60
	applymovement LOCALID_NEW_BARK_TOWN_MOM, NewBarkTown_House1_1F_Movement_MomComes
	waitmovement 0
	checkplayergender
	call_if_eq VAR_RESULT, MALE, NewBarkTown_House1_1F_EventScript_WakeLyra
	call_if_eq VAR_RESULT, FEMALE, NewBarkTown_House1_1F_EventScript_WakeEthan
	playfanfare MUS_OBTAIN_ITEM
	waitfanfare
	msgbox NewBarkTown_House1_1F_Text_TrainerCard, MSGBOX_DEFAULT
	msgbox NewBarkTown_House1_1F_Text_Save, MSGBOX_DEFAULT
	msgbox NewBarkTown_House1_1F_Text_Options, MSGBOX_DEFAULT
	msgbox NewBarkTown_House1_1F_Text_TryIt, MSGBOX_DEFAULT
	closemessage
	delay 30
	applymovement LOCALID_NEW_BARK_TOWN_MOM, NewBarkTown_House1_1F_Movement_MomGoesBack
	waitmovement 0
	fadedefaultbgm
	setvar VAR_NEW_BARK_TOWN_STATE, 1
	releaseall
	end

NewBarkTown_House1_1F_EventScript_WakeLyra:
	msgbox NewBarkTown_House1_1F_Text_WakeLyra, MSGBOX_DEFAULT
	return

NewBarkTown_House1_1F_EventScript_WakeEthan:
	msgbox NewBarkTown_House1_1F_Text_WakeEthan, MSGBOX_DEFAULT
	return

NewBarkTown_House1_1F_EventScript_Mom::
	lock
	faceplayer
	goto_if_unset FLAG_SYS_POKEMON_GET, NewBarkTown_House1_1F_EventScript_MomElmIsWaiting
	goto_if_set FLAG_RECEIVED_POKEGEAR, NewBarkTown_House1_1F_EventScript_MomWhereToGo
	msgbox NewBarkTown_House1_1F_Text_CutePokemon, MSGBOX_DEFAULT
	playfanfare MUS_OBTAIN_ITEM
	message NewBarkTown_House1_1F_Text_ReceivedPokegear
	waitmessage
	waitfanfare
	setflag FLAG_RECEIVED_POKEGEAR
	setflag FLAG_HAS_MATCH_CALL
	msgbox NewBarkTown_House1_1F_Text_EveryTrainer, MSGBOX_DEFAULT
	release
	end

NewBarkTown_House1_1F_EventScript_MomElmIsWaiting:
	msgbox NewBarkTown_House1_1F_Text_ElmIsWaiting, MSGBOX_DEFAULT
	release
	end

NewBarkTown_House1_1F_EventScript_MomWhereToGo:
	goto_if_ge VAR_ELMS_LAB_STATE, 5, NewBarkTown_House1_1F_EventScript_MomSavings
	msgbox NewBarkTown_House1_1F_Text_WhereToGo, MSGBOX_DEFAULT
	release
	end

NewBarkTown_House1_1F_EventScript_MomSavings:
	goto_if_eq VAR_MOM_SAVINGS_STATE, MOM_HAS_NOT_ASKED, NewBarkTown_House1_1F_EventScript_MomOffersToSave
	callnative CheckMomGifts, requests_effects=1
	call_if_ne VAR_RESULT, 0, NewBarkTown_House1_1F_EventScript_MomBoughtGift
	msgbox NewBarkTown_House1_1F_Text_AboutYourMoney, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, NewBarkTown_House1_1F_EventScript_MomSaysGoodbye
	message NewBarkTown_House1_1F_Text_WhatShallWeDo
	waitmessage
	dynmultipush NewBarkTown_House1_1F_Text_Deposit, 0
	dynmultipush NewBarkTown_House1_1F_Text_Withdraw, 1
	call_if_eq VAR_MOM_SAVINGS_STATE, MOM_SAVES_MONEY, NewBarkTown_House1_1F_EventScript_ListStop
	call_if_eq VAR_MOM_SAVINGS_STATE, MOM_SAVES_NOTHING, NewBarkTown_House1_1F_EventScript_ListStart
	dynmultipush gText_Cancel, 4
	dynmultistack 0, 0, FALSE, 5, FALSE, 0, DYN_MULTICHOICE_CB_NONE
	switch VAR_RESULT
	case 0, NewBarkTown_House1_1F_EventScript_Deposit
	case 1, NewBarkTown_House1_1F_EventScript_Withdraw
	case 2, NewBarkTown_House1_1F_EventScript_StopSaving
	case 3, NewBarkTown_House1_1F_EventScript_StartSaving
	goto NewBarkTown_House1_1F_EventScript_MomSaysGoodbye

NewBarkTown_House1_1F_EventScript_MomBoughtGift:
	msgbox NewBarkTown_House1_1F_Text_BoughtGift, MSGBOX_DEFAULT
	return

NewBarkTown_House1_1F_EventScript_ListStop:
	dynmultipush NewBarkTown_House1_1F_Text_StopSaving, 2
	return

NewBarkTown_House1_1F_EventScript_ListStart:
	dynmultipush NewBarkTown_House1_1F_Text_StartSaving, 3
	return

NewBarkTown_House1_1F_EventScript_MomOffersToSave:
	msgbox NewBarkTown_House1_1F_Text_SaveYourMoney, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, YES, NewBarkTown_House1_1F_EventScript_StartSaving
NewBarkTown_House1_1F_EventScript_StopSaving:
	setvar VAR_MOM_SAVINGS_STATE, MOM_SAVES_NOTHING
	msgbox NewBarkTown_House1_1F_Text_BeCareful, MSGBOX_DEFAULT
	release
	end

NewBarkTown_House1_1F_EventScript_StartSaving:
	setvar VAR_MOM_SAVINGS_STATE, MOM_SAVES_MONEY
	msgbox NewBarkTown_House1_1F_Text_TakeCareOfMoney, MSGBOX_DEFAULT
	release
	end

NewBarkTown_House1_1F_EventScript_Deposit:
	setvar VAR_0x8004, MOM_DEPOSIT
	callnative CheckMomTransfer, requests_effects=1
	goto_if_eq VAR_RESULT, MOM_TRANSFER_NOTHING, NewBarkTown_House1_1F_EventScript_NothingToDeposit
	goto_if_eq VAR_RESULT, MOM_TRANSFER_NO_ROOM, NewBarkTown_House1_1F_EventScript_MomIsFull
	message NewBarkTown_House1_1F_Text_HowMuchDeposit
	goto NewBarkTown_House1_1F_EventScript_Transfer

NewBarkTown_House1_1F_EventScript_Withdraw:
	setvar VAR_0x8004, MOM_WITHDRAW
	callnative CheckMomTransfer, requests_effects=1
	goto_if_eq VAR_RESULT, MOM_TRANSFER_NOTHING, NewBarkTown_House1_1F_EventScript_NothingSaved
	goto_if_eq VAR_RESULT, MOM_TRANSFER_NO_ROOM, NewBarkTown_House1_1F_EventScript_PlayerIsFull
	message NewBarkTown_House1_1F_Text_HowMuchWithdraw
NewBarkTown_House1_1F_EventScript_Transfer:
	waitmessage
	callnative OpenMomTransfer, requests_effects=1
	waitstate
	goto_if_eq VAR_RESULT, FALSE, NewBarkTown_House1_1F_EventScript_MomSaysGoodbye
	playse SE_SHOP
	goto_if_eq VAR_0x8004, MOM_WITHDRAW, NewBarkTown_House1_1F_EventScript_MomSaysGoodbye
	msgbox NewBarkTown_House1_1F_Text_KeepItSafe, MSGBOX_DEFAULT
	release
	end

NewBarkTown_House1_1F_EventScript_NothingToDeposit:
	msgbox NewBarkTown_House1_1F_Text_NothingToDeposit, MSGBOX_DEFAULT
	release
	end

NewBarkTown_House1_1F_EventScript_MomIsFull:
	msgbox NewBarkTown_House1_1F_Text_MomIsFull, MSGBOX_DEFAULT
	release
	end

NewBarkTown_House1_1F_EventScript_NothingSaved:
	msgbox NewBarkTown_House1_1F_Text_NothingSaved, MSGBOX_DEFAULT
	release
	end

NewBarkTown_House1_1F_EventScript_PlayerIsFull:
	msgbox NewBarkTown_House1_1F_Text_PlayerIsFull, MSGBOX_DEFAULT
	release
	end

NewBarkTown_House1_1F_EventScript_MomSaysGoodbye:
	msgbox NewBarkTown_House1_1F_Text_JustDoYourBest, MSGBOX_DEFAULT
	release
	end

NewBarkTown_House1_1F_EventScript_TV::
	msgbox NewBarkTown_House1_1F_Text_TV, MSGBOX_SIGN
	end

NewBarkTown_House1_1F_EventScript_Oven::
	msgbox NewBarkTown_House1_1F_Text_Oven, MSGBOX_SIGN
	end

NewBarkTown_House1_1F_EventScript_Sink::
	msgbox NewBarkTown_House1_1F_Text_Sink, MSGBOX_SIGN
	end

NewBarkTown_House1_1F_EventScript_Fridge::
	msgbox NewBarkTown_House1_1F_Text_Fridge, MSGBOX_SIGN
	end

NewBarkTown_House1_1F_Movement_PlayerLooksDown:
	delay_8
	walk_in_place_down
	step_end

NewBarkTown_House1_1F_Movement_MomLooksUp:
	walk_in_place_up
	step_end

NewBarkTown_House1_1F_Movement_MomComes:
	walk_up
	walk_up
	walk_left
	walk_left
	walk_left
	walk_up
	step_end

NewBarkTown_House1_1F_Movement_MomGoesBack:
	walk_in_place_down
	walk_down
	walk_down
	walk_down
	walk_right
	walk_right
	walk_right
	walk_in_place_up
	step_end

NewBarkTown_House1_1F_Text_WakeLyra:
	.string "Hi, {PLAYER}! You’re finally awake.\n"
	.string "Your friend Lyra was just here.\p"
	.string "She was playing hide-and-seek with her\n"
	.string "Marill.\p"
	.string "Oh, I almost forgot! Our acquaintance,\n"
	.string "Professor Elm, was looking for you.\p"
	.string "He said he had a favor to ask of you.\p"
	.string "You know where the lab is, right? It’s\n"
	.string "right next door to us.\p"
	.string "By the way, do you have everything you\n"
	.string "need to go out? Here, use this Bag to\l"
	.string "carry things...$"

NewBarkTown_House1_1F_Text_WakeEthan:
	.string "Hi, {PLAYER}! You’re finally awake.\n"
	.string "Your friend Ethan was just here.\p"
	.string "He was playing hide-and-seek with his\n"
	.string "Marill.\p"
	.string "Oh, I almost forgot! Our acquaintance,\n"
	.string "Professor Elm, was looking for you.\p"
	.string "He said he had a favor to ask of you.\p"
	.string "You know where the lab is, right? It’s\n"
	.string "right next door to us.\p"
	.string "By the way, do you have everything you\n"
	.string "need to go out? Here, use this Bag to\l"
	.string "carry things...$"

NewBarkTown_House1_1F_Text_TrainerCard:
	.string "This is your Trainer Card...$"

NewBarkTown_House1_1F_Text_Save:
	.string "Here you can save a record of your\n"
	.string "progress...$"

NewBarkTown_House1_1F_Text_Options:
	.string "These are also rather helpful...$"

NewBarkTown_House1_1F_Text_TryIt:
	.string "Just try them out, and you’ll know what\n"
	.string "to do in no time.$"

NewBarkTown_House1_1F_Text_ElmIsWaiting:
	.string "Professor Elm has been waiting for you,\n"
	.string "dear. Please, go and help him.$"

NewBarkTown_House1_1F_Text_CutePokemon:
	.string "Oh! {PLAYER}! That’s a cute Pokémon\n"
	.string "you have.\p"
	.string "Professor Elm must have given it to\n"
	.string "you?\p"
	.string "Oh, Professor Elm has a task for you,\n"
	.string "you say? What kind of task?\p"
	.string "...\p"
	.string "I see. That sounds a little difficult.\p"
	.string "But when someone makes that kind of\n"
	.string "request of you, it must be important!\p"
	.string "Oh, that’s right! I completely forgot!\p"
	.string "Your Pokégear came back from the\n"
	.string "repair shop!\p"
	.string "Here you go!$"

NewBarkTown_House1_1F_Text_ReceivedPokegear:
	.string "{PLAYER} received the Pokégear!$"

NewBarkTown_House1_1F_Text_EveryTrainer:
	.string "The Pokémon Gear... or Pokégear, as it’s\n"
	.string "often called, is what every Trainer\l"
	.string "should have.$"

NewBarkTown_House1_1F_Text_WhereToGo::
	.string "What’s wrong?\p"
	.string "Did you forget how to get to Mr.\n"
	.string "Pokémon’s house?\p"
	.string "Go north on Route 30. Take care, dear.$"

NewBarkTown_House1_1F_Text_SaveYourMoney::
	.string "A long journey costs money, {PLAYER}.\p"
	.string "Do you want me to save some of your\n"
	.string "prize money for you?$"

NewBarkTown_House1_1F_Text_BoughtGift:
	.string "{PLAYER}! I found something useful and\n"
	.string "bought it with your money.\p"
	.string "The delivery man has it. You can meet\n"
	.string "him in any Poké Mart.$"

NewBarkTown_House1_1F_Text_TakeCareOfMoney:
	.string "All right, I’ll take care of your money.\p"
	.string "Look after each other out there, dear!$"

NewBarkTown_House1_1F_Text_BeCareful:
	.string "All right. Then you look after all of it.\p"
	.string "Be careful out there, dear!$"

NewBarkTown_House1_1F_Text_AboutYourMoney::
	.string "Welcome home, {PLAYER}!\n"
	.string "Is this about your money?$"

NewBarkTown_House1_1F_Text_WhatShallWeDo::
	.string "What would you like to do?$"

NewBarkTown_House1_1F_Text_Deposit:
	.string "Deposit$"

NewBarkTown_House1_1F_Text_Withdraw:
	.string "Withdraw$"

NewBarkTown_House1_1F_Text_StopSaving:
	.string "Stop saving$"

NewBarkTown_House1_1F_Text_StartSaving:
	.string "Start saving$"

NewBarkTown_House1_1F_Text_HowMuchDeposit::
	.string "How much do you want to deposit?$"

NewBarkTown_House1_1F_Text_HowMuchWithdraw::
	.string "How much do you want to withdraw?$"

NewBarkTown_House1_1F_Text_KeepItSafe:
	.string "I’ll keep it safe for you, dear.$"

NewBarkTown_House1_1F_Text_NothingToDeposit::
	.string "Oh, dear! You have no money with you.$"

NewBarkTown_House1_1F_Text_MomIsFull::
	.string "Oh, my! I can’t look after any more\n"
	.string "money than this.$"

NewBarkTown_House1_1F_Text_NothingSaved::
	.string "Oh! You have no money saved.$"

NewBarkTown_House1_1F_Text_PlayerIsFull::
	.string "Your wallet is full, dear. I’ll hold on\n"
	.string "to your savings.$"

NewBarkTown_House1_1F_Text_JustDoYourBest:
	.string "Just do what you can, dear.$"

NewBarkTown_House1_1F_Text_TV:
	.string "The TV is playing a movie!\p"
	.string "Two boys are in a cave searching for\n"
	.string "treasure!\p"
	.string "I better get going...$"

NewBarkTown_House1_1F_Text_Oven:
	.string "Cinnabar Volcano Burger! Mom’s\n"
	.string "specialty!$"

NewBarkTown_House1_1F_Text_Sink:
	.string "A squeaky-clean sink! Mom loves having\n"
	.string "it clean.$"

NewBarkTown_House1_1F_Text_Fridge:
	.string "What’s in the fridge...?\p"
	.string "Lots of drinking water and sweeeet\n"
	.string "lemonade!$"
