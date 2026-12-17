#include <string.h>

#include <libetc.h>
#include <libgpu.h>

#include <dw/mod_font.h>
#include <dw/map.h>
#include <dw/ids.h>
#include <dw/clock.h>
#include <dw/entity.h>
#include <dw/font.h>
#include <dw/garbage.h>
#include <dw/input.h>
#include <dw/item.h>
#include <dw/params.h>
#include <text/dget/dget.h>
#include <dw/pstat.h>
#include <dw/script.h>
#include <dw/species.h>
#include <dw/cup_rules.h>
#include <dw/tournament.h>
#include <dw/trigger.h>
#include <dw/ui.h>
#include <dw/version.h>
#include <dw/online.h> /* MOD (online battles) */
void FlushCache(void);


extern uint16_t ACTIVE_MAP_SCRIPT;

extern uint16_t SCRIPT_STATE_2;

extern uint8_t ACTIVE_INSTRUCTION;
extern uint8_t SCRIPT_TEXTBOX_MODE;
extern uint16_t SCRIPT_NEXT_STATE_2;
extern uint8_t *SCRIPT_POINTER;
extern uint8_t ACTIVE_INSTRUCTION;


void createTextbox(int32_t, uint8_t, RECT *, RECT *, void *, void *);
void registerTextbox(int32_t, int32_t, int32_t, int32_t, int32_t);
void showMapHeadTextbox(int32_t, int32_t, int32_t, int32_t);
uint8_t *intToStringSJIS(uint8_t *, int32_t, int32_t, int32_t);
void terminateString(char *, int32_t);

void setTrigger(uint16_t trigger);
void unsetTrigger(uint16_t trigger);
void *allocateArray(uint32_t);
void freeArray(void *);

void setInputRepeatMask(uint32_t);

int32_t isTriggerSet(uint16_t trigger);
uint8_t* getScriptSection(uint8_t* ptr, int32_t section);

int32_t isXPressedAfterDialogue(void);
int32_t isKeyDown(int32_t);
void triggerBoxCloseFlag(int32_t);
void playSound(int16_t, int16_t);

void renderString(int32_t colorId,
		  int32_t posX, int32_t posY,
		  int16_t uvWidth, int16_t uvHeight,
		  uint32_t uvX, uint32_t uvY,
		  int32_t offset, int32_t hasShadow);

void renderVerticalLine(uint8_t boxId, int16_t x, int16_t y, int16_t h);
void renderHorizontalLine(uint8_t boxId, int16_t x, int16_t y, int16_t w);
void renderSelectionCursor(int32_t x, int32_t y, int16_t w, int16_t h, int32_t layer);

static void *dget_functions[] = {
	initTournamentSchedule,
	renderTournamentInfo,
	tickTournamentInfo,
	renderTournamentSchedule,
	tickTournamentSchedule,
	renderTournamentTextbox,
	tournamentCheckEligible,
	isTournamentEnabled,
	tournamentCheckFair,
	initTournamentInfo,
	buildScheduleEntries,
	buildScheduleLabels,
	fillEnabledTournamentTable,
};

uint8_t *DGET_BUFFER;
uint8_t TOURNAMENT_SELECTED_COLUMN;
uint8_t TOURNAMENT_SELECTED_ROW;
int32_t MAIN_D_801353B0;

static void *dget_sbss_order[] = {
	&MAIN_D_801353B0,
	&TOURNAMENT_SELECTED_ROW,
	&TOURNAMENT_SELECTED_COLUMN,
	&DGET_BUFFER,
};

/*
 * MOD (cup list): the device lists the cups, each once, in the order their next day comes (today's only until 10:00);
 * only today's and tomorrow's can be entered. L1/R1 switch between all cups and the ones not won yet, and a panel under
 * the list shows the chosen cup's days of the month. TOURNAMENT_SELECTED_ROW is the chosen cup's place in the list,
 * TOURNAMENT_SELECTED_COLUMN the days until it is held (set when a cup is entered). All other state is in DGET_BUFFER:
 * this file's data and bss are not in the overlay.
 */
#define CAL_ENTRY	DGET_BUFFER			/* the cup, 0x80 may enter, 0x40 over its level */
#define CAL_WAIT	(DGET_BUFFER + NUM_CUPS)	/* days until it is held */
#define CAL_COUNT	DGET_BUFFER[NUM_CUPS * 2]
#define CAL_TOP		DGET_BUFFER[NUM_CUPS * 2 + 1]
#define CAL_FILTER	DGET_BUFFER[NUM_CUPS * 2 + 2]	/* 1: the cups not won yet */
#define CAL_WIDTH	(DGET_BUFFER + NUM_CUPS * 2 + 3)	/* of the words below, enum order */
#define CAL_DIGIT_W	(CAL_WIDTH + CAL_WORDS)
#define CAL_NAME_W	(CAL_DIGIT_W + 10)
#define CAL_ROWS	7
#define CAL_BUFFER_SIZE	(NUM_CUPS * 2 + 3 + CAL_WORDS + 10 + CAL_ROWS)
#define CAL_ROW_STEP	13
#define CAL_TITLE_W	160
#define CAL_GREY	0xd
#define CAL_GREEN	5
#define CAL_YELLOW	4
/* the text area's rows: 0..6 the card, 7 the words, 8 the title, 10..16 the names, 17..19 the card's prize, 20 the
 * star, the digits and "day" */
#define CAL_WORD_Y	(7 * 12)
#define CAL_LIST_Y	(10 * 12)
#define CARD_ROW_Y	(17 * 12)
#define CAL_GLYPH_Y	(20 * 12)
#define CAL_STAR_U	0
#define CAL_DIGIT_U	16
#define CAL_L1_U	216
#define CAL_R1_U	236
#define CAL_STAR	"\xF0\x87" /* the font's star (tools/font/extra.txt) */

enum { CAL_W_TODAY, CAL_W_TOMORROW, CAL_W_WON, CAL_W_NOT_WON, CAL_W_DAY, CAL_W_DAY_END, CAL_WORDS };
/* where each word is drawn and the room it has: one table, as an 8-byte one would go to .sdata, which the overlay's
 * link drops. A sprite's right edge must stay under 256 (a texture coordinate is a byte) */
static const uint8_t CAL_WORD[2][CAL_WORDS] = { { 0, 60, 124, 180, 140, 196 }, { 60, 64, 56, 74, 52, 18 } };
#define CAL_WORD_U	CAL_WORD[0]
#define CAL_WORD_CELL	CAL_WORD[1]

/* MOD (cup card): what the winner gets: thousands of Bits, how many, the item (scripts 214 and 220;
 * tools/test_cup_prizes.py keeps them equal) */
static const uint8_t CUP_PRIZE[NUM_CUPS][3] = {
	{ 2, 1, 7 }, { 4, 3, 40 }, { 6, 1, 11 }, { 8, 1, 80 }, { 10, 1, 99 }, { 0, 0, 0 },
	{ 5, 1, 77 }, { 5, 1, 95 }, { 5, 1, 74 }, { 5, 1, 75 }, { 5, 1, 111 }, { 8, 1, 72 },
	{ 8, 1, 79 }, { 8, 1, 86 }, { 8, 1, 92 }, { 8, 1, 89 }, { 8, 1, 101 }, { 8, 1, 98 },
	{ 5, 1, 71 }, { 5, 1, 81 }, { 5, 1, 76 }, { 5, 1, 78 }, { 0, 0, 0 }, { 3, 1, 26 },
	{ 5, 1, 29 }, { 7, 1, 30 }, { 10, 1, 31 }, { 5, 1, 27 }, { 5, 1, 25 }, { 5, 1, 23 },
	{ 5, 1, 53 }, { 5, 1, 67 }, { 5, 1, 65 }, { 5, 1, 58 }, { 5, 1, 24 }, { 5, 1, 28 },
	{ 5, 1, 56 }, { 5, 1, 59 }, { 5, 1, 60 }, { 5, 1, 59 }, { 5, 1, 57 }, { 5, 1, 23 },
	{ 5, 1, 24 },
};
#define CUP_S		4 /* Grade S gives one of three items */
#define CUP_S_ITEM(i)	((i) == 0 ? 100 : 102)

extern char *TOURNAMENT_NAMES[];
extern GsOT *ACTIVE_ORDERING_TABLE;
void renderUIBoxBorder(RECT *rect, int32_t layer);
void drawLine2P(int32_t color, int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t layer, int32_t blend);

