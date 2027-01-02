TwinleafTown_House1_MapScripts::
	.byte 0

TwinleafTown_House1_EventScript_Guitarist::
	lockall
	faceplayer
	goto_if_ge VAR_LAKE_VERITY_STATE, 1, TwinleafTown_House1_EventScript_AdventureLongTimeAgo
	goto TwinleafTown_House1_EventScript_YoureOffToHangWithRival

TwinleafTown_House1_EventScript_AdventureLongTimeAgo:
	msgbox TwinleafTown_House1_Text_AdventureLongTimeAgo, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

TwinleafTown_House1_EventScript_YoureOffToHangWithRival:
	msgbox TwinleafTown_House1_Text_YoureOffToHangWithRival, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

TwinleafTown_House1_Text_AdventureLongTimeAgo:
	.string "I went on an adventure with some\n"
	.string "Pokémon a long time ago.\p"
	.string "It was only to Sandgem, the next town\n"
	.string "over, though. Yeah, good times...$"

TwinleafTown_House1_Text_YoureOffToHangWithRival:
	.string "You’re off to hang with {RIVAL}\n"
	.string "again, right? You two sure are tight!$"
