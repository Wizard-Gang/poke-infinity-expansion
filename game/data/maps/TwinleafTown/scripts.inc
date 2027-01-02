TwinleafTown_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, TwinleafTown_OnTransition
	.byte 0

TwinleafTown_OnTransition:
	call_if_eq VAR_TWINLEAF_HOME_STATE, 4, TwinleafTown_EventScript_SetPlayerHouseState5
	call_if_eq VAR_TWINLEAF_HOME_STATE, 6, TwinleafTown_EventScript_SetPlayerHouseState7
	end

TwinleafTown_EventScript_BreederF::
	lockall
	faceplayer
	goto_if_set FLAG_SYS_POKEDEX_GET, TwinleafTown_EventScript_HelpingPutTogetherPokedex
	goto_if_ge VAR_LAKE_VERITY_STATE, 1, TwinleafTown_EventScript_YouLookGoodTogether
	msgbox TwinleafTown_Text_WildPokemonAttack, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

TwinleafTown_EventScript_HelpingPutTogetherPokedex:
	msgbox TwinleafTown_Text_HelpingPutTogetherPokedex, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

TwinleafTown_EventScript_YouLookGoodTogether:
	msgbox TwinleafTown_Text_YouLookGoodTogether, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

TwinleafTown_EventScript_Collector::
	msgbox TwinleafTown_Text_TechnologyBlowsMeAway, MSGBOX_NPC
	end

TwinleafTown_EventScript_Guitarist::
	lockall
	faceplayer
	goto_if_set FLAG_SYS_POKEDEX_GET, TwinleafTown_EventScript_EveryoneGoesOnAdventures
	goto_if_ge VAR_LAKE_VERITY_STATE, 1, TwinleafTown_EventScript_RivalWentTearingOffOuch
	goto_if_set FLAG_TWINLEAF_RIVAL_LEFT_HOME, TwinleafTown_EventScript_RivalWentTearingOff
	msgbox TwinleafTown_Text_RivalWasLookingForYou2, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

TwinleafTown_EventScript_EveryoneGoesOnAdventures:
	msgbox TwinleafTown_Text_EveryoneGoesOnAdventures, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

TwinleafTown_EventScript_RivalWentTearingOffOuch:
	msgbox TwinleafTown_Text_RivalWentTearingOffOuch, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

TwinleafTown_EventScript_RivalWentTearingOff:
	msgbox TwinleafTown_Text_RivalWentTearingOff, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

TwinleafTown_EventScript_MapSignpost::
	msgbox TwinleafTown_Text_MapSign, MSGBOX_SIGN
	end

TwinleafTown_EventScript_MailboxPlayer::
	msgbox TwinleafTown_Text_PlayersHouse, MSGBOX_SIGN
	end

TwinleafTown_EventScript_MailboxRival::
	msgbox TwinleafTown_Text_RivalsHouse, MSGBOX_SIGN
	end

TwinleafTown_EventScript_RivalWasLookingForYouTrigger::
	lockall
	applymovement LOCALID_TWINLEAF_TOWN_GUITARIST, TwinleafTown_Movement_GuitaristNoticePlayer
	waitmovement LOCALID_TWINLEAF_TOWN_GUITARIST
	getplayerxy VAR_0x8004, VAR_0x8005
	goto_if_eq VAR_0x8004, 12, TwinleafTown_EventScript_GuitaristStopPlayerX12
	goto_if_eq VAR_0x8004, 13, TwinleafTown_EventScript_GuitaristStopPlayerX13
	goto_if_eq VAR_0x8004, 14, TwinleafTown_EventScript_GuitaristStopPlayerX14
	goto_if_eq VAR_0x8004, 15, TwinleafTown_EventScript_GuitaristStopPlayerX15
	goto_if_eq VAR_0x8004, 16, TwinleafTown_EventScript_GuitaristStopPlayerX16
	goto_if_eq VAR_0x8004, 17, TwinleafTown_EventScript_GuitaristStopPlayerX17
	goto_if_eq VAR_0x8004, 18, TwinleafTown_EventScript_GuitaristStopPlayerX18
	goto TwinleafTown_EventScript_GuitaristStopPlayerX19

TwinleafTown_EventScript_GuitaristStopPlayerX12:
	applymovement LOCALID_PLAYER, TwinleafTown_Movement_PlayerGetPushedBackX12
	applymovement LOCALID_TWINLEAF_TOWN_GUITARIST, TwinleafTown_Movement_GuitaristStopPlayerX12
	waitmovement LOCALID_PLAYER
	waitmovement LOCALID_TWINLEAF_TOWN_GUITARIST
	goto TwinleafTown_EventScript_RivalWasLookingForYou

