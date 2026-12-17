#include <dw/traits.h>
#include <libgpu.h>
#include <libgs.h>

#include <dw/mod_rules.h>
#include <dw/mod_font.h>
#include <dw/caps.h> /* MOD (caps) */
#include <dw/clock.h>
#include <dw/entity.h>
#include <dw/font.h>
#include <dw/input.h>
#include <dw/line.h>
#include <dw/mod_qol.h> /* MOD (skip hint) */
#include <dw/params.h>
#include <dw/partner.h>
#include <dw/script.h>
#include <dw/sound.h>
#include <dw/training.h>
#include <dw/trn2.h>
#include <dw/types.h>
#include <dw/ui.h>
#include <dw/version.h>
#include <text/trn2/trn2_hud.h> /* MOD (training block) */

extern int16_t STATS_GAINS[6];
extern int16_t INITIAL_COMBAT_STATS[][6];
extern uint32_t POLLED_INPUT;
extern uint32_t POLLED_INPUT_PREVIOUS;
extern char MAIN_D_80124C0C[];
extern char MAIN_D_80124C54[];
extern GsOT *ACTIVE_ORDERING_TABLE;

uint8_t getItemCount(ItemId type);
int32_t TRN2_statGainsAreZero(void); /* MOD (skip hint) */
void worldPosToScreenPos(TrainingSpot *item, SVECTOR *out);
void renderNumber(int32_t a, int32_t x, int32_t y, int32_t digits, int32_t value, int32_t layer);
void renderString(int32_t a, int32_t b, int32_t c, int32_t d, int32_t e, int32_t f, int32_t g, int32_t h, int32_t i);
void setPosDataPolyFT4(POLY_FT4 *prim, int32_t x, int32_t y, int32_t w, int32_t h);
void TRN2_tickPostTrainingStatsBox();
void setEntityTextDigit(POLY_FT4 *poly, int32_t x, int32_t y);
void setUVDataPolyFT4(POLY_FT4 *p, int32_t u, int32_t v, int32_t w, int32_t h);
void tickConditionBoundaries(void);
void TRN2_renderPostTrainingStatsBox(int16_t depth);
int32_t TRN2_getTrainingSpotScreenPos(int32_t key, int32_t sub, SVECTOR *out);

static void *trn2_hud_functions[] = {
	TRN2_getTrainingSpotScreenPos,
	TRN2_renderSlotSession,
	TRN2_tickSlotSession,
	TRN2_closeUIBox,
	TRN2_renderPostTrainingStatsBox,
	TRN2_tickPostTrainingStatsBox,
	TRN2_createPostTrainingStatsBox,
	TRN2_applyBaseStats,
	TRN2_saveBaseStats,
	TRN2_advanceTrainingTime,
	TRN2_calculateTrainingMultiplier,
};

/* "所持金" (money held) */
static char MAIN_D_80134BE0[] = "\x8f\x8a\x8e\x9d\x8b\xe0";

uint16_t MAIN_D_801353CE;
int16_t MAIN_D_801353D0;
int16_t MAIN_D_801353D2;
int32_t MAIN_D_801353D4;
int8_t MAIN_D_801353D8[6];
int16_t MAIN_D_801353DE;
int16_t MAIN_D_801353E0[4];

static void *trn2_hud_sbss_order[] = {
	&MAIN_D_801353E0,
	&MAIN_D_801353DE,
	&MAIN_D_801353D8,
	&MAIN_D_801353D4,
	&MAIN_D_801353D2,
	&MAIN_D_801353D0,
	&MAIN_D_801353CE,
};

// clang-format off
int8_t TRN2_D_8008DAA8[3][13] = {
	{ 0x1, 0x2, 0x3, 0x4, 0x5, 0x6, 0x7, 0x1, 0x3, 0x5, 0x2, 0x4, 0x6 },
	{ 0x6, 0x4, 0x2, 0x5, 0x3, 0x1, 0x2, 0x5, 0x3, 0x6, 0x1, 0x4, 0x7 },
	{ 0x7, 0x6, 0x5, 0x4, 0x6, 0x5, 0x4, 0x3, 0x2, 0x1, 0x3, 0x2, 0x1 },
};

