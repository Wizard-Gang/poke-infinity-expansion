NewBarkTown_House3_1F_MapScripts::
	.byte 0

NewBarkTown_House3_1F_EventScript_Parent::
	lock
	faceplayer
	goto_if_set FLAG_SYS_POKEMON_GET, NewBarkTown_House3_1F_EventScript_ParentAfterStarter
	checkplayergender
	call_if_eq VAR_RESULT, MALE, NewBarkTown_House3_1F_EventScript_NoPokemonYetLyra
	call_if_eq VAR_RESULT, FEMALE, NewBarkTown_House3_1F_EventScript_NoPokemonYetEthan
	release
	end

NewBarkTown_House3_1F_EventScript_ParentAfterStarter:
	checkplayergender
	call_if_eq VAR_RESULT, MALE, NewBarkTown_House3_1F_EventScript_YourFriendLyra
	call_if_eq VAR_RESULT, FEMALE, NewBarkTown_House3_1F_EventScript_YourFriendEthan
	release
	end

NewBarkTown_House3_1F_EventScript_NoPokemonYetLyra:
	msgbox NewBarkTown_House3_1F_Text_NoPokemonYetLyra, MSGBOX_DEFAULT
	return

NewBarkTown_House3_1F_EventScript_NoPokemonYetEthan:
	msgbox NewBarkTown_House3_1F_Text_NoPokemonYetEthan, MSGBOX_DEFAULT
	return

NewBarkTown_House3_1F_EventScript_YourFriendLyra:
	msgbox NewBarkTown_House3_1F_Text_YourFriendLyra, MSGBOX_DEFAULT
	return

NewBarkTown_House3_1F_EventScript_YourFriendEthan:
	msgbox NewBarkTown_House3_1F_Text_YourFriendEthan, MSGBOX_DEFAULT
	return

NewBarkTown_House3_1F_Text_NoPokemonYetLyra:
	.string "Hi, {PLAYER}! Lyra is upstairs.\p"
	.string "She’s playing games with her Pokémon as\n"
	.string "usual.\p"
	.string "You didn’t bring your...Pokémon? ...Oh, I\n"
	.string "should’ve known.\p"
	.string "You don’t have your own Pokémon yet.\p"
	.string "Well, I hope I didn’t hurt your feelings,\n"
	.string "{PLAYER}.$"

NewBarkTown_House3_1F_Text_NoPokemonYetEthan:
	.string "Hi, {PLAYER}! Ethan is upstairs.\p"
	.string "He’s having fun with his Pokémon as\n"
	.string "usual.\p"
	.string "You didn’t bring your...Pokémon? ...Oh, I\n"
	.string "should’ve known.\p"
	.string "You don’t have your own Pokémon yet.\p"
	.string "Well, I hope I didn’t hurt your feelings,\n"
	.string "{PLAYER}.$"

NewBarkTown_House3_1F_Text_YourFriendLyra:
	.string "Hi, {PLAYER}! Lyra is upstairs.\p"
	.string "She’s playing games with her Pokémon as\n"
	.string "usual.$"

NewBarkTown_House3_1F_Text_YourFriendEthan:
	.string "Hi, {PLAYER}! Ethan is upstairs.\p"
	.string "He’s having fun with his Pokémon as\n"
	.string "usual.$"
