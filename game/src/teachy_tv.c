#include "global.h"
#include "battle.h"
#include "battle_anim.h"
#include "battle_controllers.h"
#include "battle_main.h"
#include "battle_message.h"
#include "battle_setup.h"
#include "battle_transition.h"
#include "bg.h"
#include "decompress.h"
#include "event_object_movement.h"
#include "field_effect.h"
#include "fieldmap.h"
#include "gpu_regs.h"
#include "item.h"
#include "item_menu.h"
#include "list_menu.h"
#include "load_save.h"
#include "malloc.h"
#include "menu.h"
#include "menu_helpers.h"
#include "overworld.h"
#include "palette.h"
#include "party_menu.h"
#include "pokemon.h"
#include "random.h"
#include "scanline_effect.h"
#include "sound.h"
#include "task.h"
#include "teachy_tv.h"
#include "text.h"
#include "window.h"
#include "constants/battle_string_ids.h"
#include "constants/event_objects.h"
#include "constants/field_effects.h"
#include "constants/items.h"
#include "constants/maps.h"
#include "constants/moves.h"
#include "constants/rgb.h"
#include "constants/songs.h"

#if IS_FRLG

enum
{
    LESSON_BATTLE,
    LESSON_STATUS,
    LESSON_MATCHUPS,
    LESSON_CATCHING,
    LESSON_TMS,
    LESSON_REGISTER,
    LESSON_COUNT,
};

enum { TV_MENU, TV_AFTER_LESSON };
enum { WIN_TEXT, WIN_LIST };

#define MAP_X 8 // The part of Route 1 behind the host
#define MAP_Y 6
#define MAP_W 16
#define MAP_H 9
#define KEY_DELAY 64
#define BAG_KEY_DELAY 102
#define VOICE_PALETTES 0xFFFFFF7E

struct TeachyTv
{
    u16 frameTilemap[BG_SCREEN_SIZE / 2];
    u16 screenTilemap[BG_SCREEN_SIZE / 2];
    u16 mapTilemap[BG_SCREEN_SIZE / 2];
    u16 titleTilemap[BG_SCREEN_SIZE / 2];
    u8 mapX;
    u8 mapY;
    bool8 noGrass;
    u8 arrowsTaskId;
};

// What the player had before a demonstration.
struct TeachyTvBackup
{
    struct Bag bag;
    struct BagPosition bagPosition;
    u16 registeredItem;
};

struct LessonMon
{
    u8 side;
    u8 level;
    u16 species;
    u16 moves[MAX_MON_MOVES];
    u8 nature;
};

struct LessonTurn
{
    u8 action;
    u8 arg; // Move slot, party slot, or the pocket to take an item from
    u8 item; // Its place in the pocket
    u8 foeMoveSlot;
};

struct Voiceover
{
    u8 command;
    bool8 showHealthbox;
    u16 stringId;
    const u8 *text; // NULL: say nothing this time
};

static const u8 sText_Hello[] = _(
    "Hey, all you TRAINERS out there!\n"
    "HELLO, TRAINERS!\p"
    "……… ……… ………\p"
    "Come on, let me hear you!\n"
    "HELLO, TRAINERS!\l"
    "It's me, the POKé DUDE!\p");

static const u8 sText_BattleBefore[] = _(
    "Today, the POKé DUDE's here to\n"
    "tell you about how you can battle\l"
    "POKéMON!\p"
    "Say you're out for a stroll when,\n"
    "suddenly, a wild POKéMON appears!\p"
    "It's up to you to smartly use your\n"
    "POKéMON and their moves to reduce\l"
    "the opponent's HP to nothing, and\l"
    "claim victory!\p"
    "I'll show you how to do that in\n"
    "person and for sure!\p"
    "All righty, here goes!\p"
    "Keep your eyes glued to the super\n"
    "POKé DUDE SHOW!");

static const u8 sText_StatusBefore[] = _(
    "Today, the POKé DUDE's here to\n"
    "tell you about status problems!\p"
    "Status problems include poisoning,\n"
    "paralysis, sleep, burn…\p"
    "There are a couple others, but\n"
    "they really are trouble.\p"
    "Get any one, and your POKéMON\n"
    "may become useless in battle.\p"
    "You know, it hurts the POKé DUDE\n"
    "to see a POKéMON suffer…\p"
    "So, what should you do if your\n"
    "POKéMON gets a status problem?\p"
    "Well, you've got me to show you!\p"
    "All righty, here goes!\p"
    "Keep your eyes glued to the super\n"
    "POKé DUDE SHOW!");

static const u8 sText_MatchupsBefore[] = _(
    "Does everyone know about type\n"
    "matchups?\p"
    "POKéMON and their moves all\n"
    "belong to certain types.\p"
    "For example, there are such types\n"
    "as GRASS and WATER.\p"
    "You need to consider the type of\n"
    "the move used to attack…\p"
    "And, the type of the POKéMON that\n"
    "is hit by that attack.\p"
    "Depending on how those two types\n"
    "match up, the damage can change.\p"
    "You see, it depends on whether\n"
    "the type matchup is good or bad.\p"
    "If you don't know how matchups\n"
    "work, battles will be tough.\p"
    "So, let me demonstrate exactly\n"
    "what I mean.\p"
    "All righty, here goes!\p"
    "Keep your eyes glued to the super\n"
    "POKé DUDE SHOW!");

static const u8 sText_CatchingBefore[] = _(
    "Today, the POKé DUDE's going to\n"
    "show you how to catch POKéMON!\p"
    "Just imagine… A groovy POKéMON\n"
    "suddenly appearing in the wild!\p"
    "Oh, you want it!\n"
    "You just can't help it!\p"
    "Oh, you have to catch it!\n"
    "You gotta have it!\p"
    "Let me show you how you can make\n"
    "it happen!\p"
    "All righty, here goes!\p"
    "Keep your eyes glued to the super\n"
    "POKé DUDE SHOW!");

static const u8 sText_TMsBefore[] = _(
    "Hey, everyone!\n"
    "Do you all have TMs?\p"
    "A TM, Technical Machine, is an\n"
    "amazingly great item!\p"
    "It teaches POKéMON a move that\n"
    "it may not learn when leveling up!\p"
    "Isn't that just great? What a\n"
    "convenient world we live in!\p"
    "Open the TM POCKET and check out\n"
    "the TMs you have.\p"
    "You can check them out in detail,\n"
    "too.");

static const u8 sText_RegisterBefore[] = _(
    "A TRAINER's BAG has a bunch of\n"
    "nifty, convenient features!\p"
    "Take stuff in the KEY ITEMS\n"
    "POCKET, for instance.\p"
    "You can use a key item without\n"
    "opening the BAG every time.\p"
    "For example, let's pretend I have\n"
    "a TEACHY TV in my BAG.\p"
    "I can register it for instant use,\n"
    "and I'll show you how!\p"
    "All righty, here goes!\p"
    "Keep your eyes glued to the sorta\n"
    "super POKé DUDE SHOW!");

static const u8 sText_BattleAfter[] = _(
    "Well, did you get that?\p"
    "Even if your own POKéMON's HP\n"
    "falls to zero, and it becomes\l"
    "unable to battle, not to worry!\p"
    "Just take it to any POKéMON\n"
    "CENTER and heal it!\p"
    "All righty, be seeing you!\p"
    "Remember, TRAINERS, a good deed\n"
    "a day brings happiness to stay!");

