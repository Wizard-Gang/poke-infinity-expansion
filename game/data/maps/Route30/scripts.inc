Route30_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, Route30_OnTransition
	map_script MAP_SCRIPT_ON_FRAME_TABLE, Route30_OnFrame
	.byte 0

Route30_OnTransition:
	setflag FLAG_TEMP_11
	call_if_ge VAR_ELMS_LAB_STATE, 5, Route30_EventScript_KidsFinished
	call_if_lt VAR_ELMS_LAB_STATE, 5, Route30_EventScript_KidsBattle
	end

Route30_EventScript_KidsFinished:
	setflag FLAG_TEMP_12
	return

@ Joey only battles the player after his own battle.
Route30_EventScript_KidsBattle:
	setflag FLAG_TEMP_13
	return

Route30_OnFrame:
	map_script_2 VAR_ROUTE30_STATE, 2, Route30_EventScript_ElmCalls
	.2byte 0

Route30_EventScript_ElmCalls::
	lockall
	setvar VAR_ROUTE30_STATE, 3
	pokenavcall Route30_Text_ElmCalls
	waitmessage
	delay 30
	releaseall
	end

Route30_EventScript_ApricornMan::
	lockall
	opendoor 11, 67
	waitdooranim
	clearflag FLAG_TEMP_11
	addobject LOCALID_ROUTE30_APRICORN_MAN
	applymovement LOCALID_ROUTE30_APRICORN_MAN, Route30_Movement_LeaveHouse
	waitmovement 0
	closedoor 11, 67
	waitdooranim
	applymovement LOCALID_ROUTE30_APRICORN_MAN, Route30_Movement_LookRight
	waitmovement 0
	msgbox Route30_Text_HeyKiddo, MSGBOX_DEFAULT
	closemessage
	getplayerxy VAR_0x8004, VAR_0x8005
	applymovement LOCALID_PLAYER, Route30_Movement_ComeDown
	waitmovement 0
Route30_EventScript_ComeCloser:
	applymovement LOCALID_PLAYER, Route30_Movement_StepLeft
	waitmovement 0
	subvar VAR_0x8004, 1
	goto_if_ne VAR_0x8004, 12, Route30_EventScript_ComeCloser
	msgbox Route30_Text_Apricorns, MSGBOX_DEFAULT
	call Johto_EventScript_ReceiveApricornBox
	msgbox Route30_Text_Collector, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_ROUTE30_APRICORN_MAN, Route30_Movement_LookUp
	waitmovement 0
	opendoor 11, 67
	waitdooranim
	applymovement LOCALID_ROUTE30_APRICORN_MAN, Route30_Movement_EnterHouse
	waitmovement 0
	closedoor 11, 67
	waitdooranim
	removeobject LOCALID_ROUTE30_APRICORN_MAN
	releaseall
	end

Route30_EventScript_BusyKid::
	lockall
	msgbox Route30_Text_GoRattata, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_ROUTE30_RATTATA, Route30_Movement_RattataAttacks
	waitmovement 0
	applymovement LOCALID_ROUTE30_PIDGEY, Route30_Movement_PidgeyAttacks
	waitmovement 0
	faceplayer
	msgbox Route30_Text_LeaveMeAlone, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_ROUTE30_BUSY_KID, Route30_Movement_LookUp
	waitmovement 0
	releaseall
	end

Route30_EventScript_RunningShoes::
	msgbox Route30_Text_RunningShoes, MSGBOX_NPC
	end

Route30_EventScript_PP::
	msgbox Route30_Text_PP, MSGBOX_NPC
	end

Route30_EventScript_NotATrainer::
	msgbox Route30_Text_NotATrainer, MSGBOX_NPC
	end

Route30_EventScript_SouthSign::
	msgbox Route30_Text_SouthSign, MSGBOX_SIGN
	end

Route30_EventScript_MrPokemonSign::
	msgbox Route30_Text_MrPokemonSign, MSGBOX_SIGN
	end

