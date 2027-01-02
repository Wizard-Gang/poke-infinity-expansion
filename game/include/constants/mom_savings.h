#ifndef GUARD_CONSTANTS_MOM_SAVINGS_H
#define GUARD_CONSTANTS_MOM_SAVINGS_H

// VAR_MOM_SAVINGS_STATE
#define MOM_HAS_NOT_ASKED 0
#define MOM_SAVES_NOTHING 1
#define MOM_SAVES_MONEY   2

// VAR_0x8004, which way the money goes
#define MOM_DEPOSIT  0
#define MOM_WITHDRAW 1

// VAR_RESULT of CheckMomTransfer
#define MOM_TRANSFER_OK      0
#define MOM_TRANSFER_NOTHING 1
#define MOM_TRANSFER_NO_ROOM 2

#define MOM_GIFTS_COUNT       9 // that she buys once each
#define MOM_GIFTS_WAITING_MAX 5

#endif // GUARD_CONSTANTS_MOM_SAVINGS_H