static const u8 sText_StatusAfter[] = _(
    "Poisoning or paralysis don't go\n"
    "away after a battle.\p"
    "If a POKéMON is poisoned, it loses\n"
    "HP even while you're walking.\p"
    "You should heal POKéMON of these\n"
    "kinds of problems right away.\p"
    "Use an item, or try to get to a\n"
    "POKéMON CENTER for healing.\p"
    "That wasn't hard, was it?\n"
    "All righty, be seeing you!\p"
    "Remember, TRAINERS, a good deed\n"
    "a day brings happiness to stay!");

static const u8 sText_MatchupsAfter[] = _(
    "Is it possible to launch an attack\n"
    "that will inflict heavy damage?\p"
    "Does the opposing POKéMON pose\n"
    "a threat to your POKéMON?\p"
    "Is there any chance that it may\n"
    "have disastrously tough moves?\p"
    "Watch the type matchups to gain\n"
    "the upper hand!\p"
    "All righty, be seeing you!\p"
    "Oh, for the COOL-type POKé DUDE,\n"
    "AWESOME-type kids like you match\l"
    "up perfectly!\p"
    "Remember, a good deed a day\n"
    "brings happiness to stay!");

static const u8 sText_CatchingAfter[] = _(
    "If your first POKé BALL fails to\n"
    "catch the POKéMON, don't give up!\p"
    "Keep throwing POKé BALLS…\n"
    "It's bound to work sometime!\p"
    "All righty, be seeing you!\p"
    "Remember, TRAINERS, a good deed\n"
    "a day brings happiness to stay!");

static const u8 sText_TMsAfter[] = _(
    "POKé DUDE: NORMAL, WATER, GRASS…\n"
    "TMs also come in types.\p"
    "Check the type and teach it to\n"
    "a POKéMON that matches up well.\p"
    "For example, WATER PULSE is\n"
    "suitable for WATER-type POKéMON.\p"
    "BULLET SEED is a move that most\n"
    "GRASS-type POKéMON can learn.\p"
    "There's one other thing!\p"
    "Don't just look at the type, read\n"
    "the description, too.\p"
    "It will contain hints about what\n"
    "POKéMON might learn the move.\p"
    "For example, take a move like\n"
    "FOCUS PUNCH.\p"
    "It doesn't sound like anything a\n"
    "bird or fish POKéMON can learn.\p"
    "So, try using it on POKéMON with\n"
    "arms that can throw punches!\p"
    "Wow, I talked a lot today!\n"
    "All righty, be seeing you!\p"
    "Remember, TRAINERS, a good deed\n"
    "a day brings happiness to stay!");

static const u8 sText_RegisterAfter[] = _(
    "And now, your TEACHY TV is\n"
    "registered.\p"
    "How do you use it?\n"
    "Well, here's how it works.\p"
    "Once an item in the KEY ITEMS\n"
    "POCKET is registered, you can use\l"
    "it by pressing SELECT.\p"
    "So, you've given yourself\n"
    "one-touch access to TEACHY TV.\p"
    "All it takes for you to see me is\n"
    "pressing one button!\p"
    "That kind of attention is a little\n"
    "embarrassing!\p"
    "All righty, be seeing you!\p"
    "Remember, TRAINERS, a good deed\n"
    "a day brings happiness to stay!");

static const u8 sVoiceover_Speedier[] = _(
    "POKé DUDE: The speedier of the\n"
    "battlers gets to attack first.");

static const u8 sVoiceover_RattataFaster[] = _(
    "It looks like my RATTATA was\n"
    "faster than the PIDGEY.");

static const u8 sVoiceover_TakeTurns[] = _(
    "The battlers take turns attacking\n"
    "and reducing each other's HP.");

static const u8 sVoiceover_ItWins[] = _(
    "My RATTATA reduced the foe's HP\n"
    "to zero, so it wins!\p"
    "The POKéMON that took part in the\n"
    "battle get EXP. Points.\p"
    "When a POKéMON collects enough\n"
    "EXP. Points, it levels up.\p"
    "Leveling up makes your POKéMON\n"
    "stronger than before.");

static const u8 sVoiceover_Poisoned[] = _(
    "POKé DUDE: Uh-oh…\n"
    "My RATTATA has been poisoned…\p"
    "If a POKéMON is poisoned, it loses\n"
    "HP steadily.");

static const u8 sVoiceover_HealIt[] = _(
    "If a POKéMON develops a status\n"
    "problem, heal it right away.");

static const u8 sVoiceover_ItemUsesTurn[] = _(
    "Using an item on a POKéMON uses\n"
    "up one turn, though.\p"
    "Now, it's the opponent's turn!");

static const u8 sVoiceover_ManagedToWin[] = _(
    "Yay!\n"
    "We managed to win!");

static const u8 sVoiceover_BubbleIsWater[] = _(
    "POKé DUDE: The move BUBBLE is\n"
    "a WATER-type attack.\p"
    "The targeted ODDISH is a\n"
    "GRASS/POISON-type POKéMON.\p"
    "The WATER-type attack is absorbed\n"
    "by the GRASS-type POKéMON…\p"
    "As a result, the move becomes not\n"
    "very effective, and inflicts only\l"
    "half the usual damage.");

static const u8 sVoiceover_AbsorbIsGrass[] = _(
    "Uh-oh, this is not good!\p"
    "The ABSORB attack you just saw\n"
    "is a GRASS-type move.\p"
    "POLIWAG is a WATER-type POKéMON.\p"
    "So, ABSORB becomes super\n"
    "effective, doubling the damage.");

static const u8 sVoiceover_TryShifting[] = _(
    "It's not going to be easy to win\n"
    "with this matchup…\p"
    "Let's try shifting POKéMON!");

static const u8 sVoiceover_ShiftUsesTurn[] = _(
    "Shifting POKéMON in and out uses\n"
    "up one turn.\p"
    "Now, it's the opponent's turn.");

static const u8 sVoiceover_ButterfreeResists[] = _(
    "BUTTERFREE is a BUG/FLYING-type\n"
    "POKéMON.\p"
    "Against this POKéMON, a GRASS-\n"
    "type attack…\p"
    "…inflicts only half the usual\n"
    "damage on a BUG-type POKéMON…\p"
    "…And, it also causes only half the\n"
    "damage on a FLYING-type POKéMON.\p"
    "Therefore, BUTTERFREE, being a\n"
    "BUG/FLYING POKéMON, only takes\l"
    "one quarter of the usual damage.");

static const u8 sVoiceover_OddishIsWeak[] = _(
    "ODDISH is a GRASS/POISON-type\n"
    "POKéMON.\p"
    "A FLYING- or PSYCHIC-type attack\n"
    "is super effective against it.\p"
    "One of those types of attacks will\n"
    "inflict double the usual damage.\p"
    "Okay, here we go!");

static const u8 sVoiceover_WeWon[] = _(
    "Yeah!\n"
    "We won!");

static const u8 sVoiceover_WeakenFirst[] = _(
    "POKé DUDE: When you're trying to\n"
    "catch a POKéMON, don't throw any\l"
    "POKé BALLS right away.\p"
    "First, you need to weaken it by\n"
    "reducing its HP.");

static const u8 sVoiceover_StatusHelps[] = _(
    "Okay, that should be good enough.\p"
    "But, if it's possible, it would be\n"
    "best if the target has a status\l"
    "problem.\p"
    "For instance, it would be easier\n"
    "to catch if it were asleep or\l"
    "paralyzed.");

static const u8 sVoiceover_EasierToCatch[] = _(
    "This will make the POKéMON a lot\n"
    "easier to catch!\p"
    "Oh, yes. If you paralyze a\n"
    "POKéMON, you can't make it fall\l"
    "asleep on top of paralysis.\p"
    "In other words, you can't double\n"
    "up status problems, okay?");

