// What Joey and Wade say on the phone, in the combined HeartGold and SoulSilver build. The words are our own.
// match_call.c uses this in place of Hoenn's trainers and messages.
#if IS_HGSS

// A message names itself and its place, so only the species has to be filled in.
#define STRS_JOHTO         {STR_NONE,             STR_NONE, STR_NONE}
#define STRS_JOHTO_SPECIES {STR_SPECIES_IN_ROUTE, STR_NONE, STR_NONE}

// Each contact has the message with his own number in every topic.
#define JOHTO_CONTACT(trainer, msgId)                                     \
{                                                                         \
    .trainerId = trainer,                                                 \
    .battleTopicTextIds = BATTLE_TEXT_IDS(msgId),                         \
    .generalTextId = TEXT_ID(GEN_TOPIC_PERSONAL, msgId),                  \
    .sameRouteMatchCallTextId = TEXT_ID(REQ_TOPIC_SAME_ROUTE, msgId),     \
    .differentRouteMatchCallTextId = TEXT_ID(REQ_TOPIC_DIFF_ROUTE, msgId),\
}

// In the order of gRematchTable.
static const struct MatchCallTrainerTextInfo sMatchCallTrainers[REMATCH_JOHTO_ENTRIES] =
{
    [REMATCH_JOEY] = JOHTO_CONTACT(TRAINER_JOHTO_YOUNGSTER_JOEY, REMATCH_JOEY + 1),
    [REMATCH_WADE] = JOHTO_CONTACT(TRAINER_JOHTO_BUG_CATCHER_WADE, REMATCH_WADE + 1),
};

static const struct MatchCallText sMatchCallWildBattleTexts[REMATCH_JOHTO_ENTRIES] =
{
    [REMATCH_JOEY] = { .stringVarFuncIds = STRS_JOHTO_SPECIES, .text = COMPOUND_STRING(
        "Hey, {PLAYER}! It’s Joey!\p"
        "I nearly caught a wild\n"
        "{STR_VAR_1} on Route 30!\p"
        "Then I sneezed, and off it went.\n"
        "Next time I’ll hold my nose!") },
    [REMATCH_WADE] = { .stringVarFuncIds = STRS_JOHTO_SPECIES, .text = COMPOUND_STRING(
        "Hello, {PLAYER}? This is Wade.\p"
        "I crept up on a {STR_VAR_1}\n"
        "with my net, very quietly.\p"
        "All I caught was my own hat.\n"
        "Well, it is a nice hat!") },
};

static const struct MatchCallText sMatchCallNegativeBattleTexts[REMATCH_JOHTO_ENTRIES] =
{
    [REMATCH_JOEY] = { .stringVarFuncIds = STRS_JOHTO, .text = COMPOUND_STRING(
        "{PLAYER}? Joey here...\p"
        "I lost a battle, because I was\n"
        "busy cheering for my Rattata.\p"
        "I forgot to tell it what to do!\n"
        "We’ll do better tomorrow.") },
    [REMATCH_WADE] = { .stringVarFuncIds = STRS_JOHTO, .text = COMPOUND_STRING(
        "Hi, {PLAYER}. It’s Wade.\p"
        "I lost a battle today. Caterpie\n"
        "used so much string that we all\l"
        "got stuck in it!\p"
        "We’re still picking it off. Bye!") },
};

static const struct MatchCallText sMatchCallPositiveBattleTexts[REMATCH_JOHTO_ENTRIES] =
{
    [REMATCH_JOEY] = { .stringVarFuncIds = STRS_JOHTO, .text = COMPOUND_STRING(
        "Guess what, {PLAYER}!\n"
        "It’s Joey, and we won!\p"
        "My Rattata’s tail twitched the\n"
        "whole time. It’s a victory dance!\p"
        "I’m learning it, too. See you!") },
    [REMATCH_WADE] = { .stringVarFuncIds = STRS_JOHTO, .text = COMPOUND_STRING(
        "{PLAYER}! It’s Wade! We won!\p"
        "Weedle stared at the other\n"
        "Pokémon until it gave up.\p"
        "Everyone gets an extra leaf for\n"
        "dinner tonight!") },
};

static const struct MatchCallText sMatchCallPersonalizedTexts[REMATCH_JOHTO_ENTRIES] =
{
    [REMATCH_JOEY] = { .stringVarFuncIds = STRS_JOHTO, .text = COMPOUND_STRING(
        "Hi, {PLAYER}! This is Joey!\p"
        "I measured my Rattata today.\n"
        "It’s as long as three sandwiches!\p"
        "Well, two. It ate one.\n"
        "Talk to you soon!") },
    [REMATCH_WADE] = { .stringVarFuncIds = STRS_JOHTO, .text = COMPOUND_STRING(
        "Hello, {PLAYER}! Wade here.\p"
        "I’m drawing all the Pokémon\n"
        "that I find on Route 31.\p"
        "So far they all look like beans.\n"
        "I’ll keep practicing!") },
};

// Only a contact with a second team asks for a rematch, and nobody has one yet.
static const struct MatchCallText sMatchCallSameRouteBattleRequestTexts[REMATCH_JOHTO_ENTRIES] =
{
    [REMATCH_JOEY] = { .stringVarFuncIds = STRS_JOHTO, .text = COMPOUND_STRING(
        "{PLAYER}, it’s Joey! Are you on\n"
        "Route 30? So are we!\p"
        "My Rattata can’t sit still.\n"
        "Come over and battle us!") },
    [REMATCH_WADE] = { .stringVarFuncIds = STRS_JOHTO, .text = COMPOUND_STRING(
        "Hi, {PLAYER}! It’s Wade. I think\n"
        "I just saw you on Route 31!\p"
        "My team is wide awake.\n"
        "Do you have time for a battle?") },
};

static const struct MatchCallText sMatchCallDifferentRouteBattleRequestTexts[REMATCH_JOHTO_ENTRIES] =
{
    [REMATCH_JOEY] = { .stringVarFuncIds = STRS_JOHTO, .text = COMPOUND_STRING(
        "{PLAYER}! Joey here! We trained\n"
        "until my shoes wore out!\p"
        "We want to battle you again.\n"
        "We’re waiting on Route 30!") },
    [REMATCH_WADE] = { .stringVarFuncIds = STRS_JOHTO, .text = COMPOUND_STRING(
        "{PLAYER}, it’s Wade! My team has\n"
        "grown a lot since we met.\p"
        "Come and see on Route 31.\n"
        "I’d like another battle!") },
};

static const struct MatchCallText *const sMatchCallBattleTopics[] =
{
    [B_TOPIC_WILD - 1]     = sMatchCallWildBattleTexts,
    [B_TOPIC_NEGATIVE - 1] = sMatchCallNegativeBattleTexts,
    [B_TOPIC_POSITIVE - 1] = sMatchCallPositiveBattleTexts,
};

static const struct MatchCallText *const sMatchCallBattleRequestTopics[] =
{
    [REQ_TOPIC_SAME_ROUTE - 1] = sMatchCallSameRouteBattleRequestTexts,
    [REQ_TOPIC_DIFF_ROUTE - 1] = sMatchCallDifferentRouteBattleRequestTexts,
};

static const struct MatchCallText *const sMatchCallGeneralTopics[] =
{
    [GEN_TOPIC_PERSONAL - 1] = sMatchCallPersonalizedTexts,
};
#endif // IS_HGSS
