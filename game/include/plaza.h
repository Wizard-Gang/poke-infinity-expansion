#ifndef GUARD_PLAZA_H
#define GUARD_PLAZA_H

#include "constants/plaza.h"

#define PLAZA_TEAMS 6   // saved slots
#define PLAZA_PRESETS 8 // fixed teams
#define PLAZA_NAME 10

// Host and test builds also export the tables that src/host_catalog.c describes.
#if (defined(HOST_INTERFACE) && HOST_INTERFACE) || TESTING
#define PLAZA_EXPORTS 1
#else
#define PLAZA_EXPORTS 0
#endif

// Native save records, schema SAVE_SCHEMA (constants/save.h). SaveBlock3
// stores these exact layouts and plaza.c asserts every offset. They are also the
// engine's in-memory form; the host never reads or writes them directly, only the
// transport records in plaza_transport.h, through explicit pack and unpack.
// `set` is a rental ID and indexes gPlazaSets. Rental and preset IDs are
// append-only and never reassigned: tools/host/plaza_ids.json is the ledger.
struct Rental
{
    u16 item, moves[4];
    u8 set, nature, ability, ev[6], iv[6], reserved;
};
struct RentalTeam
{
    struct Rental mons[PARTY_SIZE];
    u8 name[PLAZA_NAME];
};
struct PlazaSave
{
    struct RentalTeam current, slots[PLAZA_TEAMS];
    u8 active, dirty;
};
extern const struct Rental gPlazaSets[];
extern const u16 gPlazaSpecies[];
extern const u8 gPlazaTeams[PLAZA_PRESETS][PARTY_SIZE];
bool32 PlazaActive(void);
bool32 PlazaInHall(void); // on the Battle Plaza map, in a battle or not
bool32 PlazaHoldsRentals(void); // on its court or the vendor map, where rentals stay checked in
bool32 PlazaValid(const struct Rental *r);
bool32 PlazaCheckIn(const struct RentalTeam *team);
bool32 PlazaCheckOut(void);
void PlazaCreate(struct Pokemon *mon, const struct Rental *r);
void PlazaRecover(void);
void PlazaPreset(struct RentalTeam *team, u32 index);
void PlazaKeep(void);
bool32 PlazaItemSuits(struct Pokemon *mon, enum Item item);
u32 PlazaMoves(struct BoxPokemon *mon, u16 *moves);
// Script specials (src/plaza_menu.h).
void PlazaShop(void);
void PlazaPushAbilities(void);
void PlazaSetAbility(void);
void PlazaPushRentals(void);
void PlazaSwapRental(void);
void PlazaPushTeams(void);
void PlazaTakeTeam(void);
void PlazaPushSlots(void);
void PlazaSlotTaken(void);
void PlazaNameTeam(void);
void PlazaSaveTeam(void);
void PlazaTrain(void);
void PlazaLeave(void);
// Callbacks of the script lists (src/script_menu.c).
struct DynamicListMenuEventArgs;
void PlazaTeamList_OnInit(struct DynamicListMenuEventArgs *args);
void PlazaTeamList_OnSelectionChanged(struct DynamicListMenuEventArgs *args);
void PlazaTeamList_OnDestroy(struct DynamicListMenuEventArgs *args);
void PlazaAbilityList_OnSelectionChanged(struct DynamicListMenuEventArgs *args);
void PlazaGate(void);
struct RankingHall1P;
void PlazaRecords(struct RankingHall1P *rows); // the lobby board, best first
u32 PlazaLook(void);
enum TrainerPicID PlazaPic(u32 look);

#if TESTING
// The rules PlazaValid applies, one at a time, for the catalog digest test.
u32 PlazaItemCounter(u32 item);
bool32 PlazaLegalMove(u32 set, u32 move);
// What a counter sells, without its menu.
u32 PlazaStock(u32 counter, u32 group, u16 *items);
#endif

#if PLAZA_EXPORTS
// E05 engine hooks (src/plaza_battle.h). Engine files call them through
// PLAZA_HOOK on an existing line, so the standalone cartridge keeps every
// line number its asserts embed and compiles none of this.
struct Trainer;
bool32 PlazaBattleActive(void);
bool32 PlazaBattleFrame(void);
bool32 PlazaBattleLinked(void); // a match's link battle runs
bool32 PlazaAgentChooses(u32 battler); // in a match's battle, the trainer AI plays for this battler
bool32 PlazaRivalGone(void);
bool32 PlazaRivalGoneAtStart(void);
void PlazaBattleTurnOver(void);
const u8 *PlazaBattleEndText(u32 outcome, const u8 *text);
bool32 PlayerAsksToForfeit(u32 battler); // battle_controller_player.c
u32 PlazaRivalPic(void);
void HostShow_UseMove(void); // src/host_battles.c
u8 *PlazaClockText(u8 *dst); // empty unless a turn clock runs
bool32 PlazaBattleTakeCommand(u32 battler);
const struct Trainer *PlazaBattleTrainer(u16 trainerId);
bool32 PlazaExhibitionBattlePending(void);
void BattleSetup_StartPlazaExhibition(void);
void PlazaBattleEndNow(void);
u32 PlazaRecordsCommand(const u8 *payload, u8 *reply, u16 *replyLen); // FIELD_RECORDS
bool32 PlazaFieldBattle(void);
void PlazaPreviewOpen(const u8 *rival, void (*done)(void)); // src/plaza_preview.h
bool32 PlazaPreviewExpired(void);  // while it is open
bool32 PlazaPreviewTimedOut(void); // once it has closed
#define PLAZA_HOOK(...) __VA_ARGS__
#else
#define PLAZA_HOOK(...)
#endif

#endif
