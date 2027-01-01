#include "global.h"
#include "load_save.h"
#include "item.h"
#include "new_game.h"
#include "constants/maps.h"
#include "event_data.h"
#include "pokemon_storage_system.h"
#include "test/test.h"

#include "test_area.h"
#include "party_menu.h"
#include "constants/move_relearner.h"
#include "constants/event_objects.h"
#include "field_player_avatar.h"
#include "event_object_movement.h"
#include "constants/event_object_movement.h"
#include "bg.h"
#include "dma3.h"
#include "main.h"
#include "menu.h"
#include "script_menu.h"
#include "sprite.h"
#include "task.h"
#include "text.h"
#include "trainer.h"
#include "trainer_pokemon_sprites.h"

TEST("Test area appearance leaves story gender unchanged")
{
    u8 gender;
    PARAMETRIZE { gender = MALE; }
    PARAMETRIZE { gender = FEMALE; }

    gSaveBlock2Ptr->playerGender = gender;
    gSaveBlock3Ptr->alternateTrainerLook = FALSE;
    EXPECT_EQ(GetPlayerAppearance(), gender);
    gSaveBlock3Ptr->alternateTrainerLook = TRUE;
    EXPECT_NE(GetPlayerAppearance(), gender);
    EXPECT_EQ(gSaveBlock2Ptr->playerGender, gender);
    gSaveBlock3Ptr->alternateTrainerLook = FALSE;
}

TEST("Test area new game starts with empty storage")
{
    struct Pokemon mon;

    ResetPokemonStorageSystem();
    CreateRandomMonWithIVs(&mon, SPECIES_WOBBUFFET, 50, MAX_PER_STAT_IVS);
    SetBoxMonAt(0, 0, &mon.box);
#if IS_FRLG
    gSaveBlock1Ptr->rivalName[0] = EOS; // NewGameInitData keeps the rival's name
#endif
    NewGameInitData();
    EXPECT_EQ(CountStorageNonEggMons(), 0);
    EXPECT_EQ(gPartiesCount[B_TRAINER_PLAYER], 0);
}

TEST("Test area stylist uses available front and back pictures and restores walking models")
{
    gSaveBlock2Ptr->playerGender = MALE;
    gPlayerAvatar.gender = MALE; // the test before can leave Leaf's
    gSaveBlock3Ptr->alternateTrainerLook = FALSE;
    gSaveBlock3Ptr->trainerLook = OBJ_EVENT_GFX_STEVEN + 1;
    EXPECT_EQ(GetTrainerLookPic(TRUE), TRAINER_PIC_STEVEN);
    EXPECT_EQ(GetTrainerLookPic(FALSE), TRAINER_PIC_STEVEN);
    EXPECT_EQ(GetPlayerAvatarGraphicsIdByStateId(PLAYER_AVATAR_STATE_NORMAL), OBJ_EVENT_GFX_STEVEN);
    gSaveBlock3Ptr->trainerLook = OBJ_EVENT_GFX_HIKER + 1;
    EXPECT_EQ(GetTrainerLookPic(TRUE), GetPlayerTrainerPic(MALE, GAME_VERSION));
    EXPECT_EQ(GetTrainerLookPic(FALSE), GetPlayerTrainerPic(MALE, GAME_VERSION));
    EXPECT_EQ(GetPlayerAvatarGraphicsIdByStateId(PLAYER_AVATAR_STATE_SURFING), PLAYER_AVATAR_GFX_MALE_SURFING);
    EXPECT_EQ(GetPlayerAvatarGraphicsIdByStateId(PLAYER_AVATAR_STATE_NORMAL), PLAYER_AVATAR_GFX_MALE_NORMAL);
    gSaveBlock3Ptr->trainerLook = 0;
}

static void InitRoomMenuTest(void)
{
    static const struct BgTemplate bg = {.bg = 0, .mapBaseIndex = 31};
    ResetBgsAndClearDma3BusyFlags(FALSE);
    InitBgsFromTemplates(0, &bg, 1);
    SetDefaultFontsPointer();
    InitStandardTextBoxWindows();
    ResetSpriteData();
    FreeAllSpritePalettes();
    ResetAllPicSprites();
}

static u32 ActiveTasks(void)
{
    u32 n = 0;
    for (u32 i = 0; i < NUM_TASKS; i++)
        n += gTasks[i].isActive;
    return n;
}