static const u8 sVoiceover_ThrowBall[] = _(
    "Okay!\n"
    "Let me throw my POKé BALL!");

static const u8 sVoiceover_PickBall[] = _(
    "Before you throw a POKé BALL,\n"
    "consider the condition and the\l"
    "type of POKéMON, and pick the kind\l"
    "of BALL that would work best.");

static const u32 sTiles[] = INCGFX_U32("graphics/teachy_tv/tiles.png", ".4bpp.smol");
static const u16 sPalettes[] = INCGFX_U16("graphics/teachy_tv/tiles.pal", ".gbapal");
static const u16 sFrameTilemap[] = INCBIN_U16("graphics/teachy_tv/tv.bin");
static const u16 sTitleTilemap[] = INCBIN_U16("graphics/teachy_tv/title.bin");
static const u16 sEndTilemap[] =
{
    0xD1, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8,
    0xE1, 0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8,
};

static const struct BgTemplate sBgTemplates[] =
{
    { .bg = 0, .charBaseIndex = 0, .mapBaseIndex = 31, .priority = 1 },
    { .bg = 1, .charBaseIndex = 0, .mapBaseIndex = 30, .priority = 0 },
    { .bg = 2, .charBaseIndex = 0, .mapBaseIndex = 29, .priority = 2 },
    { .bg = 3, .charBaseIndex = 2, .mapBaseIndex = 28, .priority = 3 },
};

static const struct WindowTemplate sWindowTemplates[] =
{
    [WIN_TEXT] = { .bg = 0, .tilemapLeft = 2, .tilemapTop = 15, .width = 26, .height = 4, .paletteNum = 3, .baseBlock = 0xF0 },
    [WIN_LIST] = { .bg = 0, .tilemapLeft = 4, .tilemapTop = 1, .width = 22, .height = 12, .paletteNum = 3, .baseBlock = 0x158 },
    DUMMY_WIN_TEMPLATE,
};

static const struct ListMenuItem sLessons[] =
{
    { COMPOUND_STRING("Teach me how to battle."), LESSON_BATTLE },
    { COMPOUND_STRING("What are status problems?"), LESSON_STATUS },
    { COMPOUND_STRING("What are type matchups?"), LESSON_MATCHUPS },
    { COMPOUND_STRING("I want to catch POKéMON."), LESSON_CATCHING },
    { COMPOUND_STRING("Teach me about TMs."), LESSON_TMS },
    { COMPOUND_STRING("How do I register an item?"), LESSON_REGISTER },
    { COMPOUND_STRING("CANCEL"), LIST_CANCEL },
};

static const struct ListMenuItem sLessonsWithoutTMs[] =
{
    { COMPOUND_STRING("Teach me how to battle."), LESSON_BATTLE },
    { COMPOUND_STRING("What are status problems?"), LESSON_STATUS },
    { COMPOUND_STRING("What are type matchups?"), LESSON_MATCHUPS },
    { COMPOUND_STRING("I want to catch POKéMON."), LESSON_CATCHING },
    { COMPOUND_STRING("CANCEL"), LIST_CANCEL },
};

static const struct ScrollArrowsTemplate sScrollArrows =
{
    .firstArrowType = SCROLL_ARROW_UP, .firstX = 120, .firstY = 12,
    .secondArrowType = SCROLL_ARROW_DOWN, .secondX = 120, .secondY = 100,
    .fullyUpThreshold = 0, .fullyDownThreshold = 1,
    .tileTag = 2048, .palTag = 2048,
};

static const u8 *const sTextBefore[] = { sText_BattleBefore, sText_StatusBefore, sText_MatchupsBefore, sText_CatchingBefore, sText_TMsBefore, sText_RegisterBefore };
static const u8 *const sTextAfter[] = { sText_BattleAfter, sText_StatusAfter, sText_MatchupsAfter, sText_CatchingAfter, sText_TMsAfter, sText_RegisterAfter };

// Where the tall grass is in that part of Route 1
static const u16 sGrassRows[MAP_H] = { 0x3FFC, 0x3FFC, 0x3FFC, 0x3FFC, 0x3FFC, 0, 0, 0x3F00, 0x3F00 };

static const struct Subsprite sGrassSubsprites[] =
{
    { .x = -8, .y = -8, .shape = SPRITE_SHAPE(16x8), .size = SPRITE_SIZE(16x8), .tileOffset = 0, .priority = 3 },
    { .x = -8, .y =  0, .shape = SPRITE_SHAPE(16x8), .size = SPRITE_SIZE(16x8), .tileOffset = 2, .priority = 2 },
};
static const struct SubspriteTable sGrassSubspriteTable[] = { { ARRAY_COUNT(sGrassSubsprites), sGrassSubsprites } };

#define RATTATA { B_SIDE_PLAYER, 15, SPECIES_RATTATA, { MOVE_TACKLE, MOVE_TAIL_WHIP, MOVE_HYPER_FANG, MOVE_QUICK_ATTACK }, NATURE_LONELY }
#define ODDISH { B_SIDE_OPPONENT, 14, SPECIES_ODDISH, { MOVE_ABSORB, MOVE_SWEET_SCENT, MOVE_POISON_POWDER }, NATURE_RASH }
#define BUTTERFREE(powder1, powder2) { B_SIDE_PLAYER, 15, SPECIES_BUTTERFREE, { MOVE_CONFUSION, MOVE_POISON_POWDER, powder1, powder2 }, NATURE_RASH }

static const struct LessonMon sLessonMons[][3] =
{
    [LESSON_BATTLE]   = { RATTATA, { B_SIDE_OPPONENT, 18, SPECIES_PIDGEY, { MOVE_TACKLE, MOVE_SAND_ATTACK, MOVE_GUST, MOVE_QUICK_ATTACK }, NATURE_NAUGHTY } },
    [LESSON_STATUS]   = { RATTATA, ODDISH },
    [LESSON_MATCHUPS] = { { B_SIDE_PLAYER, 15, SPECIES_POLIWAG, { MOVE_WATER_GUN, MOVE_HYPNOSIS, MOVE_BUBBLE }, NATURE_RASH }, BUTTERFREE(MOVE_STUN_SPORE, MOVE_SLEEP_POWDER), ODDISH },
    [LESSON_CATCHING] = { BUTTERFREE(MOVE_SLEEP_POWDER, MOVE_STUN_SPORE), { B_SIDE_OPPONENT, 11, SPECIES_JIGGLYPUFF, { MOVE_SING, MOVE_DEFENSE_CURL, MOVE_POUND }, NATURE_CAREFUL } },
};

// The last turn is repeated until the battle is over.
static const struct LessonTurn sLessonTurns[][3] =
{
    [LESSON_BATTLE]   = { { B_ACTION_USE_MOVE, 2, 0, 2 }, { B_ACTION_USE_MOVE, 2, 0, 2 }, { B_ACTION_USE_MOVE, 2, 0, 2 } },
    [LESSON_STATUS]   = { { B_ACTION_USE_MOVE, 2, 0, 2 }, { B_ACTION_USE_ITEM, POCKET_ITEMS, 1, 0 }, { B_ACTION_USE_MOVE, 2, 0, 0 } },
    [LESSON_MATCHUPS] = { { B_ACTION_USE_MOVE, 2, 0, 0 }, { B_ACTION_SWITCH, 1, 0, 0 }, { B_ACTION_USE_MOVE, 0, 0, 0 } },
    [LESSON_CATCHING] = { { B_ACTION_USE_MOVE, 0, 0, 2 }, { B_ACTION_USE_MOVE, 2, 0, 2 }, { B_ACTION_USE_ITEM, POCKET_POKE_BALLS, 0, 2 } },
};

