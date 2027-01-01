CherrygroveCity_House1_MapScripts::
	.byte 0

CherrygroveCity_House1_EventScript_CollectBadges::
	msgbox CherrygroveCity_House1_Text_CollectBadges, MSGBOX_NPC
	end

CherrygroveCity_House1_EventScript_GymLeader::
	msgbox CherrygroveCity_House1_Text_GymLeader, MSGBOX_NPC
	end

CherrygroveCity_House1_Text_CollectBadges:
	.string "You’re trying to see how good you are\n"
	.string "as a Pokémon Trainer?\p"
	.string "You better visit the Pokémon Gyms all\n"
	.string "over Johto and collect Badges.$"

CherrygroveCity_House1_Text_GymLeader:
	.string "When I get older, I’m going to be a Gym\n"
	.string "Leader!\p"
	.string "I make my Pokémon battle with my\n"
	.string "friends’ to make them tougher!$"
