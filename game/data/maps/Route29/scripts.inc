Route29_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, Route29_OnTransition
	.byte 0

Route29_OnTransition:
	checkplayergender
	call_if_eq VAR_RESULT, MALE, Route29_EventScript_FriendIsLyra
	call_if_eq VAR_RESULT, FEMALE, Route29_EventScript_FriendIsEthan
	call_if_ne VAR_ROUTE29_STATE, 1, Route29_EventScript_HideFriend
	call_if_unset FLAG_BADGE01_GET, Route29_EventScript_HideTuscany
	callnative BufferJohtoWeekday
	call_if_ne VAR_RESULT, WEEKDAY_TUE, Route29_EventScript_HideTuscany
	end

Route29_EventScript_FriendIsLyra:
	setvar VAR_OBJ_GFX_ID_0, OBJ_EVENT_GFX_RIVAL_MAY_NORMAL
	return

Route29_EventScript_FriendIsEthan:
	setvar VAR_OBJ_GFX_ID_0, OBJ_EVENT_GFX_RIVAL_BRENDAN_NORMAL
	return

Route29_EventScript_HideFriend:
	setflag FLAG_TEMP_11
	return

Route29_EventScript_HideTuscany:
	setflag FLAG_TEMP_13
	return

@ Tuesday can end while the player is on the route, so she looks at the day again.
Route29_EventScript_Tuscany::
	lock
	faceplayer
	callnative BufferJohtoWeekday
	goto_if_ne VAR_RESULT, WEEKDAY_TUE, Route29_EventScript_TuesdayIsOver
	goto_if_set FLAG_RECEIVED_TWISTED_SPOON_TUSCANY, Route29_EventScript_TuscanyGaveSpoon
	msgbox Route29_Text_TuscanyOfTuesday, MSGBOX_DEFAULT
	giveitem ITEM_TWISTED_SPOON
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	setflag FLAG_RECEIVED_TWISTED_SPOON_TUSCANY
Route29_EventScript_TuscanyGaveSpoon:
	msgbox Route29_Text_TwistedSpoon, MSGBOX_DEFAULT
	release
	end

Route29_EventScript_TuesdayIsOver:
	msgbox Route29_Text_TuesdayIsOver, MSGBOX_DEFAULT
	release
	end

Route29_EventScript_TimeOfDay::
	lock
	faceplayer
	gettimeofday
	goto_if_eq VAR_0x8000, TIME_MORNING, Route29_EventScript_WaitsForDay
	goto_if_eq VAR_0x8000, TIME_DAY, Route29_EventScript_WaitsForNight
	msgbox Route29_Text_WaitsForMorning, MSGBOX_DEFAULT
	release
	end

Route29_EventScript_WaitsForDay:
	msgbox Route29_Text_WaitsForDay, MSGBOX_DEFAULT
	release
	end

Route29_EventScript_WaitsForNight:
	msgbox Route29_Text_WaitsForNight, MSGBOX_DEFAULT
	release
	end

Route29_EventScript_TallGrass::
	msgbox Route29_Text_TallGrass, MSGBOX_NPC
	end

Route29_EventScript_Saved::
	msgbox Route29_Text_Saved, MSGBOX_NPC
	end

Route29_EventScript_Ledges::
	msgbox Route29_Text_Ledges, MSGBOX_NPC
	end

Route29_EventScript_WestSign::
	msgbox Route29_Text_WestSign, MSGBOX_SIGN
	end

Route29_EventScript_EastSign::
	msgbox Route29_Text_EastSign, MSGBOX_SIGN
	end

