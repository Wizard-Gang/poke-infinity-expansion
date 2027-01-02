TwinleafTown_RivalsHouse_1F_MapScripts::
	.byte 0

TwinleafTown_RivalsHouse_1F_EventScript_RivalsMom::
	lockall
	faceplayer
	goto_if_set FLAG_SYS_POKEDEX_GET, TwinleafTown_RivalsHouse_1F_EventScript_TookOffLikeUsual
	goto_if_ge VAR_LAKE_VERITY_STATE, 1, TwinleafTown_RivalsHouse_1F_EventScript_FriendsWithPokemonToo
	goto_if_set FLAG_TWINLEAF_TALKED_TO_RIVALS_MOM, TwinleafTown_RivalsHouse_1F_EventScript_HeShouldBeOnRoute201
	goto_if_set FLAG_TWINLEAF_RIVAL_LEFT_HOME, TwinleafTown_RivalsHouse_1F_EventScript_RocketedOffLikeUsual
	checkplayergender
	goto_if_eq VAR_RESULT, MALE, TwinleafTown_RivalsHouse_1F_EventScript_LookingForRival
	goto_if_eq VAR_RESULT, FEMALE, TwinleafTown_RivalsHouse_1F_EventScript_ComeCallingOnRival
	end

TwinleafTown_RivalsHouse_1F_EventScript_TookOffLikeUsual:
	msgbox TwinleafTown_RivalsHouse_1F_Text_TookOffLikeUsual, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

TwinleafTown_RivalsHouse_1F_EventScript_FriendsWithPokemonToo:
	msgbox TwinleafTown_RivalsHouse_1F_Text_FriendsWithPokemonToo, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

TwinleafTown_RivalsHouse_1F_EventScript_HeShouldBeOnRoute201:
	msgbox TwinleafTown_RivalsHouse_1F_Text_HeShouldBeOnRoute201, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

TwinleafTown_RivalsHouse_1F_EventScript_RocketedOffLikeUsual:
	setflag FLAG_TWINLEAF_TALKED_TO_RIVALS_MOM
	msgbox TwinleafTown_RivalsHouse_1F_Text_RocketedOffLikeUsual, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

TwinleafTown_RivalsHouse_1F_EventScript_LookingForRival:
	msgbox TwinleafTown_RivalsHouse_1F_Text_LookingForRival, MSGBOX_DEFAULT
	goto TwinleafTown_RivalsHouse_1F_EventScript_Release

TwinleafTown_RivalsHouse_1F_EventScript_Release:
	closemessage
	releaseall
	end

TwinleafTown_RivalsHouse_1F_EventScript_ComeCallingOnRival:
	msgbox TwinleafTown_RivalsHouse_1F_Text_ComeCallingOnRival, MSGBOX_DEFAULT
	goto TwinleafTown_RivalsHouse_1F_EventScript_Release

TwinleafTown_RivalsHouse_1F_Text_TookOffLikeUsual:
	.string "{RIVAL}’s mom: My {RIVAL}\n"
	.string "took off like a rocket as usual.\p"
	.string "He was shouting something about\n"
	.string "becoming the greatest Trainer ever...\p"
	.string "He just can’t sit still, that boy.\n"
	.string "I wonder who he takes after?$"

TwinleafTown_RivalsHouse_1F_Text_FriendsWithPokemonToo:
	.string "{RIVAL}’s mom: Oh, you’ve\n"
	.string "become friends with a Pokémon, too.$"

TwinleafTown_RivalsHouse_1F_Text_HeShouldBeOnRoute201:
	.string "{RIVAL}’s mom: My {RIVAL}\n"
	.string "should be out on Route 201 by now.\p"
	.string "He just can’t sit still, that boy.\n"
	.string "I wonder who he takes after?$"

TwinleafTown_RivalsHouse_1F_Text_RocketedOffLikeUsual:
	.string "{RIVAL}’s mom: That kid rocketed\n"
	.string "off again like usual.\p"
	.string "I’d guess he would be out on\n"
	.string "Route 201 by now?\p"
	.string "He just can’t sit still, that boy.\n"
	.string "I wonder who he takes after?$"

TwinleafTown_RivalsHouse_1F_Text_LookingForRival:
	.string "{RIVAL}’s mom: Oh, hi,\n"
	.string "{PLAYER}.\p"
	.string "Are you looking for {RIVAL}?\p"
	.string "He was gone for a second, but then\n"
	.string "he came running right back home.\p"
	.string "He just can’t sit still, that boy.\n"
	.string "I wonder who he takes after?$"

TwinleafTown_RivalsHouse_1F_Text_ComeCallingOnRival:
	.string "{RIVAL}’s mom: Oh, hi,\n"
	.string "{PLAYER}.\p"
	.string "Did you come calling on {RIVAL}?\p"
	.string "He was gone for a second, but then\n"
	.string "he came running right back home.\p"
	.string "He just can’t sit still, that boy.\n"
	.string "I wonder who he takes after?$"
