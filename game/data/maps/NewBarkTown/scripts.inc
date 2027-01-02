NewBarkTown_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, NewBarkTown_OnTransition
	map_script MAP_SCRIPT_ON_FRAME_TABLE, NewBarkTown_OnFrame
	.byte 0

NewBarkTown_OnTransition:
	checkplayergender
	call_if_eq VAR_RESULT, MALE, NewBarkTown_EventScript_FriendIsLyra
	call_if_eq VAR_RESULT, FEMALE, NewBarkTown_EventScript_FriendIsEthan
	setflag FLAG_HIDE_NEW_BARK_TOWN_ELM
	call_if_le VAR_NEW_BARK_TOWN_STATE, 1, NewBarkTown_EventScript_HideFriend
	call_if_eq VAR_NEW_BARK_TOWN_STATE, 3, NewBarkTown_EventScript_PlaceFriendAtLab
	end

NewBarkTown_EventScript_FriendIsLyra:
	setvar VAR_OBJ_GFX_ID_0, OBJ_EVENT_GFX_RIVAL_MAY_NORMAL
	return

NewBarkTown_EventScript_FriendIsEthan:
	setvar VAR_OBJ_GFX_ID_0, OBJ_EVENT_GFX_RIVAL_BRENDAN_NORMAL
	return

NewBarkTown_EventScript_HideFriend:
	setflag FLAG_HIDE_NEW_BARK_TOWN_FRIEND
	return

NewBarkTown_EventScript_PlaceFriendAtLab:
	clearflag FLAG_HIDE_NEW_BARK_TOWN_FRIEND
	clearflag FLAG_HIDE_NEW_BARK_TOWN_MARILL
	setobjectxyperm LOCALID_NEW_BARK_TOWN_FRIEND, 14, 12
	setobjectmovementtype LOCALID_NEW_BARK_TOWN_FRIEND, MOVEMENT_TYPE_FACE_LEFT
	setobjectxyperm LOCALID_NEW_BARK_TOWN_MARILL, 13, 12
	setobjectmovementtype LOCALID_NEW_BARK_TOWN_MARILL, MOVEMENT_TYPE_FACE_DOWN
	return

NewBarkTown_OnFrame:
	map_script_2 VAR_NEW_BARK_TOWN_STATE, 1, NewBarkTown_EventScript_HideAndSeek
	map_script_2 VAR_NEW_BARK_TOWN_STATE, 3, NewBarkTown_EventScript_FriendSeesStarter
	.2byte 0

NewBarkTown_EventScript_HideAndSeek::
	lockall
	applymovement LOCALID_NEW_BARK_TOWN_MARILL, NewBarkTown_Movement_MarillRuns
	waitmovement 0
	playse SE_EXIT
	clearflag FLAG_HIDE_NEW_BARK_TOWN_FRIEND
	addobject LOCALID_NEW_BARK_TOWN_FRIEND
	waitse
	applymovement LOCALID_NEW_BARK_TOWN_FRIEND, NewBarkTown_Movement_FriendLooks
	waitmovement 0
	applymovement LOCALID_NEW_BARK_TOWN_MARILL, NewBarkTown_Movement_MarillCircles
	waitmovement 0
	applymovement LOCALID_PLAYER, NewBarkTown_Movement_PlayerLooksLeft
	applymovement LOCALID_NEW_BARK_TOWN_FRIEND, NewBarkTown_Movement_FriendLooksRight
	waitmovement 0
	applymovement LOCALID_NEW_BARK_TOWN_MARILL, NewBarkTown_Movement_MarillJumps
	waitmovement 0
	applymovement LOCALID_NEW_BARK_TOWN_FRIEND, NewBarkTown_Movement_FriendLeaves
	applymovement LOCALID_NEW_BARK_TOWN_MARILL, NewBarkTown_Movement_MarillLeaves
	waitmovement 0
	waitmovement LOCALID_NEW_BARK_TOWN_FRIEND
	setvar VAR_NEW_BARK_TOWN_STATE, 2
	goto NewBarkTown_EventScript_FriendIsGone