static const struct Voiceover sVoiceovers[][8] =
{
    [LESSON_BATTLE] =
    {
        { CONTROLLER_CHOOSEACTION, FALSE, 0, sVoiceover_Speedier },
        { CONTROLLER_PRINTSTRING, FALSE, STRINGID_USEDMOVE, sVoiceover_RattataFaster },
        { CONTROLLER_CHOOSEACTION, FALSE, 0, sVoiceover_TakeTurns },
        { CONTROLLER_PRINTSTRING, FALSE, STRINGID_PKMNGAINEDEXP, sVoiceover_ItWins },
        { CONTROLLER_CMDS_COUNT },
    },
    [LESSON_STATUS] =
    {
        { CONTROLLER_CHOOSEACTION, FALSE, 0, NULL },
        { CONTROLLER_CHOOSEACTION, TRUE, 0, sVoiceover_Poisoned },
        { CONTROLLER_OPENBAG, FALSE, 0, sVoiceover_HealIt },
        { CONTROLLER_PRINTSTRING, FALSE, STRINGID_USEDMOVE, sVoiceover_ItemUsesTurn },
        { CONTROLLER_PRINTSTRING, FALSE, STRINGID_PKMNGAINEDEXP, sVoiceover_ManagedToWin },
        { CONTROLLER_CMDS_COUNT },
    },
    [LESSON_MATCHUPS] =
    {
        { CONTROLLER_PRINTSTRING, FALSE, STRINGID_USEDMOVE, sVoiceover_BubbleIsWater },
        { CONTROLLER_CHOOSEACTION, FALSE, 0, sVoiceover_AbsorbIsGrass },
        { CONTROLLER_CHOOSEPOKEMON, FALSE, 0, sVoiceover_TryShifting },
        { CONTROLLER_PRINTSTRING, FALSE, STRINGID_USEDMOVE, sVoiceover_ShiftUsesTurn },
        { CONTROLLER_CHOOSEACTION, FALSE, 0, sVoiceover_ButterfreeResists },
        { CONTROLLER_CHOOSEMOVE, FALSE, 0, sVoiceover_OddishIsWeak },
        { CONTROLLER_PRINTSTRING, FALSE, STRINGID_PKMNGAINEDEXP, sVoiceover_WeWon },
        { CONTROLLER_CMDS_COUNT },
    },
    [LESSON_CATCHING] =
    {
        { CONTROLLER_CHOOSEACTION, FALSE, 0, sVoiceover_WeakenFirst },
        { CONTROLLER_CHOOSEACTION, FALSE, 0, NULL },
        { CONTROLLER_CHOOSEACTION, FALSE, 0, sVoiceover_StatusHelps },
        { CONTROLLER_PRINTSTRING, FALSE, STRINGID_PKMNFELLASLEEP, sVoiceover_EasierToCatch },
        { CONTROLLER_OPENBAG, FALSE, 0, sVoiceover_ThrowBall },
        { CONTROLLER_ENDLINKBATTLE, FALSE, 0, sVoiceover_PickBall },
        { CONTROLLER_CMDS_COUNT },
    },
};

static const u16 sTMsKeys[] = { DPAD_DOWN, DPAD_DOWN, DPAD_DOWN, DPAD_UP, DPAD_UP, DPAD_UP, B_BUTTON };
static const u16 sRegisterKeys[] = { A_BUTTON, DPAD_DOWN, A_BUTTON, B_BUTTON };

static EWRAM_DATA struct TeachyTv *sTv = NULL;
static EWRAM_DATA struct TeachyTvBackup *sBackup = NULL;
static EWRAM_DATA MainCallback sExitCallback = NULL;
static EWRAM_DATA u16 sListScroll = 0;
static EWRAM_DATA u16 sListRow = 0;
static EWRAM_DATA u8 sLesson = 0;
static EWRAM_DATA u8 sMode = 0;
// The demonstration
static EWRAM_DATA bool8 sLeaveLesson = FALSE;
static EWRAM_DATA u8 sKeyTimer = 0;
static EWRAM_DATA u8 sKeyId = 0;
static EWRAM_DATA u8 sVoiceId = 0;
static EWRAM_DATA u8 sVoiceState = 0;
static EWRAM_DATA u8 sVoicePals[2] = {0};
static EWRAM_DATA u16 sVoiceBgY = 0;

static void CB2_InitTeachyTv(void);
static void CB2_ReturnToTeachyTv(void);
static void Task_Menu(u8 taskId);
static void Task_Lesson(u8 taskId);
static void Task_AfterLesson(u8 taskId);

#define tListTask data[0]
#define tHost     data[1]
#define tTimer    data[2]
#define tStep     data[3]
#define tGrassX   data[4] // How the grass moves against the host
#define tGrassY   data[5]
#define tTransition data[6]

void UseTeachyTv(MainCallback callback)
{
    sExitCallback = callback;
    sListScroll = sListRow = 0;
    sMode = TV_MENU;
    SetMainCallback2(CB2_InitTeachyTv);
}

