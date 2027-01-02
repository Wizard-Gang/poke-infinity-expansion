VioletCity_Gym_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, VioletCity_Gym_OnTransition
	.byte 0

@ The guide keeps the way closed until the player has beaten Sprout Tower's Elder.
VioletCity_Gym_OnTransition:
	call_if_defeated TRAINER_JOHTO_ELDER_LI, VioletCity_Gym_EventScript_GuideStepsAside
	call_if_not_defeated TRAINER_JOHTO_ELDER_LI, VioletCity_Gym_EventScript_GuideBlocksWay
	end

VioletCity_Gym_EventScript_GuideStepsAside:
	setflag FLAG_TEMP_11
	return

VioletCity_Gym_EventScript_GuideBlocksWay:
	setflag FLAG_TEMP_12
	setvar VAR_TEMP_1, 1
	return

VioletCity_Gym_EventScript_Falkner::
	lock
	faceplayer
	goto_if_set FLAG_BADGE01_GET, VioletCity_Gym_EventScript_FalknerBeaten
	msgbox VioletCity_Gym_Text_FalknerIntro, MSGBOX_DEFAULT
	trainerbattle_no_intro TRAINER_JOHTO_LEADER_FALKNER, VioletCity_Gym_Text_FalknerDefeat
	setflag FLAG_BADGE01_GET
	settrainerflag TRAINER_JOHTO_BIRD_KEEPER_ABE
	settrainerflag TRAINER_JOHTO_BIRD_KEEPER_ROD
	setvar VAR_VIOLET_CITY_STATE, 1
	setvar VAR_ELMS_LAB_STATE, 6
	msgbox VioletCity_Gym_Text_TakeBadge, MSGBOX_DEFAULT
	playfanfare MUS_OBTAIN_BADGE
	message VioletCity_Gym_Text_ReceivedBadge
	waitmessage
	waitfanfare
	msgbox VioletCity_Gym_Text_BadgeInfo, MSGBOX_DEFAULT
@ He offers it again until the player has room for it.
VioletCity_Gym_EventScript_GiveRoost:
	giveitem ITEM_TM51
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	setflag FLAG_RECEIVED_TM51_VIOLET_CITY
	msgbox VioletCity_Gym_Text_ExplainRoost, MSGBOX_DEFAULT
	release
	end

VioletCity_Gym_EventScript_FalknerBeaten:
	goto_if_unset FLAG_RECEIVED_TM51_VIOLET_CITY, VioletCity_Gym_EventScript_GiveRoost
	msgbox VioletCity_Gym_Text_FalknerNext, MSGBOX_DEFAULT
	release
	end

VioletCity_Gym_EventScript_Guide::
	lock
	faceplayer
	goto_if_set FLAG_BADGE01_GET, VioletCity_Gym_EventScript_GuideNiceBattle
	msgbox VioletCity_Gym_Text_GuideAdvice, MSGBOX_DEFAULT
	release
	end

VioletCity_Gym_EventScript_GuideNiceBattle:
	msgbox VioletCity_Gym_Text_GuideNiceBattle, MSGBOX_DEFAULT
	release
	end

VioletCity_Gym_EventScript_GuideSproutTower::
	msgbox VioletCity_Gym_Text_GuideSproutTower, MSGBOX_NPC
	end

@ The way to the lift is three tiles wide, so he cannot close it by standing there.
VioletCity_Gym_EventScript_GuideTurnsPlayerBack::
	lockall
	msgbox VioletCity_Gym_Text_GuideSproutTower, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PLAYER, VioletCity_Gym_Movement_StepBack
	waitmovement 0
	releaseall
	end

VioletCity_Gym_EventScript_Statue::
	lockall
	goto_if_set FLAG_BADGE01_GET, VioletCity_Gym_EventScript_StatueCertified
	msgbox VioletCity_Gym_Text_Statue, MSGBOX_DEFAULT
	releaseall
	end

VioletCity_Gym_EventScript_StatueCertified:
	msgbox VioletCity_Gym_Text_StatueCertified, MSGBOX_DEFAULT
	releaseall
	end

VioletCity_Gym_EventScript_Abe::
	trainerbattle_single TRAINER_JOHTO_BIRD_KEEPER_ABE, VioletCity_Gym_Text_AbeIntro, VioletCity_Gym_Text_AbeDefeat
	msgbox VioletCity_Gym_Text_AbePost, MSGBOX_AUTOCLOSE
	end

VioletCity_Gym_EventScript_Rod::
	trainerbattle_single TRAINER_JOHTO_BIRD_KEEPER_ROD, VioletCity_Gym_Text_RodIntro, VioletCity_Gym_Text_RodDefeat
	msgbox VioletCity_Gym_Text_RodPost, MSGBOX_AUTOCLOSE
	end