void fillEnabledTournamentTable(void)
{
	uint8_t seen[NUM_CUPS];
	uint8_t *data;
	int32_t wait, first, i, cup, count = 0;

	memset(seen, 0, sizeof(seen));
	first = minutesOfDay() <= 600 ? 0 : 1;
	for (wait = first; wait < first + 30; wait++) {
		data = &TOURNAMENT_SCHEDULE[((DAY + wait) % 30) * 6];
		for (i = 0; i < 6 && data[i] != 0xff; i++) {
			cup = data[i];
			if (seen[cup]) {
				continue;
			}
			seen[cup] = 1;
			if (isTournamentEnabled(cup) == 0 ||
			    (CAL_FILTER != 0 && isTriggerSet(modCupWonTrigger(cup)))) {
				continue;
			}
			CAL_WAIT[count] = wait;
			CAL_ENTRY[count] = cup;
			if (wait < 2) {
				if (tournamentCheckEligible(cup) != 0) {
					CAL_ENTRY[count] |= 0x80;
				}
				if (tournamentCheckFair(cup) != 0) {
					CAL_ENTRY[count] |= 0x40;
				}
			}
			count++;
		}
	}
	CAL_COUNT = count;
}

static int32_t calMode(char *str, int32_t width)
{
	if (measureStringMode(str, FIT_VANILLA) <= width) {
		return FIT_VANILLA;
	}
	return measureStringMode(str, FIT_CONDENSED) <= width ? FIT_CONDENSED : FIT_COMPACT;
}

static void calWord(int32_t word, char *str, int32_t color)
{
	setTextColor(color);
	CAL_WIDTH[word] = drawStringMode(str, CAL_WORD_U[word], word < CAL_W_DAY ? CAL_WORD_Y : CAL_GLYPH_Y,
					 calMode(str, CAL_WORD_CELL[word]));
	setTextColor(1);
}

/* the "#" of "Day #" as the build writes it: itself (Chinese) or the font's own code */
#define CAL_IS_MARK(p)	((uint8_t)(p)[0] == 0xf0 && (p)[1] == 0x65)

/* the words, the digits and the glyphs, once */
static void writeScheduleWords(void)
{
	char text[24];
	char *end;
	RECT area;
	int32_t i;

	setRECT(&area, 0, CAL_WORD_Y, 256, 12);
	clearTextSubArea(&area);
	setRECT(&area, 0, CAL_GLYPH_Y, 256, 12);
	clearTextSubArea(&area);

	calWord(CAL_W_TODAY, DGET_STR_TODAY, CAL_GREEN);
	calWord(CAL_W_TOMORROW, DGET_STR_TOMORROW, CAL_GREEN);
	calWord(CAL_W_WON, DGET_STR_WON, CAL_GREEN);
	calWord(CAL_W_NOT_WON, DGET_STR_NOT_WON, 1);

	/* "Day #": what stands before and after the number */
	strcpy(text, DGET_STR_DAY);
	for (end = text; *end != 0 && *end != '#' && !CAL_IS_MARK(end); end += (uint8_t)*end >= 0x80 ? 2 : 1) {
	}
	CAL_WIDTH[CAL_W_DAY] = CAL_WIDTH[CAL_W_DAY_END] = 0;
	if (*end != 0) {
		i = *end == '#' ? 1 : 2;
		*end = 0;
		end += i;
		if (*end != 0) {
			calWord(CAL_W_DAY_END, end, 1);
		}
	}
	if (text[0] != 0) {
		calWord(CAL_W_DAY, text, 1);
	}

	text[1] = 0;
	for (i = 0; i < 10; i++) {
		text[0] = '0' + i;
		CAL_DIGIT_W[i] = drawStringMode(text, CAL_DIGIT_U + i * 12, CAL_GLYPH_Y, FIT_VANILLA);
	}
	drawString("L1", CAL_L1_U, CAL_GLYPH_Y);
	drawString("R1", CAL_R1_U, CAL_GLYPH_Y);
	setTextColor(CAL_GREEN);
	drawString(CAL_STAR, CAL_STAR_U, CAL_GLYPH_Y);
	setTextColor(1);
}

void buildScheduleLabels(void)
{
	RECT rect1;
	RECT rect2;
	uint8_t *str;

	writeScheduleWords();
	setupBoxOrigin(readPStat(PSTAT_254), &rect2);

	setRECT(&rect1, -CAL_TITLE_W / 2, -98, CAL_TITLE_W, 20);
	createTextbox(1, 0xe1, &rect1, &rect2, 0, renderTournamentTextbox);
	TEXTBOX_IN_CELLS(1);
	registerTextbox(1, 8, 2, 0, 0);
	showMapHeadTextbox(1, 0xff, 1, 0x4d8);

	/* the box's second line stays empty */
	TEXTBOX_LINES_PTR[0x210] = 0xd;
	str = (uint8_t *)TEXTBOX_LINES_PTR + 0x240;
	*str++ = 0x01;
	*str++ = 0x01;
	terminateString((char *)str, 1);
}

static int32_t calNumberWidth(int32_t n)
{
	return (n > 9 ? CAL_DIGIT_W[n / 10] : 0) + CAL_DIGIT_W[n % 10];
}

static int32_t calLabelWidth(int32_t index)
{
	int32_t wait = CAL_WAIT[index];

	if (wait < 2) {
		return CAL_WIDTH[wait];
	}
	return CAL_WIDTH[CAL_W_DAY] + calNumberWidth((DAY + wait) % 30 + 1) + CAL_WIDTH[CAL_W_DAY_END];
}

/* the names of the rows on screen */
static void writeScheduleEntries(void)
{
	RECT area;
	uint8_t entry;
	char *name;
	int32_t i, index;

	setRECT(&area, 0, CAL_LIST_Y, 256, CAL_ROWS * 12);
	clearTextSubArea(&area);
	for (i = 0, index = CAL_TOP; i < CAL_ROWS && index < CAL_COUNT; i++, index++) {
		entry = CAL_ENTRY[index];
		/* the original's colours on a day that can be entered: 1 may enter, 7 over its level, 3 may not */
		setTextColor(CAL_WAIT[index] >= 2 ? 1 : (entry & 0xc0) == 0 ? 3 : (entry & 0x40) != 0 ? 7 : 1);
		name = TOURNAMENT_NAMES[entry & 0x3f];
		CAL_NAME_W[i] = drawStringMode(name, 0, CAL_LIST_Y + i * 12, calMode(name, 220 - calLabelWidth(index)));
	}
	setTextColor(1);
}

void buildScheduleEntries(void)
{
	RECT rect1;
	RECT rect2;

	TOURNAMENT_SELECTED_COLUMN = TOURNAMENT_SELECTED_ROW = 0;
	CAL_TOP = 0;

	setupBoxOrigin(readPStat(PSTAT_254), &rect2);

	setRECT(&rect1, -0x82, -75, 0x104, 106);

	createTextbox(2, 0xe1, &rect1, &rect2, tickTournamentSchedule,
		      renderTournamentSchedule);
	registerTextbox(2, 10, CAL_ROWS, 0, 1);

	writeScheduleEntries();
}

/* the cursor moved to this cup: the list scrolls to hold it */
static void showCup(int32_t index)
{
	int32_t top = CAL_TOP;

	TOURNAMENT_SELECTED_ROW = index;
	if (index < top) {
		top = index;
	} else if (index >= top + CAL_ROWS) {
		top = index - CAL_ROWS + 1;
	}
	if (top != CAL_TOP) {
		CAL_TOP = top;
		writeScheduleEntries();
	}
	playSound(0, 2);
}

static void switchCupFilter(void)
{
	RECT area;

	CAL_FILTER ^= 1;
	fillEnabledTournamentTable();
	TOURNAMENT_SELECTED_ROW = 0;
	CAL_TOP = 0;
	setRECT(&area, 0, TEXTBOX_DATA.box[1].vramRow * 12, 256, 12);
	clearTextSubArea(&area);
	writeScheduleEntries();
	playSound(0, 2);
}

/* MOD (cup card): the number n in ASCII digits */
static void cardNumber(char *p, int32_t n)
{
	int32_t div;

	for (div = 10000; div != 0; div /= 10) {
		if (n >= div || div == 1) {
			*p++ = '0' + n / div % 10;
		}
	}
	*p = 0;
}

