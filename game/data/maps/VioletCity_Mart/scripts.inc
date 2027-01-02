VioletCity_Mart_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, VioletCity_Mart_OnTransition
	.byte 0

VioletCity_Mart_OnTransition:
	call_if_ne VAR_ELMS_LAB_STATE, 6, VioletCity_Mart_EventScript_HideAssistant
	call Johto_EventScript_ShowDeliveryMan
	end

VioletCity_Mart_EventScript_HideAssistant:
	setflag FLAG_TEMP_11
	return

VioletCity_Mart_EventScript_Clerk::
	lock
	faceplayer
	message gText_HowMayIServeYou
	waitmessage
	call Johto_EventScript_PokeMart
	msgbox gText_PleaseComeAgain, MSGBOX_DEFAULT
	release
	end

@ He stands in every Poké Mart in Johto while a gift from Mom waits.
Johto_EventScript_ShowDeliveryMan::
	clearflag FLAG_TEMP_13
	callnative CheckMomGifts, requests_effects=1
	call_if_eq VAR_RESULT, 0, Johto_EventScript_HideDeliveryMan
	return

Johto_EventScript_HideDeliveryMan:
	setflag FLAG_TEMP_13
	return

Johto_EventScript_DeliveryMan::
	lock
	faceplayer
	callnative CheckMomGifts, requests_effects=1
	goto_if_eq VAR_RESULT, 0, Johto_EventScript_DeliveryManDone
	msgbox Johto_Text_DeliveryFromMom, MSGBOX_DEFAULT
Johto_EventScript_DeliveryManNextGift:
	giveitem VAR_0x8004, VAR_0x8005
	goto_if_eq VAR_RESULT, FALSE, Johto_EventScript_DeliveryManBagIsFull
	callnative RemoveMomGift, requests_effects=1
	callnative CheckMomGifts, requests_effects=1
	goto_if_ne VAR_RESULT, 0, Johto_EventScript_DeliveryManNextGift
Johto_EventScript_DeliveryManDone:
	msgbox Johto_Text_DeliveryDone, MSGBOX_DEFAULT
	release
	end

Johto_EventScript_DeliveryManBagIsFull:
	msgbox Johto_Text_DeliveryBagIsFull, MSGBOX_DEFAULT
	release
	end

@ Every Poké Mart in Johto sells the same goods. Later badges add their own.
Johto_EventScript_PokeMart::
	goto_if_set FLAG_BADGE01_GET, VioletCity_Mart_EventScript_StockOneBadge
	pokemart VioletCity_Mart_StockNoBadge
	return

VioletCity_Mart_EventScript_StockOneBadge:
	pokemart VioletCity_Mart_StockOneBadge
	return

	.align 2
VioletCity_Mart_StockNoBadge:
	.2byte ITEM_POKE_BALL
	.2byte ITEM_POTION
	.2byte ITEM_ANTIDOTE
	.2byte ITEM_PARALYZE_HEAL
	pokemartlistend

	.align 2
VioletCity_Mart_StockOneBadge:
	.2byte ITEM_POKE_BALL
	.2byte ITEM_POTION
	.2byte ITEM_SUPER_POTION
	.2byte ITEM_ANTIDOTE
	.2byte ITEM_PARALYZE_HEAL
	.2byte ITEM_AWAKENING
	.2byte ITEM_BURN_HEAL
	.2byte ITEM_ICE_HEAL
	.2byte ITEM_ESCAPE_ROPE
	.2byte ITEM_REPEL
	pokemartlistend

VioletCity_Mart_EventScript_BallClerk::
	lock
	faceplayer
	message gText_HowMayIServeYou
	waitmessage
	pokemart VioletCity_Mart_StockBalls
	msgbox gText_PleaseComeAgain, MSGBOX_DEFAULT
	release
	end

	.align 2
VioletCity_Mart_StockBalls:
	.2byte ITEM_HEAL_BALL
	.2byte ITEM_NET_BALL
	pokemartlistend

VioletCity_Mart_EventScript_Assistant::
	lock
	faceplayer
	goto_if_set FLAG_TEMP_12, VioletCity_Mart_EventScript_AssistantAsksAgain
	msgbox VioletCity_Mart_Text_TakeCareOfEgg, MSGBOX_YESNO
	goto VioletCity_Mart_EventScript_AssistantAnswer

