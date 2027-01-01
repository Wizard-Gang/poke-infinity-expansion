// The Plaza desks. The map's scripts run them on the game's own screens: the shop
// list, the party screen, the move relearner, the naming screen and the script
// lists. Those screens edit the party, and PlazaKeep copies the result into the save.
#include "data.h"
#include "battle_z_move.h"
#include "field_message_box.h"
#include "field_weather.h"
#include "line_break.h"
#include "list_menu.h"
#include "main.h"
#include "malloc.h"
#include "menu.h"
#include "move_relearner.h"
#include "naming_screen.h"
#include "overworld.h"
#include "party_menu.h"
#include "pokemon_icon.h"
#include "random.h"
#include "script_menu.h"
#include "shop.h"
#include "sound.h"
#include "sprite.h"
#include "task.h"
#include "window.h"
#include "constants/script_menu.h"
#include "constants/songs.h"

static EWRAM_DATA u8 sTeamName[PLAZA_NAME] = {0};
static EWRAM_DATA u8 sTeamWindow = 0;
static EWRAM_DATA u8 sTeamIcons[PARTY_SIZE] = {0};

static u32 RentalSet(u32 personality)
{
    return personality / NUM_NATURES - 0x10203000 / NUM_NATURES;
}

static bool32 ReadRental(struct Pokemon *mon, struct Rental *r)
{
    memset(r, 0, sizeof(*r));
    u32 set = RentalSet(GetMonData(mon, MON_DATA_PERSONALITY));
    if (set >= ARRAY_COUNT(gPlazaSets) || GetMonData(mon, MON_DATA_SPECIES) != gPlazaSpecies[set])
        return FALSE;
    r->set = set;
    r->item = GetMonData(mon, MON_DATA_HELD_ITEM);
    r->nature = GetMonData(mon, MON_DATA_HIDDEN_NATURE);
    r->ability = GetMonData(mon, MON_DATA_ABILITY_NUM);
    for (u32 i = 0; i < NUM_STATS; i++)
    {
        r->ev[i] = GetMonData(mon, MON_DATA_HP_EV + i);
        r->iv[i] = GetMonData(mon, MON_DATA_HP_IV + i);
    }
    for (u32 i = 0; i < MAX_MON_MOVES; i++)
        r->moves[i] = GetMonData(mon, MON_DATA_MOVE1 + i);
    return PlazaValid(r);
}

// Keep what a party screen changed: items, natures, moves, abilities and order.
// PlazaRecover needs each rental's personality to match its nature, so a changed
// one is rebuilt. An impossible party goes back to the kept team.
void PlazaKeep(void)
{
    struct Rental mons[PARTY_SIZE];
    bool32 valid = TRUE;

    if (!PLAZA.active || PlazaBusy() || COUNT != PARTY_SIZE)
        return;
    for (u32 i = 0; i < PARTY_SIZE; i++)
        valid &= ReadRental(&PARTY[i], &mons[i]);
    if (valid && memcmp(mons, PLAZA.current.mons, sizeof(mons)) == 0)
        return;
    if (valid)
    {
        memcpy(PLAZA.current.mons, mons, sizeof(mons));
        PLAZA.dirty = TRUE;
    }
    for (u32 i = 0; i < PARTY_SIZE; i++)
        PlazaCreate(&PARTY[i], &PLAZA.current.mons[i]);
}

static void SetRental(u32 slot, const struct Rental *r)
{
    if (PlazaBusy() || slot >= PARTY_SIZE || !PlazaValid(r) || memcmp(r, &PLAZA.current.mons[slot], sizeof(*r)) == 0)
        return;
    PLAZA.current.mons[slot] = *r;
    PLAZA.dirty = TRUE;
    PlazaCreate(&PARTY[slot], r);
}

// Item counters

