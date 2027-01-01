#include "global.h"
#include "constants/characters.h"
#include "event_data.h"
#include "script.h"
#include "item.h"
#include "move.h"
#include "pokemon_storage_system.h"
#include "string_util.h"
#include "constants/battle_frontier.h"
#include "constants/maps.h"
#include "constants/hold_effects.h"
#if PLAZA_EXPORTS
#include "host_catalog.h"
#include "host_field.h"
#include "plaza_exhibition.h"
#endif

// The rentals of the eight fixed teams in gPlazaTeams: level 50 singles, pick three of six.
// Every team has one Mega Stone and one Z-Crystal, no Choice items, and repeats no species or item.
// Order of stats is the engine order: HP, Atk, Def, Spe, SpA, SpD.
#define PHYSICAL {0,252,0,252,0,4}
#define SPECIAL {0,0,0,252,252,4}
#define WALL {252,0,252,0,0,4}
#define TANK {252,0,0,0,4,252}
#define BULKY {252,252,0,0,0,4}
#define SLOW {252,0,0,0,252,4}
#define FULL {31,31,31,31,31,31}
#define CASTER {31,0,31,31,31,31}
#define LAST {31,31,31,0,31,31} // moves first in Trick Room
#define RENTALS(X) \
 X(0,LOPUNNY,LOPUNNITE,JOLLY,2,PHYSICAL,FULL,FAKE_OUT,RETURN,CLOSE_COMBAT,ICE_PUNCH) \
 X(1,GARCHOMP,GROUNDIUM_Z,JOLLY,2,PHYSICAL,FULL,EARTHQUAKE,DRAGON_CLAW,FIRE_FANG,SWORDS_DANCE) \
 X(2,PRIMARINA,PRIMARIUM_Z,MODEST,0,SLOW,CASTER,SPARKLING_ARIA,MOONBLAST,ICE_BEAM,PSYCHIC) \
 X(3,CORVIKNIGHT,LEFTOVERS,ADAMANT,0,BULKY,FULL,BRAVE_BIRD,ROOST,U_TURN,IRON_HEAD) \
 X(4,AEGISLASH,WEAKNESS_POLICY,ADAMANT,0,BULKY,FULL,KINGS_SHIELD,SHADOW_SNEAK,IRON_HEAD,CLOSE_COMBAT) \
 X(5,ROTOM_HEAT,SITRUS_BERRY,TIMID,0,SPECIAL,CASTER,OVERHEAT,VOLT_SWITCH,WILL_O_WISP,THUNDERBOLT) \
 X(6,DELPHOX,FIRIUM_Z,TIMID,0,SPECIAL,CASTER,FLAMETHROWER,PSYCHIC,DAZZLING_GLEAM,NASTY_PLOT) \
 X(7,SAMUROTT_HISUI,FOCUS_SASH,JOLLY,2,PHYSICAL,FULL,CEASELESS_EDGE,AQUA_CUTTER,SACRED_SWORD,AQUA_JET) \
 X(8,DRAGONITE,LUM_BERRY,ADAMANT,2,PHYSICAL,FULL,DRAGON_DANCE,EXTREME_SPEED,EARTHQUAKE,DRAGON_CLAW) \
 X(9,CLEFABLE,LEFTOVERS,MODEST,1,SLOW,CASTER,MOONBLAST,MOONLIGHT,CALM_MIND,THUNDERBOLT) \
 X(10,EXCADRILL,LIFE_ORB,ADAMANT,0,PHYSICAL,FULL,EARTHQUAKE,IRON_HEAD,ROCK_SLIDE,SWORDS_DANCE) \
 X(11,SLOWKING_GALAR,LEFTOVERS,CALM,2,TANK,CASTER,SLUDGE_BOMB,PSYCHIC,FLAMETHROWER,CHILLY_RECEPTION) \
 X(12,GOLISOPOD,ASSAULT_VEST,ADAMANT,0,BULKY,FULL,FIRST_IMPRESSION,LIQUIDATION,LEECH_LIFE,AQUA_JET) \
 X(13,DRAGAPULT,WISE_GLASSES,TIMID,1,SPECIAL,CASTER,DRACO_METEOR,SHADOW_BALL,FLAMETHROWER,THUNDERBOLT) \
 X(14,RILLABOOM,ASSAULT_VEST,ADAMANT,2,BULKY,FULL,GRASSY_GLIDE,WOOD_HAMMER,KNOCK_OFF,U_TURN) \
 X(15,GLIMMORA,LIFE_ORB,TIMID,0,SPECIAL,CASTER,POWER_GEM,SLUDGE_WAVE,EARTH_POWER,DAZZLING_GLEAM) \
 X(16,DRAGALGE,DRAGALGITE,QUIET,2,SLOW,LAST,DRACO_METEOR,SLUDGE_BOMB,FOCUS_BLAST,THUNDERBOLT) \
 X(17,BLAZIKEN,LIFE_ORB,ADAMANT,2,PHYSICAL,FULL,PROTECT,FLARE_BLITZ,CLOSE_COMBAT,SWORDS_DANCE) \
 X(18,HIPPOWDON,SMOOTH_ROCK,IMPISH,0,WALL,FULL,EARTHQUAKE,SLACK_OFF,ICE_FANG,YAWN) \
 X(19,FLOETTE_ETERNAL,PIXIE_PLATE,TIMID,0,SPECIAL,CASTER,LIGHT_OF_RUIN,MOONBLAST,PSYCHIC,ENERGY_BALL) \
 X(20,CINDERACE,EXPERT_BELT,JOLLY,2,PHYSICAL,FULL,PYRO_BALL,HIGH_JUMP_KICK,SUCKER_PUNCH,U_TURN) \
 X(21,ABSOL,ABSOLITE_Z,JOLLY,2,PHYSICAL,FULL,KNOCK_OFF,SUCKER_PUNCH,PLAY_ROUGH,SWORDS_DANCE) \
 X(22,TORKOAL,HEAT_ROCK,BOLD,1,WALL,CASTER,LAVA_PLUME,EARTH_POWER,BODY_PRESS,YAWN) \
 X(23,CHARIZARD,CHARIZARDITE_Y,TIMID,0,SPECIAL,CASTER,FLAMETHROWER,SOLAR_BEAM,AIR_SLASH,FOCUS_BLAST) \
 X(24,VENUSAUR,GRASSIUM_Z,MODEST,2,SPECIAL,CASTER,SOLAR_BEAM,SLUDGE_BOMB,EARTH_POWER,GROWTH) \
 X(25,RAGING_BOLT,LEFTOVERS,MODEST,0,SLOW,CASTER,THUNDERCLAP,THUNDERBOLT,DRAGON_PULSE,WEATHER_BALL) \
 X(26,PELIPPER,DAMP_ROCK,BOLD,1,WALL,CASTER,SURF,HURRICANE,ROOST,U_TURN) \
 X(27,SWAMPERT,SWAMPERTITE,ADAMANT,0,PHYSICAL,FULL,LIQUIDATION,EARTHQUAKE,ROCK_SLIDE,FLIP_TURN) \
 X(28,KINGDRA,DRAGONIUM_Z,MODEST,0,SPECIAL,CASTER,SURF,DRACO_METEOR,FLASH_CANNON,HURRICANE) \
 X(29,ZAPDOS,SITRUS_BERRY,TIMID,0,SPECIAL,CASTER,THUNDER,HURRICANE,HEAT_WAVE,ROOST) \
 X(30,ARCHALUDON,LEFTOVERS,MODEST,0,SLOW,CASTER,ELECTRO_SHOT,FLASH_CANNON,DRAGON_PULSE,BODY_PRESS) \
 X(31,TYRANITAR,TYRANITARITE,ADAMANT,0,PHYSICAL,FULL,ROCK_SLIDE,CRUNCH,EARTHQUAKE,DRAGON_DANCE) \
 X(32,ROTOM_WASH,SITRUS_BERRY,BOLD,0,WALL,CASTER,HYDRO_PUMP,VOLT_SWITCH,WILL_O_WISP,THUNDERBOLT) \
 X(33,NINETALES_ALOLA,LIGHT_CLAY,TIMID,2,SPECIAL,CASTER,BLIZZARD,MOONBLAST,NASTY_PLOT,AURORA_VEIL) \
 X(34,FROSLASS,FROSLASSITE,TIMID,2,SPECIAL,CASTER,BLIZZARD,SHADOW_BALL,PSYCHIC,NASTY_PLOT) \
 X(35,BAXCALIBUR,ICIUM_Z,ADAMANT,0,PHYSICAL,FULL,ICICLE_CRASH,DRAGON_CLAW,EARTHQUAKE,DRAGON_DANCE) \
 X(36,MAMOSWINE,LIFE_ORB,JOLLY,2,PHYSICAL,FULL,ICICLE_CRASH,EARTHQUAKE,ICE_SHARD,ROCK_SLIDE) \
 X(37,SANDSLASH_ALOLA,FOCUS_SASH,ADAMANT,2,PHYSICAL,FULL,IRON_HEAD,ICICLE_CRASH,EARTHQUAKE,SWORDS_DANCE) \
 X(38,HATTERENE,FAIRIUM_Z,QUIET,2,SLOW,LAST,TRICK_ROOM,DAZZLING_GLEAM,PSYCHIC,MYSTICAL_FIRE) \
 X(39,PORYGON2,EVIOLITE,QUIET,1,SLOW,LAST,TRICK_ROOM,TRI_ATTACK,ICE_BEAM,RECOVER) \
 X(40,URSALUNA,FLAME_ORB,BRAVE,0,BULKY,LAST,FACADE,HEADLONG_RUSH,FIRE_PUNCH,PROTECT) \
 X(41,MAROWAK_ALOLA,THICK_CLUB,BRAVE,2,BULKY,LAST,FLARE_BLITZ,SHADOW_BONE,BONEMERANG,SWORDS_DANCE) \
 X(42,KINGAMBIT,LIFE_ORB,BRAVE,1,BULKY,LAST,KOWTOW_CLEAVE,IRON_HEAD,SUCKER_PUNCH,LOW_KICK) \
 X(43,DONDOZO,SITRUS_BERRY,ADAMANT,0,BULKY,FULL,WAVE_CRASH,EARTHQUAKE,BODY_PRESS,CURSE) \
 X(44,SCIZOR,SCIZORITE,ADAMANT,1,BULKY,FULL,BULLET_PUNCH,BUG_BITE,ROOST,SWORDS_DANCE) \
 X(45,GLISCOR,TOXIC_ORB,IMPISH,2,BULKY,FULL,EARTHQUAKE,KNOCK_OFF,PROTECT,SWORDS_DANCE) \
 X(46,SNORLAX,NORMALIUM_Z,ADAMANT,1,BULKY,FULL,BODY_SLAM,CRUNCH,EARTHQUAKE,CURSE) \
 X(47,HEATRAN,ASSAULT_VEST,MODEST,0,SLOW,CASTER,FLAMETHROWER,EARTH_POWER,FLASH_CANNON,DRAGON_PULSE)