static void VBlankCB_TeachyTv(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

static void CB2_TeachyTv(void)
{
    RunTasks();
    AnimateSprites();
    BuildOamBuffer();
    DoScheduledBgTilemapCopiesToVram();
    UpdatePaletteFade();
}

static void DrawTile(u8 *dst, const u8 *tiles, u16 tile)
{
    const u8 *src = &tiles[(tile & 0x3FF) * TILE_SIZE_4BPP];

    for (u32 i = 0; i < 64; i++)
    {
        u32 x = (tile & (1 << 10)) ? 7 - i % 8 : i % 8;
        u32 y = (tile & (1 << 11)) ? 7 - i / 8 : i / 8;
        u32 pixel = (src[y * 4 + x / 2] >> ((x & 1) * 4)) & 0xF;

        if (pixel != 0)
        {
            dst[i / 2] &= ~(0xF << ((i & 1) * 4));
            dst[i / 2] |= pixel << ((i & 1) * 4);
        }
    }
}

// Draws the part of Route 1 on one background, with only the tiles and palettes it needs.
static void DrawMap(void)
{
    const struct MapLayout *layout = Overworld_GetMapHeaderByGroupAndId(MAP_GROUP(MAP_ROUTE1), MAP_NUM(MAP_ROUTE1))->mapLayout;
    const struct Tileset *tilesets[] = { layout->primaryTileset, layout->secondaryTileset };
    u8 *tiles = AllocZeroed(NUM_TILES_TOTAL * TILE_SIZE_4BPP);
    u16 *metatiles = AllocZeroed(MAP_W * MAP_H * sizeof(u16));
    u8 *tile = Alloc(TILE_SIZE_4BPP);
    u8 palettes[16];
    u32 numMetatiles = 0, numPalettes = 0;

    for (u32 i = 0; i < ARRAY_COUNT(tilesets); i++)
    {
        u8 *dst = tiles + i * NUM_TILES_IN_PRIMARY_FRLG * TILE_SIZE_4BPP;

        if (tilesets[i]->isCompressed)
            DecompressDataWithHeaderWram(tilesets[i]->tiles, dst);
        else
            CpuCopy32(tilesets[i]->tiles, dst, (i == 0 ? NUM_TILES_IN_PRIMARY_FRLG : NUM_TILES_TOTAL - NUM_TILES_IN_PRIMARY_FRLG) * TILE_SIZE_4BPP);
    }

    for (u32 i = 0; i < MAP_W * MAP_H; i++)
    {
        u32 x = i % MAP_W, y = i / MAP_W, id, palette;
        u32 metatile = layout->map[(y + MAP_Y) * layout->width + x + MAP_X] & MAPGRID_METATILE_ID_MASK;
        const u16 *entries = metatile < NUM_METATILES_IN_PRIMARY_FRLG
                           ? &tilesets[0]->metatiles[metatile * NUM_TILES_PER_METATILE]
                           : &tilesets[1]->metatiles[(metatile - NUM_METATILES_IN_PRIMARY_FRLG) * NUM_TILES_PER_METATILE];

        for (id = 0; id < numMetatiles && metatiles[id] != metatile; id++)
            ;
        for (u32 j = 0; j < 4; j++)
        {
            if (id == numMetatiles)
            {
                CpuFill32(0, tile, TILE_SIZE_4BPP);
                DrawTile(tile, tiles, entries[j]);
                DrawTile(tile, tiles, entries[j + 4]);
                CpuCopy32(tile, (void *)(BG_CHAR_ADDR(2) + (id * 4 + j) * TILE_SIZE_4BPP), TILE_SIZE_4BPP);
            }
            for (palette = 0; palette < numPalettes && palettes[palette] != entries[j] >> 12; palette++)
                ;
            if (palette == numPalettes)
            {
                palettes[numPalettes++] = entries[j] >> 12;
                LoadPalette(tilesets[(entries[j] >> 12) >= NUM_PALS_IN_PRIMARY_FRLG]->palettes[entries[j] >> 12], BG_PLTT_ID(15 - palette), PLTT_SIZE_4BPP);
            }
            sTv->mapTilemap[(y * 2 + j / 2) * 32 + x * 2 + j % 2] = (id * 4 + j) | ((15 - palette) << 12);
        }
        if (id == numMetatiles)
            metatiles[numMetatiles++] = metatile;
    }
    Free(tile);
    Free(metatiles);
    Free(tiles);
}

static void ResetMap(void)
{
    ChangeBgX(3, -0x1000, BG_COORD_SET);
    ChangeBgY(3, 0x2800, BG_COORD_SET);
    sTv->mapX = 0;
    sTv->mapY = 3;
}

static void ListMoveCursor(s32 item, bool8 onInit, struct ListMenu *list)
{
    if (!onInit)
        PlaySE(SE_SELECT);
}

static void ShowMenu(struct Task *task)
{
    bool32 hasTMs = gSaveBlock1Ptr->bag.TMsHMs[0].itemId != ITEM_NONE;

    gMultiuseListMenuTemplate = (struct ListMenuTemplate)
    {
        .items = hasTMs ? sLessons : sLessonsWithoutTMs,
        .moveCursorFunc = ListMoveCursor,
        .totalItems = hasTMs ? ARRAY_COUNT(sLessons) : ARRAY_COUNT(sLessonsWithoutTMs),
        .maxShowed = hasTMs ? 6 : ARRAY_COUNT(sLessonsWithoutTMs),
        .windowId = WIN_LIST,
        .item_X = 8,
        .upText_Y = hasTMs ? 6 : 14,
        .cursorPal = 1,
        .fillValue = 0,
        .cursorShadowPal = 2,
        .scrollMultiple = LIST_NO_MULTIPLE_SCROLL,
        .fontId = FONT_NORMAL,
        .cursorKind = CURSOR_BLACK_ARROW,
    };
    task->tListTask = ListMenuInit(&gMultiuseListMenuTemplate, sListScroll, sListRow);
    PutWindowTilemap(WIN_LIST);
    CopyWindowToVram(WIN_LIST, COPYWIN_FULL);
    sTv->arrowsTaskId = hasTMs ? AddScrollIndicatorArrowPair(&sScrollArrows, &sListScroll) : TASK_NONE;
    SetGpuReg(REG_OFFSET_WIN0H, WIN_RANGE(28, 212));
    SetGpuReg(REG_OFFSET_WIN0V, WIN_RANGE(12, 100));
}

static void HideMenu(struct Task *task)
{
    DestroyListMenuTask(task->tListTask, &sListScroll, &sListRow);
    if (sTv->arrowsTaskId != TASK_NONE)
        RemoveScrollIndicatorArrowPair(sTv->arrowsTaskId);
    ClearWindowTilemap(WIN_LIST);
    ScheduleBgCopyTilemapToVram(0);
    SetGpuReg(REG_OFFSET_WIN0H, 0);
    SetGpuReg(REG_OFFSET_WIN0V, 0);
}

static void PlaceHost(struct Task *task, s32 x, s32 y, u32 anim)
{
    struct Sprite *host = &gSprites[task->tHost];

    host->x2 = x;
    host->y2 = y;
    host->invisible = FALSE;
    StartSpriteAnim(host, anim);
}

static void SpriteCB_Grass(struct Sprite *sprite)
{
    struct Task *task = &gTasks[sprite->data[0]];
    struct Sprite *host = &gSprites[task->tHost];
    s32 x, y;

    if (sTv->noGrass)
    {
        DestroySprite(sprite);
        return;
    }
    sprite->subspriteMode = SUBSPRITES_ON;
    sprite->x2 += task->tGrassX;
    sprite->y2 += task->tGrassY;
    if (sprite->animEnded)
    {
        x = sprite->x2 - host->x2;
        y = sprite->y2 - host->y2;
        sprite->subpriority = 0;
        if (x < -15 || x > 15 || y <= -16 || y >= 24)
            DestroySprite(sprite);
    }
}

static void TryRustleGrass(u32 taskId, s32 x, s32 y, bool32 still)
{
    u32 spriteId, row = y / 16 + sTv->mapY, column = (x - 16) / 16 + sTv->mapX;

    if (sTv->noGrass || x < 16 || y < 0 || row >= MAP_H || !(sGrassRows[row] & (1 << column)))
        return;
    spriteId = CreateSprite(gFieldEffectObjectTemplatePointers[FLDEFFOBJ_TALL_GRASS], 0, 0, 0);
    if (spriteId == MAX_SPRITES)
        return;
    gSprites[spriteId].x2 = x;
    gSprites[spriteId].y2 = y + 8;
    gSprites[spriteId].callback = SpriteCB_Grass;
    gSprites[spriteId].data[0] = taskId;
    if (still)
    {
        SeekSpriteAnim(&gSprites[spriteId], 4);
        gSprites[spriteId].oam.priority = 2;
    }
    else
    {
        SetSubspriteTables(&gSprites[spriteId], sGrassSubspriteTable);
    }
}

static void DrawNoise(void)
{
    for (u32 y = 1; y <= 12; y++)
    {
        for (u32 x = 2; x <= 27; x++)
            sTv->screenTilemap[y * 32 + x] = ((Random() & 3) << 10) + 0x301F;
    }
    ScheduleBgCopyTilemapToVram(2);
}

static void Say(const u8 *text)
{
    gTextFlags.autoScroll = FALSE;
    gTextFlags.canABSpeedUpPrint = TRUE;
    FillWindowPixelBuffer(WIN_TEXT, PIXEL_FILL(12));
    AddTextPrinterParameterized2(WIN_TEXT, FONT_NORMAL, text, GetPlayerTextSpeedDelay(), NULL, 1, 12, 3);
}

static void ClearText(void)
{
    FillWindowPixelBuffer(WIN_TEXT, PIXEL_FILL(12));
    CopyWindowToVram(WIN_TEXT, COPYWIN_GFX);
}

static void CB2_InitTeachyTv(void)
{
    struct Task *task;

    switch (gMain.state)
    {
    case 0:
        SetVBlankCallback(NULL);
        SetGpuReg(REG_OFFSET_DISPCNT, 0);
        DmaClearLarge16(3, (void *)VRAM, VRAM_SIZE, 0x1000);
        DmaClear32(3, OAM, OAM_SIZE);
        ScanlineEffect_Stop();
        ResetTasks();
        ResetSpriteData();
        ResetPaletteFade();
        FreeAllSpritePalettes();
        gReservedSpritePaletteCount = 0;
        ClearScheduledBgCopiesToVram();
        ResetTempTileDataBuffers();
        sTv = AllocZeroed(sizeof(*sTv));
        ResetBgsAndClearDma3BusyFlags(0);
        InitBgsFromTemplates(0, sBgTemplates, ARRAY_COUNT(sBgTemplates));
        SetBgTilemapBuffer(1, sTv->frameTilemap);
        SetBgTilemapBuffer(2, sTv->screenTilemap);
        SetBgTilemapBuffer(3, sTv->mapTilemap);
        for (u32 bg = 0; bg < 3; bg++)
        {
            ChangeBgX(bg, 0, BG_COORD_SET);
            ChangeBgY(bg, 0, BG_COORD_SET);
        }
        ResetMap();
        DecompressAndCopyTileDataToVram(1, sTiles, 0, 0, 0);
        CpuCopy16(sFrameTilemap, sTv->frameTilemap, BG_SCREEN_SIZE);
        CpuCopy16(sTitleTilemap, sTv->titleTilemap, BG_SCREEN_SIZE);
        LoadPalette(sPalettes, BG_PLTT_ID(0), sizeof(sPalettes));
        LoadSpritePalette(&gSpritePalette_GeneralFieldEffect1);
        DrawMap();
        gMain.state++;
        break;
    case 1:
        if (FreeTempTileDataBuffersIfPossible())
            break;
        InitWindows(sWindowTemplates);
        DeactivateAllTextPrinters();
        ClearText();
        PutWindowTilemap(WIN_TEXT);
        SetGpuReg(REG_OFFSET_WININ, 0x3F);
        SetGpuReg(REG_OFFSET_WINOUT, 0x1F);
        SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT1_BG2 | BLDCNT_TGT1_BG3 | BLDCNT_EFFECT_DARKEN);
        SetGpuReg(REG_OFFSET_BLDY, 5);
        SetGpuReg(REG_OFFSET_WIN0H, 0);
        SetGpuReg(REG_OFFSET_WIN0V, 0);
        task = &gTasks[CreateTask(sMode == TV_AFTER_LESSON ? Task_AfterLesson : Task_Menu, 0)];
        task->tHost = CreateObjectGraphicsSprite(OBJ_EVENT_GFX_TEACHY_TV_HOST, SpriteCallbackDummy, 0, 0, 8);
        gSprites[task->tHost].oam.priority = 2;
        gSprites[task->tHost].invisible = TRUE;
        if (sMode == TV_AFTER_LESSON)
        {
            PlaceHost(task, 120, 56, ANIM_STD_FACE_SOUTH);
            if (sLesson <= LESSON_CATCHING)
            {
                ChangeBgX(3, 0x3000, BG_COORD_ADD);
                ChangeBgY(3, 0x3000, BG_COORD_SUB);
                sTv->mapX += 3;
                sTv->mapY -= 3;
            }
            else
            {
                TryRustleGrass(task - gTasks, 120, 56, TRUE);
            }
        }
        else
        {
            ShowMenu(task);
            PlayNewMapMusic(MUS_RG_TEACHY_TV_MENU);
        }
        for (u32 bg = 0; bg < 4; bg++)
        {
            ShowBg(bg);
            ScheduleBgCopyTilemapToVram(bg);
        }
        BlendPalettes(PALETTES_ALL, 16, RGB_BLACK);
        BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
        SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_OBJ_1D_MAP | DISPCNT_OBJ_ON | DISPCNT_BG_ALL_ON | DISPCNT_WIN0_ON);
        SetVBlankCallback(VBlankCB_TeachyTv);
        SetMainCallback2(CB2_TeachyTv);
        break;
    }
}

