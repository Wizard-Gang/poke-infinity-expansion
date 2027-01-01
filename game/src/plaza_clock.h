// The clocks of a Plaza match: 45 seconds a turn, 7 minutes a player and 20 minutes a game.
// plaza_battle.h includes this. The turn and player clocks run only while the player owes a
// choice, also in the party and summary screens opened from the battle. When one runs out the
// player's buttons are pressed for them until the choice is in, so every screen closes the way
// it normally does. The game clock ends the battle at the player's next choice.
#include "palette.h"
#include "text.h"
#include "sound.h"
#include "constants/rgb.h"
#include "constants/songs.h"

#define CLOCK_SPRITES 3 // 32 pixels each
#define TAG_PLAZA_CLOCK 0xD7F0

static EWRAM_DATA struct
{
    u32 last, start, turn, total; // frames
    u16 shownTurn, shownLong;
    u8 owed, started, attempts;
    u8 turnOf, gap; // the turn the clock counts, and frames since the last request
    u8 sprites[CLOCK_SPRITES];
    bool8 drawn;
} sClock = {0};

static const u32 sClockTiles[CLOCK_SPRITES * 8 * TILE_SIZE_4BPP / sizeof(u32)] = {[0 ... CLOCK_SPRITES * 8 * TILE_SIZE_4BPP / sizeof(u32) - 1] = 0x11111111};
static const u16 sClockPalette[16] = {[1] = RGB(6, 7, 10), [2] = RGB(31, 31, 31), [3] = RGB(1, 2, 4), [4] = RGB(31, 14, 12)};
static const struct SpriteSheet sClockSheet = {sClockTiles, sizeof(sClockTiles), TAG_PLAZA_CLOCK};
static const struct SpritePalette sClockSpritePalette = {sClockPalette, TAG_PLAZA_CLOCK};
static const struct OamData sClockOam = {.shape = SPRITE_SHAPE(32x16), .size = SPRITE_SIZE(32x16), .priority = 0};

static void SpriteCB_PlazaClock(struct Sprite *sprite)
{
}

static const struct SpriteTemplate sClockTemplate =
{
    .tileTag = TAG_PLAZA_CLOCK,
    .paletteTag = TAG_PLAZA_CLOCK,
    .oam = &sClockOam,
    .callback = SpriteCB_PlazaClock,
};

static u32 ClockLeft(u32 frames, u32 seconds)
{
    return frames / 60 < seconds ? seconds - frames / 60 : 0;
}

// "Turn 45  Time 6:32". The game clock takes the second place once it is the shorter one.
// Also shown on the party screen (plaza_preview.h). Empty when no clock runs.
u8 *PlazaClockText(u8 *dst)
{
    u32 total, game;

    *dst = EOS;
    if (!PlazaBattleActive() || !sClock.owed)
        return dst;
    total = ClockLeft(sClock.total, PLAZA_PLAYER_SECONDS);
    game = ClockLeft(gMain.vblankCounter2 - sClock.start, PLAZA_GAME_SECONDS);
    dst = StringCopy(dst, COMPOUND_STRING("Turn "));
    dst = ConvertIntToDecimalStringN(dst, ClockLeft(sClock.turn, PLAZA_TURN_SECONDS), STR_CONV_MODE_LEADING_ZEROS, 2);
    dst = StringCopy(dst, game < total ? COMPOUND_STRING("  Game ") : COMPOUND_STRING("  Time "));
    total = min(total, game);
    dst = ConvertIntToDecimalStringN(dst, total / 60, STR_CONV_MODE_LEFT_ALIGN, 2);
    *dst++ = CHAR_COLON;
    return ConvertIntToDecimalStringN(dst, total % 60, STR_CONV_MODE_LEADING_ZEROS, 2);
}

static bool32 ClockSpritesUp(void)
{
    return sClock.drawn && gSprites[sClock.sprites[0]].inUse && gSprites[sClock.sprites[0]].callback == SpriteCB_PlazaClock;
}

static void ClockHide(void)
{
    if (ClockSpritesUp())
    {
        for (u32 i = 0; i < CLOCK_SPRITES; i++)
            DestroySprite(&gSprites[sClock.sprites[i]]);
        FreeSpriteTilesByTag(TAG_PLAZA_CLOCK);
        FreeSpritePaletteByTag(TAG_PLAZA_CLOCK);
    }
    sClock.drawn = FALSE;
}

