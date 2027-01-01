#include "global.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "field_player_avatar.h"
#include "script.h"
#include "script_menu.h"
#include "string_util.h"
#include "task.h"
#include "trainer.h"
#include "trainer_pokemon_sprites.h"

#include "data.h"
#include "field_effect.h"
#include "main.h"
#include "malloc.h"
#include "menu.h"
#include "party_menu.h"
#include "test_area.h"
#include "window.h"
#include "constants/event_objects.h"

#include "data/trainer_looks.h"

#if PLAZA_EXPORTS
#include "host_catalog.h"
const struct HostCatalogTable gTrainerLookTable = {sTrainerLooks, ARRAY_COUNT(sTrainerLooks), sizeof(sTrainerLooks[0])};
#endif

// A valid stylist selection owns its appearance. Zero retains the original
// alternate-look option. Unknown IDs fall back without rewriting the save.
static u32 CurrentLook(void)
{
    u32 gender = gSaveBlock2Ptr->playerGender == FEMALE;
    if (gSaveBlock3Ptr->trainerLook)
    {
        for (u32 i = 0; i < ARRAY_COUNT(sTrainerLooks); i++)
            if (sTrainerLooks[i].graphics + 1 == gSaveBlock3Ptr->trainerLook)
                return i;
    }
    else if (gSaveBlock3Ptr->alternateTrainerLook == 1)
    {
        gender ^= 1;
    }
    return gender + (IS_FRLG ? 2 : 0);
}

enum Gender GetPlayerAppearance(void)
{
    return sTrainerLooks[CurrentLook()].gender;
}

u16 GetTrainerLookId(void)
{
    u16 id = gSaveBlock3Ptr->trainerLook;
    return id == GetTrainerLookGraphics() + 1 ? id : 0;
}

u32 PlazaLook(void)
{
    return CurrentLook();
}

enum TrainerPicID PlazaPic(u32 look)
{
    return sTrainerLooks[look < ARRAY_COUNT(sTrainerLooks) ? look : 0].pic;
}

u16 GetTrainerLookGraphics(void)
{
    return sTrainerLooks[CurrentLook()].graphics;
}

enum TrainerPicID GetTrainerLookPic(bool32 front)
{
    enum TrainerPicID pic = sTrainerLooks[CurrentLook()].pic;
    if (pic != TRAINER_PIC_NONE && (front || gTrainerPicInfo[pic].backPic != NULL))
        return pic;
    return GetPlayerTrainerPic(GetPlayerAppearance(), GAME_VERSION);
}

// The Stylist's list: VAR_0x8004 becomes the row of the current look.
void PushTrainerLooks(void)
{
    for (u32 i = 0; i < ARRAY_COUNT(sTrainerLooks); i++)
    {
        u8 *name = Alloc(32);
        StringCopy(name, sTrainerLooks[i].name);
        MultichoiceDynamic_PushElement((struct ListMenuItem){name, i});
    }
    gSpecialVar_0x8004 = CurrentLook();
}

void SetTrainerLook(void)
{
    if (gSpecialVar_Result >= ARRAY_COUNT(sTrainerLooks))
        return;
    const struct TrainerLook *look = &sTrainerLooks[gSpecialVar_Result];
    struct ObjectEvent *player = &gObjectEvents[gPlayerAvatar.objectEventId];
    gSaveBlock3Ptr->trainerLook = look->graphics + 1;
    gSaveBlock3Ptr->alternateTrainerLook = look->gender != gSaveBlock2Ptr->playerGender;
    gPlayerAvatar.gender = look->gender;
    ObjectEventSetGraphicsId(player, look->graphics);
    ObjectEventTurn(player, player->facingDirection);
}

static EWRAM_DATA u8 sLookWindow = 0;
static EWRAM_DATA u16 sLookPic = 0;

void TrainerLookList_OnInit(struct DynamicListMenuEventArgs *args)
{
    const struct WindowTemplate *list = &gWindows[args->windowId].window;
    struct WindowTemplate template = CreateWindowTemplate(0, list->tilemapLeft + list->width + 2, list->tilemapTop, 8, 8, 15, list->baseBlock + list->width * list->height);
    sLookWindow = AddWindow(&template);
    SetStandardWindowBorderStyle(sLookWindow, FALSE);
    CopyWindowToVram(sLookWindow, COPYWIN_FULL);
    sLookPic = MAX_SPRITES;
}

static void FreeLookPic(void)
{
    if (sLookPic < MAX_SPRITES)
        FreeAndDestroyTrainerPicSprite(sLookPic);
    sLookPic = MAX_SPRITES;
}

void TrainerLookList_OnSelectionChanged(struct DynamicListMenuEventArgs *args)
{
    const struct WindowTemplate *window = &gWindows[sLookWindow].window;
    enum TrainerPicID pic;

    FreeLookPic();
    if (args->selectedItem >= ARRAY_COUNT(sTrainerLooks))
        return;
    pic = sTrainerLooks[args->selectedItem].pic;
    sLookPic = CreateTrainerPicSprite(pic, TRUE, window->tilemapLeft * 8 + 32, window->tilemapTop * 8 + 32, 0, GetTrainerPicTag(pic, TRUE));
    if (sLookPic < MAX_SPRITES)
        gSprites[sLookPic].oam.priority = 0;
}

void TrainerLookList_OnDestroy(struct DynamicListMenuEventArgs *args)
{
    FreeLookPic();
    ClearStdWindowAndFrame(sLookWindow, TRUE);
    RemoveWindow(sLookWindow);
}
