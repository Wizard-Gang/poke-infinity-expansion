#include "global.h"
#include "battle.h"
#include "battle_setup.h"
#include "data.h"
#include "event_data.h"
#include "gba/m4a_internal.h"
#include "m4a.h"
#include "overworld.h"
#include "pokemon.h"
#include "regions.h"
#include "sound.h"
#include "constants/battle_ai.h"
#include "constants/map_groups.h"
#include "constants/songs.h"
#include "constants/trainers.h"
#include "test/test.h"

// Run with BUILD=heartgold. The other games have none of these songs.
#if IS_HGSS

#define FIRST_JOHTO_SONG MUS_HG_NEW_BARK
#define LAST_JOHTO_SONG  MUS_HG_OAK

// Ticks of 64 cycles. A frame has 4389.
#define SOUND_TICKS_LIMIT 1800

static void GoTo(u32 map)
{
    gMapHeader = *Overworld_GetMapHeaderByGroupAndId(MAP_GROUP(map), MAP_NUM(map));
}

static bool32 IsPlaying(u32 song)
{
    return gMPlayInfo_BGM.songHeader == gSongTable[song].header;
}

static u32 SongOf(u32 map)
{
    struct WarpData warp = { .mapGroup = MAP_GROUP(map), .mapNum = MAP_NUM(map) };

    GoTo(map);
    return GetLocationMusic(&warp);
}

TEST("Every built place in Johto plays its own song")
{
    static const u16 sSongs[][2] =
    {
        {MAP_NEW_BARK_TOWN,                     MUS_HG_NEW_BARK},
        {MAP_NEW_BARK_TOWN_ELMS_LAB_1F,         MUS_HG_ELM_LAB},
        {MAP_NEW_BARK_TOWN_ELMS_LAB_2F,         MUS_HG_ELM_LAB},
        {MAP_NEW_BARK_TOWN_HOUSE1_1F,           MUS_HG_NEW_BARK},
        {MAP_NEW_BARK_TOWN_HOUSE1_2F,           MUS_HG_NEW_BARK},
        {MAP_NEW_BARK_TOWN_HOUSE2,              MUS_HG_NEW_BARK},
        {MAP_NEW_BARK_TOWN_HOUSE3_1F,           MUS_HG_NEW_BARK},
        {MAP_NEW_BARK_TOWN_HOUSE3_2F,           MUS_HG_NEW_BARK},
        {MAP_ROUTE29,                           MUS_HG_ROUTE29},
        {MAP_CHERRYGROVE_CITY,                  MUS_HG_CHERRYGROVE},
        {MAP_CHERRYGROVE_CITY_HOUSE1,           MUS_HG_CHERRYGROVE},
        {MAP_CHERRYGROVE_CITY_HOUSE2,           MUS_HG_CHERRYGROVE},
        {MAP_CHERRYGROVE_CITY_HOUSE3,           MUS_HG_CHERRYGROVE},
        {MAP_CHERRYGROVE_CITY_MART,             MUS_HG_POKE_MART},
        {MAP_CHERRYGROVE_CITY_POKEMON_CENTER_1F, MUS_HG_POKE_CENTER},
        {MAP_ROUTE30,                           MUS_HG_ROUTE30},
        {MAP_ROUTE30_HOUSE,                     MUS_HG_ROUTE30},
        {MAP_ROUTE30_MR_POKEMONS_HOUSE,         MUS_HG_ROUTE30},
        {MAP_ROUTE31,                           MUS_HG_ROUTE30},
        {MAP_ROUTE31_GATE,                      MUS_HG_ROUTE30},
        {MAP_VIOLET_CITY_NORTH,                 MUS_HG_VIOLET},
        {MAP_VIOLET_CITY_SOUTH,                 MUS_HG_VIOLET},
        {MAP_VIOLET_CITY_GYM,                   MUS_HG_GYM},
        {MAP_VIOLET_CITY_HOUSE1,                MUS_HG_VIOLET},
        {MAP_VIOLET_CITY_HOUSE2,                MUS_HG_VIOLET},
        {MAP_VIOLET_CITY_MART,                  MUS_HG_POKE_MART},
        {MAP_VIOLET_CITY_POKEMON_CENTER_1F,     MUS_HG_POKE_CENTER},
        {MAP_VIOLET_CITY_TRAINER_SCHOOL,        MUS_HG_VIOLET},
        {MAP_SPROUT_TOWER_1F,                   MUS_HG_SPROUT_TOWER},
        {MAP_SPROUT_TOWER_2F,                   MUS_HG_SPROUT_TOWER},
        {MAP_SPROUT_TOWER_3F,                   MUS_HG_SPROUT_TOWER},
    };
    struct MapHeader backup = gMapHeader;
    u32 i;

    for (i = 0; i < ARRAY_COUNT(sSongs); i++)
    {
        PlayBGM(SongOf(sSongs[i][0]));
        EXPECT_EQ(GetCurrentRegion(), REGION_JOHTO);
        EXPECT(IsPlaying(sSongs[i][1]));
    }
    m4aMPlayAllStop();
    gMapHeader = backup;
}