static void ClockShow(void)
{
    u32 turn = ClockLeft(sClock.turn, PLAZA_TURN_SECONDS);
    u32 left = min(ClockLeft(sClock.total, PLAZA_PLAYER_SECONDS), ClockLeft(gMain.vblankCounter2 - sClock.start, PLAZA_GAME_SECONDS));
    u32 tile;
    u8 text[32];
    union TextColor colors;

    if (!ClockSpritesUp())
    {
        // Coming back from the party screen drops every sprite, sheet and palette.
        if (GetSpriteTileStartByTag(TAG_PLAZA_CLOCK) == TAG_NONE && LoadSpriteSheet(&sClockSheet) == 0)
            return;
        if (LoadSpritePalette(&sClockSpritePalette) == 0xFF)
            return;
        for (u32 i = 0; i < CLOCK_SPRITES; i++)
        {
            u32 id = CreateSprite(&sClockTemplate, 16 + 32 * i, 8, 0);
            if (id == MAX_SPRITES)
            {
                while (i--)
                    DestroySprite(&gSprites[sClock.sprites[i]]);
                return;
            }
            sClock.sprites[i] = id;
            gSprites[id].oam.tileNum += 8 * i;
        }
        SetupSpritesForTextPrinting(sClock.sprites, NULL, CLOCK_SPRITES, 1);
        sClock.drawn = TRUE;
        sClock.shownTurn = 0xFFFF;
    }
    if (turn == sClock.shownTurn && left == sClock.shownLong)
        return;
    if (turn != sClock.shownTurn && turn && turn <= 5)
        PlaySE(SE_BALL_TRAY_BALL);
    sClock.shownTurn = turn;
    sClock.shownLong = left;
    tile = GetSpriteTileStartByTag(TAG_PLAZA_CLOCK);
    CpuCopy32(sClockTiles, (void *)(OBJ_VRAM0 + tile * TILE_SIZE_4BPP), sizeof(sClockTiles));
    PlazaClockText(text);
    colors = SaveTextColors(); // a battle message may still be printing
    AddSpriteTextPrinterParameterized6(sClock.sprites[0], FONT_SMALL, 3, 1, 0, 0,
        (union TextColor){.background = 1, .foreground = turn <= 10 ? 4 : 2, .shadow = 3, .accent = 1}, TEXT_SKIP_DRAW, text);
    RestoreTextColors(colors);
}

// Who is ahead when the game clock runs out: most Pokémon left, then the most HP left in percent.
static u32 HealthLeft(u32 trainer)
{
    u32 sum = 0;
    for (u32 i = 0; i < PLAZA_PICKS; i++)
        if (IsMonValidAndAliveForBattle(&gParties[trainer][i]))
            sum += GetMonData(&gParties[trainer][i], MON_DATA_HP) * 10000 / GetMonData(&gParties[trainer][i], MON_DATA_MAX_HP);
    return sum;
}

static void ClockDecide(void)
{
    s32 ahead = Remaining(B_TRAINER_PLAYER) - Remaining(B_TRAINER_OPPONENT_A);

    if (ahead == 0)
        ahead = HealthLeft(B_TRAINER_PLAYER) - HealthLeft(B_TRAINER_OPPONENT_A);
    gBattleOutcome = ahead > 0 ? B_OUTCOME_WON : ahead < 0 ? B_OUTCOME_LOST : B_OUTCOME_DREW;
    EX.battle.endReason = PLAZA_END_TIME;
}

// EndTurnEvents calls this. The link master's game clock ends the battle between turns.
void PlazaBattleTurnOver(void)
{
    if (PlazaBattleLinked() && gBattleOutcome == 0 && !ClockLeft(gMain.vblankCounter2 - sClock.start, PLAZA_GAME_SECONDS))
        ClockDecide();
}