/* MOD (cup card): the prize and whether the cup was won, drawn once into the card's rows */
static void drawCupCard(int32_t cup)
{
	const uint8_t *prize = CUP_PRIZE[cup];
	char digits[8];
	char *status;
	RECT area;
	int32_t x, i, w;
	int32_t mode, gap;
	int32_t won;

	setRECT(&area, 0, CARD_ROW_Y, 256, 36);
	clearTextSubArea(&area);
	setTextColor(1);
	if (prize[0] != 0) {
		x = drawStringMode(DGET_STR_PRIZE, 0, CARD_ROW_Y, FIT_VANILLA);
		x += drawStringMode(":", x, CARD_ROW_Y, FIT_VANILLA) + 5; /* ASCII: the half-width colon */
		cardNumber(digits, prize[0] * 1000);
		x += drawStringMode(digits, x, CARD_ROW_Y, FIT_VANILLA) + 6;
		drawStringMode(DGET_STR_BITS, x, CARD_ROW_Y, FIT_VANILLA);
	}

	/* the status, right-aligned in the card's last row */
	won = isTriggerSet(modCupWonTrigger(cup));
	status = won ? DGET_STR_WON : DGET_STR_NOT_WON;
	w = measureStringMode(status, FIT_VANILLA);
	if (won) {
		setTextColor(CAL_GREEN);
		drawString(CAL_STAR, 240 - w - 14, CARD_ROW_Y + 24);
		setTextColor(1);
	}
	drawStringMode(status, 240 - w, CARD_ROW_Y + 24, FIT_VANILLA);

	if (prize[0] == 0) {
		return;
	}
	/* a long name is condensed before it reaches the status' half of the row; Grade S's three names close up their
	 * separators when a translation does not fit in the whole row */
	mode = measureStringMode(ITEM_NAME(prize[2]), FIT_VANILLA) > (prize[1] > 1 ? 104 : 128) ? FIT_CONDENSED : FIT_VANILLA;
	gap = 16;
	if (cup == CUP_S) {
		mode = FIT_CONDENSED;
		w = measureStringMode(ITEM_NAME(prize[2]), mode) + 2 * gap;
		for (i = 0; i < 2; i++) {
			w += measureStringMode(ITEM_NAME(CUP_S_ITEM(i)), mode);
		}
		if (w > 240) {
			mode = FIT_COMPACT;
			gap = 10;
		}
	}
	x = drawStringMode(ITEM_NAME(prize[2]), 0, CARD_ROW_Y + 12, mode);
	if (prize[1] > 1) {
		digits[0] = 'x';
		cardNumber(digits + 1, prize[1]);
		drawString(digits, x + 6, CARD_ROW_Y + 12);
	}
	if (cup == CUP_S) {
		for (i = 0; i < 2; i++) {
			drawString("\xF0\x61", x + gap / 4, CARD_ROW_Y + 12);
			x += gap;
			x += drawStringMode(ITEM_NAME(CUP_S_ITEM(i)), x, CARD_ROW_Y + 12, mode);
		}
	}
}

extern void showTextboxReady(int32_t, int32_t);

GARBAGE_ARRAY(initTournamentInfo, DGET_BUFFER, 3, 9);

void initTournamentInfo(int32_t arg)
{
	RECT rect1;
	RECT rect2;
	uint8_t *saved;
	uint8_t *jumpTable;
	int16_t yOff;
	uint8_t color;
	uint8_t slot;
	int16_t x;
	int16_t y;
	uint8_t entry;

	entry = CAL_ENTRY[TOURNAMENT_SELECTED_ROW] & 0x3f;
	/* MOD (cup card): the low byte is the original's flag, the high one the cup of the card */
	MAIN_D_801353B0 = arg | (entry << 8);
	if (arg != 0) {
		color = 0xe1;
		setupBoxOrigin(readPStat(PSTAT_254), &rect2);
		yOff = -0x4f;
		slot = 8;
	} else {
		color = 0xc1;
		x = UI_BOX_DATA[2].finalPos.x + 7;
		y = UI_BOX_DATA[2].finalPos.y + 8 + (TOURNAMENT_SELECTED_ROW - CAL_TOP) * CAL_ROW_STEP;
		setRECT(&rect2, x, y, 0xf6, 0xd);
		yOff = -0x31;
		slot = 0;
	}
	setRECT(&rect1, -0x7e, yOff, 0xfc, 0x72); /* MOD (cup card): two rows more */
	createTextbox(3, color, &rect1, &rect2, tickTournamentInfo,
		      renderTournamentInfo);
	registerTextbox(3, slot, 7, 0, 0);
	drawCupCard(entry);

	saved = SCRIPT_POINTER;
	jumpTable = getCupDataJumpTable(10, entry);
	SCRIPT_POINTER = getCupDataJumpTableEntry(jumpTable, 0) + 2;
	showTextboxReady(3, 0xff);
	ACTIVE_INSTRUCTION = SCRIPT_OP_CALL_ROUTINE;
	SCRIPT_POINTER = saved;
}

/*
 * MOD (portraits): a cup lists original species by type; a species of DIGI.DAT is in no list. It takes the
 * place of the originals of its level (a Mega counts as an Ultimate): a list with nine or more originals of its
 * level (an open cup, or the over-level list of the lowest cups) holds it; a themed cup (twelve species of
 * every kind) holds it only when the list holds the original it borrows its techniques from. In an over-level
 * list that original counts only when it is of the species' own level: a Champion that borrows an Ultimate's
 * techniques is not over the level of a cup for Champions.
 */
#define CUP_OPEN_LEVEL_COUNT	9

/* MOD (cup rules): the partner's cup tag, read from DIGI.DAT once per species (key: the type + 1) */
static int32_t CUP_TAG_KEY;
static uint32_t CUP_TAG;

static uint32_t partnerCupTag(int32_t type)
{
	uint32_t *sector;
	uint32_t ref;

	if (CUP_TAG_KEY == type + 1) {
		return CUP_TAG;
	}
	CUP_TAG_KEY = type + 1;
	CUP_TAG = 0;
	sector = (uint32_t *)allocateArray(0x800);
	while (isFileReadQueueBusy()) {
		tickFileReadQueue(0);
	}
	readFileSectors(SPECIES_FILE_NAME, sector, 0, 1);
	ref = sector[SPECIES_HEADER_CUP_TAGS / 4];
	if (sector[0] == 0x49474944 && ref != 0 && type / CUP_TAGS_PER_SECTOR < (int32_t)(ref >> 24)) {
		readFileSectors(SPECIES_FILE_NAME, sector, (ref & 0xffffff) + type / CUP_TAGS_PER_SECTOR, 1);
		CUP_TAG = sector[type % CUP_TAGS_PER_SECTOR];
	}
	freeArray(sector);
	return CUP_TAG;
}

static int32_t cupListHasType(uint8_t *typePtr, DigimonId partnerType, int32_t overLevel)
{
	int32_t i;
	int32_t sameLevel;
	int32_t level;
	int32_t other;
	int32_t hasOther;
	uint8_t type;

	if (*typePtr == CUP_RULE_MARK) { /* MOD (cup rules): the ids of the list, and whoever meets the rule */
		level = typePtr[1];
		other = typePtr[2];
		typePtr += 3;
		for (i = 0; (type = typePtr[i]) < 0xfe; i++) {
			if (type == partnerType) {
				return 1;
			}
		}
		if (level != CUP_RULE_LEVEL_OR_LIST) {
			return cupRuleHolds(level, other, partnerCupTag(partnerType), DIGI_PARA(partnerType).level);
		}
		/* MOD (Version 0 Cup): every species of that level, and the list read as an unmarked one as well */
		if (DIGI_PARA(partnerType).level == other) {
			return 1;
		}
	}
	if (partnerType < NUM_ORIGINAL_DIGIMON && !isRecordOriginal(partnerType)) { /* MOD (record originals): by level */
		while ((type = *typePtr++) < 0xfe) {
			if (type == partnerType) {
				return 1;
			}
		}
		return 0;
	}
	level = DIGI_PARA(partnerType).level;
	if (level > 5) {
		level = 5;
	}
	other = getOriginalType(partnerType);
	sameLevel = 0;
	hasOther = 0;
	while ((type = *typePtr++) < 0xfe) {
		if (DIGI_PARA(type).level == level) {
			sameLevel++;
		}
		if (type == other && (!overLevel || (DIGI_PARA(type).level > 5 ? 5 : DIGI_PARA(type).level) == level)) {
			hasOther = 1;
		}
	}
	return sameLevel >= CUP_OPEN_LEVEL_COUNT || hasOther;
}

