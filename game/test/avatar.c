#include "global.h"
#include "data.h"
#include "load_save.h"
#include "event_object_movement.h"
#include "field_player_avatar.h"
#include "save.h"
#include "test_area.h"
#include "trainer.h"
#include "trainer_pokemon_sprites.h"
#include "constants/event_objects.h"
#include "test/test.h"
#include "../src/data/trainer_looks.h"

TEST("Avatar keeps every stylist choice through movement, battle and reload")
{
    u32 gender = MALE, i = 0;
    for (u32 story = MALE; story <= FEMALE; story++)
        for (u32 row = 0; row < ARRAY_COUNT(sTrainerLooks); row++)
            PARAMETRIZE { gender = story; i = row; }

    u8 flags = gPlayerAvatar.flags;
    ASSUME(gFlashMemoryPresent);
    Save_ResetSaveCounters();
    const struct TrainerLook *look = &sTrainerLooks[i];
    gSaveBlock2Ptr->playerGender = gender;
    gSaveBlock3Ptr->trainerLook = look->graphics + 1;
    gSaveBlock3Ptr->alternateTrainerLook = gender != look->gender;
    HandleSavingData(SAVE_NORMAL);
    gSaveBlock3Ptr->trainerLook = 0;
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
    EXPECT_EQ(GetTrainerLookId(), look->graphics + 1);
    EXPECT_EQ(GetPlayerAppearance(), look->gender);
    EXPECT_EQ(GetPlayerAvatarGraphicsIdByStateId(PLAYER_AVATAR_STATE_NORMAL), look->graphics);
    for (u32 state = PLAYER_AVATAR_STATE_MACH_BIKE; state <= PLAYER_AVATAR_STATE_VSSEEKER; state++)
        EXPECT_EQ(GetPlayerAvatarGraphicsIdByStateId(state), GetPlayerAvatarGraphicsIdByStateIdAndGender(state, look->gender));
    gPlayerAvatar.flags = PLAYER_AVATAR_FLAG_MACH_BIKE;
    EXPECT_EQ(GetPlayerAvatarGraphicsIdByCurrentState(), look->gender == FEMALE ? PLAYER_AVATAR_GFX_FEMALE_MACH_BIKE : PLAYER_AVATAR_GFX_MALE_MACH_BIKE);
    gPlayerAvatar.flags = PLAYER_AVATAR_FLAG_SURFING;
    EXPECT_EQ(GetPlayerAvatarGraphicsIdByCurrentState(), look->gender == FEMALE ? PLAYER_AVATAR_GFX_FEMALE_SURFING : PLAYER_AVATAR_GFX_MALE_SURFING);
    gPlayerAvatar.flags = PLAYER_AVATAR_FLAG_ON_FOOT;
    EXPECT_EQ(GetPlayerAvatarGraphicsIdByCurrentState(), look->graphics);
    EXPECT_EQ(GetTrainerLookPic(TRUE), look->pic);
    EXPECT_EQ(GetTrainerLookPic(FALSE), gTrainerPicInfo[look->pic].backPic ? look->pic : GetPlayerTrainerPic(look->gender, GAME_VERSION));
    EXPECT_EQ(GetPlayerAvatarGraphicsIdByStateId(0xff), look->graphics);
    EXPECT_EQ(gSaveBlock2Ptr->playerGender, gender);
    gPlayerAvatar.flags = flags;
    gSaveBlock3Ptr->trainerLook = 0;
    gSaveBlock3Ptr->alternateTrainerLook = FALSE;
}

TEST("Avatar falls back without changing an invalid saved selector or story gender")
{
    for (u32 gender = MALE; gender <= FEMALE; gender++)
    {
        gSaveBlock2Ptr->playerGender = gender;
        gSaveBlock3Ptr->trainerLook = 0xffff;
        gSaveBlock3Ptr->alternateTrainerLook = TRUE;
        EXPECT_EQ(GetTrainerLookId(), 0);
        EXPECT_EQ(GetPlayerAppearance(), gender);
        EXPECT_EQ(GetPlayerAvatarGraphicsIdByStateId(0xff), gender == MALE ? PLAYER_AVATAR_GFX_MALE_NORMAL : PLAYER_AVATAR_GFX_FEMALE_NORMAL);
        EXPECT_EQ(gSaveBlock2Ptr->playerGender, gender);
        EXPECT_EQ(gSaveBlock3Ptr->trainerLook, 0xffff);
        gSaveBlock3Ptr->trainerLook = 0;
        EXPECT_NE(GetPlayerAppearance(), gender);
        gSaveBlock3Ptr->alternateTrainerLook = FALSE;
        EXPECT_EQ(GetPlayerAppearance(), gender);
    }
}