@ The friend catches a Pokémon off the screen, because the engine's lessons belong to other people.
Route29_EventScript_CatchingLesson::
	lockall
	startfollowerscene
	playmoncry SPECIES_MARILL, CRY_MODE_NORMAL
	applymovement LOCALID_ROUTE29_MARILL, Route29_Movement_MarillNotices
	waitmovement 0
	waitmoncry
	applymovement LOCALID_ROUTE29_FRIEND, Route29_Movement_FriendNotices
	waitmovement 0
	checkplayergender
	call_if_eq VAR_RESULT, MALE, Route29_EventScript_ThereYouAreLyra
	call_if_eq VAR_RESULT, FEMALE, Route29_EventScript_ThereYouAreEthan
	closemessage
	getplayerxy VAR_0x8004, VAR_0x8005
	call_if_eq VAR_0x8005, 12, Route29_EventScript_FriendComes12
	call_if_eq VAR_0x8005, 13, Route29_EventScript_FriendComes13
	call_if_eq VAR_0x8005, 14, Route29_EventScript_FriendComes14
	call_if_eq VAR_0x8005, 15, Route29_EventScript_FriendComes15
	call_if_eq VAR_0x8005, 16, Route29_EventScript_FriendComes16
	call_if_eq VAR_0x8005, 17, Route29_EventScript_FriendComes17
	call_if_eq VAR_0x8005, 18, Route29_EventScript_FriendComes18
	waitmovement LOCALID_ROUTE29_FRIEND
	waitmovement LOCALID_ROUTE29_MARILL
	checkplayergender
	call_if_eq VAR_RESULT, MALE, Route29_EventScript_FollowMeLyra
	call_if_eq VAR_RESULT, FEMALE, Route29_EventScript_FollowMeEthan
	closemessage
	call_if_eq VAR_0x8005, 12, Route29_EventScript_FriendLeads12
	call_if_eq VAR_0x8005, 13, Route29_EventScript_FriendLeads13
	call_if_eq VAR_0x8005, 14, Route29_EventScript_FriendLeads14
	call_if_eq VAR_0x8005, 15, Route29_EventScript_FriendLeads15
	call_if_eq VAR_0x8005, 16, Route29_EventScript_FriendLeads16
	call_if_eq VAR_0x8005, 17, Route29_EventScript_FriendLeads17
	call_if_eq VAR_0x8005, 18, Route29_EventScript_FriendLeads18
	waitmovement LOCALID_ROUTE29_FRIEND
	waitmovement LOCALID_ROUTE29_MARILL
	waitmovement LOCALID_PLAYER
	fadescreen FADE_TO_BLACK
	playmoncry SPECIES_RATTATA, CRY_MODE_ENCOUNTER
	waitmoncry
	playse SE_BALL_THROW
	waitse
	playse SE_BALL
	waitse
	delay 30
	playfanfare MUS_CAUGHT
	waitfanfare
	fadescreen FADE_FROM_BLACK
	applymovement LOCALID_ROUTE29_FRIEND, Route29_Movement_FriendTurnsBack
	applymovement LOCALID_ROUTE29_MARILL, Route29_Movement_MarillTurnsBack
	waitmovement LOCALID_ROUTE29_FRIEND
	waitmovement LOCALID_ROUTE29_MARILL
	msgbox Route29_Text_JustLikeThat, MSGBOX_DEFAULT
	giveitem ITEM_POKE_BALL, 5
	checkplayergender
	call_if_eq VAR_RESULT, MALE, Route29_EventScript_SeeYouLyra
	call_if_eq VAR_RESULT, FEMALE, Route29_EventScript_SeeYouEthan
	closemessage
	applymovement LOCALID_ROUTE29_FRIEND, Route29_Movement_FriendLeaves
	applymovement LOCALID_ROUTE29_MARILL, Route29_Movement_MarillLeaves
	waitmovement LOCALID_ROUTE29_FRIEND
	waitmovement LOCALID_ROUTE29_MARILL
	removeobject LOCALID_ROUTE29_FRIEND
	removeobject LOCALID_ROUTE29_MARILL
	setvar VAR_ROUTE29_STATE, 2
	endfollowerscene
	releaseall
	end

Route29_EventScript_ThereYouAreLyra:
	msgbox Route29_Text_ThereYouAreLyra, MSGBOX_DEFAULT
	return

Route29_EventScript_ThereYouAreEthan:
	msgbox Route29_Text_ThereYouAreEthan, MSGBOX_DEFAULT
	return

Route29_EventScript_FollowMeLyra:
	msgbox Route29_Text_FollowMeLyra, MSGBOX_DEFAULT
	return

Route29_EventScript_FollowMeEthan:
	msgbox Route29_Text_FollowMeEthan, MSGBOX_DEFAULT
	return

Route29_EventScript_SeeYouLyra:
	msgbox Route29_Text_SeeYouLyra, MSGBOX_DEFAULT
	return

