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

/* MOD (cup rules): Rookie, Champion, Ultimate, Mega; Vaccine, Data, Virus; the eight Fields; Dark, Holy, Aqua; Blade, Gaia */
#define NEW_CUP_COUNT	(NUM_CUPS - NUM_ORIGINAL_CUPS)
/*
 * one character each, as the calendar's cells hold (the original's are single letters too): 1..4 the level cups by their
 * order, V E U Vaccine, Data, Virus, and in small letters the Fields: n d s g e b r j (Nature Spirits, Deep Savers,
 * Nightmare Soldiers, Wind Guardians, Metal Empire, Virus Busters, Dragon's Roar, Jungle Troopers), and k h a the cups
 * of the new technique rows (Dark, Holy, Aqua), w t those of the weapon and earth rows (Blade, Gaia)
 */
static char NEW_CUP_GRADES[NEW_CUP_COUNT][2] = {
	"1", "2", "3", "4", "V", "E", "U", "n", "d", "s", "g", "e", "b", "r", "j", "k", "h", "a", "w", "t",
};

void fillEnabledTournamentTable(void)
{
	int32_t day;
	uint8_t *data;
	int32_t j;
	uint8_t *ptr;
	int32_t i;
	uint8_t tournament;

	day = DAY;
	for (j = 0; j < 5; j++, day++) {
		data = &TOURNAMENT_SCHEDULE[(day % 30) * 6];
		ptr = &DGET_BUFFER[j * 6];
		for (i = 0; i < 6; i++) {
			tournament = *data++;
			if (tournament == 0xff) {
				break;
			}
			if (isTournamentEnabled(tournament) != 0) {
				*ptr++ = tournament;
			}
		}
	}

	if (minutesOfDay() <= 600) {
		j = 0;
	} else {
		j = 1;
	}
	for (; j < 2; j++) {
		ptr = &DGET_BUFFER[j * 6];
		for (i = 0; i < 6; i++, ptr++) {
			tournament = *ptr;
			if (tournament == 0xff) {
				break;
			}
			if (tournamentCheckEligible(tournament) != 0) {
				*ptr |= 0x80;
			}
			if (tournamentCheckFair(tournament) != 0) {
				*ptr |= 0x40;
			}
		}
	}
}

void buildScheduleLabels(void)
{
	uint8_t *str;
	int16_t i;
	int16_t day;
	RECT rect1;
	RECT rect2;
	uint8_t color;
#if VERSION_IS(US)
	int32_t dayOfMonth;
#endif

	color = 0xe1;
	setupBoxOrigin(readPStat(PSTAT_254), &rect2);

	setRECT(&rect1, -54, -98, 108, 20);
	createTextbox(1, color, &rect1, &rect2, 0, renderTournamentTextbox);
	TEXTBOX_IN_CELLS(1); /* MOD (font): the days row is cut into 16-pixel pieces (renderTournamentSchedule) */
	registerTextbox(1, 8, 2, 0, 0);
	showMapHeadTextbox(1, 0xff, 1, 0x4d8);

	TEXTBOX_LINES_PTR[0x210] = 0xd;

	str = (uint8_t *)TEXTBOX_LINES_PTR + 0x240;
	*str++ = 0x01;
	*str++ = 0x01;
	day = DAY;
	for (i = 0; i < 5; ++i, ++day) {
#if !VERSION_IS(US)
		str = (uint8_t *)intToStringSJIS(str, day % 30 + 1, 2, 0);
		*str++ = 0x93;
		*str++ = 0xfa;
#else
		dayOfMonth = day % 30;
#if FONT_SWITCH
		if (FONT_PROPORTIONAL) {
			/*
			 * MOD (font): each date starts at its own 16-pixel piece, a date under 10 in its middle: left to the
			 * advances, the pieces drifted ("1 2", "2 3", "4", "5")
			 */
			if (i != 0 || dayOfMonth + 1 < 10) {
				*str++ = TEXT_COLUMN;
				*str++ = i * 16 + (dayOfMonth + 1 < 10 ? 4 : 0);
			}
			str = (uint8_t *)intToStringSJIS(str, dayOfMonth + 1, dayOfMonth + 1 < 10 ? 1 : 2, 0);
			continue;
		}
#endif
		/*
		 * MOD (font): the first date under 10 without its padding space: in the row's cells a space advances by
		 * the glyph before it, 12 at the row's start (script_textbox.c), where the original's advance was not set
		 * (0); the space after it puts the next date in its column
		 */
		str = (uint8_t *)intToStringSJIS(str, dayOfMonth + 1, 2, i == 0);
		if ((i == 0) && ((dayOfMonth + 1) < 10)) {
			*str++ = 0x81;
			*str++ = 0x40;
		}
#endif
	}

	terminateString((char *)str, 1);
}

