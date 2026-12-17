#ifndef DW_DUEL_H
#define DW_DUEL_H

/*
 * MOD (card duels): the rules of a card duel, with no console code in them. The same file runs in the duel overlay,
 * in the host tests (tools/dev/playtest/duel_host.py) and in the balance simulation, so a duel is a pure function of
 * the two decks, the seed and the players' choices.
 *
 * A duel in short (docs/mods/card-duels.md has the rules as a player reads them):
 * - Each player brings a deck of DUEL_DECK_SIZE cards and holds up to DUEL_HAND_SIZE in the hand.
 * - One Digimon fights at a time. The first to knock out DUEL_KOS_TO_WIN of the rival's Digimon wins.
 * - A turn is: draw, place a Digimon if there is none, feed one card to the evolution points and evolve if they
 *   reach the cost (one level at a time, same colour), then both Digimon attack once.
 * - An attack is one of three buttons chosen in secret (circle strongest, triangle, cross weakest with an effect),
 *   and each player may add one support card: any card of the hand, or the unseen top card of the deck.
 */

#include <stdint.h>

#define DUEL_DECK_SIZE 30
#define DUEL_HAND_SIZE 4
#define DUEL_KOS_TO_WIN 3
#define DUEL_TURN_LIMIT 80 /* turns of either player; past it the duel is decided on knock-outs, then HP */
#define DUEL_HP_MAX 9990
#define DUEL_CARD_NONE 0 /* card ids are the album's: 1..511; 0 is "no card" */

enum DuelLevel { DUEL_ROOKIE, DUEL_CHAMPION, DUEL_ULTIMATE, DUEL_MEGA, DUEL_LEVELS };

enum DuelColour { DUEL_FIRE, DUEL_ICE, DUEL_NATURE, DUEL_DARK, DUEL_RARE, DUEL_COLOURS };

enum DuelButton { DUEL_CIRCLE, DUEL_TRIANGLE, DUEL_CROSS, DUEL_BUTTONS, DUEL_NO_BUTTON = 0xFF };

/* What a card's cross attack does besides its damage. */
enum DuelCross {
	DUEL_X_NONE,
	DUEL_X_COUNTER_CIRCLE,   /* the rival chose that button: its attack does nothing and comes back at it */
	DUEL_X_COUNTER_TRIANGLE,
	DUEL_X_COUNTER_CROSS,
	DUEL_X_ZERO_CIRCLE,      /* the rival chose that button: its attack does nothing */
	DUEL_X_ZERO_TRIANGLE,
	DUEL_X_ZERO_CROSS,
	DUEL_X_FIRST,            /* strikes first whoever's turn it is */
	DUEL_X_DRAIN,            /* heals what it deals */
	DUEL_X_CRASH,            /* deals its own HP and is left with 10 */
	DUEL_X_JAM,              /* the rival's support card does nothing */
	DUEL_X_TRIPLE_FIRE,      /* three times the damage against that colour; + enum DuelColour */
	DUEL_X_TRIPLE_ICE,
	DUEL_X_TRIPLE_NATURE,
	DUEL_X_TRIPLE_DARK,
	DUEL_X_TRIPLE_RARE,
	DUEL_X_COUNT
};

