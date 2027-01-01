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
	msgbox NewBarkTown_House1_1F_Text_EveryTrainer, MSGBOX_DEFAULT
	release
	end

NewBarkTown_House1_1F_EventScript_MomElmIsWaiting:
	msgbox NewBarkTown_House1_1F_Text_ElmIsWaiting, MSGBOX_DEFAULT
	release
	end

NewBarkTown_House1_1F_EventScript_MomWhereToGo:
	msgbox NewBarkTown_House1_1F_Text_WhereToGo, MSGBOX_DEFAULT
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

NewBarkTown_House1_1F_Text_WhereToGo:
	.string "What’s wrong?\p"
	.string "Did you forget how to get to Mr.\n"
	.string "Pokémon’s house?\p"
	.string "Go north on Route 30. Take care, dear.$"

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