TwinleafTown_EventScript_RivalWasLookingForYou:
	msgbox TwinleafTown_Text_RivalWasLookingForYou1, MSGBOX_DEFAULT
	closemessage
	goto_if_eq VAR_0x8004, 12, TwinleafTown_EventScript_GuitaristWalkBackX12
	goto_if_eq VAR_0x8004, 13, TwinleafTown_EventScript_GuitaristWalkBackX13
	goto_if_eq VAR_0x8004, 14, TwinleafTown_EventScript_GuitaristWalkBackX14
	goto_if_eq VAR_0x8004, 15, TwinleafTown_EventScript_GuitaristWalkBackX15
	goto_if_eq VAR_0x8004, 16, TwinleafTown_EventScript_GuitaristWalkBackX16
	goto_if_eq VAR_0x8004, 17, TwinleafTown_EventScript_GuitaristWalkBackX17
	goto_if_eq VAR_0x8004, 18, TwinleafTown_EventScript_GuitaristWalkBackX18
	goto TwinleafTown_EventScript_GuitaristWalkBackX19

TwinleafTown_EventScript_GuitaristWalkBackX12:
	applymovement LOCALID_TWINLEAF_TOWN_GUITARIST, TwinleafTown_Movement_GuitaristWalkBackX12
	waitmovement LOCALID_TWINLEAF_TOWN_GUITARIST
	goto TwinleafTown_EventScript_GuitaristRelease

TwinleafTown_EventScript_GuitaristRelease:
	releaseall
	end

TwinleafTown_EventScript_GuitaristWalkBackX13:
	applymovement LOCALID_TWINLEAF_TOWN_GUITARIST, TwinleafTown_Movement_GuitaristWalkBackX13
	waitmovement LOCALID_TWINLEAF_TOWN_GUITARIST
	goto TwinleafTown_EventScript_GuitaristRelease

TwinleafTown_EventScript_GuitaristWalkBackX14:
	applymovement LOCALID_TWINLEAF_TOWN_GUITARIST, TwinleafTown_Movement_GuitaristWalkBackX14
	waitmovement LOCALID_TWINLEAF_TOWN_GUITARIST
	goto TwinleafTown_EventScript_GuitaristRelease

TwinleafTown_EventScript_GuitaristWalkBackX15:
	applymovement LOCALID_TWINLEAF_TOWN_GUITARIST, TwinleafTown_Movement_GuitaristWalkBackX15
	waitmovement LOCALID_TWINLEAF_TOWN_GUITARIST
	goto TwinleafTown_EventScript_GuitaristRelease

TwinleafTown_EventScript_GuitaristWalkBackX16:
	applymovement LOCALID_TWINLEAF_TOWN_GUITARIST, TwinleafTown_Movement_GuitaristWalkBackX16
	waitmovement LOCALID_TWINLEAF_TOWN_GUITARIST
	goto TwinleafTown_EventScript_GuitaristRelease

TwinleafTown_EventScript_GuitaristWalkBackX17:
	applymovement LOCALID_TWINLEAF_TOWN_GUITARIST, TwinleafTown_Movement_GuitaristWalkBackX17
	waitmovement LOCALID_TWINLEAF_TOWN_GUITARIST
	goto TwinleafTown_EventScript_GuitaristRelease

TwinleafTown_EventScript_GuitaristWalkBackX18:
	applymovement LOCALID_TWINLEAF_TOWN_GUITARIST, TwinleafTown_Movement_GuitaristWalkBackX18
	waitmovement LOCALID_TWINLEAF_TOWN_GUITARIST
	goto TwinleafTown_EventScript_GuitaristRelease

TwinleafTown_EventScript_GuitaristWalkBackX19:
	applymovement LOCALID_TWINLEAF_TOWN_GUITARIST, TwinleafTown_Movement_GuitaristWalkBackX19
	waitmovement LOCALID_TWINLEAF_TOWN_GUITARIST
	goto TwinleafTown_EventScript_GuitaristRelease

TwinleafTown_EventScript_GuitaristStopPlayerX13:
	applymovement LOCALID_PLAYER, TwinleafTown_Movement_PlayerGetPushedBackX13
	applymovement LOCALID_TWINLEAF_TOWN_GUITARIST, TwinleafTown_Movement_GuitaristStopPlayerX13
	waitmovement LOCALID_PLAYER
	waitmovement LOCALID_TWINLEAF_TOWN_GUITARIST
	goto TwinleafTown_EventScript_RivalWasLookingForYou