/* What a card does as a support card. `arg` is in tens for amounts, a colour or a level where the row says so. */
enum DuelSupport {
	DUEL_S_NONE,
	DUEL_S_POWER,          /* own attack + arg*10 */
	DUEL_S_POWER_CIRCLE,   /* own circle + arg*10 */
	DUEL_S_POWER_TRIANGLE, /* own triangle + arg*10 */
	DUEL_S_POWER_CROSS,    /* own cross + arg*10 */
	DUEL_S_WEAKEN,         /* the rival's attack - arg*10 */
	DUEL_S_HEAL,           /* own HP + arg*10 */
	DUEL_S_ZERO_CIRCLE,    /* the rival's circle does nothing */
	DUEL_S_ZERO_TRIANGLE,
	DUEL_S_ZERO_CROSS,
	DUEL_S_FIRST,          /* strike first */
	DUEL_S_DOUBLE_LOW,     /* own attack x2 while own HP is at or below half of its card's */
	DUEL_S_HAND,           /* own attack + arg*10 for each card left in the hand */
	DUEL_S_SILENCE,        /* the rival's cross effect does nothing */
	DUEL_S_DOUBLE_VS,      /* own attack x2 against colour arg */
	DUEL_S_UNDERDOG,       /* own attack x2 against a Digimon of a higher level */
	DUEL_S_POINTS,         /* own evolution points + arg*10 */
	DUEL_S_SAME_COLOUR,    /* own attack + arg*10 when this card and the fighter share a colour */
	DUEL_S_COUNT
};

/* One card as the duel reads it: a row of CARD/DUELTAB.BIN (tools/card_duel.py), 12 bytes. */
typedef struct DuelCard {
	uint8_t level;   /* enum DuelLevel */
	uint8_t colour;  /* enum DuelColour */
	uint8_t hp;      /* tens */
	uint8_t attack[DUEL_BUTTONS]; /* tens */
	uint8_t cost;    /* evolution points to evolve into it, tens (0 for a Rookie) */
	uint8_t plus;    /* evolution points it gives when fed, tens */
	uint8_t cross;   /* enum DuelCross */
	uint8_t support; /* enum DuelSupport */
	uint8_t arg;     /* the support's amount, colour or level */
	uint8_t flags;   /* bit 0: the row is a card; bit 1: kept out of the rivals' decks and the prizes */
} DuelCard;

#define DUEL_CARD_REAL 1
#define DUEL_CARD_KEPT 2

enum DuelPhase {
	DUEL_PHASE_PLACE,   /* the turn's player has no fighter: duelPlace or duelMulligan */
	DUEL_PHASE_EVOLVE,  /* duelFeed and duelEvolve, each at most once, then duelToBattle */
	DUEL_PHASE_ATTACK,  /* both players duelSetAttack */
	DUEL_PHASE_SUPPORT, /* duelSupportTurn() says who chooses; duelSetSupport */
	DUEL_PHASE_RESOLVE, /* duelResolve, then the turn passes */
	DUEL_PHASE_OVER
};

/* Support choices besides a hand slot 0..DUEL_HAND_SIZE-1. */
#define DUEL_SUPPORT_NONE 0xFF
#define DUEL_SUPPORT_DECK 0xFE /* the unseen top card of the deck */

typedef struct DuelSide {
	uint16_t deck[DUEL_DECK_SIZE]; /* deck[deckCount-1] is the top */
	uint16_t hand[DUEL_HAND_SIZE]; /* DUEL_CARD_NONE marks an empty slot */
	uint16_t active;               /* the fighter's card, or DUEL_CARD_NONE */
	int16_t hp;
	uint8_t deckCount;
	uint8_t points;   /* evolution points, tens */
	uint8_t kos;      /* knock-outs scored */
	uint8_t weak;     /* the fighter was placed above Rookie: its HP and attacks are shifted right by this */
	uint8_t fed;      /* this turn: a card went to the points */
	uint8_t evolved;  /* this turn: the fighter evolved */
	uint8_t mulligan; /* this turn: the hand was thrown away */
	uint8_t button;   /* enum DuelButton chosen this turn, or DUEL_NO_BUTTON */
	uint8_t support;  /* hand slot, DUEL_SUPPORT_DECK or DUEL_SUPPORT_NONE */
	uint8_t supportSet;
	uint16_t supportCard; /* the card played as support, once it is known */
	uint8_t quirk;        /* the computer's habits (DUEL_Q_*): its deck's spare byte; set after duelInit */
} DuelSide;