int32_t tournamentCheckFair(uint8_t value)
{
	uint8_t *jumpTable;
	uint8_t *typePtr;

	jumpTable = getCupDataJumpTable(10, value);
	typePtr = getCupDataJumpTableEntry(jumpTable, 2) + 2;
	return cupListHasType(typePtr, PARTNER_ENTITY.digimonEntity.entity.type, 1);
}

int32_t isTournamentEnabled(uint8_t tournament)
{
	uint8_t trigger;
	int32_t trigIdx;
	uint8_t *scriptEntry;
	uint8_t *reqSection;
	uint8_t reqType;
	uint8_t minTriggers;
	uint8_t minWins;
	uint8_t triggerCount;
	uint8_t *triggerPtr;

	scriptEntry = getCupDataJumpTable(10, tournament);
	reqSection = getCupDataJumpTableEntry(scriptEntry, 1) + 2;
	triggerPtr = getCupDataJumpTableEntry(scriptEntry, 4) + 2;
	minTriggers = reqSection[0];
	minWins = reqSection[1];
	reqType = reqSection[2];

	if (minTriggers == 0) {
		return 1;
	}

	triggerCount = 0;
	trigger = *triggerPtr;
	if (trigger < 0xfe) {
		while ((trigger = *triggerPtr++) < 0xfe) {
			if (isTriggerSet(trigger + TRIGGER_OGRE_FORTRESS_OPENED)) {
				triggerCount++;
			}
		}
	} else {
		for (trigIdx = TRIGGER_OGRE_FORTRESS_OPENED;
		     trigIdx < TRIGGER_WARUSEADRAMON_BEATEN; trigIdx++) {
			if (isTriggerSet(trigIdx)) {
				triggerCount++;
			}
		}
	}

	if (triggerCount < minTriggers) {
		return 0;
	}

	switch (reqType) {
	case 0:
		return 1;
	case 1:
		return isTriggerSet(TRIGGER_GRADE_A_CUP_WON);
	case 2:
		scriptEntry = getScript(ACTIVE_MAP_SCRIPT);
		triggerPtr = getScriptSection(scriptEntry, 0xb) + 2;
		triggerCount = 0;
		while ((trigger = *triggerPtr++) < 0xfe) {
			if (isTriggerSet(trigger + TRIGGER_OGRE_FORTRESS_OPENED)) {
				triggerCount++;
			}
		}
		if (minWins <= triggerCount) {
			return 1;
		}
		break;
	default:
		triggerPtr = getCupDataJumpTableEntry(scriptEntry, 4) + 2;
		triggerCount = 0;
		while ((trigger = *triggerPtr++) <= reqType) {
			if (isTriggerSet(trigger + TRIGGER_OGRE_FORTRESS_OPENED)) {
				triggerCount++;
			}
		}
		if (minWins <= triggerCount) {
			return 1;
		}
		break;
	}

	return 0;
}

int32_t tournamentCheckEligible(uint8_t tournament)
{
	uint8_t *jumpTable;
	uint8_t *typePtr;

	jumpTable = getCupDataJumpTable(10, tournament);
	typePtr = getCupDataJumpTableEntry(jumpTable, 3) + 2;
	return cupListHasType(typePtr, PARTNER_ENTITY.digimonEntity.entity.type, 0);
}

/* MOD (cup list): while the card is up, the title and the list are drawn off the screen: the card is alone, also as it
 * opens and closes. Their frames follow finalPos, which the game reads after this render. */
static int32_t calHidden(int32_t box)
{
	int32_t hidden = UI_BOX_DATA[3].state != 0;

	if ((UI_BOX_DATA[box].finalPos.y > 256) != hidden) {
		UI_BOX_DATA[box].finalPos.y += hidden ? 512 : -512;
	}
	return hidden;
}

void renderTournamentTextbox(void)
{
	int16_t uvY;
	int16_t posX;
	int16_t posY;
	char *title;
	int32_t w;

	if (calHidden(1)) {
		return;
	}
	uvY = TEXTBOX_DATA.box[1].vramRow * 12;
	posX = UI_BOX_DATA[1].finalPos.x;
	posY = UI_BOX_DATA[1].finalPos.y + 3;

	/* MOD (cup list): the filter's name centred between L1 and R1; only its own width: the rest of its text row
	 * holds older text */
	title = CAL_FILTER != 0 ? DGET_STR_NOT_WON_CUPS : DGET_STR_ALL_CUPS;
	w = drawStringMode(title, 0, uvY, calMode(title, 112));
	renderString(0, posX + (CAL_TITLE_W - w) / 2, posY, w + 1, 0xc, 0, uvY, 5, 1);
	renderString(0, posX + 8, posY, 16, 0xc, CAL_L1_U, CAL_GLYPH_Y, 5, 1);
	renderString(0, posX + CAL_TITLE_W - 20, posY, 16, 0xc, CAL_R1_U, CAL_GLYPH_Y, 5, 1);
}

void tickTournamentSchedule(void)
{
	int32_t index, count;
	uint8_t entry;

	if ((UI_BOX_DATA[3].state != 0) ||
	    (UI_BOX_DATA[2].state != 1) ||
	    (isXPressedAfterDialogue() == 0)) {
		return;
	}

	/* MOD (cup list): the circle leaves too (with the Japanese buttons it confirms, and the triangle leaves) */
	if (isKeyDown(CANCEL_BUTTON | ALT_BUTTON) != 0) {
		SCRIPT_STATE_2 = 3;
		playSound(0, 4);
		return;
	}

	if (isKeyDown(PADL1 | PADR1) != 0) {
		switchCupFilter();
		return;
	}

	index = TOURNAMENT_SELECTED_ROW;
	count = CAL_COUNT;
	if (isKeyDown(CONFIRM_BUTTON | PADstart) != 0) {
		if (count == 0) {
			playSound(0, 0xb);
			return;
		}
		entry = CAL_ENTRY[index];
		if (isKeyDown(CONFIRM_BUTTON) != 0 && (entry & 0xc0) != 0) {
			TOURNAMENT_SELECTED_COLUMN = CAL_WAIT[index];
			writePStat(PSTAT_TOURNAMENT_ID, entry & 0x3f);
			SCRIPT_STATE_2 = 3;
		} else { /* MOD (cup card): a cup that cannot be entered shows its card */
			initTournamentInfo(0);
		}
		playSound(0, 3);
		return;
	}

	if (isKeyDown(PADLup | PADLdown) != 0 && count != 0) {
		showCup((index + (isKeyDown(PADLup) != 0 ? count - 1 : 1)) % count);
	}
}

/* the digits of a day of the month, from the digit row */
static void renderDayNumber(int32_t n, int32_t x, int32_t y, int32_t color)
{
	if (n > 9) {
		renderString(color, x, y, CAL_DIGIT_W[n / 10], 0xc, CAL_DIGIT_U + n / 10 * 12, CAL_GLYPH_Y, 4, 1);
		x += CAL_DIGIT_W[n / 10];
	}
	renderString(color, x, y, CAL_DIGIT_W[n % 10], 0xc, CAL_DIGIT_U + n % 10 * 12, CAL_GLYPH_Y, 4, 1);
}

static int32_t renderWord(int32_t word, int32_t x, int32_t y, int32_t color)
{
	int32_t w = CAL_WIDTH[word];

	if (w != 0) {
		renderString(color, x, y, w + 1, 0xc, CAL_WORD_U[word], word < CAL_W_DAY ? CAL_WORD_Y : CAL_GLYPH_Y, 4,
			     1);
	}
	return x + w;
}

static void calOutline(int32_t color, int32_t x, int32_t y, int32_t w, int32_t h)
{
	drawLine2P(color, x, y, x + w - 1, y, 4, 0);
	drawLine2P(color, x, y + h - 1, x + w - 1, y + h - 1, 4, 0);
	drawLine2P(color, x, y, x, y + h - 1, 4, 0);
	drawLine2P(color, x + w - 1, y, x + w - 1, y + h - 1, 4, 0);
}

/*
 * The panel under the list: the chosen cup, whether it was won, and the month with its days lit and today boxed. Not a
 * UI box of its own: the card must open over it. What is added to the ordering table later lies behind.
 */
