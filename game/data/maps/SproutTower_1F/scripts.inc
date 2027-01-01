SproutTower_1F_MapScripts::
	.byte 0

SproutTower_1F_EventScript_TallBellsprout::
	msgbox SproutTower_1F_Text_TallBellsprout, MSGBOX_NPC
	end

SproutTower_1F_EventScript_Pillar::
	msgbox SproutTower_1F_Text_Pillar, MSGBOX_NPC
	end

SproutTower_1F_EventScript_LongAgo::
	msgbox SproutTower_1F_Text_LongAgo, MSGBOX_NPC
	end

SproutTower_1F_EventScript_WonderfulMove::
	msgbox SproutTower_1F_Text_WonderfulMove, MSGBOX_NPC
	end

SproutTower_1F_EventScript_Chow::
	trainerbattle_single TRAINER_JOHTO_SAGE_CHOW, SproutTower_1F_Text_ChowIntro, SproutTower_1F_Text_ChowDefeat
	msgbox SproutTower_1F_Text_ChowPost, MSGBOX_AUTOCLOSE
	end

SproutTower_1F_Text_TallBellsprout:
	.string "A Bellsprout over 100 feet tall...\p"
	.string "People say that it became the middle\n"
	.string "pillar here.$"

SproutTower_1F_Text_Pillar:
	.string "See the pillar shaking?\p"
	.string "People are training upstairs.$"

SproutTower_1F_Text_LongAgo:
	.string "Sprout Tower was built long ago as a\n"
	.string "place for Pokémon training.$"

SproutTower_1F_Text_WonderfulMove:
	.string "Only those who reach the top will\n"
	.string "receive a wonderful move.$"

SproutTower_1F_Text_ChowIntro:
	.string "We stand guard in this tower.\p"
	.string "Here, we express our gratitude to show\n"
	.string "our respect for all Pokémon.$"

SproutTower_1F_Text_ChowDefeat:
	.string "Th-thank you!$"

SproutTower_1F_Text_ChowPost:
	.string "All living beings coexist through\n"
	.string "cooperation.\p"
	.string "We must always be thankful for this.$"