NewBarkTown_EventScript_FriendSeesStarter::
	lockall
	startfollowerscene
	applymovement LOCALID_NEW_BARK_TOWN_FRIEND, NewBarkTown_Movement_FriendPlays
	applymovement LOCALID_NEW_BARK_TOWN_MARILL, NewBarkTown_Movement_MarillPlays
	waitmovement LOCALID_NEW_BARK_TOWN_MARILL
	waitmovement LOCALID_NEW_BARK_TOWN_FRIEND
	applymovement LOCALID_PLAYER, NewBarkTown_Movement_PlayerJoins
	applymovement LOCALID_NEW_BARK_TOWN_FRIEND, NewBarkTown_Movement_FriendTurns
	waitmovement LOCALID_NEW_BARK_TOWN_FRIEND
	waitmovement LOCALID_PLAYER
	bufferpartymonnick STR_VAR_2, 0
	checkplayergender
	call_if_eq VAR_RESULT, MALE, NewBarkTown_EventScript_ShowMomLyra
	call_if_eq VAR_RESULT, FEMALE, NewBarkTown_EventScript_ShowMomEthan
	closemessage
	applymovement LOCALID_NEW_BARK_TOWN_FRIEND, NewBarkTown_Movement_FriendGoes
	applymovement LOCALID_NEW_BARK_TOWN_MARILL, NewBarkTown_Movement_MarillGoes
	applymovement LOCALID_PLAYER, NewBarkTown_Movement_PlayerWatches
	waitmovement LOCALID_NEW_BARK_TOWN_MARILL
	waitmovement LOCALID_NEW_BARK_TOWN_FRIEND
	waitmovement LOCALID_PLAYER
	applymovement LOCALID_NEW_BARK_TOWN_FRIEND, NewBarkTown_Movement_FriendGoesSouth
	applymovement LOCALID_NEW_BARK_TOWN_MARILL, NewBarkTown_Movement_MarillGoesSouth
	waitmovement LOCALID_NEW_BARK_TOWN_MARILL
	waitmovement LOCALID_NEW_BARK_TOWN_FRIEND
	setvar VAR_NEW_BARK_TOWN_STATE, 4
	endfollowerscene
NewBarkTown_EventScript_FriendIsGone:
	removeobject LOCALID_NEW_BARK_TOWN_MARILL
	removeobject LOCALID_NEW_BARK_TOWN_FRIEND
	releaseall
	end

NewBarkTown_EventScript_ShowMomLyra:
	msgbox NewBarkTown_Text_ShowMomLyra, MSGBOX_DEFAULT
	return

NewBarkTown_EventScript_ShowMomEthan:
	msgbox NewBarkTown_Text_ShowMomEthan, MSGBOX_DEFAULT
	return

@ The way to Route 29. It opens once the player has a Pokémon, the Pokégear and Elm's number.
NewBarkTown_EventScript_WestExit::
	lockall
	startfollowerscene
	goto_if_set FLAG_RECEIVED_POKEGEAR, NewBarkTown_EventScript_ElmsNumber
	setvar VAR_0x8008, LOCALID_NEW_BARK_TOWN_WOMAN
	setvar VAR_0x8007, 15
	applymovement LOCALID_NEW_BARK_TOWN_WOMAN, NewBarkTown_Movement_WomanNotices
	waitmovement 0
	msgbox NewBarkTown_Text_Wait, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PLAYER, NewBarkTown_Movement_LookRight
	applymovement LOCALID_NEW_BARK_TOWN_WOMAN, NewBarkTown_Movement_WomanComes
	waitmovement LOCALID_NEW_BARK_TOWN_WOMAN
	call NewBarkTown_EventScript_WalkToPlayersRow
	call_if_unset FLAG_SYS_POKEMON_GET, NewBarkTown_EventScript_NoPokemonYet
	call_if_set FLAG_SYS_POKEMON_GET, NewBarkTown_EventScript_NoPokegearYet
	closemessage
	call NewBarkTown_EventScript_WalkToOwnRow
	applymovement LOCALID_NEW_BARK_TOWN_WOMAN, NewBarkTown_Movement_WomanGoesBack
	applymovement LOCALID_PLAYER, NewBarkTown_Movement_StepRight
	waitmovement LOCALID_NEW_BARK_TOWN_WOMAN
	endfollowerscene
	releaseall
	end

NewBarkTown_EventScript_NoPokemonYet:
	msgbox NewBarkTown_Text_WhatAreYouDoing, MSGBOX_DEFAULT
	msgbox NewBarkTown_Text_Dangerous, MSGBOX_DEFAULT
	return

NewBarkTown_EventScript_NoPokegearYet:
	msgbox NewBarkTown_Text_WaitASec, MSGBOX_DEFAULT
	msgbox NewBarkTown_Text_AskYourMom, MSGBOX_DEFAULT
	return

