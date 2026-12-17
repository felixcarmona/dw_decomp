#ifndef DW_TOURNAMENT_H
#define DW_TOURNAMENT_H

#include <dw/types.h>

#define TOURNAMENT_ARRAY_SIZE	30

extern uint8_t TOURNAMENT_SCHEDULE[];
extern char *TOURNAMENT_GRADES[];

extern uint8_t *DGET_BUFFER;
extern uint8_t TOURNAMENT_SELECTED_COLUMN;
extern uint8_t TOURNAMENT_SELECTED_ROW;

uint32_t minutesOfDay(void);
uint8_t *getCupDataJumpTable(uint8_t section, uint8_t id);
uint8_t *getCupDataJumpTableEntry(uint8_t *scriptPtr, uint8_t id);
void updateTournamentRegistration(void);
void scriptStartTournament(void);
void scriptCheckTournamentMedal(void);
int32_t modCupWonTrigger(int32_t cup); /* utils2.c */
int32_t checkTournamentMedalConditions(void);

/*
 * MOD (medals as data): when a medal is awarded. The rows start empty (medal -1) and tools/balance.py build writes them from
 * content/tables/medals.json. A row is checked every tamer tick (MOD_MEDAL_TICK), by the script routine 0x16 (MOD_MEDAL_SCRIPT, `text`
 * is the textbox shown), or both, and may raise the tamer level (MOD_MEDAL_LEVEL_UP).
 */
#define MOD_MEDAL_MAX		23
#define MOD_MEDAL_TICK		1
#define MOD_MEDAL_SCRIPT	2
#define MOD_MEDAL_LEVEL_UP	4
/* MOD (classic and Horizon medals): the OPTIONS switch a row waits for, and whether its medal is hidden while that is off */
#define MOD_MEDAL_NEW_DIGIMON	8
#define MOD_MEDAL_NEW_CARDS	16
#define MOD_MEDAL_STORY		32
#define MOD_MEDAL_HIDE		64
/* where the original game's residents end: the ids from here on are Horizon's (the City page marks them) */
#define MOD_ORIGINAL_RESIDENTS_END	59
#define MOD_MEDAL_HARD_CLEAR	26 /* retired: never awarded, never shown (modMedalHidden); a save that has it keeps the bit */
#define MOD_MEDAL_CHAOS_BREAKER	27 /* the story gives it (NeoCrimson beaten, trigger 637); its MOD_MEDALS row only hides it */
#define MOD_MEDAL_LAST_FAREWELL	28 /* the story gives it (a departed partner's spirit beaten, trigger 638); it has no MOD_MEDALS row */
#define MOD_MEDAL_CARD_MASTER	29 /* the story gives it (every card duel rival beaten, trigger 639); no MOD_MEDALS row */
#define MOD_MEDAL_COUNT		30 /* medals 0..19 are the triggers 0x16C.., medal 20 is trigger 641, 21..26 are 643.., 27..29 are 637..639 (MEDAL_TRIGGER) */
enum {
	MOD_MEDAL_ALL_TRIGGERS = 1, /* a = first trigger, b = how many: all set */
	MOD_MEDAL_WINS,             /* tournament wins >= a */
	MOD_MEDAL_ALL_CARDS,        /* every card below the id b owned (b = 0: every card), and trigger a set (a = -1: no trigger) */
	MOD_MEDAL_ALL_MOVES,        /* the first a techniques learned */
	MOD_MEDAL_STATS,            /* HP and MP >= a, the other four stats >= b */
	MOD_MEDAL_MONEY,            /* money == a */
	MOD_MEDAL_YEAR,             /* year == a */
	MOD_MEDAL_ALL_RAISED,       /* the species a .. b - 1 raised once */
	MOD_MEDAL_FISH,             /* fish caught >= a */
	MOD_MEDAL_ALL_PARTNERS,     /* every species of the partner list raised once */
	MOD_MEDAL_RESIDENTS,        /* every city resident recruited (a = 1: the original game's only) */
	MOD_MEDAL_EVERY_MOVE,       /* the first a techniques and every technique of the new rows learned */
	MOD_MEDAL_ALL_CUPS,         /* every cup of the mask (a: cups 0..31, b: 32..63) won */
	MOD_MEDAL_TAMER_LEVEL,      /* tamer level >= a */
};
typedef struct {
	int16_t medal; /* -1 = unused row */
	int8_t kind;
	int8_t flags;
	int8_t text;
	int8_t pad;
	int32_t a;
	int32_t b;
} ModMedal;
extern ModMedal MOD_MEDALS[MOD_MEDAL_MAX];
int32_t modMedalHolds(ModMedal *m);
int32_t modMedalCount(ModMedal *m, int32_t *need);
int32_t modMedalHidden(int32_t medal);
int32_t modCityResidents(int32_t originals, int32_t *total);

void initTournamentSchedule(void);
void initTournamentInfo(int32_t source);
void fillEnabledTournamentTable(void);
void buildScheduleLabels(void);
void buildScheduleEntries(void);
void tickTournamentSchedule(void);
void renderTournamentSchedule(void);
void renderTournamentTextbox(void);
void tickTournamentInfo(void);
void renderTournamentInfo(void);
int32_t isTournamentEnabled(uint8_t tournament);
int32_t tournamentCheckFair(uint8_t value);
int32_t tournamentCheckEligible(uint8_t tournament);

#endif