static void PressRoomKey(u16 key)
{
    gMain.newKeys = gMain.newAndRepeatedKeys = key;
    RunTasks();
    gMain.newKeys = gMain.newAndRepeatedKeys = 0;
    ClearDma3Requests();
    ClearSpriteCopyRequests();
}

TEST("Test area stylist lists every look with its picture and leaves nothing behind")
{
    struct DynamicListMenuEventArgs args = {0};
    InitRoomMenuTest();
    args.windowId = CreateWindowFromRect(0, 0, 9, 12);
    TrainerLookList_OnInit(&args);
    for (args.selectedItem = 0; args.selectedItem < 8; args.selectedItem++)
        TrainerLookList_OnSelectionChanged(&args);
    TrainerLookList_OnDestroy(&args);
    for (u32 i = 0; i < MAX_SPRITES; i++)
        EXPECT(!gSprites[i].inUse);
    FreeAllOverworldWindowBuffers();
}

TEST("Test area stylist changes the model and restores it after surfing")
{
    InitRoomMenuTest();
    gSaveBlock2Ptr->playerGender = MALE;
    gPlayerAvatar.objectEventId = 0;
    struct ObjectEvent *player = &gObjectEvents[0];
    player->isPlayer = TRUE;
    player->graphicsId = OBJ_EVENT_GFX_BRENDAN_NORMAL;
    player->facingDirection = DIR_NORTH;
    player->spriteId = CreateObjectGraphicsSprite(player->graphicsId, SpriteCallbackDummy, 80, 80, 0);
    gSpecialVar_Result = 3;
    SetTrainerLook();
    EXPECT_EQ(player->graphicsId, OBJ_EVENT_GFX_LEAF);
    EXPECT_EQ(GetTrainerLookPic(FALSE), TRAINER_PIC_LEAF);
    EXPECT_EQ(gSaveBlock2Ptr->playerGender, MALE);
    EXPECT_EQ(GetPlayerAppearance(), FEMALE);
    EXPECT_EQ(GetPlayerAvatarGraphicsIdByStateId(PLAYER_AVATAR_STATE_SURFING), PLAYER_AVATAR_GFX_FEMALE_SURFING);
    EXPECT_EQ(GetPlayerAvatarGraphicsIdByStateId(PLAYER_AVATAR_STATE_NORMAL), OBJ_EVENT_GFX_LEAF);
    DestroySprite(&gSprites[player->spriteId]);
    FreeAllOverworldWindowBuffers();
}

TEST("Test area plaza protects the exact party across all six teams and every party size")
{
    struct RentalTeam team = {};
    struct Pokemon original[PARTY_SIZE];
    ResetPokemonStorageSystem();
    memset(&gSaveBlock3Ptr->plaza, 0, sizeof(gSaveBlock3Ptr->plaza));
    for (u32 count = 1; count <= PARTY_SIZE; count++)
    {
        ZeroPlayerPartyMons();
        for (u32 i = 0; i < count; i++)
            CreateMonWithIVs(&gParties[B_TRAINER_PLAYER][i], SPECIES_MUDKIP, 6 + i, i, OTID_STRUCT_PRESET(0), 31);
        CalculatePlayerPartyCount();
        gParties[B_TRAINER_PLAYER][0].hp = 1;
        memcpy(original, gParties[B_TRAINER_PLAYER], sizeof(original));
        for (u32 t = 0; t < PLAZA_TEAMS; t++)
        {
            PlazaPreset(&team, t);
            for (u32 i = 0; i < PARTY_SIZE; i++)
                EXPECT(PlazaValid(&team.mons[i]));
            EXPECT(PlazaCheckIn(&team));
            EXPECT_EQ(gPartiesCount[B_TRAINER_PLAYER], PARTY_SIZE);
            EXPECT_EQ(gPokemonStoragePtr->checkIn.count, count);
            for (u32 j = 0; j < PARTY_SIZE; j++)
            {
                struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][j];
                EXPECT_EQ(GetNature(mon), team.mons[j].nature);
                EXPECT_EQ(GetMonData(mon, MON_DATA_HIDDEN_NATURE), team.mons[j].nature);
                EXPECT_EQ(GetMonData(mon, MON_DATA_HELD_ITEM), team.mons[j].item);
                EXPECT_EQ(GetMonData(mon, MON_DATA_ABILITY_NUM), team.mons[j].ability);
            }
            EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_LEVEL), PLAZA_LEVEL);
            EXPECT_EQ(CopyMonToPC(&gParties[B_TRAINER_PLAYER][0]), MON_CANT_GIVE);
        }
        team.mons[0].set = 255;
        EXPECT(!PlazaCheckIn(&team));
        gPokemonStoragePtr->checkIn.checksum ^= 1;
        EXPECT(!PlazaCheckOut());
        gPokemonStoragePtr->checkIn.checksum ^= 1;
        EXPECT(PlazaCheckOut());
        EXPECT(!PlazaActive());
        EXPECT_EQ(gPartiesCount[B_TRAINER_PLAYER], count);
        EXPECT_EQ(memcmp(original, gParties[B_TRAINER_PLAYER], sizeof(original)), 0);
        EXPECT(!PlazaCheckOut());
    }
}