static void FreeTv(void)
{
    FreeAllWindowBuffers();
    FREE_AND_SET_NULL(sTv);
}

static void Task_Close(u8 taskId)
{
    if (gPaletteFade.active)
        return;
    FreeTv();
    DestroyTask(taskId);
    Overworld_PlaySpecialMapMusic();
    SetMainCallback2(sExitCallback);
}

static void Task_Menu(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    s32 input;

    DrawNoise();
    if (gPaletteFade.active)
        return;
    input = ListMenu_ProcessInput(task->tListTask);
    ListMenuGetScrollAndRow(task->tListTask, &sListScroll, &sListRow);
    if (JOY_NEW(SELECT_BUTTON) && sExitCallback == CB2_ReturnToField)
        input = LIST_CANCEL;
    if (input == LIST_NOTHING_CHOSEN)
        return;
    PlaySE(SE_SELECT);
    if (input == LIST_CANCEL)
    {
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
        task->func = Task_Close;
        return;
    }
    sLesson = input;
    HideMenu(task);
    task->tTimer = task->tStep = 0;
    task->func = Task_Lesson;
}

static void AddLessonMon(const struct LessonMon *lessonMon)
{
    enum BattleTrainer trainer = lessonMon->side == B_SIDE_PLAYER ? B_TRAINER_PLAYER : B_TRAINER_OPPONENT_A;
    struct Pokemon *mon = &gParties[trainer][gPartiesCount[trainer]++];

    CreateMonWithIVs(mon, lessonMon->species, lessonMon->level, GetMonPersonality(lessonMon->species, MON_MALE, lessonMon->nature, 0), OTID_STRUCT_PLAYER_ID, 0);
    for (u32 i = 0; i < MAX_MON_MOVES; i++)
        SetMonMoveSlot(mon, lessonMon->moves[i], i);
}

static void StartLesson(void)
{
    sLeaveLesson = FALSE;
    sKeyTimer = sKeyId = sVoiceId = sVoiceState = 0;
    sBackup = Alloc(sizeof(*sBackup));
    sBackup->bag = gSaveBlock1Ptr->bag;
    sBackup->bagPosition = gBagPosition;
    sBackup->registeredItem = gSaveBlock1Ptr->registeredItem;
    CpuFill32(0, &gSaveBlock1Ptr->bag, sizeof(gSaveBlock1Ptr->bag));
    ResetBagScrollPositions();
    AddBagItem(ITEM_POTION, 1);
    AddBagItem(ITEM_ANTIDOTE, 1);
    AddBagItem(ITEM_TEACHY_TV, 1);
    AddBagItem(ITEM_POKE_BALL, 5);
    AddBagItem(ITEM_GREAT_BALL, 1);
    AddBagItem(ITEM_NEST_BALL, 1);
    AddBagItem(ITEM_TM_FOCUS_PUNCH, 1);
    AddBagItem(ITEM_TM_WATER_PULSE, 1);
    AddBagItem(ITEM_TM_BULLET_SEED, 1);
    AddBagItem(ITEM_TM_FLAMETHROWER, 1);
}

static void CB2_ReturnToTeachyTv(void)
{
    gSaveBlock1Ptr->bag = sBackup->bag;
    gBagPosition = sBackup->bagPosition;
    gSaveBlock1Ptr->registeredItem = sBackup->registeredItem;
    FREE_AND_SET_NULL(sBackup);
    if (sLesson <= LESSON_CATCHING)
    {
        LoadPlayerParty();
        ZeroEnemyPartyMons();
        gBattleTypeFlags = 0;
    }
    sMode = sLeaveLesson ? TV_MENU : TV_AFTER_LESSON;
    if (!sLeaveLesson && sLesson <= LESSON_CATCHING)
        PlayNewMapMusic(MUS_RG_FOLLOW_ME);
    SetMainCallback2(CB2_InitTeachyTv);
}