#define SPECIES_ENTRY(i,s,...) [i] = SPECIES_##s,
const u16 gPlazaSpecies[] = { RENTALS(SPECIES_ENTRY) };
#define SET_ENTRY(i,s,item,n,a,e,v,m1,m2,m3,m4) [i] = {ITEM_##item, {MOVE_##m1,MOVE_##m2,MOVE_##m3,MOVE_##m4}, i,NATURE_##n,a,e,v,0},
const struct Rental gPlazaSets[] = { RENTALS(SET_ENTRY) };

// Save schema 0 (constants/plaza.h). Changing any of these layouts is a schema change.
#define SAVED_AT(type, field, offset) STATIC_ASSERT(offsetof(struct type, field) == (offset), PlazaSchema0_##type##_##field)
SAVED_AT(Rental, item, 0);
SAVED_AT(Rental, moves, 2);
SAVED_AT(Rental, set, 10);
SAVED_AT(Rental, nature, 11);
SAVED_AT(Rental, ability, 12);
SAVED_AT(Rental, ev, 13);
SAVED_AT(Rental, iv, 19);
SAVED_AT(Rental, reserved, 25);
STATIC_ASSERT(sizeof(struct Rental) == 28, PlazaSchema0_RentalSize);
SAVED_AT(RentalTeam, name, 168);
STATIC_ASSERT(sizeof(struct RentalTeam) == 180, PlazaSchema0_RentalTeamSize);
SAVED_AT(PlazaSave, slots, 180);
SAVED_AT(PlazaSave, active, 1260);
SAVED_AT(PlazaSave, dirty, 1261);
STATIC_ASSERT(sizeof(struct PlazaSave) == 1264, PlazaSchema0_PlazaSaveSize);
SAVED_AT(SaveBlock3, plaza, 0);
SAVED_AT(CheckInBox, checksum, 600);
SAVED_AT(CheckInBox, count, 602);
STATIC_ASSERT(sizeof(struct CheckInBox) == 604, PlazaSchema0_CheckInBoxSize);
STATIC_ASSERT(PLAZA_LEVEL <= MAX_LEVEL && PLAZA_RENTALS == PARTY_SIZE, PlazaFormat);
const u8 gPlazaTeams[PLAZA_PRESETS][PARTY_SIZE] = {
    {0,2,5,3,14,8}, {23,22,24,17,13,25}, {27,26,28,29,12,30}, {31,18,10,1,4,32},
    {34,33,35,36,11,37}, {16,38,39,40,41,42}, {44,9,43,45,46,47}, {21,19,20,7,15,6},
};
static const u8 sNames[][PLAZA_NAME] = {
    _("Balanced"), _("Sunshine"), _("Rainstorm"), _("Sandstorm"), _("Blizzard"), _("TrickRoom"), _("Fortress"), _("Rushdown"),
};