TwinleafTown_EventScript_GuitaristStopPlayerX14:
	applymovement LOCALID_PLAYER, TwinleafTown_Movement_PlayerGetPushedBackX14
	applymovement LOCALID_TWINLEAF_TOWN_GUITARIST, TwinleafTown_Movement_GuitaristStopPlayerX14
	waitmovement LOCALID_PLAYER
	waitmovement LOCALID_TWINLEAF_TOWN_GUITARIST
	goto TwinleafTown_EventScript_RivalWasLookingForYou

TwinleafTown_EventScript_GuitaristStopPlayerX15:
	applymovement LOCALID_PLAYER, TwinleafTown_Movement_PlayerGetPushedBackX15
	applymovement LOCALID_TWINLEAF_TOWN_GUITARIST, TwinleafTown_Movement_GuitaristStopPlayerX15
	waitmovement LOCALID_PLAYER
	waitmovement LOCALID_TWINLEAF_TOWN_GUITARIST
	goto TwinleafTown_EventScript_RivalWasLookingForYou

TwinleafTown_EventScript_GuitaristStopPlayerX16:
	applymovement LOCALID_PLAYER, TwinleafTown_Movement_PlayerGetPushedBackX16
	applymovement LOCALID_TWINLEAF_TOWN_GUITARIST, TwinleafTown_Movement_GuitaristStopPlayerX16
	waitmovement LOCALID_PLAYER
	waitmovement LOCALID_TWINLEAF_TOWN_GUITARIST
	goto TwinleafTown_EventScript_RivalWasLookingForYou

TwinleafTown_EventScript_GuitaristStopPlayerX17:
	applymovement LOCALID_PLAYER, TwinleafTown_Movement_PlayerGetPushedBackX17
	applymovement LOCALID_TWINLEAF_TOWN_GUITARIST, TwinleafTown_Movement_GuitaristStopPlayerX17
	waitmovement LOCALID_PLAYER
	waitmovement LOCALID_TWINLEAF_TOWN_GUITARIST
	goto TwinleafTown_EventScript_RivalWasLookingForYou

TwinleafTown_EventScript_GuitaristStopPlayerX18:
	applymovement LOCALID_PLAYER, TwinleafTown_Movement_PlayerGetPushedBackX18
	applymovement LOCALID_TWINLEAF_TOWN_GUITARIST, TwinleafTown_Movement_GuitaristStopPlayerX18
	waitmovement LOCALID_PLAYER
	waitmovement LOCALID_TWINLEAF_TOWN_GUITARIST
	goto TwinleafTown_EventScript_RivalWasLookingForYou

TwinleafTown_EventScript_GuitaristStopPlayerX19:
	applymovement LOCALID_PLAYER, TwinleafTown_Movement_PlayerGetPushedBackX19
	applymovement LOCALID_TWINLEAF_TOWN_GUITARIST, TwinleafTown_Movement_GuitaristStopPlayerX19
	waitmovement LOCALID_PLAYER
	waitmovement LOCALID_TWINLEAF_TOWN_GUITARIST
	goto TwinleafTown_EventScript_RivalWasLookingForYou

TwinleafTown_EventScript_RivalThud::
	lockall
	playse SE_DOOR
	clearflag FLAG_HIDE_TWINLEAF_TOWN_RIVAL
	addobject LOCALID_TWINLEAF_TOWN_RIVAL
	applymovement LOCALID_TWINLEAF_TOWN_RIVAL, TwinleafTown_Movement_RivalExitHouse
	applymovement LOCALID_PLAYER, TwinleafTown_Movement_PlayerGetPushedBackByRival
	waitmovement LOCALID_TWINLEAF_TOWN_RIVAL
	waitmovement LOCALID_PLAYER
	playse SE_WALL_HIT
	msgbox TwinleafTown_Text_BigThud, MSGBOX_DEFAULT
	delay 60
	playbgm MUS_RG_ENCOUNTER_RIVAL, FALSE
	applymovement LOCALID_TWINLEAF_TOWN_RIVAL, TwinleafTown_Movement_RivalNoticePlayer
	waitmovement LOCALID_TWINLEAF_TOWN_RIVAL
	msgbox TwinleafTown_Text_GoingToSeeProfRowan, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PLAYER, TwinleafTown_Movement_PlayerWatchRival
	applymovement LOCALID_TWINLEAF_TOWN_RIVAL, TwinleafTown_Movement_RivalWalkAwayAndWalkBack
	waitmovement LOCALID_PLAYER
	waitmovement LOCALID_TWINLEAF_TOWN_RIVAL
	delay 30
	msgbox TwinleafTown_Text_OhJeezForgotSomething, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_TWINLEAF_TOWN_RIVAL, TwinleafTown_Movement_RivalEnterHouse
	waitmovement LOCALID_TWINLEAF_TOWN_RIVAL
	removeobject LOCALID_TWINLEAF_TOWN_RIVAL
	fadedefaultbgm
	setvar VAR_TWINLEAF_TOWN_EXIT_STATE, 1
	setvar VAR_TWINLEAF_TOWN_RIVAL_STATE, 1
	releaseall
	end