static u32 GearGroup(u32 item)
{
    switch (GetItemHoldEffect(item))
    {
    case HOLD_EFFECT_TYPE_POWER:
    case HOLD_EFFECT_PLATE:
        return 2;
    case HOLD_EFFECT_LIGHT_BALL:
    case HOLD_EFFECT_LEEK:
    case HOLD_EFFECT_THICK_CLUB:
    case HOLD_EFFECT_LUCKY_PUNCH:
    case HOLD_EFFECT_METAL_POWDER:
    case HOLD_EFFECT_QUICK_POWDER:
    case HOLD_EFFECT_DEEP_SEA_SCALE:
    case HOLD_EFFECT_DEEP_SEA_TOOTH:
    case HOLD_EFFECT_DRIVE:
    case HOLD_EFFECT_MEMORY:
    case HOLD_EFFECT_PRIMAL_ORB:
    case HOLD_EFFECT_SOUL_DEW:
    case HOLD_EFFECT_ADAMANT_ORB:
    case HOLD_EFFECT_LUSTROUS_ORB:
    case HOLD_EFFECT_GRISEOUS_ORB:
    case HOLD_EFFECT_OGERPON_MASK:
        return 3;
    case HOLD_EFFECT_CHOICE_BAND:
    case HOLD_EFFECT_CHOICE_SPECS:
    case HOLD_EFFECT_CHOICE_SCARF:
    case HOLD_EFFECT_LIFE_ORB:
    case HOLD_EFFECT_EXPERT_BELT:
    case HOLD_EFFECT_MUSCLE_BAND:
    case HOLD_EFFECT_WISE_GLASSES:
    case HOLD_EFFECT_SCOPE_LENS:
    case HOLD_EFFECT_WIDE_LENS:
    case HOLD_EFFECT_ZOOM_LENS:
    case HOLD_EFFECT_METRONOME:
    case HOLD_EFFECT_PUNCHING_GLOVE:
    case HOLD_EFFECT_LOADED_DICE:
    case HOLD_EFFECT_QUICK_CLAW:
    case HOLD_EFFECT_FLINCH:
    case HOLD_EFFECT_BERSERK_GENE:
    case HOLD_EFFECT_GRIP_CLAW:
    case HOLD_EFFECT_BINDING_BAND:
        return 0;
    default:
        return 1;
    }
}

static u32 BerryGroup(u32 item)
{
    switch (GetItemHoldEffect(item))
    {
    case HOLD_EFFECT_RESIST_BERRY:
        return 1;
    case HOLD_EFFECT_ATTACK_UP:
    case HOLD_EFFECT_DEFENSE_UP:
    case HOLD_EFFECT_SPEED_UP:
    case HOLD_EFFECT_SP_ATTACK_UP:
    case HOLD_EFFECT_SP_DEFENSE_UP:
    case HOLD_EFFECT_CRITICAL_UP:
    case HOLD_EFFECT_RANDOM_STAT_UP:
    case HOLD_EFFECT_MICLE_BERRY:
    case HOLD_EFFECT_CUSTAP_BERRY:
    case HOLD_EFFECT_JABOCA_BERRY:
    case HOLD_EFFECT_ROWAP_BERRY:
    case HOLD_EFFECT_KEE_BERRY:
    case HOLD_EFFECT_MARANGA_BERRY:
        return 2;
    default:
        return 0;
    }
}

static bool32 InGroup(u32 counter, u32 group, u32 item)
{
    switch (counter)
    {
    case PLAZA_DESK_GEAR: return GearGroup(item) == group;
    case PLAZA_DESK_BERRIES: return BerryGroup(item) == group;
    case PLAZA_DESK_SUPPLIES: return (GetItemHoldEffect(item) != HOLD_EFFECT_GEMS) == group;
    default: return TRUE;
    }
}

// Whether a Mega Stone, a Z-Crystal or a TM does anything for this rental.
bool32 PlazaItemSuits(struct Pokemon *mon, enum Item item)
{
    enum Species species = GetMonData(mon, MON_DATA_SPECIES);
    if (GetItemPocket(item) == POCKET_TM_HM)
        return CanLearnTeachableMove(species, GetItemTMHMMoveId(item));
    switch (GetItemHoldEffect(item))
    {
    case HOLD_EFFECT_MEGA_STONE:
        for (const struct FormChange *c = GetSpeciesFormChanges(species); c && c->method != FORM_CHANGE_TERMINATOR; c++)
            if (c->method == FORM_CHANGE_BATTLE_MEGA_EVOLUTION_ITEM && c->param1 == item)
                return TRUE;
        return FALSE;
    case HOLD_EFFECT_Z_CRYSTAL:
        for (u32 i = 0; i < MAX_MON_MOVES; i++)
        {
            enum Move move = GetMonData(mon, MON_DATA_MOVE1 + i);
            if ((item <= ITEM_FAIRIUM_Z && GetMoveType(move) == GetItemSecondaryId(item)) || GetSignatureZMove(move, species, item))
                return TRUE;
        }
        return FALSE;
    default:
        return TRUE;
    }
}