Route30_EventScript_TrainerTips::
	msgbox Route30_Text_TrainerTips, MSGBOX_SIGN
	end

Route30_EventScript_HouseSign::
	msgbox Route30_Text_HouseSign, MSGBOX_SIGN
	end

Route30_EventScript_Don::
	trainerbattle_single TRAINER_JOHTO_BUG_CATCHER_DON, Route30_Text_DonIntro, Route30_Text_DonDefeat
	msgbox Route30_Text_DonPost, MSGBOX_AUTOCLOSE
	end

Route30_EventScript_Joey::
	trainerbattle_single TRAINER_JOHTO_YOUNGSTER_JOEY, Route30_Text_JoeyIntro, Route30_Text_JoeyDefeat, Route30_EventScript_JoeyAfterBattle
	goto_if_unset FLAG_HAS_MATCH_CALL, Route30_EventScript_JoeyPost
	goto_if_unset FLAG_REGISTERED_JOEY, Route30_EventScript_JoeyAsksForNumber
Route30_EventScript_JoeyPost:
	msgbox Route30_Text_JoeyPost, MSGBOX_AUTOCLOSE
	end

Route30_EventScript_JoeyAfterBattle::
	special PlayerFaceTrainerAfterBattle
	waitmovement 0
	goto_if_set FLAG_HAS_MATCH_CALL, Route30_EventScript_JoeyAsksForNumber
	release
	end

Route30_EventScript_JoeyAsksForNumber:
	msgbox Route30_Text_JoeyAsksForNumber, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Route30_EventScript_JoeyNoNumber
	setvar VAR_0x8004, TRAINER_JOHTO_YOUNGSTER_JOEY
	special SetMatchCallRegisteredFlag
	playfanfare MUS_REGISTER_MATCH_CALL
	message Route30_Text_JoeyRegistered
	waitmessage
	waitfanfare
	msgbox Route30_Text_JoeyWillCall, MSGBOX_DEFAULT
	release
	end

Route30_EventScript_JoeyNoNumber:
	msgbox Route30_Text_JoeyNoNumber, MSGBOX_DEFAULT
	release
	end

Route30_EventScript_Mikey::
	trainerbattle_single TRAINER_JOHTO_YOUNGSTER_MIKEY, Route30_Text_MikeyIntro, Route30_Text_MikeyDefeat
	msgbox Route30_Text_MikeyPost, MSGBOX_AUTOCLOSE
	end

Route30_Movement_LeaveHouse:
	walk_down
	step_end

Route30_Movement_LookRight:
	walk_in_place_right
	step_end

Route30_Movement_LookUp:
	walk_in_place_up
	step_end

Route30_Movement_ComeDown:
	walk_down
	walk_down
	walk_in_place_left
	delay_16
	delay_16
	step_end

Route30_Movement_StepLeft:
	walk_left
	step_end

Route30_Movement_EnterHouse:
	walk_up
	set_invisible
	step_end

Route30_Movement_RattataAttacks:
	jump_in_place_up
	jump_in_place_up
	jump_in_place_up
	step_end

Route30_Movement_PidgeyAttacks:
	jump_in_place_down
	jump_in_place_down
	step_end

Route30_Text_ElmCalls:
	.string "H-hello? {PLAYER}?\p"
	.string "It’s a disaster! Uh, um, it’s just\n"
	.string "terrible!\p"
	.string "What should I do? It... Oh, no...\p"
	.string "Please get back here now!$"

Route30_Text_HeyKiddo:
	.string "Hey, kiddo!\p"
	.string "How in the world can you be so oblivious\n"
	.string "to my eye-catching house? Hold it\l"
	.string "right there!$"

Route30_Text_Apricorns:
	.string "When you follow that path up north, you\n"
	.string "will see Mr. Pokémon’s house.\p"
	.string "But before you go, let me finish what I\n"
	.string "have to say.\p"
	.string "Do you...have any Apricorns? Apricorn\n"
	.string "trees bear fruit once a day. I have one\l"
	.string "of those trees, too!\p"
	.string "Apricorns are really something. You can\n"
	.string "make Poké Balls and other things.\p"
	.string "They are quite useful.\p"
	.string "I have a feeling this is meant to be,\n"
	.string "because I have something for you!$"