TrainingSpot TRN2_D_8008DAD0[7] = {
	{ 0x3f2, 0x0, -0x3cf, 0x0 },
	{ -0x1fa, 0x0, -0x791, 0x2 },
	{ -0x315, 0x0, -0x36b, 0x3 },
	{ 0x598, 0x0, 0x4fc, 0x1 },
	{ 0xc, 0x0, 0x1bd, 0x4 },
	{ -0x6f3, 0x0, 0x824, 0x5 },
	{ 0x0, 0x0, 0x0, -0x1 },
};

TrainingSpot TRN2_D_8008DB08[3] = {
	{ -0x33d, 0x0, 0x1003, 0x2 },
	{ 0x2fe, 0x0, 0x6a, 0x4 },
	{ 0x0, 0x0, 0x0, -0x1 },
};

TrainingSpot TRN2_D_8008DB20[2] = {
	{ 0x59a, 0x0, -0x11b, 0x1 },
	{ 0x0, 0x0, 0x0, -0x1 },
};

TrainingSpot TRN2_D_8008DB30[3] = {
	{ -0x52b, 0x0, 0x540, 0x2 },
	{ -0x228, 0x0, 0x6be, 0x0 },
	{ 0x0, 0x0, 0x0, -0x1 },
};

TrainingSpot TRN2_D_8008DB48[3] = {
	{ 0x2ee, 0x0, 0x7f8, 0x4 },
	{ -0xcc, 0x0, 0x962, 0x3 },
	{ 0x0, 0x0, 0x0, -0x1 },
};

TrainingSpot TRN2_D_8008DB60[3] = {
	{ 0x5e9, 0x0, 0x5b, 0x2 },
	{ 0x0, 0x0, 0x3e8, 0x0 },
	{ 0x0, 0x0, 0x0, -0x1 },
};

TrainingSpot TRN2_D_8008DB78[2] = {
	{ -0x7e1, 0x0, 0x562, 0x5 },
	{ 0x0, 0x0, 0x0, -0x1 },
};

MapTrainingSpots TRN2_TRAINING_SPOTS[8] = {
	{ 0x70, TRN2_D_8008DAD0 },
	{ 0x4e, TRN2_D_8008DB08 },
	{ 0xa5, TRN2_D_8008DB20 },
	{ 0x6b, TRN2_D_8008DB30 },
	{ 0x6c, TRN2_D_8008DB48 },
	{ 0x63, TRN2_D_8008DB60 },
	{ 0x77, TRN2_D_8008DB78 },
	{ -0x1, NULL },
};
// clang-format on

/*
 * MOD (training as data): the gain multiplier of the second gym set is the first one's rule over this overlay's own tables (written by tools/balance.py from
 * content/tables/training.json "training2"; -1 = does not exist). It was 100 % in the code before and ignored training.json.
 */
int16_t MOD_TRAIN2_NUM[MOD_TRAIN_MODES][MOD_TRAIN_TYPES] = {
	{ -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1 },
	{ -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1 },
};
int16_t MOD_TRAIN2_LEVEL[MOD_TRAIN_LEVELS] = { -1, -1, -1, -1, -1, -1, -1, -1 };
ModTrainBonus MOD_TRAIN2_BONUS[MOD_TRAIN_BONUS_MAX] = {
	{ -1, 0, 0, 0, 1 }, { -1, 0, 0, 0, 1 }, { -1, 0, 0, 0, 1 }, { -1, 0, 0, 0, 1 }, { -1, 0, 0, 0, 1 }, { -1, 0, 0, 0, 1 },
};