static bool32 SuitsParty(enum Item item)
{
    for (u32 i = 0; i < PARTY_SIZE; i++)
        if (PlazaItemSuits(&PARTY[i], item))
            return TRUE;
    return FALSE;
}

static const u8 *StockName(enum Item item)
{
    return GetItemPocket(item) == POCKET_TM_HM ? GetMoveName(GetItemTMHMMoveId(item)) : GetItemName(item);
}

// The stock of one counter, ending in ITEM_NONE. Mints stay in stat order.
static u32 Stock(u32 counter, u32 group, u16 *items)
{
    u32 count = 0;
    for (u32 item = 1; item < ITEMS_COUNT; item++)
    {
        bool32 sold;
        if (counter == PLAZA_DESK_NATURES)
            sold = item >= ITEM_LONELY_MINT && item <= ITEM_SERIOUS_MINT;
        else if (counter == PLAZA_DESK_TMS)
            sold = GetItemPocket(item) == POCKET_TM_HM && GetItemTMHMIndex(item) <= NUM_TECHNICAL_MACHINES && GetItemTMHMMoveId(item);
        else
            sold = Counter(item) == counter;
        if (!sold || !InGroup(counter, group, item) || !SuitsParty(item))
            continue;
        u32 at = count++;
        if (counter != PLAZA_DESK_NATURES)
            for (; at && StringCompare(StockName(item), StockName(items[at - 1])) < 0; at--)
                items[at] = items[at - 1];
        items[at] = item;
    }
    items[count] = ITEM_NONE;
    return count;
}

// VAR_0x8004 is the counter and VAR_0x8005 its group.
void PlazaShop(void)
{
    u16 *items = Alloc((ITEMS_COUNT + 1) * sizeof(u16));
    Stock(gSpecialVar_0x8004, gSpecialVar_0x8005, items);
    CreateVendorMenu(items, CB2_ChooseMonForVendorItem);
}

// Move Master: every legal move the rental does not know yet.
u32 PlazaMoves(struct BoxPokemon *mon, u16 *moves)
{
    u32 count = 0, set = RentalSet(GetBoxMonData(mon, MON_DATA_PERSONALITY));
    if (set >= ARRAY_COUNT(gPlazaSets))
        return 0;
    for (u32 move = 1; move < MOVES_COUNT && count < MAX_RELEARNER_MOVES; move++)
        if (LegalMove(set, move) && !BoxMonKnowsMove(mon, move))
            moves[count++] = move;
    return count;
}

// Script lists. MultichoiceDynamic frees each name.
static void Push(const u8 *name, u32 id)
{
    u8 *text = Alloc(32);
    StringCopy(text, name);
    MultichoiceDynamic_PushElement((struct ListMenuItem){text, id});
}

static enum Ability RentalAbility(u32 slot)
{
    return GetSpeciesAbility(gPlazaSpecies[PLAZA.current.mons[gSpecialVar_0x8004].set], slot);
}

// VAR_0x8004 is the rental. VAR_RESULT becomes its current ability slot.
void PlazaPushAbilities(void)
{
    for (u32 i = 0; i < NUM_ABILITY_SLOTS; i++)
    {
        bool32 listed = RentalAbility(i) != ABILITY_NONE;
        for (u32 j = 0; j < i; j++)
            if (RentalAbility(j) == RentalAbility(i))
                listed = FALSE;
        if (listed)
            Push(gAbilitiesInfo[RentalAbility(i)].name, i);
    }
    gSpecialVar_Result = PLAZA.current.mons[gSpecialVar_0x8004].ability;
}