Route30_Text_Collector:
	.string "With that Apricorn Box, you can carry\n"
	.string "so many Apricorns.\p"
	.string "You’ll be a decent Apricorn collector!$"

Route30_Text_GoRattata:
	.string "Go, Rattata!\p"
	.string "Tackle!$"

Route30_Text_LeaveMeAlone:
	.string "What? This is a big battle! Leave me\n"
	.string "alone!$"

Route30_Text_RunningShoes:
	.string "Oh! You’re wearing the Running Shoes.\p"
	.string "They make you feel like you are flying,\n"
	.string "don’t they?\p"
	.string "But beware of wild Pokémon and\n"
	.string "Trainers!\p"
	.string "When you run, the noise will attract\n"
	.string "them.$"

Route30_Text_PP:
	.string "A Pokémon can use its moves as long as\n"
	.string "the moves still have PP.\p"
	.string "When a move has no PP remaining, that\n"
	.string "Pokémon cannot use that move.\p"
	.string "Then you should take your Pokémon to\n"
	.string "the Pokémon Center.$"

Route30_Text_NotATrainer:
	.string "I’m not a Trainer.\p"
	.string "But if you look one in the eyes, prepare\n"
	.string "to battle.$"

Route30_Text_SouthSign:
	.string "Rt. 30\n"
	.string "South to Cherrygrove City$"

Route30_Text_MrPokemonSign:
	.string "Mr. Pokémon’s House\n"
	.string "Straight Ahead!$"

Route30_Text_TrainerTips:
	.string "Trainer Tips\p"
	.string "No stealing other people’s Pokémon!\p"
	.string "Poké Balls are to be thrown only at\n"
	.string "wild Pokémon!$"

Route30_Text_HouseSign:
	.string "Mr. Pokémon’s House$"

Route30_Text_DonIntro:
	.string "Instead of a bug Pokémon, I found a\n"
	.string "Trainer!$"

Route30_Text_DonDefeat:
	.string "Argh! You’re too strong!$"

Route30_Text_DonPost:
	.string "I ran out of Poké Balls while I was\n"
	.string "catching Pokémon.\p"
	.string "I should’ve bought some more...$"

Route30_Text_JoeyIntro:
	.string "I just lost, so I’m trying to find more\n"
	.string "Pokémon.\p"
	.string "Wait! You look weak! Come on, let’s\n"
	.string "battle!$"

Route30_Text_JoeyDefeat:
	.string "Oh... I’m out of Pokémon that can fight.$"

Route30_Text_JoeyPost:
	.string "I knew it--if you don’t have many\n"
	.string "Pokémon, battles are harder! I need to\l"
	.string "catch more Pokémon!$"

Route30_Text_MikeyIntro:
	.string "You’re a Pokémon Trainer, right? Then\n"
	.string "you have to battle!$"

Route30_Text_MikeyDefeat:
	.string "That’s strange. I won before.$"

Route30_Text_MikeyPost:
	.string "Becoming a good Trainer is really tough.\n"
	.string "I’m going to battle other people to get\l"
	.string "better.$"

Route30_Text_JoeyAsksForNumber:
	.string "You’re good! My Rattata and I want to\n"
	.string "tell you how our training goes.\p"
	.string "Can we trade phone numbers?$"

Route30_Text_JoeyRegistered:
	.string "{PLAYER} saved Joey’s number in the\n"
	.string "Pokégear!$"

Route30_Text_JoeyWillCall:
	.string "All right! Keep your Pokégear close.\n"
	.string "I always have news about my Rattata!$"

Route30_Text_JoeyNoNumber:
	.string "Oh... That’s okay. Come back if you\n"
	.string "change your mind!$"
