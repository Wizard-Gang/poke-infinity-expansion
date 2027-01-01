@ What trainers.js runs in a new game: the game's own script commands make the trainer.
@ Built with the headers and macros of the game that runs it, and linked against its symbols.
#include "config/general.h"
#include "constants/global.h"
#include "constants/abilities.h"
#include "constants/flags.h"
#include "constants/items.h"
#include "constants/map_scripts.h"
#include "constants/maps.h"
#include "constants/moves.h"
#include "constants/plaza.h"
#include "constants/pokemon.h"
#include "constants/species.h"
#include "constants/vars.h"
	.include "asm/macros.inc"
	.include "asm/macros/event.inc"
	.include "constants/constants.inc"
	.text

@ The move to Littleroot is over, so nobody stops the trainer on the way out of the Plaza.
	.global MakeTrainer
MakeTrainer:
	lockall
	setvar VAR_LITTLEROOT_INTRO_STATE, 7
	setflag FLAG_SYS_POKEMON_GET
	givemon SPECIES_TREECKO, 50
	warp MAP_LITTLEROOT_TOWN_TEST_AREA, PLAZA_LOBBY_ENTRY_X, PLAZA_LOBBY_ENTRY_Y
	waitstate
	releaseall
	end

	.global SaveTrainer
SaveTrainer:
	lockall
	callnative Script_ForceSaveGame
	waitstate
	releaseall
	end
