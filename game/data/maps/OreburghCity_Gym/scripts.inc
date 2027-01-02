OreburghCity_Gym_MapScripts::
	.byte 0

OreburghCity_Gym_EventScript_Guide::
	msgbox OreburghCity_Gym_Text_Guide, MSGBOX_NPC
	end

OreburghCity_Gym_Text_Guide:
	.string "Marl fights with stone. Water and\n"
	.string "grass wear stone down.$"

OreburghCity_Gym_EventScript_Osk::
	trainerbattle_single TRAINER_SINNOH_OSK, OreburghCity_Gym_Text_OskIntro, OreburghCity_Gym_Text_OskLose
	msgbox OreburghCity_Gym_Text_OskAfter, MSGBOX_AUTOCLOSE
	end

OreburghCity_Gym_Text_OskIntro:
	.string "This floor was a quarry once. Stand\n"
	.string "your ground on it!$"

OreburghCity_Gym_Text_OskLose:
	.string "My ground gave way.$"

OreburghCity_Gym_Text_OskAfter:
	.string "Marl laid this floor by hand.$"

OreburghCity_Gym_EventScript_Wenna::
	trainerbattle_single TRAINER_SINNOH_WENNA, OreburghCity_Gym_Text_WennaIntro, OreburghCity_Gym_Text_WennaLose
	msgbox OreburghCity_Gym_Text_WennaAfter, MSGBOX_AUTOCLOSE
	end

OreburghCity_Gym_Text_WennaIntro:
	.string "I came for a picnic and stayed for\n"
	.string "the battles!$"

OreburghCity_Gym_Text_WennaLose:
	.string "I should have packed more snacks.$"

OreburghCity_Gym_Text_WennaAfter:
	.string "The Leader is just past me.$"

OreburghCity_Gym_EventScript_Marl::
	trainerbattle_single TRAINER_SINNOH_GYM_LEADER_MARL, OreburghCity_Gym_Text_MarlIntro, OreburghCity_Gym_Text_MarlLose, OreburghCity_Gym_EventScript_MarlDefeated, NO_MUSIC
	goto_if_unset FLAG_RECEIVED_OREBURGH_GYM_TM, OreburghCity_Gym_EventScript_GiveTM
	msgbox OreburghCity_Gym_Text_MarlAfter, MSGBOX_DEFAULT
	release
	end

OreburghCity_Gym_EventScript_MarlDefeated::
	message OreburghCity_Gym_Text_ReceivedBadge
	waitmessage
	call Common_EventScript_PlayGymBadgeFanfare
	msgbox OreburghCity_Gym_Text_BadgeInfo, MSGBOX_DEFAULT
	setflag FLAG_BADGE01_GET
	settrainerflag TRAINER_SINNOH_OSK
	settrainerflag TRAINER_SINNOH_WENNA
	goto OreburghCity_Gym_EventScript_GiveTM

OreburghCity_Gym_EventScript_GiveTM:
	giveitem ITEM_TM_ROCK_TOMB
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	setflag FLAG_RECEIVED_OREBURGH_GYM_TM
	msgbox OreburghCity_Gym_Text_MarlAfter, MSGBOX_DEFAULT
	release
	end

OreburghCity_Gym_Text_MarlIntro:
	.string "I am Marl. I cut stone for thirty\n"
	.string "years before I ran this Gym.\p"
	.string "Stone taught me patience. Let us see\n"
	.string "what your journey taught you.$"

OreburghCity_Gym_Text_MarlLose:
	.string "Cleanly split, right down the grain.$"

OreburghCity_Gym_Text_ReceivedBadge:
	.string "{PLAYER} received the Coal Badge\n"
	.string "from Marl.$"

OreburghCity_Gym_Text_BadgeInfo:
	.string "With that badge your Pokémon may use\n"
	.string "Rock Smash outside of battle.$"

OreburghCity_Gym_Text_MarlAfter:
	.string "Keep the edge sharp and the hand\n"
	.string "steady. That is all I know.$"