Route29_EventScript_SeeYouEthan:
	msgbox Route29_Text_SeeYouEthan, MSGBOX_DEFAULT
	return

Route29_EventScript_FriendComes12:
	applymovement LOCALID_ROUTE29_FRIEND, Route29_Movement_FriendComes12
	applymovement LOCALID_ROUTE29_MARILL, Route29_Movement_MarillComes12
	return

Route29_EventScript_FriendLeads12:
	applymovement LOCALID_ROUTE29_FRIEND, Route29_Movement_FriendLeads12
	applymovement LOCALID_ROUTE29_MARILL, Route29_Movement_MarillLeads12
	applymovement LOCALID_PLAYER, Route29_Movement_PlayerFollows12
	return

Route29_EventScript_FriendComes13:
	applymovement LOCALID_ROUTE29_FRIEND, Route29_Movement_FriendComes13
	applymovement LOCALID_ROUTE29_MARILL, Route29_Movement_MarillComes13
	return

Route29_EventScript_FriendLeads13:
	applymovement LOCALID_ROUTE29_FRIEND, Route29_Movement_FriendLeads13
	applymovement LOCALID_ROUTE29_MARILL, Route29_Movement_MarillLeads13
	applymovement LOCALID_PLAYER, Route29_Movement_PlayerFollows13
	return

Route29_EventScript_FriendComes14:
	applymovement LOCALID_ROUTE29_FRIEND, Route29_Movement_FriendComes14
	applymovement LOCALID_ROUTE29_MARILL, Route29_Movement_MarillComes14
	return

Route29_EventScript_FriendLeads14:
	applymovement LOCALID_ROUTE29_FRIEND, Route29_Movement_FriendLeads14
	applymovement LOCALID_ROUTE29_MARILL, Route29_Movement_MarillLeads14
	applymovement LOCALID_PLAYER, Route29_Movement_PlayerFollows14
	return

Route29_EventScript_FriendComes15:
	applymovement LOCALID_ROUTE29_FRIEND, Route29_Movement_FriendComes15
	applymovement LOCALID_ROUTE29_MARILL, Route29_Movement_MarillComes15
	return

Route29_EventScript_FriendLeads15:
	applymovement LOCALID_ROUTE29_FRIEND, Route29_Movement_FriendLeads15
	applymovement LOCALID_ROUTE29_MARILL, Route29_Movement_MarillLeads15
	applymovement LOCALID_PLAYER, Route29_Movement_PlayerFollows15
	return

Route29_EventScript_FriendComes16:
	applymovement LOCALID_ROUTE29_FRIEND, Route29_Movement_FriendComes16
	applymovement LOCALID_ROUTE29_MARILL, Route29_Movement_MarillComes16
	return

Route29_EventScript_FriendLeads16:
	applymovement LOCALID_ROUTE29_FRIEND, Route29_Movement_FriendLeads16
	applymovement LOCALID_ROUTE29_MARILL, Route29_Movement_MarillLeads16
	applymovement LOCALID_PLAYER, Route29_Movement_PlayerFollows16
	return

Route29_EventScript_FriendComes17:
	applymovement LOCALID_ROUTE29_FRIEND, Route29_Movement_FriendComes17
	applymovement LOCALID_ROUTE29_MARILL, Route29_Movement_MarillComes17
	return

Route29_EventScript_FriendLeads17:
	applymovement LOCALID_ROUTE29_FRIEND, Route29_Movement_FriendLeads17
	applymovement LOCALID_ROUTE29_MARILL, Route29_Movement_MarillLeads17
	applymovement LOCALID_PLAYER, Route29_Movement_PlayerFollows17
	return

Route29_EventScript_FriendComes18:
	applymovement LOCALID_ROUTE29_FRIEND, Route29_Movement_FriendComes18
	applymovement LOCALID_ROUTE29_MARILL, Route29_Movement_MarillComes18
	return

Route29_EventScript_FriendLeads18:
	applymovement LOCALID_ROUTE29_FRIEND, Route29_Movement_FriendLeads18
	applymovement LOCALID_ROUTE29_MARILL, Route29_Movement_MarillLeads18
	applymovement LOCALID_PLAYER, Route29_Movement_PlayerFollows18
	return