// Press what leads to a legal choice from wherever the player is. A command is cleared when it is
// done; the battler's active flag can fall earlier, with the other game's.
static void ClockChoose(bool32 replace)
{
    u32 battler = GetBattlerAtPosition(B_POSITION_PLAYER_LEFT);
    u32 command = gBattleResources->bufferA[battler][0];
    bool32 active = command != CONTROLLER_TERMINATOR_NOP && !PlayerAsksToForfeit(battler);
    u32 keys = 0;

    gMain.newKeys = gMain.newAndRepeatedKeys = gMain.heldKeys = 0;
    if (gPaletteFade.active)
        return;
    if (gMain.callback2 == BattleMainCB2)
    {
        if (++sClock.attempts % 8)
            return;
        if (!active)
            keys = B_BUTTON; // a message, or the forfeit question: B is NO
        else if (command == CONTROLLER_CHOOSEACTION)
        {
            gActionSelectionCursor[battler] = 0;
            keys = A_BUTTON;
        }
        else if (command == CONTROLLER_CHOOSEMOVE)
        {
            u32 unusable = CheckMoveLimitations(battler, 0, MOVE_LIMITATIONS_ALL), slot = 0;
            while (slot < MAX_MON_MOVES - 1 && (unusable & (1 << slot)))
                slot++;
            gMoveSelectionCursor[battler] = slot;
            keys = sClock.attempts % 32 ? A_BUTTON : B_BUTTON; // B leaves whatever A does not settle
        }
    }
    else if (++sClock.attempts % 8)
    {
        return;
    }
    else if (!replace)
    {
        keys = B_BUTTON;
    }
    else
    {
        // The battle's party screen lists the active Pokémon first. A opens the menu, whose first
        // entry sends the Pokémon out; two Bs leave a summary or another entry.
        u32 slot = 1;
        while (slot < PLAZA_PICKS - 1 && !IsMonValidAndAliveForBattle(&gParties[B_TRAINER_PLAYER][slot]))
            slot++;
        keys = sClock.attempts % 32 < 16 ? A_BUTTON : B_BUTTON;
        if (keys == A_BUTTON)
            gPartyMenu.slotId = slot;
    }
    gMain.newKeys = gMain.newAndRepeatedKeys = keys;
}

// A Pokémon has to come in, rather than a switch the player asked for.
static bool32 LinkReplaces(u32 battler)
{
    const u8 *buffer = gBattleResources->bufferA[battler];
    return buffer[0] == CONTROLLER_CHOOSEPOKEMON && (buffer[1] == PARTY_ACTION_SEND_OUT || buffer[1] == PARTY_ACTION_CHOOSE_FAINTED_MON);
}

// The rival is gone: close whatever screen covers the battle.
static void ClockLeaveScreen(void)
{
    ClockChoose(LinkReplaces(GetBattlerAtPosition(B_POSITION_PLAYER_LEFT)));
}

// Every frame of a battle. Each game keeps its own player's turn and time. Requests come over the
// link one by one, so a turn goes on across the gaps between them.
static void ClockFrame(void)
{
    u32 battler = GetBattlerAtPosition(B_POSITION_PLAYER_LEFT), command = gBattleResources->bufferA[battler][0];
    u32 now = gMain.vblankCounter2, passed;
    bool32 replace = LinkReplaces(battler);

    if (!sClock.started)
    {
        sClock.started = TRUE;
        sClock.start = sClock.last = now;
    }
    passed = now - sClock.last;
    sClock.last = now;
    if (EX.mode == PLAZA_MODE_AGENTS)
        return; // nobody to hurry
    if (command != CONTROLLER_CHOOSEACTION && command != CONTROLLER_CHOOSEMOVE && command != CONTROLLER_CHOOSEPOKEMON)
    {
        sClock.owed = FALSE;
        if (sClock.gap < 30)
            sClock.gap++;
        else
            ClockHide();
        return;
    }
    if (!sClock.owed)
    {
        sClock.owed = TRUE;
        sClock.gap = 0;
        if (replace || sClock.turnOf != gBattleResults.battleTurnCounter)
            sClock.turn = sClock.attempts = 0;
        sClock.turnOf = gBattleResults.battleTurnCounter;
    }
    sClock.turn += passed;
    sClock.total += passed;
    if (gMain.callback2 == BattleMainCB2 && !gPaletteFade.active)
        ClockShow();
    if (!ClockLeft(sClock.turn, PLAZA_TURN_SECONDS) || !ClockLeft(sClock.total, PLAZA_PLAYER_SECONDS))
        ClockChoose(replace);
}