static void renderCupMonth(int32_t index)
{
	RECT rect;
	GsBOXF box;
	int32_t cup, x, y, cx, cy, day, i, on, today;
	uint8_t *data;

	cup = CAL_ENTRY[index] & 0x3f;
	setRECT(&rect, UI_BOX_DATA[2].finalPos.x, UI_BOX_DATA[2].finalPos.y + 109, 0x104, 53);
	x = rect.x;
	y = rect.y;

	renderString(0, x + 10, y + 5, CAL_NAME_W[index - CAL_TOP] + 1, 0xc, 0, CAL_LIST_Y + (index - CAL_TOP) * 12, 4,
		     1);
	if (isTriggerSet(modCupWonTrigger(cup))) {
		cx = x + 250 - CAL_WIDTH[CAL_W_WON];
		renderString(0, cx - 14, y + 5, 0xc, 0xc, CAL_STAR_U, CAL_GLYPH_Y, 4, 1);
		renderWord(CAL_W_WON, cx, y + 5, 0);
	} else {
		renderWord(CAL_W_NOT_WON, x + 250 - CAL_WIDTH[CAL_W_NOT_WON], y + 5, 0);
	}
	drawLine2P(0xfad990, x + 3, y + 19, x + rect.w - 4, y + 19, 4, 0);

	today = DAY % 30;
	for (day = 0; day < 30; day++) {
		data = &TOURNAMENT_SCHEDULE[day * 6];
		for (i = 0, on = 0; i < 6 && data[i] != 0xff; i++) {
			if (data[i] == cup) {
				on = 1;
			}
		}
		cx = x + 10 + (day % 15) * 16;
		cy = y + 23 + (day / 15) * 13;
		renderDayNumber(day + 1, cx + (16 - calNumberWidth(day + 1)) / 2, cy,
				day == today ? CAL_YELLOW : on ? 0 : CAL_GREY);
		if (day == today) {
			calOutline(0x40e8f8, cx - 1, cy - 1, 17, 14);
		}
		if (on) {
			calOutline(0xf8d860, cx, cy, 15, 12);
			box.attribute = 0;
			box.r = 40;
			box.g = 120;
			box.b = 150;
			box.x = cx;
			box.y = cy;
			setWH(&box, 15, 12);
			GsSortBoxFill(&box, ACTIVE_ORDERING_TABLE, 4);
		}
	}

	renderUIBoxBorder(&rect, 4);
	drawLine2P(0x20202, x + 3, y + 3, x + 3, y + rect.h - 3, 4, 0);
	drawLine2P(0x20202, x + rect.w - 4, y + 3, x + rect.w - 4, y + rect.h - 3, 4, 0);
	box.attribute = 0x40000000; /* half see-through, as the list's box */
	box.r = box.g = box.b = 0;
	box.x = x + 4;
	box.y = y + 3;
	setWH(&box, rect.w - 8, rect.h - 6);
	GsSortBoxFill(&box, ACTIVE_ORDERING_TABLE, 4);
}

void renderTournamentSchedule(void)
{
	int32_t i, j, index, count, wait, x, y, sy, color, labelX;

	if (calHidden(2)) {
		return;
	}
	x = UI_BOX_DATA[2].finalPos.x;
	y = UI_BOX_DATA[2].finalPos.y;
	count = CAL_COUNT;

	for (i = 0, index = CAL_TOP, sy = y + 9; i < CAL_ROWS && index < count; i++, index++, sy += CAL_ROW_STEP) {
		wait = CAL_WAIT[index];
		/* later days in grey, unless chosen */
		color = wait < 2 || index == TOURNAMENT_SELECTED_ROW ? 0 : CAL_GREY;
		if (isTriggerSet(modCupWonTrigger(CAL_ENTRY[index] & 0x3f))) { /* MOD (cups won) */
			renderString(0, x + 9, sy, 0xc, 0xc, CAL_STAR_U, CAL_GLYPH_Y, 4, 1);
		}
		renderString(color, x + 22, sy, CAL_NAME_W[i] + 1, 0xc, 0, CAL_LIST_Y + i * 12, 4, 1);
		labelX = x + 250 - calLabelWidth(index);
		if (wait < 2) {
			renderWord(wait, labelX, sy, 0);
		} else {
			j = (DAY + wait) % 30 + 1;
			labelX = renderWord(CAL_W_DAY, labelX, sy, color);
			renderDayNumber(j, labelX, sy, color);
			renderWord(CAL_W_DAY_END, labelX + calNumberWidth(j), sy, color);
		}
	}

	/* more above or below: a small triangle */
	for (j = 0; j < 4; j++) {
		if (CAL_TOP > 0) {
			drawLine2P(0xf0f0f0, x + 130 - j, y + 4 + j, x + 130 + j, y + 4 + j, 4, 0);
		}
		if (CAL_TOP + CAL_ROWS < count) {
			drawLine2P(0xf0f0f0, x + 127 + j, y + 99 + j, x + 133 - j, y + 99 + j, 4, 0);
		}
	}

	if (count != 0) {
		index = TOURNAMENT_SELECTED_ROW;
		renderSelectionCursor(x + 5, y + 8 + (index - CAL_TOP) * CAL_ROW_STEP, 250, CAL_ROW_STEP, 4);
		renderCupMonth(index);
	} else { /* nothing left to win */
		labelX = x + (0x104 - 14 - CAL_WIDTH[CAL_W_WON]) / 2;
		renderString(0, labelX, y + 47, 0xc, 0xc, CAL_STAR_U, CAL_GLYPH_Y, 4, 1);
		renderWord(CAL_W_WON, labelX + 14, y + 47, 0);
	}
}

void tickTournamentInfo(void)
{
	if (((MAIN_D_801353B0 & 0xff) == 0) &&
	    (UI_BOX_DATA[3].state == 1) &&
	    (isXPressedAfterDialogue() != 0) &&
	    (isKeyDown(PADstart | CONFIRM_BUTTON | CANCEL_BUTTON | ALT_BUTTON) != 0)) {
		triggerBoxCloseFlag(3);
		if ((MAIN_D_801353B0 & 0xff) == 0) {
			playSound(0, 3);
		}
	}
}

void renderTournamentInfo(void)
{
	int32_t i;
	int16_t uvY;
	int16_t posX;
	int16_t posY;

	uvY = TEXTBOX_DATA.box[3].vramRow * 12;
	posX = UI_BOX_DATA[3].finalPos.x + 6;
	posY = UI_BOX_DATA[3].finalPos.y + 3;

	/* MOD (cup card): the script's rows without the fifth (blank on every cup), a line, the prize and the status */
	for (i = 0; i < 7; i++, uvY += 12) {
		if (i != 4) {
			renderString(0, posX, posY, 0xf0, 0xc, 0, uvY, 3, 1);
			posY += 13;
		}
	}
	renderHorizontalLine(3, 3, 83, 0xf6);
	posY += 5;
	renderString(0, posX, posY, 0xf0, 0xc, 0, CARD_ROW_Y, 3, 1);
	posY += 13;
	if ((MAIN_D_801353B0 >> 8) == CUP_S) { /* three names take the row: the status goes up beside the Bits */
		renderString(0, posX, posY, 0xf0, 0xc, 0, CARD_ROW_Y + 12, 3, 1);
		renderString(0, posX + 0x80, posY - 13, 0x70, 0xc, 0x80, CARD_ROW_Y + 24, 3, 1);
	} else {
		renderString(0, posX, posY, 0x80, 0xc, 0, CARD_ROW_Y + 12, 3, 1);
		renderString(0, posX + 0x80, posY, 0x70, 0xc, 0x80, CARD_ROW_Y + 24, 3, 1);
	}
}

/*
 * MOD (online battles, docs/handoff/online-battles-plan.md 2.9): the room menu of the Arena lobby's online NPC. DGET is
 * the overlay read on both lobby screens (ARENA_MAPS), so its script calls routine 0x12 (this one) with pstat 240 set to
 * 0x80 + an operation; the routine answers in pstat 240 (OLS_*, below 0x80, so the calendar runs again as before) and the
 * script's own lines, translated like every story line, say what that means. Everything goes through the host's lobby
 * block in the 8 MB mailbox (dw/online.h): with 2 MB or without the host the answer is OLS_OFF and nothing is touched.
 * The only things drawn here are a room's code, its member count, the code entry box and the map list and the room's
 * map, named by the game's own area captions: no new words, so no text.
 * No variables: the menu keeps its state in the lobby block's g_ fields and SCRIPT_STATE_2 (this file's data and bss
 * are not in the overlay).
 */