@ Every Apricorn tree in Johto. The player needs the Apricorn Box from Route 30 first.
Johto_EventScript_ApricornTree::
	goto_if_set FLAG_RECEIVED_APRICORN_BOX, ApricornTreeScript
	msgbox Johto_Text_ApricornTreeWithoutBox, MSGBOX_SIGN
	end

Johto_Text_ApricornTreeWithoutBox:
	.string "It’s an Apricorn tree!\p"
	.string "You have nothing to carry\n"
	.string "Apricorns in.$"

Route29_Text_WaitsForDay:
	.string "I’m waiting for Pokémon that appear\n"
	.string "only in the daytime.$"

Route29_Text_WaitsForNight:
	.string "I’m waiting for Pokémon that appear\n"
	.string "only at night.$"

Route29_Text_WaitsForMorning:
	.string "I’m waiting for Pokémon that appear\n"
	.string "only in the morning.$"

Route29_Text_TuscanyOfTuesday:
	.string "Please allow me to introduce myself.\n"
	.string "I am Tuscany of Tuesday.\p"
	.string "By way of introduction, please\n"
	.string "accept this gift.$"

Route29_Text_TwistedSpoon:
	.string "Tuscany: Wouldn’t you agree that it\n"
	.string "is most adorable?\p"
	.string "It strengthens Psychic-type moves.\n"
	.string "I am certain it will be of use.$"

Route29_Text_TuesdayIsOver:
	.string "Tuscany: Tuesday was over before\n"
	.string "I even noticed…\p"
	.string "I’ll see you again next Tuesday…$"

Route29_Text_TallGrass:
	.string "Hey, how are your Pokémon?\p"
	.string "If they’re weak and not ready for\n"
	.string "battle, keep out of the tall grass.$"

Route29_Text_Saved:
	.string "I wanted to take a break, so I saved to\n"
	.string "record my progress.$"

Route29_Text_Ledges:
	.string "Do you see those ledges? It’s scary to\n"
	.string "jump off them.\p"
	.string "But you can go to New Bark Town\n"
	.string "without walking through tall grass.$"

Route29_Text_WestSign:
	.string "Rt. 29\n"
	.string "East to New Bark Town$"

Route29_Text_EastSign:
	.string "Rt. 29\n"
	.string "West to Cherrygrove City$"

Route29_Movement_MarillNotices:
	walk_fast_down
	walk_fast_right
	walk_fast_right
	walk_fast_up
	jump_in_place_left
	jump_in_place_left
	step_end

Route29_Movement_FriendNotices:
	walk_in_place_right
	emote_exclamation_mark
	step_end

Route29_Movement_FriendComes12:
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_right
	walk_fast_right
	walk_fast_down
	walk_fast_down
	walk_fast_left
	walk_fast_left
	walk_fast_up
	walk_fast_up
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	step_end

Route29_Movement_MarillComes12:
	walk_fast_left
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_right
	walk_fast_right
	walk_fast_down
	walk_fast_down
	walk_fast_left
	walk_fast_left
	walk_fast_up
	walk_fast_up
	walk_fast_right
	walk_fast_right
	walk_fast_right
	step_end

Route29_Movement_FriendLeads12:
	walk_down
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
	walk_left
	walk_left
	step_end

Route29_Movement_MarillLeads12:
	walk_right
	walk_down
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
	walk_left
	step_end

Route29_Movement_PlayerFollows12:
	delay_16
	walk_left
	walk_down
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

Route29_Movement_FriendComes13:
	walk_right
	walk_right
	walk_up
	walk_up
	walk_up
	walk_right
	walk_right
	step_end

Route29_Movement_MarillComes13:
	walk_left
	walk_right
	walk_right
	walk_up
	walk_up
	walk_up
	walk_right
	step_end

Route29_Movement_FriendLeads13:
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
	walk_left
	walk_left
	step_end

Route29_Movement_MarillLeads13:
	walk_right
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
	walk_left
	step_end

Route29_Movement_PlayerFollows13:
	delay_16
	walk_left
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

Route29_Movement_FriendComes14:
	walk_right
	walk_right
	walk_up
	walk_up
	walk_right
	walk_right
	step_end