#if PLAZA_EXPORTS
// The catalog's view of the tables above (host_catalog.h).
const struct HostCatalogTable gPlazaSetTable = {gPlazaSets, ARRAY_COUNT(gPlazaSets), sizeof(gPlazaSets[0])};
const struct HostCatalogTable gPlazaSpeciesTable = {gPlazaSpecies, ARRAY_COUNT(gPlazaSpecies), sizeof(gPlazaSpecies[0])};
const struct HostCatalogTable gPlazaPresetTable = {gPlazaTeams, ARRAY_COUNT(gPlazaTeams), sizeof(gPlazaTeams[0])};
const struct HostCatalogTable gPlazaPresetNameTable = {sNames, ARRAY_COUNT(sNames), sizeof(sNames[0])};
STATIC_ASSERT(ARRAY_COUNT(gPlazaSpecies) == ARRAY_COUNT(gPlazaSets), PlazaSpeciesPerSet);
STATIC_ASSERT(ARRAY_COUNT(sNames) == PLAZA_PRESETS, PlazaNamePerPreset);
#endif

void PlazaPreset(struct RentalTeam *team, u32 index)
{
    if (index >= PLAZA_PRESETS)
        return;
    for (u32 i = 0; i < PARTY_SIZE; i++)
        team->mons[i] = gPlazaSets[gPlazaTeams[index][i]];
    StringCopy(team->name, sNames[index]);
}