VioletCity_Gym_Movement_StepBack:
	walk_down
	step_end

VioletCity_Gym_Text_FalknerIntro:
	.string "Falkner: I’m Falkner, the Violet City\n"
	.string "Pokémon Gym Leader!\p"
	.string "People say you can clip Flying-type\n"
	.string "Pokémon’s wings with a jolt of\l"
	.string "electricity...\p"
	.string "I won’t allow such insults to bird\n"
	.string "Pokémon!\p"
	.string "I’ll show you the real power of the\n"
	.string "magnificent bird Pokémon!$"

VioletCity_Gym_Text_FalknerDefeat:
	.string "I understand... I’ll bow out gracefully.$"

VioletCity_Gym_Text_TakeBadge:
	.string "Falkner: ...For pity’s sake! My dad’s\n"
	.string "cherished bird Pokémon...\p"
	.string "But a defeat is a defeat. All right.\p"
	.string "Take this official Pokémon League\n"
	.string "Badge. This one is the Zephyr Badge.$"

VioletCity_Gym_Text_ReceivedBadge:
	.string "{PLAYER} received the Zephyr Badge\n"
	.string "from Falkner!$"

VioletCity_Gym_Text_BadgeInfo:
	.string "Falkner: With that Badge, Pokémon,\n"
	.string "including traded Pokémon up to Lv. 20,\l"
	.string "will obey you without question.\p"
	.string "It also enables you to use the hidden\n"
	.string "move Rock Smash anytime outside of\l"
	.string "battle.$"

VioletCity_Gym_Text_ExplainRoost:
	.string "Falkner: This TM holds Roost.\p"
	.string "A Pokémon that knows it can land and\n"
	.string "win back half of its HP.\p"
	.string "My own Pidgeotto relies on it.$"

VioletCity_Gym_Text_FalknerNext:
	.string "Falkner: There are Pokémon Gyms in\n"
	.string "cities and towns ahead.\p"
	.string "You should test your skills at these\n"
	.string "Gyms.\p"
	.string "As for your next move... I would suggest\n"
	.string "Azalea Town.\p"
	.string "I’m going to train harder to become the\n"
	.string "greatest Bird Keeper of all!$"

VioletCity_Gym_Text_GuideAdvice:
	.string "Yo, Champ in the making! I’m no Trainer,\n"
	.string "but I can give some advice! Believe me!\l"
	.string "If you believe, then a Championship\l"
	.string "dream can come true.\p"
	.string "You believe? Then listen.\p"
	.string "The Grass type is weak against the\n"
	.string "Flying type. Keep this in mind.$"

VioletCity_Gym_Text_GuideNiceBattle:
	.string "Nice battle! Keep it up, and you’ll be\n"
	.string "the Champ in no time at all!$"

VioletCity_Gym_Text_GuideSproutTower:
	.string "Yo! Champ in the making! You must be\n"
	.string "here to challenge Falkner, the Gym\l"
	.string "Leader, right?\p"
	.string "You are quite welcome. ...Almost!\p"
	.string "This city has a tower called the Sprout\n"
	.string "Tower where Trainers come to train\l"
	.string "themselves.\p"
	.string "Challenging Falkner may be too\n"
	.string "difficult if you haven’t gone through\l"
	.string "their training. Ha ha ha!$"

VioletCity_Gym_Text_Statue:
	.string "Violet City Pokémon Gym$"

VioletCity_Gym_Text_StatueCertified:
	.string "Violet City Pokémon Gym\p"
	.string "Gym Leader: Falkner Certified Trainer!\n"
	.string "{PLAYER}$"

VioletCity_Gym_Text_AbeIntro:
	.string "I can’t believe how ridiculously high\n"
	.string "this is! But from up here, you can tell\l"
	.string "what it feels like to be a bird Pokémon!\p"
	.string "Let me see if you’re good enough to\n"
	.string "face Falkner!$"

VioletCity_Gym_Text_AbeDefeat:
	.string "This can’t be true!$"

VioletCity_Gym_Text_AbePost:
	.string "Even though you’re a rookie Trainer,\n"
	.string "you’re not bothered by these heights\l"
	.string "at all... You’re really something!$"

VioletCity_Gym_Text_RodIntro:
	.string "Ho ho!\p"
	.string "You some kind of big shot? We’ll see\n"
	.string "what happens if you get pushed around\l"
	.string "up here. Think you’ll stagger and fall?\p"
	.string "People here are training night and day\n"
	.string "to become bird Pokémon masters.\p"
	.string "Bring it on!$"

VioletCity_Gym_Text_RodDefeat:
	.string "Gaaah!$"

VioletCity_Gym_Text_RodPost:
	.string "Falkner’s skills are for real!\p"
	.string "Don’t get cocky!$"
