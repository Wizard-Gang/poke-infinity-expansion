WindrowPass_MapScripts::
	.byte 0

WindrowPass_EventScript_Ivy::
	trainerbattle_single TRAINER_SINNOH_PICNICKER_IVY, WindrowPass_Text_IvyIntro, WindrowPass_Text_IvyDefeat
	msgbox WindrowPass_Text_IvyPost, MSGBOX_AUTOCLOSE
	end

WindrowPass_EventScript_Torvin::
	trainerbattle_single TRAINER_SINNOH_BLACK_BELT_TORVIN, WindrowPass_Text_TorvinIntro, WindrowPass_Text_TorvinDefeat
	msgbox WindrowPass_Text_TorvinPost, MSGBOX_AUTOCLOSE
	end

WindrowPass_EventScript_Odell::
	trainerbattle_single TRAINER_SINNOH_HIKER_ODELL, WindrowPass_Text_OdellIntro, WindrowPass_Text_OdellDefeat
	msgbox WindrowPass_Text_OdellPost, MSGBOX_AUTOCLOSE
	end

WindrowPass_EventScript_Perrin::
	trainerbattle_single TRAINER_SINNOH_BIRD_KEEPER_PERRIN, WindrowPass_Text_PerrinIntro, WindrowPass_Text_PerrinDefeat
	msgbox WindrowPass_Text_PerrinPost, MSGBOX_AUTOCLOSE
	end

WindrowPass_EventScript_OldMan::
	msgbox WindrowPass_Text_OldMan, MSGBOX_NPC
	end

WindrowPass_EventScript_Woman::
	msgbox WindrowPass_Text_Woman, MSGBOX_NPC
	end

WindrowPass_EventScript_PassSign::
	msgbox WindrowPass_Text_PassSign, MSGBOX_SIGN
	end

WindrowPass_EventScript_TunnelSign::
	msgbox WindrowPass_Text_TunnelSign, MSGBOX_SIGN
	end

WindrowPass_Text_IvyIntro:
	.string "I packed lunch for two, but the wind\n"
	.string "took half of it. Battle me for the\l"
	.string "rest!$"

WindrowPass_Text_IvyDefeat:
	.string "There goes dessert, too!$"

WindrowPass_Text_IvyPost:
	.string "Hold on to your hat up there. The\n"
	.string "pass is called Windrow for a reason.$"

WindrowPass_Text_TorvinIntro:
	.string "Every morning I punch the wind.\n"
	.string "Every morning it wins!\p"
	.string "You look easier!$"

WindrowPass_Text_TorvinDefeat:
	.string "You hit harder than a gale!$"

WindrowPass_Text_TorvinPost:
	.string "The wind never tires. That’s why\n"
	.string "it’s the best training partner.$"

WindrowPass_Text_OdellIntro:
	.string "Nobody comes down to this hollow by\n"
	.string "mistake. You want what’s in the\l"
	.string "grass, don’t you?$"

WindrowPass_Text_OdellDefeat:
	.string "Fair and square!$"

WindrowPass_Text_OdellPost:
	.string "There’s a ledge to the west. Hop\n"
	.string "down it, and you’re back in the\l"
	.string "meadow in no time.$"

WindrowPass_Text_PerrinIntro:
	.string "My Pokémon used to fly home to\n"
	.string "Larkspire by themselves. Now they\l"
	.string "stay close to me.\p"
	.string "Let’s see how close!$"

WindrowPass_Text_PerrinDefeat:
	.string "They came back to me, at least...$"

WindrowPass_Text_PerrinPost:
	.string "They listened for a bell up there. I\n"
	.string "haven’t heard it since yesterday.$"

WindrowPass_Text_OldMan:
	.string "That tunnel whistles when the wind\n"
	.string "is right. It’s an old song, and I\l"
	.string "know every note.\p"
	.string "Today it sounds wrong. As if\n"
	.string "somebody stood in the middle of it.$"

WindrowPass_Text_Woman:
	.string "Larkspire lies on the other side of\n"
	.string "the mountain. Take the steps up, and\l"
	.string "then the tunnel.$"

WindrowPass_Text_PassSign:
	.string "Windrow Pass\p"
	.string "Up the steps: Windrow Tunnel and\n"
	.string "Larkspire$"

WindrowPass_Text_TunnelSign:
	.string "Windrow Tunnel\p"
	.string "The wind goes first. Please follow.$"