// Checks in with the first preset over a one-Pokémon party.
static struct Pokemon *RentAtlas(void)
{
    struct Pokemon *lead = &gParties[B_TRAINER_PLAYER][0];

    InitRoomMenuTest();
    ResetPokemonStorageSystem();
    memset(&gSaveBlock3Ptr->plaza, 0, sizeof(gSaveBlock3Ptr->plaza));
    SetBagItemsPointers();
    ClearBag();
    ZeroPlayerPartyMons();
    CreateMonWithIVs(lead, SPECIES_TORCHIC, 9, 7, OTID_STRUCT_PRESET(1), 30);
    CalculatePlayerPartyCount();
    gSpecialVar_Result = PLAZA_TEAMS;
    PlazaTakeTeam();
    EXPECT_EQ(gSpecialVar_Result, TRUE);
    EXPECT(PlazaActive());
    return lead;
}

TEST("Test area gate rents a team and the terminal saves and swaps without the bag")
{
    struct Pokemon *lead = RentAtlas();
    struct PlazaSave *plaza = &gSaveBlock3Ptr->plaza;

    gSpecialVar_0x8004 = 0;
    gSpecialVar_Result = SPECIES_DRAGONITE;
    PlazaSwapRental();
    EXPECT_EQ(GetMonData(lead, MON_DATA_SPECIES), SPECIES_DRAGONITE);
    EXPECT(plaza->dirty);
    gSpecialVar_0x8005 = 0;
    PlazaSlotTaken();
    EXPECT_EQ(gSpecialVar_Result, FALSE);
    PlazaSaveTeam();
    EXPECT(!plaza->dirty);
    EXPECT_EQ(memcmp(&plaza->slots[0], &plaza->current, sizeof(plaza->current)), 0);
    PlazaSlotTaken();
    EXPECT_EQ(gSpecialVar_Result, TRUE);
    gSpecialVar_Result = 1; // an empty slot is no team
    PlazaTakeTeam();
    EXPECT_EQ(gSpecialVar_Result, FALSE);
    PlazaLeave();
    EXPECT_EQ(gSpecialVar_Result, TRUE);
    EXPECT_EQ(GetMonData(lead, MON_DATA_SPECIES), SPECIES_TORCHIC);
    FreeAllOverworldWindowBuffers();
}

TEST("Test area keeps the items, natures, moves and order the party screens change")
{
    struct Pokemon *lead = RentAtlas();
    struct Rental *mons = gSaveBlock3Ptr->plaza.current.mons;
    struct Rental second = mons[1];
    u32 item = ITEM_FOCUS_SASH, nature = NATURE_HARDY, move = MOVE_POUND;

    PlazaKeep();
    EXPECT(!gSaveBlock3Ptr->plaza.dirty);
    SetMonData(lead, MON_DATA_HELD_ITEM, &item);
    SetMonData(lead, MON_DATA_HIDDEN_NATURE, &nature);
    SetMonData(lead, MON_DATA_MOVE1, &move);
    struct Pokemon swap = lead[1];
    lead[1] = lead[0];
    lead[0] = swap;
    PlazaKeep();
    EXPECT(gSaveBlock3Ptr->plaza.dirty);
    EXPECT_EQ(memcmp(&mons[0], &second, sizeof(second)), 0);
    EXPECT_EQ(mons[1].item, ITEM_FOCUS_SASH);
    EXPECT_EQ(mons[1].nature, NATURE_HARDY);
    EXPECT_EQ(mons[1].moves[0], MOVE_POUND);
    EXPECT_EQ(GetNature(&lead[1]), NATURE_HARDY);
    move = MOVE_SPORE; // not legal: the kept team comes back
    SetMonData(lead, MON_DATA_MOVE1, &move);
    PlazaKeep();
    EXPECT_EQ(GetMonData(lead, MON_DATA_MOVE1), second.moves[0]);
    EXPECT(!AddBagItem(ITEM_FOCUS_SASH, 1));
    EXPECT(PlazaCheckOut());
    FreeAllOverworldWindowBuffers();
}

