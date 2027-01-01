#ifndef GUARD_TEACHY_TV_H
#define GUARD_TEACHY_TV_H

#include "main.h"

void UseTeachyTv(MainCallback callback);
// The demonstrations. The battle and the bag are the usual ones, with the keys pressed for the player.
u16 TeachyTvFilterKeys(u16 keys);
bool32 TeachyTvShowVoiceover(enum BattlerId battler);
u32 TeachyTvGetFoeMoveSlot(void);

#endif // GUARD_TEACHY_TV_H
