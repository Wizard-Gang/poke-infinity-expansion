WindrowTunnel_MapScripts::
	.byte 0

WindrowTunnel_EventScript_HushMan::
	trainerbattle_single TRAINER_SINNOH_HUSH_WINDROW_M, WindrowTunnel_Text_HushManIntro, WindrowTunnel_Text_HushManDefeat
	msgbox WindrowTunnel_Text_HushManPost, MSGBOX_AUTOCLOSE
	end

WindrowTunnel_EventScript_HushWoman::
	trainerbattle_single TRAINER_SINNOH_HUSH_WINDROW_F, WindrowTunnel_Text_HushWomanIntro, WindrowTunnel_Text_HushWomanDefeat
	msgbox WindrowTunnel_Text_HushWomanPost, MSGBOX_AUTOCLOSE
	end

@ He has the clapper of Larkspire's bell. The player may win it before or after hearing about it in the town.
WindrowTunnel_EventScript_Yarrow::
	lock
	faceplayer
	msgbox WindrowTunnel_Text_YarrowIntro, MSGBOX_DEFAULT
	trainerbattle_no_intro TRAINER_SINNOH_HUSH_YARROW, WindrowTunnel_Text_YarrowDefeat
	msgbox WindrowTunnel_Text_YarrowGivesUp, MSGBOX_DEFAULT
	setflag FLAG_RECEIVED_LARKSPIRE_CLAPPER
	playfanfare MUS_OBTAIN_ITEM
	message WindrowTunnel_Text_GotClapper
	waitmessage
	waitfanfare
	msgbox WindrowTunnel_Text_YarrowLeaves, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	setflag FLAG_HIDE_WINDROW_TUNNEL_HUSH
	removeobject LOCALID_WINDROW_TUNNEL_HUSH_M
	removeobject LOCALID_WINDROW_TUNNEL_HUSH_F
	removeobject LOCALID_WINDROW_TUNNEL_YARROW
	playse SE_EXIT
	waitse
	fadescreen FADE_FROM_BLACK
	releaseall
	end

WindrowTunnel_EventScript_Gus::
	trainerbattle_single TRAINER_SINNOH_HIKER_GUS, WindrowTunnel_Text_GusIntro, WindrowTunnel_Text_GusDefeat
	msgbox WindrowTunnel_Text_GusPost, MSGBOX_AUTOCLOSE
	end

WindrowTunnel_EventScript_Dorrit::
	trainerbattle_single TRAINER_SINNOH_RUIN_MANIAC_DORRIT, WindrowTunnel_Text_DorritIntro, WindrowTunnel_Text_DorritDefeat
	msgbox WindrowTunnel_Text_DorritPost, MSGBOX_AUTOCLOSE
	end

WindrowTunnel_EventScript_Boy::
	msgbox WindrowTunnel_Text_Boy, MSGBOX_NPC
	end

WindrowTunnel_Text_HushManIntro:
	.string "Shh.\p"
	.string "This hall is resting.$"

WindrowTunnel_Text_HushManDefeat:
	.string "...Loud.$"

WindrowTunnel_Text_HushManPost:
	.string "You step so heavily. Go back.$"

WindrowTunnel_Text_HushWomanIntro:
	.string "Listen.\p"
	.string "No, don’t talk. Listen. Isn’t it\n"
	.string "better like this?$"

WindrowTunnel_Text_HushWomanDefeat:
	.string "Now I hear you breathing. How awful.$"

WindrowTunnel_Text_HushWomanPost:
	.string "It was almost quiet in here.$"

WindrowTunnel_Text_YarrowIntro:
	.string "...\p"
	.string "You came all this way with those\n"
	.string "shoes? I heard you at the entrance.\p"
	.string "I am Yarrow. What lies behind me\n"
	.string "rang for a hundred years over\l"
	.string "Larkspire. It has earned its rest.\p"
	.string "And now, hush.$"

WindrowTunnel_Text_YarrowDefeat:
	.string "So much noise for one small piece of\n"
	.string "iron.$"

WindrowTunnel_Text_YarrowGivesUp:
	.string "Yarrow: Take it, then. It won’t\n"
	.string "matter.\p"
	.string "There are more bells than you can\n"
	.string "carry, and there are more of us than\l"
	.string "you have met.$"

WindrowTunnel_Text_GotClapper:
	.string "{PLAYER} got back the clapper of a\n"
	.string "bell!$"

WindrowTunnel_Text_YarrowLeaves:
	.string "Yarrow: One day every bell will be\n"
	.string "still, and the whole land will sleep\l"
	.string "well.\p"
	.string "You will thank us. Quietly.$"

WindrowTunnel_Text_GusIntro:
	.string "Hear that whistling? That’s the\n"
	.string "tunnel. This? That’s my battle cry!$"

WindrowTunnel_Text_GusDefeat:
	.string "My echo lost, too!$"

WindrowTunnel_Text_GusPost:
	.string "Folks in gray went up to the north\n"
	.string "hall. They asked me to take off my\l"
	.string "boots!$"

WindrowTunnel_Text_DorritIntro:
	.string "Somebody carried a heavy thing\n"
	.string "through here. See the scratches in\l"
	.string "the floor?\p"
	.string "Wait, are you after it, too?$"

WindrowTunnel_Text_DorritDefeat:
	.string "I dug in the wrong spot!$"

WindrowTunnel_Text_DorritPost:
	.string "The scratches turn north at the big\n"
	.string "hall to the west. I’m not going near\l"
	.string "those people again.$"

WindrowTunnel_Text_Boy:
	.string "My sister says the tunnel is scary.\n"
	.string "I say it’s only the wind.\p"
	.string "...You go first.$"
