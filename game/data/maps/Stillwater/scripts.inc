Stillwater_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, Stillwater_OnTransition
	.byte 0

Stillwater_OnTransition::
	call_if_ge VAR_STILLWATER_STATE, 1, Stillwater_EventScript_OpenGym
	call_if_set FLAG_SINNOH_BADGE05_GET, Stillwater_EventScript_OpenNorthRoad
	end

@ The two travelers leave once the player has the Wisp Badge.
Stillwater_EventScript_OpenNorthRoad:
	setflag FLAG_TEMP_11
	return

@ The man waits in the doorway until Isolde is home.
Stillwater_EventScript_OpenGym:
	setobjectxyperm LOCALID_STILLWATER_GYM_MAN, 33, 14
	return

Stillwater_EventScript_GymMan::
	lock
	faceplayer
	goto_if_ge VAR_STILLWATER_STATE, 1, Stillwater_EventScript_GymManGymOpen
	msgbox Stillwater_Text_GymManBellSilent, MSGBOX_DEFAULT
	release
	end

Stillwater_EventScript_GymManGymOpen:
	msgbox Stillwater_Text_GymManGymOpen, MSGBOX_DEFAULT
	release
	end

Stillwater_EventScript_OldMan::
	lock
	faceplayer
	goto_if_ge VAR_STILLWATER_STATE, 1, Stillwater_EventScript_OldManGymOpen
	msgbox Stillwater_Text_OldManBellSilent, MSGBOX_DEFAULT
	release
	end

Stillwater_EventScript_OldManGymOpen:
	msgbox Stillwater_Text_OldManGymOpen, MSGBOX_DEFAULT
	release
	end

Stillwater_EventScript_Girl::
	lock
	faceplayer
	goto_if_ge VAR_STILLWATER_STATE, 1, Stillwater_EventScript_GirlGymOpen
	msgbox Stillwater_Text_GirlBellSilent, MSGBOX_DEFAULT
	release
	end

Stillwater_EventScript_GirlGymOpen:
	msgbox Stillwater_Text_GirlGymOpen, MSGBOX_DEFAULT
	release
	end

Stillwater_EventScript_ReedCutter::
	msgbox Stillwater_Text_ReedCutter, MSGBOX_NPC
	end

Stillwater_EventScript_RoadBram::
	msgbox Stillwater_Text_RoadBram, MSGBOX_NPC
	end

Stillwater_EventScript_RoadHedda::
	msgbox Stillwater_Text_RoadHedda, MSGBOX_NPC
	end

Stillwater_EventScript_TownSign::
	msgbox Stillwater_Text_TownSign, MSGBOX_SIGN
	end

Stillwater_EventScript_GymSign::
	msgbox Stillwater_Text_GymSign, MSGBOX_SIGN
	end

Stillwater_EventScript_PoolSign::
	msgbox Stillwater_Text_PoolSign, MSGBOX_SIGN
	end

Stillwater_Text_GymManBellSilent:
	.string "The Gym is closed. Isolde is out in\n"
	.string "the marsh with her lantern, looking\l"
	.string "for people in the fog.\p"
	.string "She won’t come home before they do.\n"
	.string "That’s Isolde.$"

Stillwater_Text_GymManGymOpen:
	.string "Isolde is back, and the Gym is open!\p"
	.string "It’s dark in there. She says that\n"
	.string "you have to listen your way through.$"

Stillwater_Text_OldManBellSilent:
	.string "I count the strokes of the Fog Bell\n"
	.string "to fall asleep. I haven’t slept for\l"
	.string "nine nights.\p"
	.string "Silence is no rest at all, whatever\n"
	.string "those gray people say.$"

Stillwater_Text_OldManGymOpen:
	.string "Two hundred and six strokes last\n"
	.string "night, and then I slept like a\l"
	.string "stone!$"

Stillwater_Text_GirlBellSilent:
	.string "Papa went to Gullwater to sell\n"
	.string "reeds. He isn’t back yet…\p"
	.string "Miss Isolde said that she’d find\n"
	.string "him.$"

Stillwater_Text_GirlGymOpen:
	.string "Papa’s home! He followed the bell,\n"
	.string "just like he always does!$"

Stillwater_Text_ReedCutter:
	.string "We cut the reeds in winter and weave\n"
	.string "them into roofs, mats and boats.\p"
	.string "A Kecleon keeps hiding in my\n"
	.string "bundles. I only notice when one of\l"
	.string "them sneezes.$"

Stillwater_Text_RoadBram:
	.string "Cinder Road climbs into the hills.\n"
	.string "The smoke up there is thicker than\l"
	.string "any fog.\p"
	.string "Isolde lets nobody past who can’t\n"
	.string "find the way without their eyes.\l"
	.string "Show us the Wisp Badge, and we’ll\l"
	.string "step aside.$"

Stillwater_Text_RoadHedda:
	.string "Listen first, then walk. That’s what\n"
	.string "Isolde teaches in her Gym.\p"
	.string "Come back with the Wisp Badge!$"

Stillwater_Text_TownSign:
	.string "Stillwater\p"
	.string "Nobody is lost who can still hear\n"
	.string "the bell.$"

Stillwater_Text_GymSign:
	.string "Stillwater Pokémon Gym\n"
	.string "Leader: Isolde\p"
	.string "The lantern that even ghosts follow!$"

Stillwater_Text_PoolSign:
	.string "The Still Pool\p"
	.string "Please don’t throw stones. It\n"
	.string "remembers every ring.$"