NewBarkTown_EventScript_ElmsNumber:
	setvar VAR_0x8008, LOCALID_NEW_BARK_TOWN_ELM
	setvar VAR_0x8007, 14 @ The woman stands in row 15.
	playse SE_EXIT
	clearflag FLAG_HIDE_NEW_BARK_TOWN_ELM
	addobject LOCALID_NEW_BARK_TOWN_ELM
	waitse
	msgbox NewBarkTown_Text_WaitOneSecond, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PLAYER, NewBarkTown_Movement_LookRight
	applymovement LOCALID_NEW_BARK_TOWN_ELM, NewBarkTown_Movement_ElmComes
	waitmovement LOCALID_NEW_BARK_TOWN_ELM
	call NewBarkTown_EventScript_WalkToPlayersRow
	msgbox NewBarkTown_Text_MyNumber, MSGBOX_DEFAULT
	playfanfare MUS_OBTAIN_ITEM
	message NewBarkTown_Text_RegisteredElm
	waitmessage
	waitfanfare
	msgbox NewBarkTown_Text_IllCall, MSGBOX_DEFAULT
	closemessage
	call NewBarkTown_EventScript_WalkToOwnRow
	applymovement LOCALID_NEW_BARK_TOWN_ELM, NewBarkTown_Movement_ElmGoesBack
	waitmovement LOCALID_NEW_BARK_TOWN_ELM
	playse SE_EXIT
	removeobject LOCALID_NEW_BARK_TOWN_ELM
	setvar VAR_NEW_BARK_TOWN_EXIT_STATE, 1
	endfollowerscene
	releaseall
	end

@ Moves the person in VAR_0x8008 from the row in VAR_0x8007 to the player's row, and back.
NewBarkTown_EventScript_WalkToPlayersRow:
	getplayerxy VAR_0x8004, VAR_0x8005
	copyvar VAR_0x8006, VAR_0x8007
NewBarkTown_EventScript_WalkToPlayersRowStep:
	goto_if_eq VAR_0x8006, VAR_0x8005, NewBarkTown_EventScript_FacePlayer
	goto_if_lt VAR_0x8006, VAR_0x8005, NewBarkTown_EventScript_WalkToPlayersRowDown
	applymovement VAR_0x8008, NewBarkTown_Movement_StepUp
	waitmovement VAR_0x8008
	subvar VAR_0x8006, 1
	goto NewBarkTown_EventScript_WalkToPlayersRowStep

NewBarkTown_EventScript_WalkToPlayersRowDown:
	applymovement VAR_0x8008, NewBarkTown_Movement_StepDown
	waitmovement VAR_0x8008
	addvar VAR_0x8006, 1
	goto NewBarkTown_EventScript_WalkToPlayersRowStep

NewBarkTown_EventScript_FacePlayer:
	applymovement VAR_0x8008, NewBarkTown_Movement_LookLeft
	waitmovement VAR_0x8008
	return

NewBarkTown_EventScript_WalkToOwnRow:
	goto_if_eq VAR_0x8006, VAR_0x8007, NewBarkTown_EventScript_WalkToOwnRowEnd
	goto_if_lt VAR_0x8006, VAR_0x8007, NewBarkTown_EventScript_WalkToOwnRowDown
	applymovement VAR_0x8008, NewBarkTown_Movement_StepUp
	waitmovement VAR_0x8008
	subvar VAR_0x8006, 1
	goto NewBarkTown_EventScript_WalkToOwnRow

NewBarkTown_EventScript_WalkToOwnRowDown:
	applymovement VAR_0x8008, NewBarkTown_Movement_StepDown
	waitmovement VAR_0x8008
	addvar VAR_0x8006, 1
	goto NewBarkTown_EventScript_WalkToOwnRow

NewBarkTown_EventScript_WalkToOwnRowEnd:
	return

NewBarkTown_EventScript_Woman::
	lock
	faceplayer
	goto_if_eq VAR_NEW_BARK_TOWN_EXIT_STATE, 1, NewBarkTown_EventScript_WomanPokegear
	goto_if_set FLAG_SYS_POKEMON_GET, NewBarkTown_EventScript_WomanPokemon
	msgbox NewBarkTown_Text_NiceBag, MSGBOX_DEFAULT
	release
	end

NewBarkTown_EventScript_WomanPokemon:
	msgbox NewBarkTown_Text_AdorablePokemon, MSGBOX_DEFAULT
	release
	end

NewBarkTown_EventScript_WomanPokegear:
	msgbox NewBarkTown_Text_ImpressivePokegear, MSGBOX_DEFAULT
	release
	end

