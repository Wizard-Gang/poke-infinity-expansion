#include "global.h"
#include "bg.h"
#include "dma3.h"
#include "fieldmap.h"
#include "main.h"
#include "malloc.h"
#include "overworld.h"
#include "palette.h"
#include "region_map.h"
#include "rtc.h"
#include "sprite.h"
#include "string_util.h"
#include "task.h"
#include "text.h"
#include "window.h"
#include "constants/map_groups.h"
#include "constants/region_map_sections.h"
#include "test/test.h"

// Run with BUILD=heartgold. The other games have no Pokégear.
#if IS_HGSS

static void Closed(void)
{
}

static void Frames(u32 count, u16 key)
{
    while (count--)
    {
        gMain.newKeys = gMain.newAndRepeatedKeys = key;
        gMain.callback2();
        gMain.newKeys = gMain.newAndRepeatedKeys = 0;
        TransferPlttBuffer(); // A fade waits for it.
        ClearDma3Requests();
        ClearSpriteCopyRequests();
    }
}

static void Open(void (*screen)(MainCallback callback), u32 map)
{
    ResetSpriteData();
    FreeAllSpritePalettes();
    ResetPaletteFade();
    ResetTasks();
    SetDefaultFontsPointer();
    gSaveBlock1Ptr->location.mapGroup = MAP_GROUP(map);
    gSaveBlock1Ptr->location.mapNum = MAP_NUM(map);
    gSaveBlock1Ptr->pos.x = gSaveBlock1Ptr->pos.y = 5;
    gMapHeader = *Overworld_GetMapHeaderByGroupAndId(MAP_GROUP(map), MAP_NUM(map));
    screen(Closed);
    Frames(60, 0);
    EXPECT(gMain.callback2 != Closed);
    EXPECT(!gPaletteFade.active);
}

static void Close(MainCallback field, IntrCallback vblank)
{
    Frames(1, B_BUTTON);
    for (u32 i = 0; i < 120 && gMain.callback2 != Closed; i++)
        Frames(1, 0);
    EXPECT(gMain.callback2 == Closed);
    SetMainCallback2(field);
    SetVBlankCallback(vblank);
    ResetSpriteData();
    ResetPaletteFade();
}

static u32 UsedWindows(void)
{
    u32 count = 0;

    for (u32 i = 0; i < WINDOWS_MAX; i++)
        count += gWindows[i].window.bg != 0xFF && gWindows[i].tileData != NULL;
    return count;
}

TEST("The Pokégear shows the weekday and the time")
{
    static const u8 *const weekdays[WEEKDAY_COUNT] = {
        COMPOUND_STRING("SUN "), COMPOUND_STRING("MON "), COMPOUND_STRING("TUE "), COMPOUND_STRING("WED "),
        COMPOUND_STRING("THU "), COMPOUND_STRING("FRI "), COMPOUND_STRING("SAT "),
    };
    MainCallback field = gMain.callback2;
    IntrCallback vblank = gMain.vblankCallback;
    struct Time offset = gSaveBlock2Ptr->localTimeOffset;
    struct MapHeader backup = gMapHeader;
    const u8 *shown, *time;
    u8 expected[16];
    u32 hours, minutes;

    PARAMETRIZE { hours = 0; minutes = 0; time = COMPOUND_STRING("00:00"); }
    PARAMETRIZE { hours = 9; minutes = 5; time = COMPOUND_STRING("09:05"); }
    PARAMETRIZE { hours = 23; minutes = 59; time = COMPOUND_STRING("23:59"); }

    for (u32 day = 0; day < WEEKDAY_COUNT; day++)
    {
        RtcCalcLocalTimeOffset(7000 + day, hours, minutes, 0); // Day 0 and day 7000 are Saturdays.
        Open(FieldInitPokegear, MAP_NEW_BARK_TOWN);
        EXPECT_NE(Pokegear_TestClock(&shown), WINDOW_NONE);
        StringCopy(StringCopy(expected, weekdays[(WEEKDAY_SAT + day) % WEEKDAY_COUNT]), time);
        EXPECT_EQ(StringCompare(shown, expected), 0);
        Close(field, vblank);
    }
    gSaveBlock2Ptr->localTimeOffset = offset;
    gMapHeader = backup;
}