extern int32_t MOD_COLD_CACHE_TYPE;
extern int32_t MOD_RENDER_PASS;
#define OL_PSTAT 240
#define OL_CODE_LEN 5
#define OL_WAIT_FRAMES 900
enum { OL_OP_STATUS, OL_OP_CREATE, OL_OP_JOIN, OL_OP_START, OL_OP_LEAVE, OL_OP_WAIT, OL_OP_SEEN, OL_OP_MAP };
enum { OLS_OFF, OLS_UNLINKED, OLS_NO_ROOM, OLS_WAITING, OLS_FULL_OWNER, OLS_FULL_GUEST, OLS_MATCH, OLS_WON, OLS_LOST,
       OLS_DRAW, OLS_ERROR, OLS_CANCELLED };
enum { OL_ST_SEND = 10, OL_ST_ENTRY = 20, OL_ST_ROOM = 30, OL_ST_CLOSE = 40, OL_ST_MAPS = 50 };
/*
 * The maps a room can be made on (OL_OP_CREATE's list, named by the game's own area captions, MAP_NAME_PTR, so in every
 * language): the screens whose wild Digimon the referee package holds kits for (tools/online/arenas.txt) and that a
 * tamer reaches by walking. OL_OP_MAP answers OLS_MAP + the room's map's place here (the script warps there).
 */
#define OL_MAP_COUNT 8
#define OLS_MAP 16
/* row 0 the screens; row 1 each map's rival, the wild Digimon both players walk into (the kits' fighter 1: placed Digimon
 * 0), named "VS ..." under the list and in the room's box. One 16-byte table: an 8-byte one would go to .sdata, which the
 * overlay's link drops. */
static const uint8_t OL_ARENA[2][OL_MAP_COUNT] = {
	{ 0, 11, 36, 72, 90, 116, 128, 138 },
	{ 83, 86, 80, 151, 71, 91, 80, 67 },
};
#define OL_MAPS OL_ARENA[0]
#define OL_WILD OL_ARENA[1]
extern char *MAP_NAME_PTR[];
#define OL_MAP_NAME(screen) MAP_NAME_PTR[MAP_ENTRIES[screen].loadingName]

/* a map caption without its leading padding (the US captions are centred with
   spaces), so the names start at the box's left edge like a menu list */
static char *olMapName(int32_t screen)
{
	char *p = OL_MAP_NAME(screen);
	while (*p == ' ') p++;
	return p;
}
#define OL_LIST_ROWS (OL_MAP_COUNT + 1)

/* the place of a screen in OL_MAPS (none or another: the first) */
static int32_t olMapIndex(int32_t map)
{
	int32_t i;

	for (i = OL_MAP_COUNT - 1; i > 0 && OL_MAPS[i] + 1 != map; i--);
	return i;
}

static void olDrawRival(int32_t i, int32_t v)
{
	drawString("VS", 0, v);
	drawString(DIGIMON_NAME(OL_WILD[i]), 32, v);
}

static int32_t olState(void)
{
	volatile OnlineLobby *l = ONLINE_LOBBY;

	if (MOD_COLD_CACHE_TYPE < 0 || ONLINE_MAILBOX->magic != OQ_MAGIC || l->magic != OQ_LOBBY_MAGIC) return OLS_OFF;
	if (!l->linked) return OLS_UNLINKED;
	if (l->phase == OQ_PH_MATCH) return OLS_MATCH;
	if (l->phase == OQ_PH_ENDED && l->results != l->pad2[0]) /* a result not seen yet (OL_OP_SEEN) */
		return l->winner == 255 ? OLS_DRAW : l->winner == l->me ? OLS_WON : OLS_LOST;
	if (l->phase == OQ_PH_NONE || !l->code[0]) return OLS_NO_ROOM;
	if (l->members < 2) return OLS_WAITING;
	return l->owner ? OLS_FULL_OWNER : OLS_FULL_GUEST;
}

/*
 * The code entry is a keyboard grid as the name keyboard's (that one lives in SHOP, whose slot DGET holds here, so it is
 * drawn again with the same calls): the typed code above, then every key in rows of ten, A-J, K-T, U-Z and the delete
 * cell (the mod font's «), 0-9, and OK under them (grey until all five are in). The digits are drawn yellow (text
 * colour 4, the speaker names' yellow), in the grid, the typed code and the room box, so they read apart from the
 * letters. A cell's number (g_cursor) is row * 10 + column (40 + column is the OK row; the third row has 7 cells); the characters typed so far are g_code[0..g_from)
 * during the entry, as typed (the server's codes use only 31 of them, hub.go codeAlphabet: another code finds no room).
 * The grid's glyphs are drawn into the box's five rows once (g_timer, while the entry runs), the code row every frame; a
 * box of two rows is the room's code.
 */
#define OL_KEY_DEL 26
#define OL_KEY_OK 40
#define OL_KEY_COLS 10
#define OL_DIGIT_COLOR 4
#define OL_KEY_CHAR(k) ((k) < OL_KEY_DEL ? 'A' + (k) : '0' + (k) - 30)
#define OL_CHAR_COLOR(ch) ((ch) >= '0' && (ch) <= '9' ? OL_DIGIT_COLOR : 0)

static void olRenderBox(void)
{
	volatile OnlineLobby *l = ONLINE_LOBBY;
	RECT area;
	char c[3];
	int32_t i, x, y, uvY, n = l->g_from, grid = SCRIPT_STATE_2 != OL_ST_ENTRY || !l->g_timer;

	uvY = TEXTBOX_DATA.box[1].vramRow * 12;
	x = UI_BOX_DATA[1].finalPos.x;
	y = UI_BOX_DATA[1].finalPos.y;
	if (TEXTBOX_DATA.box[1].vramRows == OL_LIST_ROWS) { /* the map list: drawn once, the cursor on a row, its rival under */
		if (MOD_RENDER_PASS == 0 && l->g_timer != l->g_cursor + 1) {
			setRECT(&area, 0, uvY + (l->g_timer ? OL_MAP_COUNT * 12 : 0), 240, l->g_timer ? 12 : OL_LIST_ROWS * 12);
			clearTextSubArea(&area);
			for (i = 0; !l->g_timer && i < OL_MAP_COUNT; i++) drawString(olMapName(OL_MAPS[i]), 0, uvY + i * 12);
			olDrawRival(l->g_cursor % OL_MAP_COUNT, uvY + OL_MAP_COUNT * 12);
			l->g_timer = l->g_cursor + 1;
		}
		for (i = 0; i < OL_LIST_ROWS; i++) renderString(0, x + 12, y + 6 + i * 14 + (i == OL_MAP_COUNT ? 4 : 0), 184, 12, 0, uvY + i * 12, 5, 1);
		renderSelectionCursor(x + 8, y + 5 + l->g_cursor * 14, 190, 14, 5);
		return;
	}
	if (TEXTBOX_DATA.box[1].vramRows != 5) { /* the room's code and its members (n/2), its map under them */
		if (MOD_RENDER_PASS == 0) {
			setRECT(&area, 0, uvY, 240, 36);
			clearTextSubArea(&area);
			if (l->map) {
				drawString(olMapName(l->map - 1), 0, uvY + 12);
				olDrawRival(olMapIndex(l->map), uvY + 24);
			}
			c[1] = 0;
			for (i = 0; i < OL_CODE_LEN; i++) {
				c[0] = l->code[i] ? l->code[i] : '-';
				drawString(c, i * 16, uvY);
			}
			c[0] = '0' + (l->members > 2 ? 2 : l->members);
			drawString(c, 92, uvY);
			drawString("\xF0\x61", 104, uvY); /* the font's own slash (as the name keyboard's); '/' has no glyph */
			c[0] = '2';
			drawString(c, 112, uvY);
		}
		for (i = 0; i < OL_CODE_LEN; i++) renderString(OL_CHAR_COLOR(l->code[i]), x + 10 + i * 16, y + 4, 16, 0xc, i * 16, uvY, 5, 1);
		renderString(0, x + 90, y + 4, 44, 0xc, 80, uvY, 5, 1);
		if (l->map) renderString(0, x + 10, y + 18, 176, 24, 0, uvY + 12, 5, 1);
		return;
	}
	if (MOD_RENDER_PASS == 0) {
		setRECT(&area, 0, uvY, 160, grid ? 60 : 12);
		clearTextSubArea(&area);
		c[1] = 0;
		c[2] = 0;
		for (i = 0; i < OL_CODE_LEN; i++) {
			c[0] = i < n ? l->g_code[i] : '-';
			drawString(c, i * 16, uvY);
		}
		drawString("OK", 96, uvY);
		for (i = 0; grid && i < OL_KEY_OK; i++) {
			if (i == OL_KEY_DEL) {
				c[0] = 0xF0;
				c[1] = 0x5B;
			} else if (i < OL_KEY_DEL || i >= 30) {
				c[0] = OL_KEY_CHAR(i);
				c[1] = 0;
			} else continue;
			drawString(c, (i % OL_KEY_COLS) * 16, uvY + 12 + (i / OL_KEY_COLS) * 12);
		}
		if (SCRIPT_STATE_2 == OL_ST_ENTRY) l->g_timer = 1;
	}
	for (i = 0; i < OL_CODE_LEN; i++)
		renderString(i < n ? OL_CHAR_COLOR(l->g_code[i]) : 0, x + 50 + i * 16, y + 5, 16, 12, i * 16, uvY, 5, 1);
	renderHorizontalLine(1, x + 8, y + 20, 164);
	for (i = 0; i < 4; i++)
		renderString(i == 3 ? OL_DIGIT_COLOR : 0, x + 12, y + 26 + i * 14, 160, 12, 0, uvY + 12 + i * 12, 5, 1);
	renderString(n < OL_CODE_LEN ? 0xd : 0, x + 78, y + 84, 24, 12, 96, uvY, 5, 1);
	i = l->g_cursor;
	if (i >= OL_KEY_OK) renderSelectionCursor(x + 74, y + 83, 23, 14, 5);
	else renderSelectionCursor(x + 9 + (i % OL_KEY_COLS) * 16, y + 25 + (i / OL_KEY_COLS) * 14, 15, 14, 5);
}