// Starting a battle empties the heap, so what the player had is put away after it.
static void CB2_StartDemonstrationBattle(void)
{
    CB2_InitBattle();
    StartLesson();
}

static void Task_StartBattle(u8 taskId)
{
    if (gTasks[taskId].tTimer == 0)
    {
        BattleTransition_StartOnField(gTasks[taskId].tTransition);
        gTasks[taskId].tTimer++;
    }
    else if (IsBattleTransitionDone())
    {
        DestroyTask(taskId);
        SetMainCallback2(CB2_StartDemonstrationBattle);
    }
}

static void Task_OpenBag(u8 taskId)
{
    if (gPaletteFade.active)
        return;
    FreeTv();
    DestroyTask(taskId);
    StartLesson();
    GoToBagMenu(ITEMMENULOCATION_FIELD, sLesson == LESSON_TMS ? POCKET_TM_HM : POCKET_KEY_ITEMS, CB2_ReturnToTeachyTv);
}

static void StartDemonstration(struct Task *task)
{
    if (sLesson > LESSON_CATCHING)
    {
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
        task->func = Task_OpenBag;
        return;
    }
    FreeTv();
    SavePlayerParty();
    ZeroPlayerPartyMons();
    ZeroEnemyPartyMons();
    for (u32 i = 0; i < ARRAY_COUNT(sLessonMons[0]) && sLessonMons[sLesson][i].species != SPECIES_NONE; i++)
        AddLessonMon(&sLessonMons[sLesson][i]);
    gMain.savedCallback = CB2_ReturnToTeachyTv;
    gBattleTypeFlags = BATTLE_TYPE_POKEDUDE | BATTLE_TYPE_CATCH_TUTORIAL;
    gBattleEnvironment = BATTLE_ENVIRONMENT_GRASS;
    PlayMapChosenOrBattleBGM(0);
    task->tTransition = sLesson == LESSON_BATTLE ? B_TRANSITION_WHITE_BARS_FADE : B_TRANSITION_SLICE;
    task->tTimer = 0;
    task->func = Task_StartBattle;
}

static void EraseEnd(void)
{
    FillBgTilemapBufferRect_Palette0(1, 0, 20, 10, 8, 2);
    ScheduleBgCopyTilemapToVram(1);
}

enum
{
    STEP_NOISE, STEP_TITLE, STEP_WALK_IN, STEP_WAIT_HELLO, STEP_SAY_BEFORE, STEP_WAIT_BEFORE, STEP_KEY_BEFORE,
    STEP_WALK_UP, STEP_WALK_RIGHT, STEP_DEMONSTRATION, STEP_SAY_AFTER, STEP_WAIT_AFTER, STEP_KEY_AFTER,
    STEP_WALK_OUT, STEP_END, STEP_TO_MENU,
};

static void NextStep(struct Task *task)
{
    task->tTimer = 0;
    task->tStep++;
}

static void Task_Lesson(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    struct Sprite *host = &gSprites[task->tHost];

    if (JOY_NEW(B_BUTTON) && task->tStep != STEP_TO_MENU)
    {
        sTv->noGrass = TRUE;
        host->invisible = TRUE;
        DeactivateAllTextPrinters();
        ClearText();
        EraseEnd();
        task->tTimer = 0;
        task->tStep = STEP_TO_MENU;
        return;
    }

    switch (task->tStep)
    {
    case STEP_NOISE:
        DrawNoise();
        if (++task->tTimer >= 64)
        {
            CpuCopy16(sTv->titleTilemap, sTv->screenTilemap, BG_SCREEN_SIZE);
            ScheduleBgCopyTilemapToVram(2);
            PlaceHost(task, 8, 56, ANIM_STD_GO_EAST);
            PlayNewMapMusic(MUS_RG_FOLLOW_ME);
            NextStep(task);
        }
        break;
    case STEP_TITLE:
        if (++task->tTimer == 134)
        {
            FillBgTilemapBufferRect_Palette0(2, 0, 2, 1, 26, 12);
            ScheduleBgCopyTilemapToVram(2);
            NextStep(task);
        }
        break;
    case STEP_WALK_IN:
        if (task->tTimer < 35)
        {
            task->tTimer++;
        }
        else if (host->x2 == 120)
        {
            StartSpriteAnim(host, ANIM_STD_FACE_SOUTH);
            Say(sText_Hello);
            NextStep(task);
        }
        else
        {
            host->x2++;
        }
        break;
    case STEP_WAIT_HELLO:
    case STEP_WAIT_BEFORE:
    case STEP_WAIT_AFTER:
        if (!RunTextPrintersRetIsActive(WIN_TEXT))
            NextStep(task);
        break;
    case STEP_SAY_BEFORE:
        Say(sTextBefore[sLesson]);
        NextStep(task);
        break;
    case STEP_KEY_BEFORE:
    case STEP_KEY_AFTER:
        if (!JOY_NEW(A_BUTTON))
            break;
        ClearText();
        NextStep(task);
        if (task->tStep == STEP_WALK_UP)
        {
            if (sLesson > LESSON_CATCHING)
            {
                task->tStep = STEP_DEMONSTRATION;
                break;
            }
            StartSpriteAnim(host, ANIM_STD_GO_NORTH);
            task->tGrassX = 0;
            task->tGrassY = 1;
        }
        else
        {
            StartSpriteAnim(host, ANIM_STD_GO_WEST);
            task->tGrassX = task->tGrassY = 0;
            TryRustleGrass(taskId, host->x2, host->y2, FALSE);
        }
        break;
    case STEP_WALK_UP:
        ChangeBgY(3, 0x100, BG_COORD_SUB);
        if (++task->tTimer % 16 == 0)
        {
            sTv->mapY--;
            TryRustleGrass(taskId, host->x2, host->y2, FALSE);
        }
        if (task->tTimer == 48)
        {
            StartSpriteAnim(host, ANIM_STD_GO_EAST);
            task->tGrassX = -1;
            task->tGrassY = 0;
            NextStep(task);
        }
        break;
    case STEP_WALK_RIGHT:
        ChangeBgX(3, 0x100, BG_COORD_ADD);
        if (++task->tTimer % 16 == 0)
            sTv->mapX++;
        if ((task->tTimer + 8) % 16 == 0)
            TryRustleGrass(taskId, host->x2 + 8, host->y2, FALSE);
        if (task->tTimer == 48)
        {
            StartSpriteAnim(host, ANIM_STD_FACE_EAST);
            task->tGrassX = 0;
            NextStep(task);
        }
        break;
    case STEP_DEMONSTRATION:
        StartDemonstration(task);
        break;
    case STEP_SAY_AFTER:
        Say(sTextAfter[sLesson]);
        NextStep(task);
        break;
    case STEP_WALK_OUT:
        if (host->x2 % 16 == 0)
            TryRustleGrass(taskId, host->x2 - 8, host->y2, FALSE);
        if (host->x2 == 8)
            NextStep(task);
        else
            host->x2--;
        break;
    case STEP_END:
        if (task->tTimer == 0)
        {
            CopyToBgTilemapBufferRect(1, sEndTilemap, 20, 10, 8, 2);
            ScheduleBgCopyTilemapToVram(1);
        }
        if (++task->tTimer > 126)
        {
            EraseEnd();
            NextStep(task);
        }
        break;
    case STEP_TO_MENU:
        if (task->tTimer == 0)
            PlayNewMapMusic(MUS_RG_TEACHY_TV_MENU);
        DrawNoise();
        if (++task->tTimer >= 64)
        {
            host->invisible = TRUE;
            sTv->noGrass = FALSE;
            ResetMap();
            ShowMenu(task);
            task->func = Task_Menu;
        }
        break;
    }
}