TEST("Test area Move Master lists legal new moves and the Ability Trainer changes the slot")
{
    static EWRAM_DATA u16 moves[MAX_RELEARNER_MOVES];
    struct Pokemon *lead = RentAtlas();
    struct Rental *r = &gSaveBlock3Ptr->plaza.current.mons[0];

    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        u32 set = gSaveBlock3Ptr->plaza.current.mons[i].set, count = PlazaMoves(&lead[i].box, moves);
        EXPECT_GT(count, 0);
        EXPECT_LT(count, MAX_RELEARNER_MOVES); // the list is never cut
        for (u32 j = 0; j < count; j++)
        {
            EXPECT(PlazaLegalMove(set, moves[j]));
            EXPECT(!MonKnowsMove(&lead[i], moves[j]));
        }
    }
    EXPECT_EQ(r->ability, 2);
    gSpecialVar_0x8004 = 0;
    gSpecialVar_Result = 0;
    PlazaSetAbility();
    EXPECT_EQ(r->ability, 0);
    EXPECT_EQ(GetMonData(lead, MON_DATA_ABILITY_NUM), 0);
    EXPECT(PlazaCheckOut());
    FreeAllOverworldWindowBuffers();
}

TEST("Test area check-in survives reloading the saved party and repairs an interrupted battle")
{
    ResetPokemonStorageSystem();
    memset(&gSaveBlock3Ptr->plaza, 0, sizeof(gSaveBlock3Ptr->plaza));
    ZeroPlayerPartyMons();
    struct Pokemon *lead = &gParties[B_TRAINER_PLAYER][0];
    CreateMonWithIVs(lead, SPECIES_TREECKO, 17, 42, OTID_STRUCT_PRESET(1), 19);
    CalculatePlayerPartyCount();
    struct Pokemon original = *lead;
    struct RentalTeam team = {};
    PlazaPreset(&team, 2);
    EXPECT(PlazaCheckIn(&team));
    gSaveBlock1Ptr->location.mapGroup = MAP_GROUP(MAP_LITTLEROOT_TOWN_TEST_AREA);
    gSaveBlock1Ptr->location.mapNum = MAP_NUM(MAP_LITTLEROOT_TOWN_TEST_AREA);
    gSaveBlock1Ptr->pos.y = 12;
    gSaveBlock3Ptr->plaza.slots[3] = team;
    SavePlayerParty();
    ZeroPlayerPartyMons();
    LoadPlayerParty();
    PlazaRecover();
    EXPECT(PlazaActive());
    EXPECT_EQ(memcmp(&team, &gSaveBlock3Ptr->plaza.slots[3], sizeof(team)), 0);
    // The vendor map keeps them at any row; its rows reach past the Plaza's lobby line.
    gSaveBlock1Ptr->location.mapGroup = MAP_GROUP(MAP_LITTLEROOT_TOWN_PLAZA_VENDORS);
    gSaveBlock1Ptr->location.mapNum = MAP_NUM(MAP_LITTLEROOT_TOWN_PLAZA_VENDORS);
    gSaveBlock1Ptr->pos.y = 21;
    PlazaRecover();
    EXPECT(PlazaActive());
    EXPECT(!PlazaInHall());
    gSaveBlock1Ptr->location.mapGroup = MAP_GROUP(MAP_LITTLEROOT_TOWN_TEST_AREA);
    gSaveBlock1Ptr->location.mapNum = MAP_NUM(MAP_LITTLEROOT_TOWN_TEST_AREA);
    gSaveBlock1Ptr->pos.y = 12;
    SetBoxMonAt(0, 0, &lead->box);
    EXPECT(!gPokemonStoragePtr->boxes[0][0].hasSpecies);
    gPartiesCount[B_TRAINER_PLAYER] = 3;
    PlazaRecover();
    EXPECT(!PlazaActive());
    EXPECT_EQ(memcmp(&original, lead, sizeof(original)), 0);
    EXPECT(PlazaCheckIn(&team));
    gSaveBlock1Ptr->pos.y = 19;
    PlazaRecover();
    EXPECT(!PlazaActive());
    EXPECT_EQ(memcmp(&original, lead, sizeof(original)), 0);
}