/* kind: 0 the room (two more rows for its map and rival), 5 the keyboard, OL_LIST_ROWS the map list (its rows of text) */
static void olOpenBox(int32_t kind)
{
	RECT rect;
	RECT origin;

	setupBoxOrigin(readPStat(PSTAT_254), &origin);
	if (kind == 5) setRECT(&rect, -0x5a, -0x62, 0xb4, 0x64);
	else if (kind == OL_LIST_ROWS) setRECT(&rect, -0x9c, -0x62, 0xcc, 0x8e); /* left: Horizon Play's preview is top right */
	else if (kind) setRECT(&rect, -0x62, -0x62, 0xc4, 0x8e);
	else setRECT(&rect, -0x62, -0x62, 0xc4, ONLINE_LOBBY->map ? 0x30 : 0x16);
	createTextbox(1, 0xe1, &rect, &origin, 0, olRenderBox);
	registerTextbox(1, 8, kind ? kind : 3, 0, 0);
}

/* the partner as a fight's fighter record (TFighter, proto.go): species, stats at full HP and MP, techniques, their
 * priorities and discipline; the place is the arena's and the team the server's */
static void olPut16(volatile uint8_t *p, int32_t v)
{
	p[0] = v >> 8;
	p[1] = v;
}

static void olFighter(volatile OnlineLobby *l)
{
	Stats *s = &PARTNER_ENTITY.digimonEntity.stats;
	volatile uint8_t *f = l->fighter;
	int32_t i;

	for (i = 0; i < 40; i++) f[i] = 0;
	olPut16(f, PARTNER_ENTITY.digimonEntity.entity.type);
	olPut16(f + 14, s->base.off);
	olPut16(f + 16, s->base.def);
	olPut16(f + 18, s->base.speed);
	olPut16(f + 20, s->base.brain);
	olPut16(f + 22, s->base.hp);
	olPut16(f + 24, s->base.mp);
	olPut16(f + 26, s->base.hp);
	olPut16(f + 28, s->base.mp);
	for (i = 0; i < 4; i++) {
		f[30 + i] = s->base.moves[i];
		f[34 + i] = s->base.movesPrio[i];
	}
	f[38] = PARTNER_PARA.discipline;
	l->fighter_set = 1;
}

/* online_dress.c (linked here) to OL_DRESS_ADDR, above 2 MB, where the battle overlay calls it: its J and JAL into
 * itself move with it, everything else it calls is main's. Only with a host (8 MB): 2 MB mirrors that address. */
extern uint32_t ol_dress_START[], ol_dress_END[];
static void olDressInstall(void)
{
	volatile uint32_t *to = (volatile uint32_t *)OL_DRESS_ADDR;
	uint32_t base = (uint32_t)ol_dress_START, end = (uint32_t)ol_dress_END, delta = OL_DRESS_ADDR + 16 - base, w, t, i;

	to[0] = 0;
	for (i = 0; base + i * 4 < end; i++) {
		w = ol_dress_START[i];
		t = ((base + i * 4 + 4) & 0xF0000000) | ((w & 0x03FFFFFF) << 2);
		if ((w >> 27) == 1 && t >= base && t < end) w = (w & 0xFC000000) | (((t + delta) >> 2) & 0x03FFFFFF);
		to[4 + i] = w;
	}
	to[1] = (uint32_t)olDress + delta;
	to[0] = OL_DRESS_MAGIC;
	FlushCache();
}

static void olSend(int32_t cmd)
{
	volatile OnlineLobby *l = ONLINE_LOBBY;
	int32_t i;

	for (i = 0; i < 8; i++) l->cmd_code[i] = cmd == OQ_CMD_JOIN && i < OL_CODE_LEN ? l->g_code[i] : 0;
	if (cmd == OQ_CMD_CREATE) { /* the map list's choice */
		l->cmd_code[0] = 'M';
		l->cmd_code[1] = OL_MAPS[l->g_cursor % OL_MAP_COUNT];
	}
	l->view = 0;
	l->g_errors = l->errors;
	l->g_timer = 0;
	l->partner = PARTNER_ENTITY.digimonEntity.entity.type;
	olFighter(l);
	l->cmd = cmd;
	l->cmd_seq = l->cmd_seq + 1;
}

static void olFinish(int32_t result)
{
	writePStat(OL_PSTAT, result);
	setInputRepeatMask(0);
	ACTIVE_INSTRUCTION = 0;
}