static void Task_AfterLesson(u8 taskId)
{
    if (!gPaletteFade.active)
    {
        gTasks[taskId].tStep = STEP_SAY_AFTER;
        gTasks[taskId].func = Task_Lesson;
    }
}

// The demonstrations

static const struct LessonTurn *GetLessonTurn(void)
{
    return &sLessonTurns[sLesson][min(gBattleResults.battleTurnCounter, ARRAY_COUNT(sLessonTurns[0]) - 1)];
}

u32 TeachyTvGetFoeMoveSlot(void)
{
    return GetLessonTurn()->foeMoveSlot;
}

static u16 GetCursorKey(u32 cursor, u32 target)
{
    if ((cursor ^ target) & 1)
        return (target & 1) ? DPAD_RIGHT : DPAD_LEFT;
    if ((cursor ^ target) & 2)
        return (target & 2) ? DPAD_DOWN : DPAD_UP;
    return A_BUTTON;
}

static u16 GetBattleKey(void)
{
    const struct LessonTurn *turn = GetLessonTurn();

    if (!gMain.inBattle)
        return 0;
    if (gMain.callback2 == BattleMainCB2)
    {
        u32 command = gBattleResources->bufferA[B_BATTLER_0][0];
        bool32 choosesAction = command == CONTROLLER_CHOOSEACTION && gBattle_BG0_Y == DISPLAY_HEIGHT;
        bool32 choosesMove = command == CONTROLLER_CHOOSEMOVE && gBattle_BG0_Y == DISPLAY_HEIGHT * 2;

        if (!(gBattleControllerExecFlags & (1u << B_BATTLER_0)) || (!choosesAction && !choosesMove))
        {
            sKeyTimer = 0;
            return 0;
        }
        if (++sKeyTimer < KEY_DELAY)
            return 0;
        sKeyTimer = 0;
        return choosesAction ? GetCursorKey(gActionSelectionCursor[B_BATTLER_0], turn->action) : GetCursorKey(gMoveSelectionCursor[B_BATTLER_0], turn->arg);
    }

    if (gPaletteFade.active || ++sKeyTimer < BAG_KEY_DELAY)
        return 0;
    sKeyTimer = 0;
    if (gMain.callback2 == CB2_BagMenuRun)
    {
        if (gBagPosition.pocket != turn->arg)
            return DPAD_RIGHT;
        if (gBagPosition.cursorPosition[turn->arg] != turn->item)
            return DPAD_DOWN;
    }
    else if (turn->action == B_ACTION_SWITCH && FuncIsActiveTask(Task_HandleChooseMonInput) && gPartyMenu.slotId != turn->arg)
    {
        return DPAD_DOWN;
    }
    return A_BUTTON;
}

u16 TeachyTvFilterKeys(u16 keys)
{
    const u16 softReset = A_BUTTON | B_BUTTON | START_BUTTON | SELECT_BUTTON;

    if (sBackup == NULL || (keys & softReset) == softReset)
        return keys;

    if (sLesson <= LESSON_CATCHING)
    {
        if (gMain.callback2 == BattleMainCB2 && (keys & B_BUTTON))
            sLeaveLesson = TRUE;
        if (sVoiceState != 0)
            return keys & (A_BUTTON | B_BUTTON);
        return (gMain.callback2 == BattleMainCB2 ? keys & B_BUTTON : 0) | GetBattleKey();
    }

    if (keys & B_BUTTON)
        sLeaveLesson = TRUE;
    if (gMain.callback2 != CB2_BagMenuRun || gPaletteFade.active || ++sKeyTimer < (sLeaveLesson ? 16 : BAG_KEY_DELAY))
        return 0;
    sKeyTimer = 0;
    if (sLeaveLesson)
        return B_BUTTON;
    if (sLesson == LESSON_TMS)
        return sTMsKeys[min(sKeyId++, ARRAY_COUNT(sTMsKeys) - 1)];
    return sRegisterKeys[min(sKeyId++, ARRAY_COUNT(sRegisterKeys) - 1)];
}

static bool32 IsVoiceoverFor(const struct Voiceover *voice, enum BattlerId battler)
{
    const u8 *buffer = gBattleResources->bufferA[battler];
    u32 stringId = buffer[2] | (buffer[3] << 8);

    if (buffer[0] != voice->command)
        return FALSE;
    if (voice->command != CONTROLLER_PRINTSTRING)
        return IsOnPlayerSide(battler);
    return stringId == voice->stringId && (stringId != STRINGID_USEDMOVE || !IsOnPlayerSide(battler));
}

// Called before a controller takes a command. TRUE while the POKé DUDE talks, and the command waits.
bool32 TeachyTvShowVoiceover(enum BattlerId battler)
{
    const struct Voiceover *voice;
    u32 pals = (1u << (sVoicePals[0] + 16)) | (1u << (sVoicePals[1] + 16));

    if (sBackup == NULL || !HasAnyBattleFlags(BATTLE_TYPE_POKEDUDE) || !(gBattleControllerExecFlags & (1u << battler)))
        return FALSE;
    voice = &sVoiceovers[sLesson][sVoiceId];
    if (!IsVoiceoverFor(voice, battler))
        return FALSE;
    if (voice->text == NULL)
    {
        sVoiceId++;
        return FALSE;
    }
    if (gPaletteFade.active)
        return TRUE;

    switch (sVoiceState++)
    {
    case 0:
        if (voice->showHealthbox)
            LoadHealthboxPalsForLevelUp(&sVoicePals[0], &sVoicePals[1], battler);
        BeginNormalPaletteFade(VOICE_PALETTES, 4, 0, 8, RGB_BLACK);
        break;
    case 1:
        if (voice->showHealthbox)
            BeginNormalPaletteFade(pals, 4, 8, 0, RGB_BLACK);
        break;
    case 2:
        sVoiceBgY = gBattle_BG0_Y;
        gBattle_BG0_Y = 0;
        BtlCtrl_DrawVoiceoverMessageFrame();
        BattleStringExpandPlaceholdersToDisplayedString(voice->text);
        BattlePutTextOnWindow(gDisplayedStringBattle, B_WIN_OAK_OLD_MAN);
        break;
    case 3:
        if (IsTextPrinterActiveOnWindow(B_WIN_OAK_OLD_MAN) || !JOY_NEW(A_BUTTON))
        {
            sVoiceState = 3;
            break;
        }
        PlaySE(SE_SELECT);
        if (voice->showHealthbox)
            BeginNormalPaletteFade(pals, 4, 0, 8, RGB_BLACK);
        break;
    case 4:
        BeginNormalPaletteFade(VOICE_PALETTES, 4, 8, 0, RGB_BLACK);
        break;
    case 5:
        if (voice->stringId == STRINGID_PKMNGAINEDEXP)
        {
            BattleStopLowHpSound();
            PlayBGM(MUS_VICTORY_WILD);
        }
        if (voice->showHealthbox)
            FreeHealthboxPalsForLevelUp(battler);
        BtlCtrl_RemoveVoiceoverMessageFrame();
        gBattle_BG0_Y = sVoiceBgY;
        sVoiceState = 0;
        sVoiceId++;
        break;
    }
    return TRUE;
}

#endif // IS_FRLG