VioletCity_Mart_EventScript_AssistantAsksAgain:
	msgbox VioletCity_Mart_Text_WillYouTakeIt, MSGBOX_YESNO
VioletCity_Mart_EventScript_AssistantAnswer:
	setflag FLAG_TEMP_12
	goto_if_eq VAR_RESULT, NO, VioletCity_Mart_EventScript_AssistantInsists
	getpartysize
	goto_if_eq VAR_RESULT, PARTY_SIZE, VioletCity_Mart_EventScript_AssistantWaits
	giveegg SPECIES_TOGEPI
	setvar VAR_VIOLET_CITY_STATE, 3
	setvar VAR_ELMS_LAB_STATE, 7
	playfanfare MUS_OBTAIN_ITEM
	message VioletCity_Mart_Text_ReceivedEgg
	waitmessage
	waitfanfare
	msgbox VioletCity_Mart_Text_ElmsWish, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	playse SE_EXIT
	removeobject LOCALID_VIOLET_CITY_MART_ASSISTANT
	waitse
	fadescreen FADE_FROM_BLACK
	release
	end

VioletCity_Mart_EventScript_AssistantInsists:
	msgbox VioletCity_Mart_Text_YouMustBeKidding, MSGBOX_DEFAULT
	release
	end

VioletCity_Mart_EventScript_AssistantWaits:
	msgbox VioletCity_Mart_Text_PartyIsFull, MSGBOX_DEFAULT
	release
	end

VioletCity_Mart_EventScript_GrowStrong::
	msgbox VioletCity_Mart_Text_GrowStrong, MSGBOX_NPC
	end

VioletCity_Mart_EventScript_HeldItems::
	msgbox VioletCity_Mart_Text_HeldItems, MSGBOX_NPC
	end

Johto_Text_DeliveryFromMom:
	.string "Hello! You’re {PLAYER}, right?\n"
	.string "I have a delivery from your mom!$"

Johto_Text_DeliveryDone:
	.string "That’s all I have for you. See you\n"
	.string "again!$"

Johto_Text_DeliveryBagIsFull:
	.string "Your Bag is full? Then I’ll keep this\n"
	.string "for you. Come back any time!$"

VioletCity_Mart_Text_TakeCareOfEgg:
	.string "Long time no see, {PLAYER}. I’ve been\n"
	.string "waiting for you. This is from Professor\l"
	.string "Elm.\p"
	.string "The thing is...we would like you to take\n"
	.string "care of an Egg!$"

VioletCity_Mart_Text_WillYouTakeIt:
	.string "{PLAYER}, will you take this Egg?$"

VioletCity_Mart_Text_ReceivedEgg:
	.string "{PLAYER} received the Egg from the\n"
	.string "assistant!$"

VioletCity_Mart_Text_ElmsWish:
	.string "After you left, Professor Elm received\n"
	.string "a phone call. I have no idea what they\l"
	.string "were talking about.\p"
	.string "But, after a while, Professor Elm\n"
	.string "suddenly cried out, “I can’t think of\l"
	.string "anyone more suited than {PLAYER}!”\p"
	.string "Then he insisted that I hand this Egg\n"
	.string "to you.\p"
	.string "That’s how I came here to deliver the\n"
	.string "Egg to you.\p"
	.string "It seems that a Pokémon will hatch from\n"
	.string "it only when you keep it in your party\l"
	.string "of Pokémon.\p"
	.string "That’s another reason we’ve chosen\n"
	.string "you, {PLAYER}.\p"
	.string "Please take care of it!$"

VioletCity_Mart_Text_YouMustBeKidding:
	.string "What? I never expected you’d say no!\n"
	.string "You must be kidding, right?\p"
	.string "Professor Elm really wants you to take\n"
	.string "care of it...$"

VioletCity_Mart_Text_PartyIsFull:
	.string "Your party is full. You cannot take the\n"
	.string "Egg yet. I’ll wait here for you.$"

VioletCity_Mart_Text_GrowStrong:
	.string "When you first catch a Pokémon, it may\n"
	.string "be weak.\p"
	.string "But it will eventually grow to be\n"
	.string "strong.\p"
	.string "It’s important to treat Pokémon with\n"
	.string "love.$"

VioletCity_Mart_Text_HeldItems:
	.string "Pokémon can hold items like a Potion or\n"
	.string "an Antidote.\p"
	.string "But they don’t appear to know how to\n"
	.string "use man-made items.$"