typedef struct Duel {
	const DuelCard *cards; /* the table, indexed by card id */
	uint16_t cardCount;
	uint32_t seed;
	DuelSide side[2];
	uint8_t turn;   /* whose turn: 0 or 1 */
	uint8_t phase;  /* enum DuelPhase */
	uint8_t winner; /* 0, 1 or 2 for a draw; valid in DUEL_PHASE_OVER */
	uint8_t turns;  /* turns played */
} Duel;

/* What a resolved exchange did, for the screen to play back. `first` is who struck first. */
typedef struct DuelStrike {
	uint8_t by;       /* the striker */
	uint8_t happened; /* 0 when the striker was knocked out before its turn to strike */
	uint8_t button;
	uint8_t effect;   /* the cross effect that applied, or DUEL_X_NONE */
	int16_t power;    /* damage dealt */
	int16_t healed;   /* HP the striker won back (drain) */
	uint8_t ko;       /* the target was knocked out */
} DuelStrike;

typedef struct DuelExchange {
	DuelStrike strike[2]; /* in the order they happened */
	uint16_t support[2];  /* the support cards as played, by player; DUEL_CARD_NONE for none */
	uint8_t supportDone[2]; /* 0 when the support was jammed or had nothing to do */
	int16_t hpAfter[2];
} DuelExchange;

void duelInit(Duel *d, const DuelCard *cards, int32_t cardCount, const uint16_t *deck0, const uint16_t *deck1,
              uint32_t seed);
uint32_t duelRandom(Duel *d);

const DuelCard *duelCard(const Duel *d, int32_t id);
int32_t duelHandCount(const Duel *d, int32_t player);
int32_t duelActiveAttack(const Duel *d, int32_t player, int32_t button);
int32_t duelActiveMaxHp(const Duel *d, int32_t player);

/* Each returns 1 when it applied and 0 when the rules refuse it (nothing changes then). */
int32_t duelCanMulligan(const Duel *d, int32_t player);
int32_t duelMulligan(Duel *d, int32_t player);
int32_t duelPlace(Duel *d, int32_t player, int32_t slot);
int32_t duelCanFeed(const Duel *d, int32_t player, int32_t slot);
int32_t duelFeed(Duel *d, int32_t player, int32_t slot);
int32_t duelCanEvolve(const Duel *d, int32_t player, int32_t slot);
int32_t duelEvolve(Duel *d, int32_t player, int32_t slot);
int32_t duelToBattle(Duel *d);
int32_t duelSetAttack(Duel *d, int32_t player, int32_t button);
int32_t duelFirstStriker(const Duel *d); /* by the turn alone, before effects */
int32_t duelSupportTurn(const Duel *d);  /* who chooses a support now, or -1 */
int32_t duelSetSupport(Duel *d, int32_t player, int32_t choice);
int32_t duelResolve(Duel *d, DuelExchange *out);

/* A legal deck: DUEL_DECK_SIZE real cards, no more than DUEL_COPIES_MAX of one. */
#define DUEL_COPIES_MAX 4
int32_t duelDeckLegal(const DuelCard *cards, int32_t cardCount, const uint16_t *deck);

/* The computer's player. `skill` 0 plays at random among sensible moves, 1 plays the odds, 2 also reads the rival.
 * Its habits are the side's `quirk` byte (a rival's row of tools/card_duel.py RIVALS); 0 plays as reckoned: */
#define DUEL_Q_FAVOURITE(q) ((q) & 3)                 /* 1..3: a button it likes (circle, triangle, cross); 0 none */
#define DUEL_Q_FONDNESS(q) (((q) >> 2 & 3) * 20 + 20) /* how often it presses that button at once, percent */
#define DUEL_Q_SUPPORTS(q) ((q) >> 4 & 3)             /* support cards: 0 as reckoned, 1 freely, 2 saved, 3 hoarded */
#define DUEL_Q_FEEDER 0x40                            /* feeds a card every turn it does not evolve */
#define DUEL_Q_LESSON 0x80                            /* the guided duel: the screen gives hints and no prize */
void duelAiAct(Duel *d, int32_t player, int32_t skill);

#endif
