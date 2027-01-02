OreburghGate_1F_MapScripts::
	.byte 0

OreburghGate_1F_EventScript_Miner::
	msgbox OreburghGate_1F_Text_Miner, MSGBOX_NPC
	end

OreburghGate_1F_Text_Miner:
	.string "Keep one hand on the wall and you\n"
	.string "will come out on the other side.$"

OreburghGate_1F_EventScript_Mason::
	lock
	faceplayer
	goto_if_set FLAG_RECEIVED_HM_ROCK_SMASH_SINNOH, OreburghGate_1F_EventScript_MasonDone
	msgbox OreburghGate_1F_Text_Mason, MSGBOX_DEFAULT
	giveitem ITEM_HM_ROCK_SMASH
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	setflag FLAG_RECEIVED_HM_ROCK_SMASH_SINNOH
OreburghGate_1F_EventScript_MasonDone:
	msgbox OreburghGate_1F_Text_MasonDone, MSGBOX_DEFAULT
	release
	end

OreburghGate_1F_Text_Mason:
	.string "My hands are too sore for breaking\n"
	.string "rocks today. You take over.$"

OreburghGate_1F_Text_MasonDone:
	.string "Earn the badge in town and your\n"
	.string "Pokémon may clear rocks anywhere.$"
