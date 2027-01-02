TollgateRoad_MapScripts::
	.byte 0

TollgateRoad_EventScript_Niall::
	trainerbattle_single TRAINER_SINNOH_CAMPER_NIALL, TollgateRoad_Text_NiallIntro, TollgateRoad_Text_NiallDefeat
	msgbox TollgateRoad_Text_NiallAfter, MSGBOX_AUTOCLOSE
	end

TollgateRoad_EventScript_Petra::
	trainerbattle_single TRAINER_SINNOH_PICNICKER_PETRA, TollgateRoad_Text_PetraIntro, TollgateRoad_Text_PetraDefeat
	msgbox TollgateRoad_Text_PetraAfter, MSGBOX_AUTOCLOSE
	end

TollgateRoad_EventScript_Osric::
	trainerbattle_single TRAINER_SINNOH_BIRD_KEEPER_OSRIC, TollgateRoad_Text_OsricIntro, TollgateRoad_Text_OsricDefeat
	msgbox TollgateRoad_Text_OsricAfter, MSGBOX_AUTOCLOSE
	end

TollgateRoad_EventScript_Keeper::
	lock
	faceplayer
	goto_if_ge VAR_FERNHOLLOW_STATE, 3, TollgateRoad_EventScript_KeeperBell
	msgbox TollgateRoad_Text_KeeperTwoInGray, MSGBOX_DEFAULT
	release
	end

TollgateRoad_EventScript_KeeperBell:
	msgbox TollgateRoad_Text_KeeperBell, MSGBOX_DEFAULT
	release
	end

TollgateRoad_EventScript_Walker::
	msgbox TollgateRoad_Text_Walker, MSGBOX_NPC
	end

TollgateRoad_EventScript_SouthSign::
	msgbox TollgateRoad_Text_SouthSign, MSGBOX_SIGN
	end

TollgateRoad_EventScript_NorthSign::
	msgbox TollgateRoad_Text_NorthSign, MSGBOX_SIGN
	end

TollgateRoad_Text_NiallIntro:
	.string "I pitched my tent beside the old\n"
	.string "road.\p"
	.string "Nobody passes, so I get to battle\n"
	.string "everybody who does!$"

TollgateRoad_Text_NiallDefeat:
	.string "Back into the tent I go…$"

TollgateRoad_Text_NiallAfter:
	.string "The gate is up ahead. Don’t worry,\n"
	.string "it has been open for forty years.$"

TollgateRoad_Text_PetraIntro:
	.string "You came through without paying the\n"
	.string "toll? Then you can pay me in battle!$"

TollgateRoad_Text_PetraDefeat:
	.string "Paid in full!$"

TollgateRoad_Text_PetraAfter:
	.string "I was joking about the toll. The\n"
	.string "keeper only wants somebody to talk\l"
	.string "to.$"

TollgateRoad_Text_OsricIntro:
	.string "My Hoothoot won’t go near Hushwood.\n"
	.string "It says the wood is too quiet!$"

TollgateRoad_Text_OsricDefeat:
	.string "That was anything but quiet.$"

TollgateRoad_Text_OsricAfter:
	.string "A Hoothoot finds its way home by\n"
	.string "ear.\p"
	.string "So did everybody in Fernhollow,\n"
	.string "until their bell stopped.$"

TollgateRoad_Text_KeeperTwoInGray:
	.string "Welcome to the tollgate! Nobody has\n"
	.string "had to pay since I was a boy.\p"
	.string "But two people in gray came by last\n"
	.string "night, and they paid anyway.\p"
	.string "They didn’t say a word. They carried\n"
	.string "something heavy, all wrapped up in\l"
	.string "wool.\p"
	.string "They went north, into Hushwood.$"

TollgateRoad_Text_KeeperBell:
	.string "I heard a bell from the north at\n"
	.string "dusk! So Fernhollow is calling its\l"
	.string "people home again.\p"
	.string "Those two in gray came back this\n"
	.string "way. Their hands were empty.$"

TollgateRoad_Text_Walker:
	.string "Hushwood begins just north of here.\p"
	.string "Keep to the trodden path. Without\n"
	.string "the Dusk Bell, people walk in\l"
	.string "circles in there.$"

TollgateRoad_Text_SouthSign:
	.string "Tollgate Road\p"
	.string "South: Copperwick\n"
	.string "North: Hushwood and Fernhollow$"

TollgateRoad_Text_NorthSign:
	.string "Hushwood ahead\p"
	.string "If you can’t hear the bell, stay on\n"
	.string "the path.$"
