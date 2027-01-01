@ A on one of the host's NPCs (src/host_npcs.c). The host supplies the text.
HostNpcs_EventScript_Talk::
	lock
	special HostNpcs_Talk
	release
	end

@ A trainer challenges the player (FIELD_CALL).
HostNpcs_EventScript_Call::
	lockall
	special HostNpcs_Approach
	special HostNpcs_Talk
	releaseall
	end