TEST("The clock of the open Pokégear goes on")
{
    MainCallback field = gMain.callback2;
    IntrCallback vblank = gMain.vblankCallback;
    struct Time offset = gSaveBlock2Ptr->localTimeOffset;
    struct MapHeader backup = gMapHeader;
    u8 *pixels = Alloc(7 * 2 * TILE_SIZE_4BPP);
    const u8 *shown;
    u32 window;

    RtcCalcLocalTimeOffset(7003, 23, 59, 0); // A Tuesday.
    Open(FieldInitPokegear, MAP_NEW_BARK_TOWN);
    window = Pokegear_TestClock(&shown);
    EXPECT_EQ(StringCompare(shown, COMPOUND_STRING("TUE 23:59")), 0);
    memcpy(pixels, gWindows[window].tileData, 7 * 2 * TILE_SIZE_4BPP);

    RtcCalcLocalTimeOffset(7004, 0, 0, 0);
    Frames(60, 0);
    EXPECT_EQ(StringCompare(shown, COMPOUND_STRING("WED 00:00")), 0);
    EXPECT_NE(memcmp(pixels, gWindows[window].tileData, 7 * 2 * TILE_SIZE_4BPP), 0);

    Close(field, vblank);
    gSaveBlock2Ptr->localTimeOffset = offset;
    gMapHeader = backup;
    Free(pixels);
}

TEST("The map on a wall has no clock")
{
    MainCallback field = gMain.callback2;
    IntrCallback vblank = gMain.vblankCallback;
    struct MapHeader backup = gMapHeader;
    void (*screen)(MainCallback callback);
    u32 windows;

    PARAMETRIZE { screen = FieldInitRegionMap; windows = 2; }
    PARAMETRIZE { screen = FieldInitPokegear; windows = 3; }

    Open(screen, MAP_NEW_BARK_TOWN);
    EXPECT_EQ(UsedWindows(), windows);
    Close(field, vblank);
    gMapHeader = backup;
}

TEST("The Pokégear shows no time when the clock does not work")
{
    EXPECT(PokegearClockWorks(0));
    EXPECT(PokegearClockWorks(RTC_INIT_WARNING));
    EXPECT(!PokegearClockWorks(RTC_INIT_ERROR));
    EXPECT(!PokegearClockWorks(RTC_ERR_POWER_FAILURE));
    EXPECT(!PokegearClockWorks(RTC_ERR_INVALID_MINUTE));
}

// The frame around a box is one tile wide.
static bool32 Covers(u32 window, u32 x, u32 y)
{
    u32 left = GetWindowAttribute(window, WINDOW_TILEMAP_LEFT), top = GetWindowAttribute(window, WINDOW_TILEMAP_TOP);

    return x + 1 >= left && x <= left + GetWindowAttribute(window, WINDOW_WIDTH)
        && y + 1 >= top && y <= top + GetWindowAttribute(window, WINDOW_HEIGHT);
}

TEST("The clock covers no other box and no named place")
{
    MainCallback field = gMain.callback2;
    IntrCallback vblank = gMain.vblankCallback;
    struct MapHeader backup = gMapHeader;
    const u8 *shown;
    u32 map, window, covered = 0, places = 0;

    PARAMETRIZE { map = MAP_NEW_BARK_TOWN; }
    PARAMETRIZE { map = MAP_PALLET_TOWN; }

    Open(FieldInitPokegear, map);
    window = Pokegear_TestClock(&shown);
    ASSUME(window != WINDOW_NONE);
    for (u32 y = 0; y < DISPLAY_TILE_HEIGHT; y++)
    {
        for (u32 x = 0; x < DISPLAY_TILE_WIDTH; x++)
        {
            bool32 named = GetRegionMapSecIdAt(x, y) != MAPSEC_NONE;

            places += named;
            if (!Covers(window, x, y))
                continue;
            covered++;
            EXPECT(!named);
            EXPECT(!Covers(0, x, y));
            EXPECT(!Covers(1, x, y));
        }
    }
    EXPECT_EQ(covered, 9 * 4);
    EXPECT_GT(places, 0);
    Close(field, vblank);
    gMapHeader = backup;
}

TEST("Every weekday and time fits the clock of the Pokégear")
{
    static const u8 *const weekdays[] = {
        COMPOUND_STRING("SUN "), COMPOUND_STRING("MON "), COMPOUND_STRING("TUE "), COMPOUND_STRING("WED "),
        COMPOUND_STRING("THU "), COMPOUND_STRING("FRI "), COMPOUND_STRING("SAT "),
    };
    u8 text[16];

    for (u32 day = 0; day < ARRAY_COUNT(weekdays); day++)
    {
        for (u32 minute = 0; minute < 24 * 60; minute++)
        {
            FormatDecimalTimeWithoutSeconds(StringCopy(text, weekdays[day]), minute / 60, minute % 60, TRUE);
            EXPECT_LE(GetStringWidth(FONT_NORMAL, text, 0), 56);
        }
    }
}

#endif // IS_HGSS