int16_t TRN2_calculateTrainingMultiplier(type, mode)
	int32_t type;
	int16_t mode;
{
	uint32_t num;
	uint32_t den;
	uint8_t tt;
	int32_t lv;
	int32_t i;
	ModTrainBonus *bonus;
	int16_t counter;

	if (mode < 0 || mode >= MOD_TRAIN_MODES) {
		return 0;
	}
	tt = RAISE_ROW(type).trainingType;
	if (tt >= MOD_TRAIN_TYPES) {
		tt = MOD_TRAIN_TYPES - 1;
	}
	lv = DIGI_PARA(type).level;
	if (lv >= MOD_TRAIN_LEVELS) {
		lv = MOD_TRAIN_LEVELS - 1;
	}
	if (MOD_TRAIN2_NUM[mode][tt] < 0 || MOD_TRAIN2_LEVEL[lv] < 0) {
		return 0;
	}
	num = MOD_TRAIN2_NUM[mode][tt] * MOD_TRAIN2_LEVEL[lv];
	den = 100;
	for (i = 0; i < MOD_TRAIN_BONUS_MAX; i++) {
		bonus = &MOD_TRAIN2_BONUS[i];
		if (bonus->kind < 0 || bonus->den <= 0 || (bonus->modes & (1 << mode)) == 0) {
			continue;
		}
		if (bonus->kind == 0 && isTriggerSet(bonus->arg) == 1) {
			num = num * bonus->num;
			den = den * bonus->den;
		} else if (bonus->kind == 1) {
			counter = mode < 3 ? (&PARTNER_PARA.upgradeHPcounter)[mode] : (&PARTNER_PARA.upgradeDefenseCounter)[mode - 3];
			if (counter >= bonus->arg) {
				num = num * bonus->num;
				den = den * bonus->den;
			}
		} else if (bonus->kind == 2 && getItemCount(bonus->arg) > 0) {
			num = num * bonus->num;
			den = den * bonus->den;
		}
	}

	return (num * 10) / den;
}

/* MOD (training block) */
#define TB(name) TRN2_##name
#define TB_SLOT MAIN_D_801353BC
#define TB_RULES MOD_TRAIN2_RULES
#define TB_START_MIN (MAIN_D_801353D0 * 60 + MAIN_D_801353D2)
#include "../trn/trn_block.h"

void TRN2_advanceTrainingTime(int16_t tiredGain, int16_t energyLoss, int16_t happyLoss)
{
	int16_t clockHour;

	if (MOD_TRAIT(TRAIT_TIRELESS)) tiredGain -= tiredGain / 8; /* MOD (traits) */
	PARTNER_PARA.tiredness += tiredGain;
	PARTNER_PARA.energyLevel -= energyLoss;
	PARTNER_PARA.happiness -= happyLoss;
	if (MOD_TRAIN2_RULES[MOD_TR_TIRED_AT] >= 0 && PARTNER_PARA.tiredness >= MOD_TRAIN2_RULES[MOD_TR_TIRED_AT]) { /* MOD (training as data): the session's rules */
		PARTNER_PARA.happiness -= MOD_TRAIN2_RULES[MOD_TR_PEN_HAPPY] > 0 ? MOD_TRAIN2_RULES[MOD_TR_PEN_HAPPY] : 0;
		PARTNER_PARA.discipline -= MOD_TRAIN2_RULES[MOD_TR_PEN_DISC] > 0 ? MOD_TRAIN2_RULES[MOD_TR_PEN_DISC] : 0;
	}

	CURRENT_FRAME = MAIN_D_801353CE + 0x4b0;
	HOUR = MAIN_D_801353D0 + 1;
	if (HOUR >= 0x18) {
		PARTNER_PARA.age++;
		DAY++;
		dailyPStatTrigger();
		HOUR -= 0x18;
		CURRENT_FRAME -= 0x7080;
		if (DAY >= 30) { /* MOD: the field clock and tournament calendar have 30 days. */
			DAY = 0;
			YEAR++;
			if (YEAR >= 0x64) {
				YEAR = 0;
			}
		}
	}

	clockHour = HOUR % 12;
	updateMinuteHand(HOUR, MINUTE);
	if ((HOUR % 4) == 0) {
		if (MOD_TRAIN2_RULES[MOD_TR_LIFE_BELOW] >= 0 && MOD_TRAIN2_RULES[MOD_TR_LIFE_PER] > 0 && PARTNER_PARA.happiness < MOD_TRAIN2_RULES[MOD_TR_LIFE_BELOW]) {
			PARTNER_PARA.remainingLifetime = PARTNER_PARA.remainingLifetime - (((PARTNER_PARA.happiness - MOD_TRAIN2_RULES[MOD_TR_LIFE_BELOW]) / -MOD_TRAIN2_RULES[MOD_TR_LIFE_PER]) + 1);
		}
	}

	if (PARTNER_PARA.condition & 1) {
		PARTNER_PARA.sicknessCounter++;
		PARTNER_PARA.missedSleepHours++;
	}

	if (PARTNER_PARA.condition & 4) {
		PARTNER_PARA.starvationTimer -= MOD_TRAIN2_RULES[MOD_TR_STARVE] > 0 ? MOD_TRAIN2_RULES[MOD_TR_STARVE] : 0;
		if (PARTNER_PARA.starvationTimer <= 0) {
			if (PARTNER_PARA.energyLevel < RAISE_ROW(PARTNER_ENTITY.digimonEntity.entity.type).energyThreshold) {
				PARTNER_PARA.careMistakes++;
			}
		}
	} else {
		PARTNER_PARA.foodLevel -= MOD_TRAIN2_RULES[MOD_TR_FOOD] > 0 ? MOD_TRAIN2_RULES[MOD_TR_FOOD] : 0;
	}

	PARTNER_PARA.energyLevel -= RAISE_ROW(PARTNER_ENTITY.digimonEntity.entity.type).energyUsage;
	if (PARTNER_PARA.condition & 8) {
		PARTNER_PARA.poopingTimer -= 0x4b0;
	} else {
		PARTNER_PARA.poopLevel -= MOD_TRAIN2_RULES[MOD_TR_POOP] > 0 ? MOD_TRAIN2_RULES[MOD_TR_POOP] : 0;
	}

	PARTNER_PARA.remainingLifetime -= MOD_TRAIN2_RULES[MOD_TR_LIFE_COST] > 0 ? MOD_TRAIN2_RULES[MOD_TR_LIFE_COST] : 0;
	PARTNER_PARA.evoTimer++;
	if (PARTNER_PARA.remainingLifetime < 0) {
		PARTNER_PARA.remainingLifetime = 0;
	}

	if (PARTNER_PARA.condition & 0x20) {
		PARTNER_PARA.injuryTimer++;
	}

	if (PARTNER_PARA.condition & 0x40) {
		PARTNER_PARA.sicknessTimer++;
	}

	tickConditionBoundaries();
}