static void onlineLobbyTick(void)
{
	volatile OnlineLobby *l = ONLINE_LOBBY;
	int32_t op = readPStat(OL_PSTAT) & 0x7f, state = olState(), i, row, col, n, key;

	if (state == OLS_OFF) { /* no host, 2 MB, or the host went away while the menu was open */
		if (SCRIPT_STATE_2 == OL_ST_ENTRY || SCRIPT_STATE_2 == OL_ST_ROOM || SCRIPT_STATE_2 == OL_ST_MAPS) triggerBoxCloseFlag(1);
		olFinish(OLS_OFF);
		return;
	}
	switch (SCRIPT_STATE_2) {
	case 0:
		olDressInstall();
		if (op == OL_OP_SEEN) {
			l->pad2[0] = l->results;
			olFinish(olState());
		} else if (op == OL_OP_MAP) { /* the room's map, as its place in OL_MAPS (none or another: the first) */
			olFinish(OLS_MAP + olMapIndex(l->map));
		} else if (op == OL_OP_CREATE) { /* the map list first */
			l->g_cursor = 0;
			l->g_timer = 0;
			l->view = OL_MAPS[0] + 1;
			setInputRepeatMask(0xf000);
			olOpenBox(OL_LIST_ROWS);
			SCRIPT_STATE_2 = OL_ST_MAPS;
		} else if (op == OL_OP_START || op == OL_OP_LEAVE) {
			olSend(op == OL_OP_START ? OQ_CMD_START : OQ_CMD_LEAVE);
			SCRIPT_STATE_2 = OL_ST_SEND;
		} else if (op == OL_OP_JOIN) {
			for (i = 0; i < 8; i++) l->g_code[i] = 0;
			l->g_cursor = 0;
			l->g_from = 0;
			l->g_timer = 0;
			setInputRepeatMask(0xf000);
			olOpenBox(5);
			SCRIPT_STATE_2 = OL_ST_ENTRY;
		} else if (op == OL_OP_WAIT && state != OLS_WAITING && state != OLS_FULL_GUEST) {
			olFinish(state); /* nothing to wait for: the room moved on before the box (a second tamer, the start) */
		} else if (op == OL_OP_WAIT) {
			l->g_from = state;
			l->g_errors = l->errors;
			olOpenBox(0);
			SCRIPT_STATE_2 = OL_ST_ROOM;
		} else {
			olFinish(state);
		}
		break;
	case OL_ST_SEND: /* the host carried the command out and the room shows it, the server refused it, or no answer */
		l->g_timer++;
		if (l->errors != l->g_errors || l->g_timer > OL_WAIT_FRAMES) {
			olFinish(OLS_ERROR);
		} else if (l->cmd_done == l->cmd_seq &&
		           (op == OL_OP_START ? l->phase >= OQ_PH_MATCH : op == OL_OP_LEAVE ? l->phase == OQ_PH_NONE : l->code[0] != 0)) {
			olFinish(state);
		}
		break;
	case OL_ST_ENTRY: /* the keyboard grid: the d-pad moves (wrapping), confirm types or deletes or sends, cancel deletes */
		if (UI_BOX_DATA[1].state != 1) break;
		row = l->g_cursor / OL_KEY_COLS;
		col = l->g_cursor % OL_KEY_COLS;
		n = l->g_from;
		key = -1;
		if (isKeyDown(PADLup)) row = (row + 4) % 5;
		else if (isKeyDown(PADLdown)) row = (row + 1) % 5;
		else if (row < 4 && isKeyDown(PADLleft)) col = (col + (row == 2 ? 6 : 9)) % (row == 2 ? 7 : 10);
		else if (row < 4 && isKeyDown(PADLright)) col = (col + 1) % (row == 2 ? 7 : 10);
		else if (isKeyDown(CONFIRM_BUTTON)) key = row == 4 ? OL_KEY_OK : l->g_cursor;
		else if (isKeyDown(PADstart)) key = OL_KEY_OK;
		else if (isKeyDown(CANCEL_BUTTON)) key = n ? OL_KEY_DEL : 99;
		else break;
		if (key < 0) { /* a move (the third row's last cell, delete, is under and over the columns past it) */
			l->g_cursor = row * OL_KEY_COLS + (row == 2 && col > 6 ? 6 : col);
			playSound(0, 2);
		} else if (key == 99) { /* cancel on an empty code */
			triggerBoxCloseFlag(1);
			playSound(0, 4);
			l->pad2[1] = OLS_CANCELLED;
			l->g_timer = 0;
			SCRIPT_STATE_2 = OL_ST_CLOSE;
		} else if (key == OL_KEY_DEL && n) {
			l->g_from = n - 1;
			playSound(0, 4);
		} else if (key == OL_KEY_OK && n == OL_CODE_LEN) {
			triggerBoxCloseFlag(1);
			setInputRepeatMask(0);
			olSend(OQ_CMD_JOIN);
			playSound(0, 3);
			SCRIPT_STATE_2 = OL_ST_SEND;
		} else if (key != OL_KEY_DEL && key != OL_KEY_OK && n < OL_CODE_LEN) {
			l->g_code[n] = OL_KEY_CHAR(key);
			l->g_from = n + 1;
			if (n + 1 == OL_CODE_LEN) l->g_cursor = OL_KEY_OK + col; /* all in: to OK, as the name keyboard */
			playSound(0, 3);
		} else {
			playSound(0, 0xb); /* OK before five letters, delete on an empty code, a sixth letter */
		}
		break;
	case OL_ST_MAPS: /* the map list: up and down move (wrapping), confirm makes the room there, cancel backs out */
		if (UI_BOX_DATA[1].state != 1) break;
		i = l->g_cursor;
		if (isKeyDown(PADLup)) i = (i + OL_MAP_COUNT - 1) % OL_MAP_COUNT;
		else if (isKeyDown(PADLdown)) i = (i + 1) % OL_MAP_COUNT;
		else if (isKeyDown(CONFIRM_BUTTON) || isKeyDown(PADstart)) i = -1;
		else if (isKeyDown(CANCEL_BUTTON)) i = -2;
		else break;
		if (i >= 0) {
			l->g_cursor = i;
			l->view = OL_MAPS[i] + 1;
			playSound(0, 2);
			break;
		}
		triggerBoxCloseFlag(1);
		setInputRepeatMask(0);
		if (i == -1) {
			olSend(OQ_CMD_CREATE);
			playSound(0, 3);
			SCRIPT_STATE_2 = OL_ST_SEND;
		} else {
			l->view = 0;
			playSound(0, 4);
			l->pad2[1] = OLS_CANCELLED;
			l->g_timer = 0;
			SCRIPT_STATE_2 = OL_ST_CLOSE;
		}
		break;
	case OL_ST_ROOM: /* the room's code and members until something changes (a second player, the start, a result) */
		if (state != l->g_from || l->errors != l->g_errors || (UI_BOX_DATA[1].state == 1 && isKeyDown(CANCEL_BUTTON))) {
			triggerBoxCloseFlag(1);
			l->pad2[1] = state != l->g_from ? state : l->errors != l->g_errors ? OLS_ERROR : OLS_CANCELLED;
			l->g_timer = 0;
			SCRIPT_STATE_2 = OL_ST_CLOSE;
		}
		break;
	case OL_ST_CLOSE:
		if (UI_BOX_DATA[1].state == 0 || ++l->g_timer > 30) olFinish(l->pad2[1]);
		break;
	}
}

void initTournamentSchedule(void)
{
	uint32_t selectionResult;
	uint8_t value;

	if (readPStat(OL_PSTAT) & 0x80) { /* MOD (online battles): the lobby's room menu */
		onlineLobbyTick();
		return;
	}
	selectionResult = 0;

	switch (SCRIPT_STATE_2) {
	case 0:
		if (isTriggerSet(TRIGGER_TOURNAMENT_REGISTERED) != 0) {
			ACTIVE_INSTRUCTION = 0;
		} else {
			DGET_BUFFER = allocateArray(CAL_BUFFER_SIZE);
			CAL_FILTER = 0;
			writePStat(PSTAT_TOURNAMENT_ID, 0xff);
			fillEnabledTournamentTable();
			triggerBoxCloseFlag(0);
			setInputRepeatMask(0xf000);
			buildScheduleLabels();
			buildScheduleEntries();
			SCRIPT_STATE_2 = 2;
		}
		break;
	case 1:
		freeArray(DGET_BUFFER);
		ACTIVE_INSTRUCTION = 0;
		break;
	case 2:
		break;
	case 3:
		setInputRepeatMask(0);
		value = readPStat(PSTAT_TOURNAMENT_ID);
		if (value != 0xff) { /* MOD (cup list): the list goes at once, nothing shrinking behind the card */
			TEXTBOX_DATA.box[1].flags &= ~0x40;
			TEXTBOX_DATA.box[2].flags &= ~0x40;
		}
		triggerBoxCloseFlag(2);
		triggerBoxCloseFlag(1);

		if (value == 0xff) {
			SCRIPT_STATE_2 = 1;
		} else {
			initTournamentInfo(1);
			if (tournamentCheckFair(value) != 0) {
				showMapHeadTextbox(3, readPStat(PSTAT_254), 0, 0x4d8);
				setTrigger(TRIGGER_TOURNAMENT_OVERLEVELED);
			} else {
				showMapHeadTextbox(2, readPStat(PSTAT_254), 0, 0x4d8);
				unsetTrigger(TRIGGER_TOURNAMENT_OVERLEVELED);
			}
			SCRIPT_STATE_2 = 2;
			SCRIPT_NEXT_STATE_2 = 4;
			SCRIPT_TEXTBOX_MODE = 1;
		}
		break;
	case 4:
		showMapheadSelection(4, 0xfd, 2, (int32_t *)&selectionResult, 0x4d8);
		SCRIPT_STATE_2 = 2;
		SCRIPT_NEXT_STATE_2 = 5;
		SCRIPT_TEXTBOX_MODE = 2;
		break;
	case 5:
		triggerBoxCloseFlag(3);
		setTrigger(TRIGGER_TOURNAMENT_REGISTERED);
		setTrigger(TRIGGER_38);
		setTrigger(TRIGGER_39);
		value = DAY;
		if (TOURNAMENT_SELECTED_COLUMN != 0) {
			value = (value + 1) | 0x80;
		}
		writePStat(PSTAT_TOURNAMENT_DAY, value);
		writePStat(PSTAT_TOURNAMENT_DIGIMON,
			   PARTNER_ENTITY.digimonEntity.entity.type);
		SCRIPT_STATE_2 = 1;
		break;
	case 6:
		triggerBoxCloseFlag(3);
		SCRIPT_STATE_2 = 1;
	default:
		break;
	}
}