static void Say(const u8 *text)
{
    DrawDialogueFrame(0, FALSE);
    AddTextPrinterParameterized2(0, FONT_NORMAL, text, TEXT_SKIP_DRAW, NULL, TEXT_COLOR_DARK_GRAY, TEXT_COLOR_WHITE, TEXT_COLOR_LIGHT_GRAY);
    CopyWindowToVram(0, COPYWIN_FULL);
}

void PlazaAbilityList_OnSelectionChanged(struct DynamicListMenuEventArgs *args)
{
    if ((u32)args->selectedItem < NUM_ABILITY_SLOTS)
        Say(gAbilitiesInfo[RentalAbility(args->selectedItem)].description);
}

void PlazaSetAbility(void)
{
    struct Rental r = PLAZA.current.mons[gSpecialVar_0x8004];
    r.ability = gSpecialVar_Result;
    SetRental(gSpecialVar_0x8004, &r);
}

void PlazaPushRentals(void)
{
    u16 species[ARRAY_COUNT(gPlazaSpecies)];
    for (u32 i = 0; i < ARRAY_COUNT(species); i++)
    {
        u32 at = i;
        for (; at && StringCompare(GetSpeciesName(gPlazaSpecies[i]), GetSpeciesName(species[at - 1])) < 0; at--)
            species[at] = species[at - 1];
        species[at] = gPlazaSpecies[i];
    }
    for (u32 i = 0; i < ARRAY_COUNT(species); i++)
        Push(GetSpeciesName(species[i]), species[i]);
}

// VAR_RESULT is the chosen species. The rental's own species restores its set.
void PlazaSwapRental(void)
{
    for (u32 i = 0; i < ARRAY_COUNT(gPlazaSpecies); i++)
        if (gPlazaSpecies[i] == gSpecialVar_Result)
            SetRental(gSpecialVar_0x8004, &gPlazaSets[i]);
}

// Teams: saved ones first, then the presets, then a random preset.
#define TEAM_RANDOM (PLAZA_TEAMS + PLAZA_PRESETS)

static bool32 TeamById(u32 id, struct RentalTeam *team)
{
    if (id >= TEAM_RANDOM)
        return FALSE;
    if (id < PLAZA_TEAMS)
        *team = PLAZA.slots[id];
    else
        PlazaPreset(team, id - PLAZA_TEAMS);
    for (u32 i = 0; i < PARTY_SIZE; i++)
        if (!PlazaValid(&team->mons[i]))
            return FALSE;
    return TRUE;
}

// The gate and its attendant lend the fixed teams only. The vendors' clerk has the rest too.
void PlazaPushTeams(void)
{
    struct RentalTeam team;
    bool32 fixed = PlazaInHall();
    for (u32 i = fixed ? PLAZA_TEAMS : 0; i < TEAM_RANDOM; i++)
        if ((i >= PLAZA_TEAMS || PLAZA.slots[i].name[0]) && TeamById(i, &team))
            Push(team.name, i);
    if (!fixed)
        Push(COMPOUND_STRING("Random"), TEAM_RANDOM);
}

// VAR_RESULT is the chosen team, then whether it is now the party.
void PlazaTakeTeam(void)
{
    struct RentalTeam team;
    u32 id = gSpecialVar_Result;
    if (id == TEAM_RANDOM)
        id = PLAZA_TEAMS + Random() % PLAZA_PRESETS;
    gSpecialVar_Result = !PlazaBusy() && TeamById(id, &team) && PlazaCheckIn(&team);
}

static void FreeTeamIcons(void)
{
    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        if (sTeamIcons[i] != MAX_SPRITES)
            FreeAndDestroyMonIconSprite(&gSprites[sTeamIcons[i]]);
        sTeamIcons[i] = MAX_SPRITES;
    }
}

void PlazaTeamList_OnInit(struct DynamicListMenuEventArgs *args)
{
    const struct WindowTemplate *list = &gWindows[args->windowId].window;
    struct WindowTemplate template = CreateWindowTemplate(0, list->tilemapLeft + list->width + 2, list->tilemapTop, 12, 8, 15, list->baseBlock + list->width * list->height);
    sTeamWindow = AddWindow(&template);
    SetStandardWindowBorderStyle(sTeamWindow, FALSE);
    CopyWindowToVram(sTeamWindow, COPYWIN_FULL);
    LoadMonIconPalettes();
    memset(sTeamIcons, MAX_SPRITES, sizeof(sTeamIcons));
}

