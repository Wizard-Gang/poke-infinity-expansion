Slatehaven_Gym_MapScripts::
	.byte 0

Slatehaven_Gym_EventScript_Guide::
	msgbox Slatehaven_Gym_Text_Guide, MSGBOX_NPC
	end

Slatehaven_Gym_Text_Guide:
	.string "Marl fights with stone. Water and\n"
	.string "grass wear stone down.$"

Slatehaven_Gym_EventScript_Osk::
	trainerbattle_single TRAINER_SINNOH_OSK, Slatehaven_Gym_Text_OskIntro, Slatehaven_Gym_Text_OskLose
	msgbox Slatehaven_Gym_Text_OskAfter, MSGBOX_AUTOCLOSE
	end

Slatehaven_Gym_Text_OskIntro:
	.string "This floor was a quarry once. Stand\n"
	.string "your ground on it!$"

Slatehaven_Gym_Text_OskLose:
	.string "My ground gave way.$"

Slatehaven_Gym_Text_OskAfter:
	.string "Marl laid this floor by hand.$"

Slatehaven_Gym_EventScript_Wenna::
	trainerbattle_single TRAINER_SINNOH_WENNA, Slatehaven_Gym_Text_WennaIntro, Slatehaven_Gym_Text_WennaLose
	msgbox Slatehaven_Gym_Text_WennaAfter, MSGBOX_AUTOCLOSE
	end

Slatehaven_Gym_Text_WennaIntro:
	.string "I came for a picnic and stayed for\n"
	.string "the battles!$"

Slatehaven_Gym_Text_WennaLose:
	.string "I should have packed more snacks.$"

Slatehaven_Gym_Text_WennaAfter:
	.string "The Leader is just past me.$"

Slatehaven_Gym_EventScript_Marl::
	trainerbattle_single TRAINER_SINNOH_GYM_LEADER_MARL, Slatehaven_Gym_Text_MarlIntro, Slatehaven_Gym_Text_MarlLose, Slatehaven_Gym_EventScript_MarlDefeated, NO_MUSIC
	goto_if_unset FLAG_RECEIVED_SLATEHAVEN_GYM_TM, Slatehaven_Gym_EventScript_GiveTM
	msgbox Slatehaven_Gym_Text_MarlAfter, MSGBOX_DEFAULT
	release
	end

Slatehaven_Gym_EventScript_MarlDefeated::
	message Slatehaven_Gym_Text_ReceivedBadge
	waitmessage
	call Common_EventScript_PlayGymBadgeFanfare
	msgbox Slatehaven_Gym_Text_BadgeInfo, MSGBOX_DEFAULT
	setflag FLAG_BADGE01_GET
	settrainerflag TRAINER_SINNOH_OSK
	settrainerflag TRAINER_SINNOH_WENNA
	goto Slatehaven_Gym_EventScript_GiveTM

Slatehaven_Gym_EventScript_GiveTM:
	giveitem ITEM_TM_ROCK_TOMB
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	setflag FLAG_RECEIVED_SLATEHAVEN_GYM_TM
	msgbox Slatehaven_Gym_Text_MarlAfter, MSGBOX_DEFAULT
	release
	end

Slatehaven_Gym_Text_MarlIntro:
	.string "I am Marl. I cut stone for thirty\n"
	.string "years before I ran this Gym.\p"
	.string "Stone taught me patience. Let us see\n"
	.string "what your journey taught you.$"

Slatehaven_Gym_Text_MarlLose:
	.string "Cleanly split, right down the grain.$"

Slatehaven_Gym_Text_ReceivedBadge:
	.string "{PLAYER} received the Slate Badge\n"
	.string "from Marl.$"

Slatehaven_Gym_Text_BadgeInfo:
	.string "With that badge your Pokémon may use\n"
	.string "Rock Smash outside of battle.$"

Slatehaven_Gym_Text_MarlAfter:
	.string "Keep the edge sharp and the hand\n"
	.string "steady. That is all I know.$"
