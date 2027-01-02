#ifndef GUARD_CONSTANTS_OPPONENTS_SINNOH_H
#define GUARD_CONSTANTS_OPPONENTS_SINNOH_H

// Sinnoh's trainers. Only its build has these teams. See src/data/trainers_sinnoh.party.
// Kanto's and Johto's ranges end before this. See docs/contracts/id-registry.md.
#define SINNOH_TRAINERS_START 2240

// Each rival battle has one entry for each Pokémon that he can have.
#define TRAINER_SINNOH_RIVAL_TURTWIG  (SINNOH_TRAINERS_START + 0)
#define TRAINER_SINNOH_RIVAL_CHIMCHAR (SINNOH_TRAINERS_START + 1)
#define TRAINER_SINNOH_RIVAL_PIPLUP   (SINNOH_TRAINERS_START + 2)

// The rival on Route 203, then the trainers up to the first Gym.
#define TRAINER_SINNOH_RIVAL_2_TURTWIG  (SINNOH_TRAINERS_START + 3)
#define TRAINER_SINNOH_RIVAL_2_CHIMCHAR (SINNOH_TRAINERS_START + 4)
#define TRAINER_SINNOH_RIVAL_2_PIPLUP   (SINNOH_TRAINERS_START + 5)
#define TRAINER_SINNOH_PERRIN           (SINNOH_TRAINERS_START + 6)
#define TRAINER_SINNOH_TILDA            (SINNOH_TRAINERS_START + 7)
#define TRAINER_SINNOH_BRAM             (SINNOH_TRAINERS_START + 8)
#define TRAINER_SINNOH_OSK              (SINNOH_TRAINERS_START + 9)
#define TRAINER_SINNOH_WENNA            (SINNOH_TRAINERS_START + 10)
#define TRAINER_SINNOH_GYM_LEADER_MARL  (SINNOH_TRAINERS_START + 11)

#define TRAINERS_COUNT_SINNOH 12

#endif // GUARD_CONSTANTS_OPPONENTS_SINNOH_H
