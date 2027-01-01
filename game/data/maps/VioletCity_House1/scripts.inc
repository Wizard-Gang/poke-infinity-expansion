VioletCity_House1_MapScripts::
	.byte 0

VioletCity_House1_EventScript_Strawberry::
	lock
	faceplayer
	playmoncry SPECIES_PIDGEY, CRY_MODE_NORMAL
	msgbox VioletCity_House1_Text_Strawberry, MSGBOX_DEFAULT
	waitmoncry
	release
	end

VioletCity_House1_EventScript_FoodNames::
	msgbox VioletCity_House1_Text_FoodNames, MSGBOX_NPC
	end

VioletCity_House1_EventScript_MyPidgey::
	msgbox VioletCity_House1_Text_MyPidgey, MSGBOX_NPC
	end

VioletCity_House1_Text_Strawberry:
	.string "Strawberry: Pijji!$"

VioletCity_House1_Text_FoodNames:
	.string "She uses the names of all the foods she\n"
	.string "really enjoys eating.\p"
	.string "For the nicknames she gives to her\n"
	.string "Pokémon, I mean.$"

VioletCity_House1_Text_MyPidgey:
	.string "I call my Pidgey Strawberry!$"