NewBarkTown_EventScript_NewPokemon::
	msgbox NewBarkTown_Text_NewPokemon, MSGBOX_NPC
	end

NewBarkTown_EventScript_TownSign::
	msgbox NewBarkTown_Text_TownSign, MSGBOX_SIGN
	end

NewBarkTown_EventScript_LabSign::
	msgbox NewBarkTown_Text_LabSign, MSGBOX_SIGN
	end

NewBarkTown_EventScript_PlayersHouseSign::
	msgbox NewBarkTown_Text_PlayersHouseSign, MSGBOX_SIGN
	end

NewBarkTown_EventScript_FriendsHouseSign::
	lockall
	checkplayergender
	call_if_eq VAR_RESULT, MALE, NewBarkTown_EventScript_BufferLyra
	call_if_eq VAR_RESULT, FEMALE, NewBarkTown_EventScript_BufferEthan
	msgbox NewBarkTown_Text_FriendsHouseSign, MSGBOX_DEFAULT
	releaseall
	end

NewBarkTown_EventScript_BufferLyra:
	bufferstring STR_VAR_1, NewBarkTown_Text_Lyra
	return

NewBarkTown_EventScript_BufferEthan:
	bufferstring STR_VAR_1, NewBarkTown_Text_Ethan
	return

NewBarkTown_Movement_MarillRuns:
	delay_16
	delay_16
	delay_16
	delay_16
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	lock_facing_direction
	jump_down
	unlock_facing_direction
	face_right
	delay_16
	face_up
	delay_16
	face_left
	delay_16
	face_up
	delay_16
	walk_up
	delay_16
	delay_16
	delay_16
	delay_16
	step_end

NewBarkTown_Movement_FriendLooks:
	delay_16
	delay_16
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	face_right
	emote_exclamation_mark
	step_end

NewBarkTown_Movement_MarillCircles:
	face_left
	emote_exclamation_mark
	walk_in_place_fast_up
	walk_in_place_fast_up
	walk_in_place_fast_up
	walk_in_place_fast_up
	face_down
	delay_16
	face_right
	delay_16
	face_up
	delay_16
	face_left
	delay_16
	walk_in_place_fast_left
	walk_in_place_fast_left
	walk_in_place_fast_left
	walk_in_place_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	step_end

NewBarkTown_Movement_PlayerLooksLeft:
	face_left
	delay_16
	step_end

NewBarkTown_Movement_FriendLooksRight:
	walk_in_place_fast_right
	walk_in_place_fast_right
	walk_in_place_fast_right
	walk_in_place_fast_right
	step_end

NewBarkTown_Movement_MarillJumps:
	jump_in_place_left
	jump_in_place_left
	jump_in_place_left
	jump_in_place_left
	step_end

NewBarkTown_Movement_FriendLeaves:
	face_down
	walk_down
	walk_down
	walk_down
	walk_down
	face_left
	walk_left
	walk_left
	step_end

NewBarkTown_Movement_MarillLeaves:
	face_left
	walk_left
	face_down
	walk_down
	walk_down
	walk_down
	walk_down
	face_left
	walk_left
	walk_left
	step_end

NewBarkTown_Movement_FriendPlays:
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	walk_in_place_fast_down
	delay_8
	delay_8
	walk_in_place_fast_right
	delay_8
	walk_in_place_fast_up
	delay_8
	walk_in_place_fast_down
	delay_8
	walk_in_place_fast_up
	delay_8
	emote_exclamation_mark
	step_end

NewBarkTown_Movement_MarillPlays:
	jump_in_place_right
	jump_in_place_right
	jump_in_place_right
	walk_fast_down
	walk_fast_right
	walk_fast_right
	walk_fast_up
	walk_fast_up
	walk_fast_left
	walk_fast_left
	walk_fast_down
	walk_fast_down
	walk_fast_up
	walk_fast_up
	walk_fast_right
	walk_fast_right
	walk_fast_down
	walk_in_place_left
	step_end

NewBarkTown_Movement_PlayerJoins:
	walk_down
	walk_down
	walk_right
	step_end

NewBarkTown_Movement_FriendTurns:
	delay_16
	walk_in_place_left
	step_end

NewBarkTown_Movement_FriendGoes:
	walk_down
	walk_left
	walk_left
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_in_place_up
	step_end

NewBarkTown_Movement_MarillGoes:
	walk_left
	walk_down
	walk_left
	walk_left
	walk_in_place_up
	delay_16
	delay_16
	delay_16
	walk_in_place_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	jump_in_place_down
	jump_in_place_down
	step_end

