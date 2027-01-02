#ifndef GUARD_MATCH_CALL_H
#define GUARD_MATCH_CALL_H

enum {
    MATCH_CALL_TYPE_NON_TRAINER,
    MATCH_CALL_TYPE_TRAINER,
    MATCH_CALL_TYPE_WALLY,
    MATCH_CALL_TYPE_BIRCH,
    MATCH_CALL_TYPE_MAY_BRENDAN,
    MATCH_CALL_TYPE_GYMLEADER_ELITEFOUR
};

struct RematchTrainer;

#define CONTACT_NONE 0xFFFF

// What a region decides about its contacts. Finding, registering and calling them is shared.
struct ContactProfile
{
    const struct RematchTrainer *contacts; // Each has its first trainer ID and place here.
    u16 count;    // How many of them can be registered. 0: the region has no phone.
    u16 callers;  // How many of them, from the first, call and ask for a rematch on their own.
    u16 flags;    // Flag of the first contact. It is set once the contact is registered.
    u16 cooldown; // Minutes from one call to the next.
    bool32 (*chance)(void);           // Whether somebody calls now that the cooldown is over.
    bool32 (*reachable)(u32 contact); // Whether this contact calls a player who is here.
};

extern const struct ContactProfile gContactProfile;
u32 ContactFind(const struct ContactProfile *profile, u32 trainerId);
bool32 ContactRegister(const struct ContactProfile *profile, u32 trainerId);
bool32 ContactRegistered(const struct ContactProfile *profile, u32 contact);
u32 ContactCall(const struct ContactProfile *profile, struct ContactCalls *calls, s32 minute, u16 errors, bool32 safe);

s32 GetRematchIdxByTrainerIdx(s32 trainerIdx);
void InitMatchCallCounters(void);
bool32 TryStartMatchCall(void);
bool32 IsMatchCallTaskActive(void);
void StartMatchCallFromScript(const u8 *message);
void BufferPokedexRatingForMatchCall(u8 *destStr);
bool32 SelectMatchCallMessage(int trainerId, u8 *str);
void LoadMatchCallWindowGfx(u32 windowId, u32 destOffset, u32 paletteId);
void DrawMatchCallTextBoxBorder(u32 windowId, u32 tileOffset, u32 paletteId);
void RedrawMatchCallTextBoxBorder(void);

bool32 GetActiveTrainerRematches(u32 matchCallId);
void SetActiveTrainerRematches(u32 matchCallId, u32 value);
void SetTrainerRematchStepCounter(u32 value);

#endif //GUARD_MATCH_CALL_H