TwinleafTown_EventScript_SetPlayerHouseState5:
	setvar VAR_TWINLEAF_HOME_STATE, 5
	return

TwinleafTown_EventScript_SetPlayerHouseState7:
	setvar VAR_TWINLEAF_HOME_STATE, 7
	return

TwinleafTown_Movement_GuitaristNoticePlayer:
	walk_in_place_fast_up
	emote_exclamation_mark
	delay_16
	delay_8
	step_end

TwinleafTown_Movement_PlayerGetPushedBackX12:
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	lock_facing_direction
	walk_down
	unlock_facing_direction
	walk_in_place_fast_up
	step_end

TwinleafTown_Movement_GuitaristStopPlayerX12:
	walk_fast_up
	walk_fast_right
	walk_fast_up
	walk_fast_up
	walk_fast_left
	walk_in_place_fast_down
	walk_down
	step_end

TwinleafTown_Movement_GuitaristWalkBackX12:
	walk_right
	walk_down
	walk_down
	walk_left
	step_end

TwinleafTown_Movement_GuitaristWalkBackX13:
	walk_left
	walk_down
	walk_down
	step_end

TwinleafTown_Movement_GuitaristWalkBackX14:
	walk_left
	walk_left
	walk_down
	walk_down
	step_end

TwinleafTown_Movement_GuitaristWalkBackX15:
	walk_left
	walk_left
	walk_left
	walk_down
	walk_down
	step_end

TwinleafTown_Movement_GuitaristWalkBackX16:
	walk_left
	walk_left
	walk_left
	walk_left
	walk_down
	walk_down
	step_end

TwinleafTown_Movement_GuitaristWalkBackX17:
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_down
	walk_down
	step_end

TwinleafTown_Movement_GuitaristWalkBackX18:
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_down
	walk_down
	step_end

TwinleafTown_Movement_GuitaristWalkBackX19:
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_down
	walk_down
	step_end

TwinleafTown_Movement_PlayerGetPushedBackX13:
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	lock_facing_direction
	walk_down
	unlock_facing_direction
	walk_in_place_fast_up
	step_end

TwinleafTown_Movement_GuitaristStopPlayerX13:
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_right
	walk_in_place_fast_down
	walk_down
	step_end

TwinleafTown_Movement_PlayerGetPushedBackX14:
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	lock_facing_direction
	walk_down
	unlock_facing_direction
	walk_in_place_fast_up
	step_end

TwinleafTown_Movement_GuitaristStopPlayerX14:
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_right
	walk_fast_right
	walk_in_place_fast_down
	walk_down
	step_end

TwinleafTown_Movement_PlayerGetPushedBackX15:
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	lock_facing_direction
	walk_down
	unlock_facing_direction
	walk_in_place_fast_up
	step_end

TwinleafTown_Movement_GuitaristStopPlayerX15:
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_in_place_fast_down
	walk_down
	step_end

TwinleafTown_Movement_PlayerGetPushedBackX16:
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	lock_facing_direction
	walk_down
	unlock_facing_direction
	walk_in_place_fast_up
	step_end

TwinleafTown_Movement_GuitaristStopPlayerX16:
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_in_place_fast_down
	walk_down
	step_end

TwinleafTown_Movement_PlayerGetPushedBackX17:
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	lock_facing_direction
	walk_down
	unlock_facing_direction
	walk_in_place_fast_up
	step_end

TwinleafTown_Movement_GuitaristStopPlayerX17:
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_in_place_fast_down
	walk_down
	step_end

TwinleafTown_Movement_PlayerGetPushedBackX18:
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	lock_facing_direction
	walk_down
	unlock_facing_direction
	walk_in_place_fast_up
	step_end