Route29_Movement_MarillComes14:
	walk_left
	walk_right
	walk_right
	walk_up
	walk_up
	walk_right
	step_end

Route29_Movement_FriendLeads14:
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
	walk_left
	walk_left
	step_end

Route29_Movement_MarillLeads14:
	walk_right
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
	walk_left
	step_end

Route29_Movement_PlayerFollows14:
	delay_16
	walk_left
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

Route29_Movement_FriendComes15:
	walk_right
	walk_right
	walk_up
	walk_right
	walk_right
	step_end

Route29_Movement_MarillComes15:
	walk_left
	walk_right
	walk_right
	walk_up
	walk_right
	step_end

Route29_Movement_FriendLeads15:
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
	walk_left
	walk_left
	step_end

Route29_Movement_MarillLeads15:
	walk_right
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
	walk_left
	step_end

Route29_Movement_PlayerFollows15:
	delay_16
	walk_left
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

Route29_Movement_FriendComes16:
	walk_right
	walk_right
	walk_right
	walk_right
	step_end

Route29_Movement_MarillComes16:
	walk_left
	walk_right
	walk_right
	walk_right
	step_end

Route29_Movement_FriendLeads16:
	walk_down
	walk_down
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	step_end

Route29_Movement_MarillLeads16:
	walk_right
	walk_down
	walk_down
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	step_end

Route29_Movement_PlayerFollows16:
	delay_16
	walk_left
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

Route29_Movement_FriendComes17:
	walk_right
	walk_right
	walk_down
	walk_right
	walk_right
	step_end

Route29_Movement_MarillComes17:
	walk_left
	walk_right
	walk_right
	walk_down
	walk_right
	step_end

Route29_Movement_FriendLeads17:
	walk_down
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	step_end

Route29_Movement_MarillLeads17:
	walk_right
	walk_down
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	step_end

Route29_Movement_PlayerFollows17:
	delay_16
	walk_left
	walk_down
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	step_end

Route29_Movement_FriendComes18:
	walk_right
	walk_right
	walk_down
	walk_down
	walk_right
	walk_right
	step_end

Route29_Movement_MarillComes18:
	walk_left
	walk_right
	walk_right
	walk_down
	walk_down
	walk_right
	step_end

Route29_Movement_FriendLeads18:
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	step_end

Route29_Movement_MarillLeads18:
	walk_right
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	step_end

Route29_Movement_PlayerFollows18:
	delay_16
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	step_end

Route29_Movement_FriendTurnsBack:
	walk_right
	step_end

Route29_Movement_MarillTurnsBack:
	walk_left
	walk_in_place_right
	step_end

Route29_Movement_FriendLeaves:
	walk_down
	walk_down
	walk_left
	walk_left
	walk_left
	walk_left
	walk_down
	walk_down
	walk_down
	walk_down
	walk_left
	walk_left
	walk_left
	step_end

Route29_Movement_MarillLeaves:
	walk_right
	walk_down
	walk_down
	walk_left
	walk_left
	walk_left
	walk_left
	walk_down
	walk_down
	walk_down
	walk_down
	walk_left
	walk_left
	step_end

Route29_Text_ThereYouAreLyra:
	.string "Lyra: There you are!$"

Route29_Text_ThereYouAreEthan:
	.string "Ethan: There you are!$"

Route29_Text_FollowMeLyra:
	.string "Lyra: {PLAYER}! You can catch wild\n"
	.string "Pokémon with Poké Balls.\p"
	.string "Follow me!$"

Route29_Text_FollowMeEthan:
	.string "Ethan: {PLAYER}! You can catch wild\n"
	.string "Pokémon with Poké Balls.\p"
	.string "Follow me!$"

Route29_Text_JustLikeThat:
	.string "See? Just like that!\p"
	.string "It’s better to lower your target’s HP\n"
	.string "more than I did, or make it sleep or\l"
	.string "something.\p"
	.string "You can try all kinds of things to see\n"
	.string "what works.\p"
	.string "I’ll give you these. Good luck!$"

Route29_Text_SeeYouLyra:
	.string "Lyra: See you!$"

Route29_Text_SeeYouEthan:
	.string "Ethan: See ya!$"
