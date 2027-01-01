SproutTower_2F_MapScripts::
	.byte 0

SproutTower_2F_EventScript_Nico::
	trainerbattle_single TRAINER_JOHTO_SAGE_NICO, SproutTower_2F_Text_NicoIntro, SproutTower_2F_Text_NicoDefeat
	msgbox SproutTower_2F_Text_NicoPost, MSGBOX_AUTOCLOSE
	end

SproutTower_2F_EventScript_Edmond::
	trainerbattle_single TRAINER_JOHTO_SAGE_EDMOND, SproutTower_2F_Text_EdmondIntro, SproutTower_2F_Text_EdmondDefeat
	msgbox SproutTower_2F_Text_EdmondPost, MSGBOX_AUTOCLOSE
	end

SproutTower_2F_Text_NicoIntro:
	.string "However hard we battle, the tower will\n"
	.string "stand strong.$"

SproutTower_2F_Text_NicoDefeat:
	.string "I fought hard, but I’m too weak.$"

SproutTower_2F_Text_NicoPost:
	.string "The flexible pillar protects the tower,\n"
	.string "even from earthquakes.$"

SproutTower_2F_Text_EdmondIntro:
	.string "I sway like leaves in the wind...$"

SproutTower_2F_Text_EdmondDefeat:
	.string "Oh, I’m weak!$"

SproutTower_2F_Text_EdmondPost:
	.string "I tried to copy Bellsprout’s gentle\n"
	.string "movements for battle...\p"
	.string "But I didn’t train well enough.$"