void buildScheduleEntries(void)
{
	TextBoxData *textBox;
	RECT rect1;
	RECT rect2;
	int32_t col;
	int32_t gradeLen;
	uint8_t *textStart;
	uint8_t *entryPtr;
	char *grade;
	uint8_t color;
	uint8_t *textPtr;
	uint8_t entry;
	int32_t i;
	int32_t mark;

	color = 0xe1;
	TOURNAMENT_SELECTED_COLUMN = TOURNAMENT_SELECTED_ROW = 0;

	setupBoxOrigin(readPStat(PSTAT_254), &rect2);

	setRECT(&rect1, -0x82, -0x3e, 0x104, 0x7c);

	createTextbox(2, color, &rect1, &rect2, tickTournamentSchedule,
		      renderTournamentSchedule);
	TEXTBOX_IN_CELLS(2); /* MOD (font): the grades are cut into 12-pixel columns */
	registerTextbox(2, 10, 6, 0, 1);

	textPtr = (uint8_t *)TEXTBOX_LINES_PTR + 0x280;
	for (i = 0; i < 6; ++i) {
		textStart = textPtr;
		entryPtr = (uint8_t *)(DGET_BUFFER + i);
		for (col = 0; col < 5; ++col, entryPtr += 6) {
			entry = *entryPtr;
#if VERSION_IS(US)
			/*
			 * MOD (cup rules): each day's mark starts at its own 12-pixel column, whatever the marks before it
			 * measured (the figures and small letters of the cups after the original's are 8 wide: 2 further in)
			 */
			gradeLen = col * 12;
			if (entry != 0xff && (entry & 0x3f) >= 23) {
				mark = NEW_CUP_GRADES[((entry & 0x3f) - 23) % NEW_CUP_COUNT][0];
				if (mark < 'A' || mark > 'Z') {
					gradeLen += 2;
				}
			}
			if (gradeLen != 0) {
				*textPtr++ = TEXT_COLUMN;
				*textPtr++ = gradeLen;
			}
#endif
			*textPtr++ = '\x01';
			if (entry != 0xff) {
				if ((entry & 0xc0) == 0) {
					*textPtr++ = '\x03';
				} else if ((entry & 0x40) != 0) {
					*textPtr++ = '\a';
				} else {
					*textPtr++ = '\x01';
				}
				entry &= 0x3f;
				/* MOD (cup rules): the cups after the original's have their mark here, the same in every language */
				grade = entry < 23 ? TOURNAMENT_GRADES[entry] : NEW_CUP_GRADES[(entry - 23) % NEW_CUP_COUNT];
				gradeLen = strlen(grade);
				if (gradeLen == 2) {
					*textPtr++ = '\x0f';
					*textPtr++ = '\0';
					strcpy((char *)textPtr, grade);
					textPtr += gradeLen;
					*textPtr++ = '\x0f';
					*textPtr++ = '\0';
				} else {
					strcpy(textPtr, grade);
					textPtr += gradeLen;
				}
			} else {
				*textPtr++ = '\x01';
				*textPtr++ = '\x81';
				*textPtr++ = '\x40';
#if !VERSION_IS(US)
				*textPtr++ = '\x81';
				*textPtr++ = '\x40';
#endif
			}
		}
		if (i != 5) {
			terminateString((char *)textPtr, 0);
		} else {
			terminateString((char *)textPtr, 1);
		}
		textPtr = textStart + 0x40;
	}

	textBox = &TEXTBOX_DATA.box[2];
	textBox->pageReady = 1;
	++textBox->writeCount;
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

	MAIN_D_801353B0 = arg;
	if (arg != 0) {
		color = 0xe1;
		setupBoxOrigin(readPStat(PSTAT_254), &rect2);
		yOff = -0x4f;
		slot = 8;
	} else {
		color = 0xc1;
		x = UI_BOX_DATA[2].finalPos.x + 4;
		y = UI_BOX_DATA[2].finalPos.y + 3;
		x = x + TOURNAMENT_SELECTED_COLUMN * 51 + 3;
		y = y + TOURNAMENT_SELECTED_ROW * 16 + 0x16;
		setRECT(&rect2, x, y, 0x2a, 0xd);
		yOff = -0x31;
		slot = 0;
	}
	setRECT(&rect1, -0x7e, yOff, 0xfc, 0x63);
	createTextbox(3, color, &rect1, &rect2, tickTournamentInfo,
		      renderTournamentInfo);
	registerTextbox(3, slot, 7, 0, 0);

	entry = *(uint8_t *)(DGET_BUFFER +
			     (uint32_t)TOURNAMENT_SELECTED_COLUMN * 6 +
			     (uint32_t)TOURNAMENT_SELECTED_ROW);
	entry &= 0x3f;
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
	int32_t sameLevel;
	int32_t level;
	int32_t other;
	int32_t hasOther;
	uint8_t type;

	if (*typePtr == CUP_RULE_MARK) { /* MOD (cup rules): the ids of the list, and whoever meets the rule */
		level = typePtr[1];
		other = typePtr[2];
		typePtr += 3;
		while ((type = *typePtr++) < 0xfe) {
			if (type == partnerType) {
				return 1;
			}
		}
		return cupRuleHolds(level, other, partnerCupTag(partnerType), DIGI_PARA(partnerType).level);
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

void renderTournamentTextbox(void)
{
	int16_t uvY;
	int16_t posX;
	int16_t posY;

	uvY = TEXTBOX_DATA.box[1].vramRow * 12;
	posX = UI_BOX_DATA[1].finalPos.x + 6;
	posY = UI_BOX_DATA[1].finalPos.y + 3;

#if !VERSION_IS(US)
	renderString(0, posX, posY, 0x60, 0xc, 0, uvY, 5, 1);
#else
	drawString(DGET_STR_TOURNAMENT, 0, (uint32_t)uvY);   /* MOD (text sources): keyed, text/dget/dget.yaml */
	renderString(0, posX, posY, 0x54, 0xc, 0, uvY, 5, 1);
#endif
}

void tickTournamentSchedule(void)
{
	uint8_t entry;

	if ((UI_BOX_DATA[3].state != 0) ||
	    (UI_BOX_DATA[2].state != 1) ||
	    (isXPressedAfterDialogue() == 0)) {
		return;
	}

	if (isKeyDown(CANCEL_BUTTON) != 0) {
		SCRIPT_STATE_2 = 3;
		playSound(0, 4);
		return;
	}

	if (isKeyDown(CONFIRM_BUTTON) != 0) {
		entry = *(uint8_t *)(DGET_BUFFER +
				     (uint32_t)TOURNAMENT_SELECTED_COLUMN * 6 +
				     (uint32_t)TOURNAMENT_SELECTED_ROW);
		if ((entry != 0xff) && ((entry & 0xc0) != 0)) {
			writePStat(PSTAT_TOURNAMENT_ID, entry & 0x3f);
			SCRIPT_STATE_2 = 3;
			playSound(0, 3);
		} else {
			playSound(0, 0xb);
		}
		return;
	}

	if (isKeyDown(PADLleft) != 0) {
		if (TOURNAMENT_SELECTED_COLUMN == 0) {
			TOURNAMENT_SELECTED_COLUMN = 4;
		}
		else {
			--TOURNAMENT_SELECTED_COLUMN;
		}
		playSound(0, 2);
		return;
	}

	if (isKeyDown(PADLright) != 0) {
		if (TOURNAMENT_SELECTED_COLUMN == 4) {
			TOURNAMENT_SELECTED_COLUMN = 0;
		}
		else {
			++TOURNAMENT_SELECTED_COLUMN;
		}
		playSound(0, 2);
		return;
	}

	if (isKeyDown(PADLup) != 0) {
		if (TOURNAMENT_SELECTED_ROW == 0) {
			TOURNAMENT_SELECTED_ROW = 5;
		}
		else {
			--TOURNAMENT_SELECTED_ROW;
		}
		playSound(0, 2);
		return;
	}

	if (isKeyDown(PADLdown) != 0) {
		if (TOURNAMENT_SELECTED_ROW == 5) {
			TOURNAMENT_SELECTED_ROW = 0;
		} else {
			++TOURNAMENT_SELECTED_ROW;
		}
		playSound(0, 2);
		return;
	}

	if (isKeyDown(PADstart) != 0) {
		entry = *(uint8_t *)(DGET_BUFFER +
				     (uint32_t)TOURNAMENT_SELECTED_COLUMN * 6 +
				     (uint32_t)TOURNAMENT_SELECTED_ROW);
		if (entry != 0xff) {
			initTournamentInfo(0);
			playSound(0, 3);
		} else {
			playSound(0, 0xb);
		}
		return;
	}
}

void renderTournamentSchedule(void)
{
	int32_t row;
	int16_t textOff;
	int16_t x;
	int16_t y;
	int16_t cellOff;
	int16_t sy;
	int16_t sx;
	int32_t i;

	x = UI_BOX_DATA[2].finalPos.x + 4;
	y = UI_BOX_DATA[2].finalPos.y + 3;
	for (i = 0, sx = 0x34; i < 5; i++, sx += 0x33) {
		renderVerticalLine(2, sx, 2, 0x13);
		renderVerticalLine(2, sx, 0x16, 0x64);
	}
	renderHorizontalLine(2, 3, 0x14, 0xfe);

	sx = x + TOURNAMENT_SELECTED_COLUMN * 51 + 3;
	sy = y + TOURNAMENT_SELECTED_ROW * 16 + 0x16;
	renderSelectionCursor(sx, sy, 0x2a, 0xd, 4);

#if !VERSION_IS(US)
	cellOff = 0;
	textOff = 0x6c;
	sx = x + 6;
	sy = y + 2;
	for (i = 0; i < 5; i++, sx += 0x33, cellOff += 0x24) {
		renderString(0, sx, sy, 0x24, 0xc, cellOff, textOff, 4, 1);
	}
#else
	sx = x + 0xc;
	sy = y + 2;
	textOff = 0x6c;
	renderString(0, sx, sy, 0x10, 0xc, 0, textOff, 4, 1);
	renderString(0, sx + 0x33, sy, 0x10, 0xc, 0x10, textOff, 4, 1);
	renderString(0, sx + 0x66, sy, 0x10, 0xc, 0x20, textOff, 4, 1);
	renderString(0, sx + 0x99, sy, 0x10, 0xc, 0x30, textOff, 4, 1);
	renderString(0, sx + 0xcc, sy, 0x10, 0xc, 0x40, textOff, 4, 1);
#endif

	textOff += 0xc;
#if !VERSION_IS(US)
	sy = y + 0x16;
#else
	sy = y + 0x18;
#endif
	for (row = 0; row < 6; row++, sy += 0x10, textOff += 0xc) {
#if !VERSION_IS(US)
		sx = x + 0xc;
		for (i = 0, cellOff = 0; i < 5; i++, sx += 0x33, cellOff += 0x18) {
			renderString(0, sx, sy, 0x18, 0xc, cellOff, textOff, 4, 1);
		}
#else
		sx = x + 0x14;
		for (i = 0, cellOff = 0; i < 5; i++, sx += 0x33, cellOff += 0xc) {
			renderString(0, sx, sy, 0xc, 0xc, cellOff, textOff, 4, 1);
		}
#endif
	}
}

void tickTournamentInfo(void)
{
	if ((MAIN_D_801353B0 == 0) &&
	    (UI_BOX_DATA[3].state == 1) &&
	    (isXPressedAfterDialogue() != 0) &&
	    (isKeyDown(PADstart | CONFIRM_BUTTON | CANCEL_BUTTON) != 0)) {
		triggerBoxCloseFlag(3);
		if (MAIN_D_801353B0 == 0) {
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

	i = 0;
	while (i < 7) {
		renderString(0, posX, posY, 0xf0, 0xc, 0, uvY, 3, 1);
		i++;
		posY += 13;
		uvY += 12;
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
			DGET_BUFFER = allocateArray(TOURNAMENT_ARRAY_SIZE);
			memset(DGET_BUFFER, 0xff, TOURNAMENT_ARRAY_SIZE);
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
		triggerBoxCloseFlag(2);
		triggerBoxCloseFlag(1);

		value = readPStat(PSTAT_TOURNAMENT_ID);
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