static bool32 LegalMove(u32 set, enum Move move)
{
    if (!move || move >= MOVES_COUNT)
        return FALSE;
    for (u32 i = 0; i < MAX_MON_MOVES; i++)
        if (gPlazaSets[set].moves[i] == move)
            return TRUE;
    enum Species species = gPlazaSpecies[set];
    if (CanLearnTeachableMove(species, move))
        return TRUE;
    const struct LevelUpMove *list = GetSpeciesLevelUpLearnset(species);
    for (; list && list->move != LEVEL_UP_MOVE_END; list++)
        if (list->move == move)
            return TRUE;
    return FALSE;
}

static u32 Counter(u32 item)
{
    if (!item || item >= ITEMS_COUNT || !gItemsInfo[item].name || GetItemName(item)[0] == CHAR_QUESTION_MARK || item == ITEM_ENIGMA_BERRY_E_READER)
        return 0;
    if (item >= FIRST_BERRY_INDEX && item <= LAST_BERRY_INDEX)
        return 5;
    enum HoldEffect effect = GetItemHoldEffect(item);
    if (effect == HOLD_EFFECT_MEGA_STONE)
        return 3;
    if (effect == HOLD_EFFECT_Z_CRYSTAL)
        return 4;
    if (effect == HOLD_EFFECT_NONE || effect == HOLD_EFFECT_EXP_SHARE || effect == HOLD_EFFECT_FRIENDSHIP_UP
     || effect == HOLD_EFFECT_DOUBLE_PRIZE || effect == HOLD_EFFECT_REPEL || effect == HOLD_EFFECT_CAN_ALWAYS_RUN
     || effect == HOLD_EFFECT_PREVENT_EVOLVE || effect == HOLD_EFFECT_LUCKY_EGG)
        return 0;
    if ((item >= ITEM_NORMAL_GEM && item <= ITEM_FAIRY_GEM)
     || (item >= ITEM_ELECTRIC_SEED && item <= ITEM_GRASSY_SEED)
     || (item >= ITEM_ABSORB_BULB && item <= ITEM_SNOWBALL)
     || item == ITEM_ADRENALINE_ORB || item == ITEM_BLUNDER_POLICY || item == ITEM_ROOM_SERVICE
     || item == ITEM_BERRY_JUICE || item == ITEM_FOCUS_SASH || item == ITEM_WEAKNESS_POLICY || item == ITEM_EJECT_BUTTON
     || item == ITEM_EJECT_PACK || item == ITEM_RED_CARD || item == ITEM_THROAT_SPRAY
     || item == ITEM_POWER_HERB || item == ITEM_WHITE_HERB || item == ITEM_MENTAL_HERB
     || item == ITEM_MIRROR_HERB || item == ITEM_BOOSTER_ENERGY || item == ITEM_AIR_BALLOON)
        return 6;
    return 2;
}

