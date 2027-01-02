Larkspire_House1_MapScripts::
	.byte 0

@ After the Gym she gives an Egg that the flock left on the tower, once there is room in the party.
Larkspire_House1_EventScript_Keeper::
	lock
	faceplayer
	goto_if_set FLAG_RECEIVED_LARKSPIRE_EGG, Larkspire_House1_EventScript_KeeperHasGivenEgg
	goto_if_set FLAG_SINNOH_BADGE03_GET, Larkspire_House1_EventScript_KeeperOffersEgg
	goto_if_eq VAR_LARKSPIRE_STATE, 2, Larkspire_House1_EventScript_KeeperHappy
	msgbox Larkspire_House1_Text_KeeperSad, MSGBOX_DEFAULT
	release
	end

Larkspire_House1_EventScript_KeeperHappy:
	msgbox Larkspire_House1_Text_KeeperHappy, MSGBOX_DEFAULT
	release
	end

Larkspire_House1_EventScript_KeeperOffersEgg:
	msgbox Larkspire_House1_Text_KeeperOffersEgg, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Larkspire_House1_EventScript_KeeperLater
	specialvar VAR_RESULT, CalculatePlayerPartyCount
	goto_if_eq VAR_RESULT, PARTY_SIZE, Larkspire_House1_EventScript_KeeperNoRoom
	setflag FLAG_RECEIVED_LARKSPIRE_EGG
	giveegg SPECIES_TOGEPI
	playfanfare MUS_OBTAIN_ITEM
	message Larkspire_House1_Text_ReceivedEgg
	waitmessage
	waitfanfare
	msgbox Larkspire_House1_Text_KeeperHasGivenEgg, MSGBOX_DEFAULT
	release
	end

Larkspire_House1_EventScript_KeeperLater:
	msgbox Larkspire_House1_Text_KeeperLater, MSGBOX_DEFAULT
	release
	end

Larkspire_House1_EventScript_KeeperNoRoom:
	msgbox Larkspire_House1_Text_KeeperNoRoom, MSGBOX_DEFAULT
	release
	end

Larkspire_House1_EventScript_KeeperHasGivenEgg:
	msgbox Larkspire_House1_Text_KeeperHasGivenEgg, MSGBOX_DEFAULT
	release
	end

Larkspire_House1_Text_KeeperSad:
	.string "I’ve kept the Wind Bell for forty\n"
	.string "years. I slept through one night,\l"
	.string "and now it’s silent.\p"
	.string "There are eight old bells, they say,\n"
	.string "one in every town that had a reason\l"
	.string "for it. Ours calls the lost ones\l"
	.string "home.$"

Larkspire_House1_Text_KeeperHappy:
	.string "You brought its voice back! I heard\n"
	.string "it through these old walls, and I\l"
	.string "cried like a child.\p"
	.string "Ansel has gone down to the Gym. Go\n"
	.string "on, don’t keep that flock waiting.$"

Larkspire_House1_Text_KeeperOffersEgg:
	.string "There you are! When the flock came\n"
	.string "back, it left an Egg up on the\l"
	.string "tower. None of them will sit on it.\p"
	.string "It needs somebody who gets around.\n"
	.string "Would you take it along?$"

Larkspire_House1_Text_ReceivedEgg:
	.string "{PLAYER} received the Egg!$"

Larkspire_House1_Text_KeeperHasGivenEgg:
	.string "Keep it close to you and keep\n"
	.string "walking. That’s all an Egg ever\l"
	.string "wants.$"

Larkspire_House1_Text_KeeperLater:
	.string "I’ll keep it warm until you change\n"
	.string "your mind.$"

Larkspire_House1_Text_KeeperNoRoom:
	.string "But your party is full! Make some\n"
	.string "room, and come back for it.$"
