#ifndef GUARD_TEST_AREA_H
#define GUARD_TEST_AREA_H

// One selectable trainer look. A look is identified by its field model
// (graphics); the save stores graphics + 1 in SaveBlock3.trainerLook.
struct TrainerLook
{
    u16 graphics;
    enum TrainerPicID pic;
    enum Gender gender;
    const u8 *name;
};

u16 GetTrainerLookId(void);
u16 GetTrainerLookGraphics(void);
enum TrainerPicID GetTrainerLookPic(bool32 front);
void PushTrainerLooks(void);
void SetTrainerLook(void);
struct DynamicListMenuEventArgs;
void TrainerLookList_OnInit(struct DynamicListMenuEventArgs *args);
void TrainerLookList_OnSelectionChanged(struct DynamicListMenuEventArgs *args);
void TrainerLookList_OnDestroy(struct DynamicListMenuEventArgs *args);

#endif