bool32 PlazaValid(const struct Rental *r)
{
    if (r->set >= ARRAY_COUNT(gPlazaSets) || r->nature >= NUM_NATURES || r->ability >= NUM_ABILITY_SLOTS
     || !IsSpeciesEnabled(gPlazaSpecies[r->set]) || !GetSpeciesAbility(gPlazaSpecies[r->set], r->ability)
     || (r->item && !Counter(r->item)) || r->reserved)
        return FALSE;
    u32 total = 0;
    for (u32 i = 0; i < 6; i++)
    {
        if (r->iv[i] > 31 || r->ev[i] > MAX_PER_STAT_EVS)
            return FALSE;
        total += r->ev[i];
    }
    for (u32 i = 0; i < 4; i++)
    {
        if (!LegalMove(r->set, r->moves[i]))
            return FALSE;
        for (u32 j = 0; j < i; j++)
            if (r->moves[i] == r->moves[j])
                return FALSE;
    }
    return total <= MAX_TOTAL_EVS;
}

#if TESTING
u32 PlazaItemCounter(u32 item)
{
    return Counter(item);
}

bool32 PlazaLegalMove(u32 set, u32 move)
{
    return set < ARRAY_COUNT(gPlazaSets) && LegalMove(set, move);
}
#endif

// Match both the displayed personality nature and the nature used for stats.
static u32 RentalPersonality(const struct Rental *r)
{
    return (0x10203000 / NUM_NATURES + r->set) * NUM_NATURES + r->nature;
}

void PlazaCreate(struct Pokemon *mon, const struct Rental *r)
{
    CreateMon(mon, gPlazaSpecies[r->set], PLAZA_LEVEL, RentalPersonality(r), OTID_STRUCT_PLAYER_ID);
    SetMonData(mon, MON_DATA_HIDDEN_NATURE, &r->nature);
    SetMonData(mon, MON_DATA_ABILITY_NUM, &r->ability);
    SetMonData(mon, MON_DATA_HELD_ITEM, &r->item);
    for (u32 i = 0; i < 6; i++)
    {
        SetMonData(mon, MON_DATA_HP_EV + i, &r->ev[i]);
        SetMonData(mon, MON_DATA_HP_IV + i, &r->iv[i]);
    }
    u8 max = 255;
    SetMonData(mon, MON_DATA_FRIENDSHIP, &max);
    for (u32 i = 0; i < 4; i++)
        SetMonMoveSlot(mon, r->moves[i], i);
    SetMonData(mon, MON_DATA_PP_BONUSES, &max);
    CalculateMonStats(mon);
    HealPokemon(mon);
}

#define PLAZA (gSaveBlock3Ptr->plaza)
#define BOX (gPokemonStoragePtr->checkIn)
#define PARTY (gParties[B_TRAINER_PLAYER])
#define COUNT (gPartiesCount[B_TRAINER_PLAYER])

bool32 PlazaActive(void)
{
    return gSaveBlock3Ptr && gPokemonStoragePtr && (PLAZA.active || BOX.count);
}

static u16 BoxChecksum(void)
{
    const u8 *bytes = (const u8 *)BOX.party;
    u16 sum = BOX.count;
    for (u32 i = 0; i < sizeof(BOX.party); i++)
        sum = sum * 31 + bytes[i];
    return sum;
}

static bool32 SafeBox(void)
{
    return BOX.count && BOX.count <= PARTY_SIZE && BOX.checksum == BoxChecksum();
}

// The script holds field input and autosaves until both the team and warp are committed.
bool32 PlazaCheckIn(const struct RentalTeam *team)
{
    for (u32 i = 0; i < PARTY_SIZE; i++)
        if (!PlazaValid(&team->mons[i]))
            return FALSE;
    if (PlazaActive())
    {
        if (!SafeBox())
            return FALSE;
    }
    else
    {
        if (!COUNT || COUNT > PARTY_SIZE)
            return FALSE;
        memcpy(BOX.party, PARTY, sizeof(BOX.party));
        BOX.count = COUNT;
        BOX.checksum = BoxChecksum();
    }
    PLAZA.current = *team;
    PLAZA.active = TRUE;
    PLAZA.dirty = FALSE;
    for (u32 i = 0; i < PARTY_SIZE; i++)
        PlazaCreate(&PARTY[i], &team->mons[i]);
    COUNT = PARTY_SIZE;
    return TRUE;
}