void PlazaTeamList_OnSelectionChanged(struct DynamicListMenuEventArgs *args)
{
    struct RentalTeam team;
    const struct WindowTemplate *window = &gWindows[sTeamWindow].window;
    FreeTeamIcons();
    if (!TeamById(args->selectedItem, &team))
        return;
    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        sTeamIcons[i] = CreateMonIconNoPersonality(gPlazaSpecies[team.mons[i].set], SpriteCB_MonIcon,
            window->tilemapLeft * 8 + 16 + 32 * (i % 3), window->tilemapTop * 8 + 14 + 32 * (i / 3), 0);
        if (sTeamIcons[i] != MAX_SPRITES)
            gSprites[sTeamIcons[i]].oam.priority = 0;
    }
}

void PlazaTeamList_OnDestroy(struct DynamicListMenuEventArgs *args)
{
    FreeTeamIcons();
    FreeMonIconPalettes();
    ClearStdWindowAndFrame(sTeamWindow, TRUE);
    RemoveWindow(sTeamWindow);
}

// Saving: every named slot, then the first free one.
void PlazaPushSlots(void)
{
    u32 empty = PLAZA_TEAMS;
    for (u32 i = 0; i < PLAZA_TEAMS; i++)
    {
        if (PLAZA.slots[i].name[0])
            Push(PLAZA.slots[i].name, i);
        else if (empty == PLAZA_TEAMS)
            empty = i;
    }
    if (empty < PLAZA_TEAMS)
        Push(COMPOUND_STRING("New team"), empty);
}

// VAR_0x8005 is the slot. VAR_RESULT tells whether it already holds a team.
void PlazaSlotTaken(void)
{
    const struct RentalTeam *slot = &PLAZA.slots[gSpecialVar_0x8005];
    gSpecialVar_Result = slot->name[0] != 0;
    StringCopy(sTeamName, slot->name[0] ? slot->name : PLAZA.current.name);
    StringCopy(gStringVar1, sTeamName);
}

void PlazaNameTeam(void)
{
    DoNamingScreen(NAMING_SCREEN_TEAM, sTeamName, 0, 0, 0, CB2_ReturnToFieldContinueScriptPlayMapMusic);
}

void PlazaSaveTeam(void)
{
    if (sTeamName[0] != EOS && sTeamName[0] != CHAR_SPACE)
        StringCopy(PLAZA.current.name, sTeamName);
    PLAZA.slots[gSpecialVar_0x8005] = PLAZA.current;
    PLAZA.dirty = FALSE;
    StringCopy(gStringVar1, PLAZA.current.name);
}

// Training: one list of the six stats beside the message box.
#define tWindow data[0]
#define tList   data[1]
#define tSlot   data[2]
#define tIvs    data[3]
#define STAT_X  56

static const struct ListMenuItem sStatRows[] = {
    {COMPOUND_STRING("HP"), STAT_HP}, {COMPOUND_STRING("Attack"), STAT_ATK}, {COMPOUND_STRING("Defense"), STAT_DEF},
    {COMPOUND_STRING("Sp. Atk"), STAT_SPATK}, {COMPOUND_STRING("Sp. Def"), STAT_SPDEF}, {COMPOUND_STRING("Speed"), STAT_SPEED},
};

static void Task_PlazaTrain(u8 taskId);

static u32 EvsLeft(const struct Rental *r)
{
    u32 left = MAX_TOTAL_EVS;
    for (u32 i = 0; i < NUM_STATS; i++)
        left -= r->ev[i];
    return left;
}

static void PrintStat(u8 window, u32 stat, u8 y)
{
    const struct Task *task = &gTasks[FindTaskIdByFunc(Task_PlazaTrain)];
    const struct Rental *r = &PLAZA.current.mons[task->tSlot];
    u8 text[8];
    ConvertIntToDecimalStringN(text, task->tIvs ? r->iv[stat] : r->ev[stat], STR_CONV_MODE_RIGHT_ALIGN, 3);
    AddTextPrinterParameterized(window, FONT_NORMAL, text, STAT_X, y, TEXT_SKIP_DRAW, NULL);
}