void TRN2_saveBaseStats(void)
{
	INITIAL_COMBAT_STATS[0][0] = PARTNER_ENTITY.digimonEntity.stats.base.hp;
	INITIAL_COMBAT_STATS[0][1] = PARTNER_ENTITY.digimonEntity.stats.base.mp;
	INITIAL_COMBAT_STATS[0][2] = PARTNER_ENTITY.digimonEntity.stats.base.off;
	INITIAL_COMBAT_STATS[0][3] = PARTNER_ENTITY.digimonEntity.stats.base.def;
	INITIAL_COMBAT_STATS[0][4] = PARTNER_ENTITY.digimonEntity.stats.base.speed;
	INITIAL_COMBAT_STATS[0][5] = PARTNER_ENTITY.digimonEntity.stats.base.brain;
}

void TRN2_applyBaseStats(void)
{
	PARTNER_ENTITY.digimonEntity.stats.base.hp = INITIAL_COMBAT_STATS[0][0];
	PARTNER_ENTITY.digimonEntity.stats.base.mp = INITIAL_COMBAT_STATS[0][1];
	PARTNER_ENTITY.digimonEntity.stats.base.off = INITIAL_COMBAT_STATS[0][2];
	PARTNER_ENTITY.digimonEntity.stats.base.def = INITIAL_COMBAT_STATS[0][3];
	PARTNER_ENTITY.digimonEntity.stats.base.speed = INITIAL_COMBAT_STATS[0][4];
	PARTNER_ENTITY.digimonEntity.stats.base.brain = INITIAL_COMBAT_STATS[0][5];
}

/* MOD (training block, src/trn/trn_block.h): a block opens the box once, after its last session */
void TRN2_createPostTrainingStatsBox(void)
{
	MOD_CAP_STATS_GAINS(); /* MOD (mega ceiling): every session, a block's too; expanded here, as BTL may not be loaded */
	if (TRN2_MOD_QUIET) {
		return;
	}
	clearTextArea();
	TRN2_modOpenStatsBox();
}

