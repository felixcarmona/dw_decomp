#ifndef DW_MOD_QOL_H
#define DW_MOD_QOL_H

#include <dw/types.h>

/* MOD (quality of life, src/main/mod_qol.c) */

/* a plate at (x, y) with text (the letters R x S T A > B, digits, / and spaces): the letters from index hi on in (r, g, b), the
   others white */
void modPlate(int32_t x, int32_t y, const char *text, int32_t hi, int32_t r, int32_t g, int32_t b);
/* Arm only when routine 0x1e starts the screen-49 shift; removed on leaving the screen. */
void modShopPlateAdd(void);
/* the battle speed (BTL, STD, VS): before each tick of a battle's loop, held = the fight stays at x1; after the pad is
   read, R2 switches x1 / x2; the plate (object 0x19b) in the bottom right corner. MOD_SPEED_FIGHT: the plate is up */
extern int8_t MOD_SPEED_FIGHT;
void modSpeedBeforeTick(int32_t held);
void modSpeedInput(void);
void modSpeedPlateAdd(void);
void modSpeedPlateRemove(void);
/* the tallies' skip hint: modCountHintDraw when the counting box opens (draws the line into the text area); each frame
   modCountHintRow draws the divider at y of the box (x, w) and, when show, the line centred 4 below it */
#define MOD_COUNT_ROW_H 17 /* what the box grows by: the divider and the line under it */
void modCountHintDraw(void);
void modCountHintRow(int32_t x, int32_t w, int32_t y, int32_t show, int32_t layer);

/* why a block stops (MOD_TB_LEARNED is the block's own check) after a session that started at minute t0 of the day, with the gym's tiredness rule tiredAt */
enum { MOD_TB_GO, MOD_TB_HUNGRY, MOD_TB_TOILET, MOD_TB_SLEEPY, MOD_TB_TIRED, MOD_TB_UNWELL, MOD_TB_EVOLVE, MOD_TB_LIFE,
       MOD_TB_LEARNED };
int32_t modTrainStopReason(int32_t t0, int32_t tiredAt);

/* the evolution's cancel (mod_qol.c): bit 0 this evolution may be cancelled, bit 1 one was cancelled and none is
   offered until the partner has slept */
#define MOD_EVO_CANCEL_ALLOWED 1
#define MOD_EVO_CANCEL_HELD 2
extern int8_t MOD_EVO_CANCEL;
extern char MOD_EVO_CANCEL_TEXT[];
void modEvoCancelDraw(int32_t hold, int32_t ticks, int32_t w, int32_t row);

/* the partner's line (mod_qol.c): the state each form of this egg arrived with, newest first, for the save machine's
   rewind. Entry 0 is the current form; a rewind takes it off and gives the partner the one after it back. Five forms
   hold a whole line from In-training to Mega; a sixth (the Fresh one, or a form that evolved within its level) drops
   the oldest. Saved bit-packed as record SAVE_TAG_PARTNER_LINE (MOD_LINE_RECORD bytes, modPartnerLineRecord). */
#define MOD_LINE_MAX 5
typedef struct {
	int16_t species, hp, mp, off, def, speed, brain, lifetime, age, weight;
} ModLineEntry;
typedef struct {
	uint8_t count;   /* entries in use */
	uint8_t used;    /* rewinds this egg has made */
	uint8_t rewound; /* bit n: the partner was rewound out of level n (its tamer-level roll is not given again); bit 7: this egg had its remodel (digimon routine 18) */
	uint8_t pending; /* a rewind the script started, or an evolution item used (no tamer-level roll), for EVL_applyEvolution (always 0 when saved) */
	ModLineEntry entry[MOD_LINE_MAX];
} ModPartnerLine;
#define MOD_LINE_ENTRY_BYTES 16 /* 127 bits: species 10, hp 15, mp 15, off/def/speed/brain 14, lifetime 15, age 8, weight 8 */
#define MOD_LINE_RECORD (3 + MOD_LINE_MAX * MOD_LINE_ENTRY_BYTES) /* count, used, rewound, then the packed entries */
extern ModPartnerLine MOD_PARTNER_LINE;
void modPartnerLineRecord(uint8_t *rec, int32_t load);
void modPartnerLinePush(int32_t oldType);
#define modPartnerLineStart() modPartnerLinePush(-1) /* a new egg */
void modPartnerLineQuery(int32_t start);

#endif