static void SayTraining(const struct Task *task)
{
    const struct Rental *r = &PLAZA.current.mons[task->tSlot];
    StringCopy(gStringVar1, GetSpeciesName(gPlazaSpecies[r->set]));
    ConvertIntToDecimalStringN(gStringVar2, EvsLeft(r), STR_CONV_MODE_LEFT_ALIGN, 3);
    StringExpandPlaceholders(gStringVar4, task->tIvs ? COMPOUND_STRING("{STR_VAR_1}'s IVs\n{DPAD_LEFTRIGHT} Change")
        : COMPOUND_STRING("{STR_VAR_1}'s EVs   {STR_VAR_2} left\n{DPAD_LEFTRIGHT} Change"));
    Say(gStringVar4);
}

// LEFT at 0 jumps to the most allowed and RIGHT at the most to 0, on a new press.
static void Train(struct Task *task, u32 stat, s32 direction)
{
    struct Rental r = PLAZA.current.mons[task->tSlot];
    u8 *value = task->tIvs ? &r.iv[stat] : &r.ev[stat];
    s32 most = task->tIvs ? MAX_PER_STAT_IVS : min((u32)MAX_PER_STAT_EVS, *value + EvsLeft(&r));
    s32 next = *value + direction * (task->tIvs ? 1 : 4);
    if (*value == (direction < 0 ? 0 : most) && JOY_NEW(DPAD_LEFT | DPAD_RIGHT))
        next = direction < 0 ? most : 0;
    next = max(0, min(next, most));
    if (next == *value)
        return;
    *value = next;
    PlaySE(SE_SELECT);
    SetRental(task->tSlot, &r);
    RedrawListMenu(task->tList);
    CopyWindowToVram(task->tWindow, COPYWIN_GFX);
    SayTraining(task);
}

static void Task_PlazaTrain(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    s32 input = ListMenu_ProcessInput(task->tList);
    s32 direction = !!JOY_REPEAT(DPAD_RIGHT) - !!JOY_REPEAT(DPAD_LEFT);
    if (input >= 0 || input == LIST_CANCEL || PlazaBusy())
    {
        PlaySE(SE_SELECT);
        DestroyListMenuTask(task->tList, NULL, NULL);
        ClearStdWindowAndFrame(task->tWindow, TRUE);
        RemoveWindow(task->tWindow);
        DestroyTask(taskId);
        ScriptContext_Enable();
    }
    else if (direction)
    {
        u16 row;
        ListMenuGetCurrentItemArrayId(task->tList, &row);
        Train(task, sStatRows[row].id, direction);
    }
}

// VAR_0x8004 is the rental and VAR_RESULT 0 for EVs or 1 for IVs.
void PlazaTrain(void)
{
    struct Task *task = &gTasks[CreateTask(Task_PlazaTrain, 80)];
    task->tSlot = gSpecialVar_0x8004;
    task->tIvs = gSpecialVar_Result;
    task->tWindow = CreateWindowFromRect(0, 0, 11, 2 * NUM_STATS);
    SetStandardWindowBorderStyle(task->tWindow, FALSE);
    struct ListMenuTemplate template = {
        .items = sStatRows, .totalItems = NUM_STATS, .maxShowed = NUM_STATS,
        .moveCursorFunc = ListMenuDefaultCursorMoveFunc, .itemPrintFunc = PrintStat,
        .windowId = task->tWindow, .item_X = 8, .upText_Y = 1,
        .cursorPal = 2, .fillValue = 1, .cursorShadowPal = 3, .fontId = FONT_NORMAL,
        .scrollMultiple = LIST_NO_MULTIPLE_SCROLL,
    };
    task->tList = ListMenuInit(&template, 0, 0);
    CopyWindowToVram(task->tWindow, COPYWIN_FULL);
    SayTraining(task);
}

#undef tWindow
#undef tList
#undef tSlot
#undef tIvs

// The gate, on the way out.
void PlazaLeave(void)
{
    gSpecialVar_Result = !PlazaBusy() && PlazaCheckOut();
}

#if TESTING
u32 PlazaStock(u32 counter, u32 group, u16 *items)
{
    return Stock(counter, group, items);
}
#endif