NewBarkTown_Movement_PlayerWatches:
	delay_16
	delay_16
	walk_in_place_down
	step_end

NewBarkTown_Movement_FriendGoesSouth:
	walk_down
	walk_down
	walk_down
	step_end

NewBarkTown_Movement_MarillGoesSouth:
	walk_down
	walk_down
	walk_down
	walk_down
	step_end

NewBarkTown_Movement_WomanNotices:
	walk_in_place_left
	emote_exclamation_mark
	delay_16
	step_end

NewBarkTown_Movement_WomanComes:
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	step_end

NewBarkTown_Movement_WomanGoesBack:
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	step_end

NewBarkTown_Movement_ElmComes:
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	step_end

NewBarkTown_Movement_ElmGoesBack:
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	step_end

NewBarkTown_Movement_StepUp:
	walk_up
	step_end

NewBarkTown_Movement_StepDown:
	walk_down
	step_end

NewBarkTown_Movement_StepRight:
	delay_16
	delay_16
	walk_right
	step_end

NewBarkTown_Movement_LookLeft:
	face_left
	step_end

NewBarkTown_Movement_LookRight:
	face_right
	step_end

NewBarkTown_Text_ShowMomLyra:
	.string "Lyra: {PLAYER}!\p"
	.string "So you picked... {STR_VAR_2}!\p"
	.string "That’s a cute Pokémon you have!\p"
	.string "When you walk with it, it’ll become more\n"
	.string "friendly.\p"
	.string "You should turn around and talk to it\n"
	.string "sometimes, too.\p"
	.string "Oh, that’s right! Why don’t you show it\n"
	.string "to your mom? See ya!$"

NewBarkTown_Text_ShowMomEthan:
	.string "Ethan: {PLAYER}!\p"
	.string "So you picked... {STR_VAR_2}!\p"
	.string "That’s a cute Pokémon you have!\p"
	.string "When you walk with it, it’ll become more\n"
	.string "friendly.\p"
	.string "You should turn around and talk to it\n"
	.string "sometimes, too.\p"
	.string "Oh, that’s right! Why don’t you show it\n"
	.string "to your mom? See ya!$"

NewBarkTown_Text_Wait:
	.string "Wait, {PLAYER}!$"

NewBarkTown_Text_WhatAreYouDoing:
	.string "What do you think you’re doing?$"

NewBarkTown_Text_Dangerous:
	.string "It’s dangerous to go out without a\n"
	.string "Pokémon!\p"
	.string "Wild Pokémon jump out of the grass on\n"
	.string "the way to the next town.$"

NewBarkTown_Text_WaitASec:
	.string "Wait a sec!$"

NewBarkTown_Text_AskYourMom:
	.string "Did you leave your Pokégear at home?\p"
	.string "You should ask your mom.$"

NewBarkTown_Text_WaitOneSecond:
	.string "Professor Elm: Wait one second!$"

NewBarkTown_Text_MyNumber:
	.string "I almost completely forgot about\n"
	.string "this... Here, I’ll give you my number.$"

NewBarkTown_Text_RegisteredElm:
	.string "{PLAYER} registered Professor Elm in\n"
	.string "the Pokégear!$"

NewBarkTown_Text_IllCall:
	.string "Professor Elm: I’ll call you if anything\n"
	.string "comes up.$"

NewBarkTown_Text_NiceBag:
	.string "I like your Bag!$"

NewBarkTown_Text_AdorablePokemon:
	.string "Oh! Your Pokémon is adorable! I wish I\n"
	.string "had one!$"

NewBarkTown_Text_ImpressivePokegear:
	.string "Wow, your Pokégear is impressive!$"

NewBarkTown_Text_NewPokemon:
	.string "Yo, {PLAYER}!\p"
	.string "I hear Professor Elm discovered some\n"
	.string "new Pokémon.$"

NewBarkTown_Text_TownSign:
	.string "New Bark Town\n"
	.string "Winds of a New Beginning$"

NewBarkTown_Text_LabSign:
	.string "Elm Pokémon Lab$"

NewBarkTown_Text_PlayersHouseSign:
	.string "{PLAYER}’s House$"

NewBarkTown_Text_FriendsHouseSign:
	.string "{STR_VAR_1}’s House$"

NewBarkTown_Text_Lyra:
	.string "Lyra$"

NewBarkTown_Text_Ethan:
	.string "Ethan$"