bool32 PlazaCheckOut(void)
{
    if (!SafeBox())
        return FALSE;
    memcpy(PARTY, BOX.party, sizeof(BOX.party));
    COUNT = BOX.count;
    memset(&BOX, 0, sizeof(BOX));
    memset(&PLAZA.current, 0, sizeof(PLAZA.current));
    PLAZA.active = PLAZA.dirty = FALSE;
    return TRUE;
}

bool32 PlazaInHall(void)
{
    return gSaveBlock1Ptr->location.mapGroup == MAP_GROUP(MAP_LITTLEROOT_TOWN_TEST_AREA)
        && gSaveBlock1Ptr->location.mapNum == MAP_NUM(MAP_LITTLEROOT_TOWN_TEST_AREA);
}

static bool32 OnCourt(void)
{
    return PlazaInHall() && gSaveBlock1Ptr->pos.y < PLAZA_LOBBY_Y;
}

// The opening in the rail, the only floor on its row. Its script takes the rentals back.
static bool32 AtGate(void)
{
    return PlazaInHall() && gSaveBlock1Ptr->pos.y == PLAZA_LOBBY_Y;
}

bool32 PlazaHoldsRentals(void)
{
    return OnCourt() || (gSaveBlock1Ptr->location.mapGroup == MAP_GROUP(MAP_LITTLEROOT_TOWN_PLAZA_VENDORS)
        && gSaveBlock1Ptr->location.mapNum == MAP_NUM(MAP_LITTLEROOT_TOWN_PLAZA_VENDORS));
}

void PlazaRecover(void)
{
    if (!PlazaActive())
        return;
#if PLAZA_EXPORTS
    // A match on the court keeps its temporary party; anywhere else it ends first.
    if (PlazaExhibitionHold(OnCourt() || AtGate()))
        return;
#endif
    if (!(PlazaHoldsRentals() || AtGate()) || !PLAZA.active || COUNT != PARTY_SIZE)
    {
        PlazaCheckOut();
        return;
    }
    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        const struct Rental *r = &PLAZA.current.mons[i];
        if (r->set >= ARRAY_COUNT(gPlazaSets) || !PARTY[i].box.hasSpecies
         || PARTY[i].box.personality != RentalPersonality(r) || PARTY[i].level != PLAZA_LEVEL)
        {
            PlazaCheckOut();
            return;
        }
    }
}

#if PLAZA_EXPORTS
// A match (court or field) owns the party until FINISH or ABORT: the gate and the
// desks refuse. Result 3 sends the gate script to Plaza_Busy. The standalone build
// compiles none of this.
static bool32 PlazaBusy(void)
{
    return gPlazaExhibition.state != PLAZA_EXHIBITION_NONE;
}
#else
#define PlazaBusy() FALSE
#endif

void PlazaGate(void)
{
    if (PlazaBusy())
        gSpecialVar_Result = 3;
    else
        gSpecialVar_Result = PlazaActive() ? (PLAZA.dirty ? 2 : 1) : 0;
}

#if PLAZA_EXPORTS
static EWRAM_DATA struct RankingHall1P sRivalRecords[HALL_RECORDS_COUNT] = {0}; // from the host, best first
#endif

void PlazaRecords(struct RankingHall1P *rows)
{
    struct RankingHall1P record = {.winStreak = gSaveBlock3Ptr->plazaBest, .language = GAME_LANGUAGE};

    StringCopy(record.name, gSaveBlock2Ptr->playerName);
    memset(rows, 0, HALL_RECORDS_COUNT * sizeof(*rows));
#if PLAZA_EXPORTS
    memcpy(rows, sRivalRecords, sizeof(sRivalRecords));
#endif
    for (u32 i = 0; i < HALL_RECORDS_COUNT; i++)
        if (record.winStreak > rows[i].winStreak)
        {
            struct RankingHall1P next = rows[i];
            rows[i] = record;
            record = next;
        }
}

#include "plaza_menu.h"
#if PLAZA_EXPORTS
#include "plaza_match.h"
#include "plaza_battle.h"
#endif