TEST("Battles in Johto have Johto's themes, and battles in Kanto keep theirs")
{
    struct MapHeader backup = gMapHeader;
    TrainerBattleParameter params = gTrainerBattleParameter;
    u32 flags = gBattleTypeFlags;
    u32 map = 0, type = 0, song = 0, victory = 0, victorySong = 0;

    PARAMETRIZE { map = MAP_ROUTE29; song = MUS_HG_VS_WILD; victory = MUS_VICTORY_WILD; victorySong = MUS_HG_VICTORY_WILD; }
    PARAMETRIZE { map = MAP_ROUTE29; song = MUS_HG_VS_WILD; victory = MUS_CAUGHT; victorySong = MUS_HG_CAUGHT; }
    PARAMETRIZE { map = MAP_ROUTE30; type = BATTLE_TYPE_TRAINER; song = MUS_HG_VS_TRAINER; victory = MUS_VICTORY_TRAINER; victorySong = MUS_HG_VICTORY_TRAINER; }
    PARAMETRIZE { map = MAP_ROUTE1; song = MUS_RG_VS_WILD; victory = MUS_VICTORY_WILD; victorySong = MUS_VICTORY_WILD; }
    PARAMETRIZE { map = MAP_ROUTE1; type = BATTLE_TYPE_TRAINER; song = MUS_RG_VS_TRAINER; victory = MUS_VICTORY_TRAINER; victorySong = MUS_VICTORY_TRAINER; }

    GoTo(map);
    memset(&gTrainerBattleParameter, 0, sizeof(gTrainerBattleParameter));
    gBattleTypeFlags = type;
    PlayBattleBGM();
    EXPECT(IsPlaying(song));
    PlayBGM(victory);
    EXPECT(IsPlaying(victorySong));

    m4aMPlayAllStop();
    gBattleTypeFlags = flags;
    gTrainerBattleParameter = params;
    gMapHeader = backup;
}

// Test builds replace gTrainers, so GetBattleBGM and PlayTrainerEncounterMusic cannot see who the
// Trainers of Johto are. Read the generated teams here.
static const struct Trainer sJohtoTrainers[DIFFICULTY_COUNT][TRAINERS_COUNT] =
{
#include "../src/data/trainers_johto.h"
#include "../src/data/trainers_johto_story.h"
};
#define JOHTO_TRAINER(id) (&sJohtoTrainers[DIFFICULTY_NORMAL][id])

TEST("The rival and the Gym Leader of Johto have their own battle themes")
{
    struct MapHeader backup = gMapHeader;

    GoTo(MAP_CHERRYGROVE_CITY);
    EXPECT_EQ(JOHTO_TRAINER(TRAINER_JOHTO_RIVAL_CHIKORITA)->trainerClass, TRAINER_CLASS_RIVAL);
    EXPECT_EQ(JOHTO_TRAINER(TRAINER_JOHTO_RIVAL_CYNDAQUIL)->trainerClass, TRAINER_CLASS_RIVAL);
    EXPECT_EQ(JOHTO_TRAINER(TRAINER_JOHTO_RIVAL_TOTODILE)->trainerClass, TRAINER_CLASS_RIVAL);
    PlayBGM(MUS_VS_RIVAL); // What GetBattleBGM picks for the class
    EXPECT(IsPlaying(MUS_HG_VS_RIVAL));

    GoTo(MAP_VIOLET_CITY_GYM);
    EXPECT_EQ(JOHTO_TRAINER(TRAINER_JOHTO_LEADER_FALKNER)->trainerClass, TRAINER_CLASS_LEADER);
    PlayBGM(MUS_VS_GYM_LEADER);
    EXPECT(IsPlaying(MUS_HG_VS_GYM_LEADER));
    PlayBGM(MUS_VICTORY_GYM_LEADER);
    EXPECT(IsPlaying(MUS_HG_VICTORY_GYM_LEADER));

    m4aMPlayAllStop();
    gMapHeader = backup;
}