void TRN2_modOpenStatsBox(void)
{
	int32_t i;
	DVECTOR screenPos;
	RECT finalPos;
	RECT startPos;

	MAIN_D_801353D4 = 0;

	for (i = 0; i < 6; i++) {
		if (STATS_GAINS[i] == 0) {
			MAIN_D_801353D8[i] = 0;
		} else {
			MAIN_D_801353D8[i] = 1;
		}
	}

	for (i = 0; i < 4; i++) {
		if (i < 3) {
			drawString(&MAIN_D_80124C0C[(i * 2) * 12], 0, (i * 12) * 2);
			drawString(&MAIN_D_80124C0C[((i * 2) + 1) * 12], 0, ((i * 2) + 1) * 12);
		}
		if (i == 3) {
			drawString(MAIN_D_80134BE0, 0, 84);
			DRAW_STRING_CELLS(MAIN_D_80124C54, 0, 240);
		}
		DrawSync(0);
	}

	MAIN_D_801353DE = 100;

	setRECT(&finalPos, -94, -78, 188, 96);
	/* MOD (skip hint, patch 0333): a row at the bottom for "Press × to skip" while the gains count */
	if (!TRN2_statGainsAreZero()) {
		finalPos.h += MOD_COUNT_ROW_H;
		modCountHintDraw();
	}

	getEntityScreenPos(ENTITY_TABLE[1], 1, &screenPos);

	setRECT(&startPos, screenPos.vx - 5, screenPos.vy - 5, 10, 10);
	createAnimatedUIBox(1, 0, 2, &finalPos, &startPos, TRN2_tickPostTrainingStatsBox, (RenderFunction)TRN2_renderPostTrainingStatsBox);
}

void TRN2_tickPostTrainingStatsBox(void)
{
	int32_t i;

	if (MAIN_D_801353DE > 0) {
		MAIN_D_801353DE--;
	}

	for (i = 0; i < 6; i++) {
		if (STATS_GAINS[i] != 0) {
			break;
		}
	}

	/* A face-button edge on pad 1 still counts with other buttons or pad 2 held. */
	if ((POLLED_INPUT & ~POLLED_INPUT_PREVIOUS) & (CONFIRM_BUTTON | CANCEL_BUTTON)) {
		MAIN_D_801353D4 = 1;
	}

	if (MAIN_D_801353D4 != 1) {
		return;
	}

	for (i = 0; i < 6; i++) {
		if (STATS_GAINS[i] != 0) {
			/* MOD (caps): summed in 32 bits, the new limits (were
			 * 9999 / 999) */
			{
				int32_t sum = INITIAL_COMBAT_STATS[0][i] + STATS_GAINS[i];

				if ((STATS_GAINS[i] > 0) && (sum > CAP_OF_STAT_INDEX(i))) {
					sum = CAP_OF_STAT_INDEX(i);
				}
				INITIAL_COMBAT_STATS[0][i] = sum;
			}
			STATS_GAINS[i] = 0;
		}
	}

	MAIN_D_801353DE = 0;
}

