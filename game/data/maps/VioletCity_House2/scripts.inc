VioletCity_House2_MapScripts::
	.byte 0

VioletCity_House2_EventScript_Collector::
	lock
	faceplayer
	goto_if_set FLAG_VIOLET_CITY_NPC_TRADE_COMPLETED, VioletCity_House2_EventScript_TradeCompleted
	ingame_trade INGAME_TRADE_ONIX, VioletCity_House2_Text_WantToTrade, VioletCity_House2_EventScript_DeclineTrade, VioletCity_House2_EventScript_NotBellsprout, VioletCity_House2_Text_Yay
	setflag FLAG_VIOLET_CITY_NPC_TRADE_COMPLETED
	release
	end

VioletCity_House2_EventScript_DeclineTrade::
	msgbox VioletCity_House2_Text_Aww, MSGBOX_DEFAULT
	release
	end

VioletCity_House2_EventScript_NotBellsprout::
	msgbox VioletCity_House2_Text_NotBellsprout, MSGBOX_DEFAULT
	release
	end

VioletCity_House2_EventScript_TradeCompleted::
	msgbox VioletCity_House2_Text_OldOnix, MSGBOX_DEFAULT
	release
	end

VioletCity_House2_EventScript_TradedPokemon::
	msgbox VioletCity_House2_Text_TradedPokemon, MSGBOX_NPC
	end

VioletCity_House2_Text_WantToTrade:
	.string "I collect Pokémon. Do you have\n"
	.string "Bellsprout?\p"
	.string "Want to trade it for my Onix?$"

VioletCity_House2_Text_Yay:
	.string "Yay! I got myself Bellsprout! Thanks!$"

VioletCity_House2_Text_NotBellsprout:
	.string "Huh? That’s not Bellsprout. What a\n"
	.string "letdown...$"

VioletCity_House2_Text_Aww:
	.string "You don’t want to trade? Aww...$"

VioletCity_House2_Text_OldOnix:
	.string "Hi, how’s my old Onix doing?$"

VioletCity_House2_Text_TradedPokemon:
	.string "A Pokémon you get in a trade grows\n"
	.string "quickly.\p"
	.string "But if you don’t have the right Gym\n"
	.string "Badge, they may disobey you.$"