TEST("The Trainers on the built maps of Johto are heard before a battle")
{
    struct MapHeader backup = gMapHeader;
    u32 map = 0, trainer = 0, song = 0;

    PARAMETRIZE { map = MAP_ROUTE30; trainer = TRAINER_JOHTO_YOUNGSTER_JOEY; song = MUS_HG_ENCOUNTER_BOY_1; }
    PARAMETRIZE { map = MAP_ROUTE30; trainer = TRAINER_JOHTO_YOUNGSTER_MIKEY; song = MUS_HG_ENCOUNTER_BOY_1; }
    PARAMETRIZE { map = MAP_ROUTE30; trainer = TRAINER_JOHTO_BUG_CATCHER_DON; song = MUS_HG_ENCOUNTER_BOY_1; }
    PARAMETRIZE { map = MAP_ROUTE31; trainer = TRAINER_JOHTO_BUG_CATCHER_WADE; song = MUS_HG_ENCOUNTER_BOY_1; }
    PARAMETRIZE { map = MAP_VIOLET_CITY_GYM; trainer = TRAINER_JOHTO_BIRD_KEEPER_ABE; song = MUS_HG_ENCOUNTER_BOY_2; }
    PARAMETRIZE { map = MAP_VIOLET_CITY_GYM; trainer = TRAINER_JOHTO_BIRD_KEEPER_ROD; song = MUS_HG_ENCOUNTER_BOY_2; }
    PARAMETRIZE { map = MAP_SPROUT_TOWER_1F; trainer = TRAINER_JOHTO_SAGE_JIN; song = MUS_HG_ENCOUNTER_SAGE; }
    PARAMETRIZE { map = MAP_SPROUT_TOWER_3F; trainer = TRAINER_JOHTO_SAGE_TROY; song = MUS_HG_ENCOUNTER_SAGE; }
    PARAMETRIZE { map = MAP_SPROUT_TOWER_3F; trainer = TRAINER_JOHTO_ELDER_LI; song = MUS_HG_ENCOUNTER_SAGE; }

    GoTo(map);
    PlayBGM(gTrainerApproachMusicStyles[JOHTO_TRAINER(trainer)->encounterMusic]);
    EXPECT(IsPlaying(song));

    m4aMPlayAllStop();
    gMapHeader = backup;
}

TEST("A song without a Johto version plays as it is, and silence stays silent")
{
    struct MapHeader backup = gMapHeader;

    GoTo(MAP_NEW_BARK_TOWN);
    PlayBGM(MUS_SURF);
    EXPECT(IsPlaying(MUS_SURF));
    FadeInNewBGM(MUS_VS_WILD, 1); // Fading in takes the same way.
    EXPECT(gMPlayInfo_BGM.songHeader == gSongTable[MUS_HG_VS_WILD].header);
    PlayBGM(MUS_NONE);
    EXPECT(gMPlayInfo_BGM.songHeader == gSongTable[MUS_DUMMY].header);

    m4aMPlayAllStop();
    gMapHeader = backup;
}

TEST("Every song of Johto starts with all of its tracks and leaves the frame enough time")
{
    u32 i, song = 0, track, frame, voices, mostVoices = 0;
    s32 most = 0;
    struct Benchmark benchmark;
    struct SoundInfo *soundInfo = SOUND_INFO_PTR;

    for (i = FIRST_JOHTO_SONG; i <= LAST_JOHTO_SONG; i++)
    {
        PARAMETRIZE { song = i; }
    }

    EXPECT_LE(gSongTable[song].header->trackCount, gMPlayInfo_BGM.trackCount);
    m4aSongNumStart(song);
    EXPECT(IsPlaying(song));
    for (track = 0; track < gSongTable[song].header->trackCount; track++)
        EXPECT(gMPlayInfo_BGM.tracks[track].flags & MPT_FLG_EXIST);

    for (frame = 0; frame < 300; frame++)
    {
        BENCHMARK(&benchmark) { m4aSoundMain(); }
        EXPECT(IsBGMPlaying());
        if (benchmark.ticks > most)
            most = benchmark.ticks;
        for (voices = 0, track = 0; track < MAX_DIRECTSOUND_CHANNELS; track++)
            voices += (soundInfo->chans[track].statusFlags & SOUND_CHANNEL_SF_ON) != 0;
        if (voices > mostVoices)
            mostVoices = voices;
    }
    Test_MgbaPrintf("song %d: %d ticks, %d voices", song, most, mostVoices);
    EXPECT_GT(mostVoices, 0);
    EXPECT_LT(most, SOUND_TICKS_LIMIT);
    m4aMPlayAllStop();
}

#endif // IS_HGSS