TEST("Test area rental spreads reject 511 EVs, 253 in a stat and an IV of 32")
{
    struct RentalTeam team = {};
    PlazaPreset(&team, 0);
    struct Rental *r = &team.mons[0];
    static const u8 full[NUM_STATS] = {252, 252, 0, 6, 0, 0};
    memcpy(r->ev, full, sizeof(full));
    EXPECT(PlazaValid(r));
    r->ev[STAT_DEF] = 1;
    EXPECT(!PlazaValid(r));
    memset(r->ev, 0, sizeof(r->ev));
    EXPECT(PlazaValid(r));
    r->ev[STAT_ATK] = MAX_PER_STAT_EVS + 1;
    EXPECT(!PlazaValid(r));
    r->ev[STAT_ATK] = 0;
    r->iv[STAT_SPEED] = MAX_PER_STAT_IVS + 1;
    EXPECT(!PlazaValid(r));
}

// Opens the Training list on the lead's HP row, with no EVs trained yet.
static struct Rental *OpenTraining(bool32 ivs)
{
    RentAtlas();
    struct Rental *r = &gSaveBlock3Ptr->plaza.current.mons[0];
    memset(r->ev, 0, sizeof(r->ev));
    PlazaCreate(&gParties[B_TRAINER_PLAYER][0], r);
    gSpecialVar_0x8004 = 0;
    gSpecialVar_Result = ivs;
    PlazaTrain();
    return r;
}

TEST("Test area training changes EVs at once, jumps at the ends and stops at 510")
{
    struct Rental *r = OpenTraining(FALSE);
    struct Pokemon *lead = &gParties[B_TRAINER_PLAYER][0];
    u32 hp = GetMonData(lead, MON_DATA_MAX_HP);

    PressRoomKey(DPAD_RIGHT);
    EXPECT_EQ(r->ev[STAT_HP], 4);
    EXPECT_EQ(GetMonData(lead, MON_DATA_MAX_HP), hp + 1);
    PressRoomKey(DPAD_LEFT);
    PressRoomKey(DPAD_LEFT);
    EXPECT_EQ(r->ev[STAT_HP], MAX_PER_STAT_EVS);
    PressRoomKey(DPAD_DOWN);
    PressRoomKey(DPAD_LEFT);
    EXPECT_EQ(r->ev[STAT_ATK], MAX_PER_STAT_EVS);
    PressRoomKey(DPAD_DOWN);
    PressRoomKey(DPAD_LEFT);
    EXPECT_EQ(r->ev[STAT_DEF], MAX_TOTAL_EVS - 2 * MAX_PER_STAT_EVS);
    EXPECT(PlazaValid(r));
    PressRoomKey(DPAD_RIGHT);
    EXPECT_EQ(r->ev[STAT_DEF], 0);
    EXPECT(gSaveBlock3Ptr->plaza.dirty);
    PressRoomKey(B_BUTTON);
    EXPECT_EQ(ActiveTasks(), 0);
    EXPECT(PlazaCheckOut());
    EXPECT_EQ(GetMonEVCount(lead), 0);
    FreeAllOverworldWindowBuffers();
}

TEST("Test area training changes IVs one at a time")
{
    struct Rental *r = OpenTraining(TRUE);

    PressRoomKey(DPAD_LEFT);
    EXPECT_EQ(r->iv[STAT_HP], MAX_PER_STAT_IVS - 1);
    PressRoomKey(DPAD_RIGHT);
    PressRoomKey(DPAD_RIGHT);
    EXPECT_EQ(r->iv[STAT_HP], 0);
    PressRoomKey(B_BUTTON);
    EXPECT(PlazaCheckOut());
    FreeAllOverworldWindowBuffers();
}