TwinleafTown_Movement_GuitaristStopPlayerX18:
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_in_place_fast_down
	walk_down
	step_end

TwinleafTown_Movement_PlayerGetPushedBackX19:
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	delay_8
	lock_facing_direction
	walk_down
	unlock_facing_direction
	walk_in_place_fast_up
	step_end

TwinleafTown_Movement_GuitaristStopPlayerX19:
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_in_place_fast_down
	walk_down
	step_end

TwinleafTown_Movement_RivalExitHouse:
	walk_fast_down
	walk_in_place_fast_up
	step_end

TwinleafTown_Movement_PlayerGetPushedBackByRival:
	face_up
	lock_facing_direction
	walk_down
	unlock_facing_direction
	step_end

TwinleafTown_Movement_RivalNoticePlayer:
	emote_exclamation_mark
	step_end

TwinleafTown_Movement_PlayerWatchRival:
	delay_16
	delay_8
	walk_in_place_right
	delay_16
	delay_16
	delay_16
	delay_16
	delay_16
	walk_in_place_up
	step_end

TwinleafTown_Movement_RivalWalkAwayAndWalkBack:
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	emote_exclamation_mark
	delay_16
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_in_place_fast_down
	step_end

TwinleafTown_Movement_RivalEnterHouse:
	walk_up
	set_invisible
	step_end

TwinleafTown_Text_WildPokemonAttack:
	.string "It’s true that wild Pokémon do attack\n"
	.string "people sometimes...\p"
	.string "But, Pokémon also open their hearts\n"
	.string "to you, so you can become friends.$"

TwinleafTown_Text_HelpingPutTogetherPokedex:
	.string "Oh, you’re helping put together\n"
	.string "a Pokédex?\p"
	.string "That means you’re going to travel\n"
	.string "all over the place with Pokémon!\p"
	.string "That sounds like a lot of fun!\n"
	.string "I’m a little envious, to be honest!$"

TwinleafTown_Text_YouLookGoodTogether:
	.string "Oh! A Pokémon!\n"
	.string "You look good together!$"

TwinleafTown_Text_TechnologyBlowsMeAway:
	.string "Technology just blows me away!\p"
	.string "I mean, now you can play with people\n"
	.string "around the world...wirelessly!$"

TwinleafTown_Text_RivalWasLookingForYou2:
	.string "Hiya, {PLAYER}.\n"
	.string "{RIVAL} was looking for you.\p"
	.string "I think he’s home now.\n"
	.string "Why don’t you go check it out?$"

TwinleafTown_Text_EveryoneGoesOnAdventures:
	.string "Everyone goes off on adventures,\n"
	.string "and then they gradually grow up...$"

TwinleafTown_Text_RivalWentTearingOffOuch:
	.string "{RIVAL}? He went tearing off\n"
	.string "in a huge rush a while ago.\p"
	.string "...Ouch. He ran right into me earlier. It’s\n"
	.string "still hurting. That kid’s growing up\l"
	.string "tough.$"

TwinleafTown_Text_RivalWentTearingOff:
	.string "Hiya, {PLAYER}.\n"
	.string "You’re looking for {RIVAL}?\p"
	.string "He just went tearing off a little\n"
	.string "while ago.\p"
	.string "He’s probably not gone too far.\n"
	.string "Why not go chase after him?$"

TwinleafTown_Text_MapSign:
	.string "Twinleaf Town\n"
	.string "Fresh and Free!$"

TwinleafTown_Text_PlayersHouse:
	.string "{PLAYER}’s House$"

TwinleafTown_Text_RivalsHouse:
	.string "{RIVAL}’s House$"

TwinleafTown_Text_RivalWasLookingForYou1:
	.string "Hiya, {PLAYER}.\n"
	.string "{RIVAL} was looking for you.\p"
	.string "I think he’s home now.\n"
	.string "Why don’t you go check it out?$"

TwinleafTown_Text_BigThud:
	.string "Thud!!$"

TwinleafTown_Text_GoingToSeeProfRowan:
	.string "{RIVAL}: What was that about?!\p"
	.string "Oh, hey, {PLAYER}!\p"
	.string "Hey! I’m going to see Prof. Rowan!\n"
	.string "You should come, too! And quickly!$"

TwinleafTown_Text_OhJeezForgotSomething:
	.string "{RIVAL}: Oh, jeez!\n"
	.string "Forgot something!$"