void TRN2_renderPostTrainingStatsBox(int16_t depth)
{
	RECT *box = &UI_BOX_DATA[1].finalPos;
	GsBOXF rect;
	int32_t i;
	int32_t first;
	int16_t y;

	first = 1;
	for (i = 0; i < 6; i++) {
		if (STATS_GAINS[i] == 0) {
			continue;
		}
		if ((MAIN_D_801353DE == 0) && (STATS_GAINS[i] > 0) && (first == 1)) {
			playSound(0, 0x16);
			STATS_GAINS[i] -= 1;
			INITIAL_COMBAT_STATS[0][i] += 1;

			/* MOD (caps): the new limits (were 9999 / 999) */
			if (INITIAL_COMBAT_STATS[0][i] > CAP_OF_STAT_INDEX(i)) {
				INITIAL_COMBAT_STATS[0][i] = CAP_OF_STAT_INDEX(i);
			}
			first = 0;
		}
		if (STATS_GAINS[i] != 0) {
			POLY_FT4 *prim = (POLY_FT4 *)GsGetWorkBase();
			setEntityTextDigit(prim, 256, 491);
			setRGB0(prim, 0x80, 0x80, 0x80);
			setUVDataPolyFT4(prim, 96, 180, 12, 12);
			setPosDataPolyFT4(prim, box->x + 130, (box->y + 9) + (i * 13), 12, 12);
			AddPrim((ACTIVE_ORDERING_TABLE->org + 6) - depth, prim++);
			GsSetWorkBase((PACKET *)prim);
		}
		/* MOD (caps): a wider gain grows to the right, into the free part of the box */
		renderNumber(5, box->x + 142, (box->y + 9) + (i * 13), CAPS_DIGITS(3, STATS_GAINS[i]), STATS_GAINS[i], 6 - depth);
	}

	for (i = 0; i < 6; i++) {
		renderNumber(0, box->x + 68, (box->y + 9) + (i * 13), 4, INITIAL_COMBAT_STATS[0][i], 6 - depth);
	}

	/* MOD (skip hint): the column's divider stops over the hint's row, which is drawn while a gain counts */
	y = (box->h > 96) ? box->y + 90 : (box->y + box->h) - 3;
	drawLine2P(0xfad990, box->x + 122, box->y + 2, box->x + 122, y, 6 - depth, 0);
	drawLine2P(0x20202, box->x + 123, box->y + 2, box->x + 123, y, 6 - depth, 0);
	if (box->h > 96) {
		modCountHintRow(box->x, box->w, box->y + 91, !TRN2_statGainsAreZero(), 6 - depth);
	}

	for (i = 0; i < 6; i++) {
		renderString(4, box->x + 10, (box->y + 9) + (i * 13), 48, 12, 0, i * 12, 6 - depth, 0);
	}

	rect.attribute = 0;
	rect.x = box->x + 66;
	rect.h = 2;

	for (i = 0; i < 6; i++) {
		y = (box->y + 20) + (i * 13);
		rect.y = y - 2;

		/* MOD (caps): full at the old limit (the bar has no room past it) */
		if (i < 2) {
			rect.w = (CAPS_MIN(INITIAL_COMBAT_STATS[0][i], 9999) * 50) / 9999;
		} else {
			rect.w = (CAPS_MIN(INITIAL_COMBAT_STATS[0][i], 999) * 50) / 999;
		}
		switch (MAIN_D_801353D8[i]) {
		case 0:
			rect.r = rect.g = rect.b = 0x78;
			GsSortBoxFill(&rect, ACTIVE_ORDERING_TABLE, (uint16_t)(6 - depth));
			rect.r = rect.g = rect.b = 0x28;
			break;
		case 1:
			rect.r = 0x69;
			rect.g = 0xc2;
			rect.b = 0xff;
			GsSortBoxFill(&rect, ACTIVE_ORDERING_TABLE, (uint16_t)(6 - depth));
			rect.r = 0;
			rect.g = 0x5a;
			rect.b = 0x96;
			break;
		}
		rect.w = 50;

		drawLine3P(0x20202, box->x + 64, y, box->x + 64, y - 3, box->x + 117, y - 3, 6 - depth, 0);
		drawLine3P(0x666666, box->x + 117, y - 2, box->x + 117, y, box->x + 65, y, 6 - depth, 0);
		GsSortBoxFill(&rect, ACTIVE_ORDERING_TABLE, (uint16_t)(6 - depth));
	}
}

void TRN2_closeUIBox(id)
	int16_t id;
{
	if (UI_BOX_DATA[id].state != 0) {
		removeAnimatedUIBox(id, NULL);
	}
}

void TRN2_tickSlotSession(void)
{
	RECT rect = { -8, -8, 16, 16 };
	int16_t *p = MAIN_D_801353E0;

	switch (p[1]) {
	case 0:
		TRN2_createSlotMachineBox(p[2]);
		p[1] = 1;
		break;
	case 1:
		p[3] = TRN2_getSlotMachineResult();
		if (p[3] != -1) {
			p[1] = 2;
		}
		break;
	case 2:
		if (UI_BOX_DATA[3].state == 0) {
			p[0] = p[3];
			removeObject(0xfdc, 0);
		}
		break;
	}
}

void TRN2_renderSlotSession(void)
{
}

int32_t TRN2_getTrainingSpotScreenPos(int32_t key, int32_t sub, SVECTOR *out)
{
	int32_t i;
	int32_t id;
	TrainingSpot *p;

	i = 0;
	for (;;) {
		id = TRN2_TRAINING_SPOTS[i].mapId;
		if (id == key) {
			break;
		}
		if (id == -1) {
			return -1;
		}
		i++;
	}

	p = TRN2_TRAINING_SPOTS[i].spots;
	for (;;) {
		if (p->stat == sub) {
			break;
		}
		if (p->stat == -1) {
			return -1;
		}
		p++;
	}

	worldPosToScreenPos(p, out);
	return 0;
}
