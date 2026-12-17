#include <libgs.h>
#include <dw/caps.h> /* MOD (caps) */
#include <dw/combat.h>
#include <dw/entity.h>
#include <dw/garbage.h>
#include <dw/mod_fps.h>
#include <dw/mod_options.h> /* MOD (type advantage): DAMAGE COLORS */
#include <dw/params.h>
#include <dw/types.h>
#include <dw/world_object.h>

#include "common.h"

/* A number that pops out of an entity, such as damage or healing. */
typedef struct {
	int32_t value;
	int32_t numDigits;
	int16_t x;
	int16_t y;
	uint8_t frameId; /* 0xFF when the entry is free */
	uint8_t color;
	uint8_t icon; /* 0 for none, else an index + 1 in ENTITY_TEXT_ICON_U */
	int8_t step; /* MOD (smooth motion): how far y moved this tick (was unused) */
} EntityTextDataEntry;

/* The numbers of one fighter, shown one after another. */
typedef struct {
	int32_t activeElements;
	EntityTextDataEntry entries[8];
	uint8_t activeList[8]; /* entries in the order they show, 0xFF ends */
} EntityTextData;

/* How far a number moves down on each of its first 21 frames. */
int8_t ENTITY_TEXT_Y_OFFSETS[24] = {
	0, -7, -5, -5, -2, -1, 1, 2, 5, 5, 7, -4,
	-3, -2, 0, -1, 1, 0, 2, 3, 0, 0, 0, 0,
};
/* The u of each icon in its texture page. */
uint8_t ENTITY_TEXT_ICON_U[8] = { 0xB0, 0xC8, 0xB8, 0xC0, 0xD0, 0, 0, 0 };

EntityTextData ENTITY_TEXT_DATA[4];

/* MOD (fps): the numbers rise and expire in the late tick (once per tick,
 * after all the object ticks, where the render used to move them). The late
 * tick records which entries the render draws this tick and on which layer,
 * as the original drew them before advancing. */
static uint8_t MOD_ENTITY_TEXT_DRAW[4][8];
static uint8_t MOD_ENTITY_TEXT_DRAW_COUNT[4];
void lateTickEntityText(int32_t instanceId);

void getEntityScreenPos(Entity *entity, int32_t mode, DVECTOR *out);
void convertValueToDigits(int32_t n, int32_t value, int32_t *outCount,
			  int32_t *digits);
extern int8_t GAME_STATE;
extern GsOT *ACTIVE_ORDERING_TABLE;

void drawEntityText(int32_t color, int32_t n, int32_t x, int32_t y,
			int32_t value, int32_t layer);
void drawEntityTextIcon(int32_t x, int32_t y, int32_t u, int32_t layer);

void initializeEntityText();
void addEntityText(Entity *entity, int16_t slotId, int16_t color, int32_t value, uint8_t icon);
void setCombatTextPosition(Entity *entity, EntityTextDataEntry *entry);
void renderEntityText(int32_t instanceId);
void removeEntityText(int32_t id);

void *entity_text_order_anchor[] = {
	removeEntityText,
	renderEntityText,
	setCombatTextPosition,
	addEntityText,
	initializeEntityText,
};

void initializeEntityText()
{
	int32_t id;
	int32_t i;
	EntityTextData *data;

	for (id = 0; id < 4; id++) {
		data = &ENTITY_TEXT_DATA[id];
		for (i = 0; i < 8; i++) {
			data->entries[i].frameId = 0xFF;
			data->activeList[i] = 0xFF;
		}
		data->activeElements = 0;
	}

	i = i;
}

GARBAGE(addEntityText, 10);

/*
 * Shows value over entity, in the slot of that fighter (0 is the partner).
 * Up to eight numbers per slot rise one after another; icon adds a small
 * sprite before the number.
 */
void addEntityText(Entity *entity, int16_t slotId, int16_t color, int32_t value,
		   uint8_t icon)
{
	int32_t i;
	int32_t digits[6]; /* MOD (caps): was 4 */
	EntityTextData *slot;
	EntityTextDataEntry *entry;
	int32_t j;

	slot = &ENTITY_TEXT_DATA[slotId];
	if (slot->activeElements == 8) {
		return;
	}

	i = 0;
	while (i < 8) {
		if (slot->entries[i].frameId == 0xFF) {
			break;
		}
		i += 1;
	}

	entry = &slot->entries[i];
	/* MOD (caps): 5 digits for a hit past 9999 (was always 4: 12345 showed
	 * as 1234) */
	convertValueToDigits(CAPS_DIGITS(4, value), value, &entry->numDigits, digits);
	entry->value = value;
	entry->color = color;
	entry->icon = icon;
	entry->frameId = 0;
	setCombatTextPosition(entity, entry);
	if (GAME_STATE != 4) {
		entry->x += slot->activeElements * 4;
		entry->y += slot->activeElements * 4;
	} else {
		entry->x = slot->activeElements * 4;
		entry->y = slot->activeElements * 4;
	}

	for (j = 0; j < 8; j++) {
		if (slot->activeList[j] == 0xFF) {
			slot->activeList[j] = i;
			break;
		}
	}
	j = j;

	if (slot->activeElements == 0) {
		MOD_ENTITY_TEXT_DRAW_COUNT[slotId] = 0;
		addObjectLate(OBJECT_ID_ENTITY_TEXT, slotId, 0, lateTickEntityText, renderEntityText);
	}
	slot->activeElements += 1;
}

void setCombatTextPosition(Entity *entity, EntityTextDataEntry *entry)
{
	DVECTOR xy;

	getEntityScreenPos(entity, 0, &xy);
	entry->x = xy.vx;
	entry->y = xy.vy - 8;
}

void lateTickEntityText(int32_t instanceId)
{
	uint8_t *frame;
	EntityTextData *slot;
	EntityTextDataEntry *entry;
	long i;

	slot = &ENTITY_TEXT_DATA[instanceId];
	MOD_ENTITY_TEXT_DRAW_COUNT[instanceId] = 0;
	i = 0;
	while (i < 8) {
		if (slot->activeList[i] == 0xFF) {
			break;
		}
		entry = &slot->entries[slot->activeList[i]];
		frame = &entry->frameId;
		if (*frame == 0xFF) {
			break;
		}
		/* Each number waits for the one before it to rise a bit. */
		if (i != 0 && slot->entries[slot->activeList[i - 1]].frameId < 11) {
			break;
		}
		entry->step = 0;
		if (*frame < 21) {
			/* MOD (healing techniques): a healed amount rises, fast and then slower, where a hit bounces */
			if (entry->icon & ENTITY_TEXT_RISE) {
				entry->step = *frame < 6 ? -3 : *frame < 14 ? -2 : -1;
			} else {
				entry->step = ENTITY_TEXT_Y_OFFSETS[*frame];
			}
			entry->y += entry->step;
		}

		/* drawn by renderEntityText on layer 14 - i */
		MOD_ENTITY_TEXT_DRAW[instanceId][i] = slot->activeList[i];
		MOD_ENTITY_TEXT_DRAW_COUNT[instanceId] = i + 1;

		*frame += 1;
		if (*frame >= 31) {
			entry->frameId = 0xFF;
			slot->activeList[i] = 0xFF;
		}
		i++;
	}

	/* Once the first number is gone, move the others up. */
	if (slot->activeList[0] == 0xFF) {
		for (i = 1; i < 8; i++) {
			if (slot->activeList[i] != 0xFF) {
				slot->activeList[i - 1] = slot->activeList[i];
			} else {
				slot->activeList[i - 1] = 0xFF;
				break;
			}
		}
		slot->activeList[7] = 0xFF;
	}

	for (i = 0; i < 8; i++) {
		if (slot->activeList[i] != 0xFF) {
			break;
		}
	}
	if (i == 8) {
		/* removeEntityText, keeping the object for this tick's render */
		if (slot->activeElements != 0) {
			removeObjectAfterRender(OBJECT_ID_ENTITY_TEXT, instanceId);
			slot->activeElements = 0;
			i = 0;
			while (i < 8) {
				slot->entries[i].frameId = 0xFF;
				slot->activeList[i] = 0xFF;
				i += 1;
			}
		}
	}
}

/* MOD (critical hits): a critical hit's number is yellow with a red outline: the number in yellow, then the same
 * number in red one pixel to every side. A primitive added earlier is drawn over the later ones of its layer, so the
 * yellow goes first. drawEntityText (utils2.c) takes the colour and the offset from these. */
extern int32_t MOD_ETEXT_TINT;
extern int32_t MOD_ETEXT_DX;
extern int32_t MOD_ETEXT_DY;
static const int8_t CRIT_OUT[8][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}, {-1, -1}, {1, -1}, {-1, 1}, {1, 1}};

static __attribute__((noinline)) void modCritNumber(int32_t color, int16_t n, int16_t x, int16_t y, int16_t value, int32_t layer)
{
	int32_t i;

	MOD_ETEXT_TINT = 0x28e0ff; /* yellow (0xff, 0xe0, 0x28) */
	drawEntityText(color, n, x, y, value, layer);
	MOD_ETEXT_TINT = 0x1414d8; /* red (0xd8, 0x14, 0x14) */
	for (i = 0; i < 8; i++) {
		MOD_ETEXT_DX = CRIT_OUT[i][0];
		MOD_ETEXT_DY = CRIT_OUT[i][1];
		drawEntityText(color, n, x, y, value, layer);
	}
	MOD_ETEXT_TINT = -1;
	MOD_ETEXT_DX = 0;
	MOD_ETEXT_DY = 0;
}

/* MOD (type advantage): the arrow beside a technique's damage number, up and green for a hit the type advantage
 * favours (ENTITY_TEXT_ADV), down and red for one it resists (ENTITY_TEXT_DIS), 7 by 4 pixels in a black outline. A big
 * one (ENTITY_TEXT_BIG) has a second, darker arrow 3 rows behind it. Flat tiles: runs of {x, y, width} of the arrow
 * pointing up, drawn mirrored to point down. */
static const int8_t ARROW_FILL[6][3] = {{3, 0, 1}, {2, 1, 3}, {1, 2, 2}, {4, 2, 2}, {0, 3, 2}, {5, 3, 2}};
static const int8_t ARROW_OUT[7][3] = {{2, -1, 3}, {1, 0, 5}, {0, 1, 7}, {-1, 2, 9}, {-1, 3, 9}, {-1, 4, 4}, {4, 4, 4}};

static __attribute__((noinline)) void modArrowRuns(const int8_t (*run)[3], int32_t runs, uint32_t rgb, int32_t x, int32_t y,
		int32_t down, int32_t layer)
{
	TILE *tile;
	int32_t i;

	tile = (TILE *)GsGetWorkBase();
	if (!modPacketFits(runs * (int32_t)sizeof(TILE))) {
		return;
	}
	for (i = 0; i < runs; i++) {
		setTile(tile);
		setRGB0(tile, rgb & 0xff, (rgb >> 8) & 0xff, (rgb >> 16) & 0xff);
		setXY0(tile, x + run[i][0], y + (down ? 3 - run[i][1] : run[i][1]));
		setWH(tile, run[i][2], 1);
		AddPrim(ACTIVE_ORDERING_TABLE->org + layer, tile++);
	}
	GsSetWorkBase((PACKET *)tile);
}

/* x, y: where the number is drawn. A primitive added earlier is drawn over the later ones of its layer, so the front
 * arrow goes first, each arrow's colour before its outline. */
static __attribute__((noinline)) void modTypeArrows(EntityTextDataEntry *entry, int32_t x, int32_t y, int32_t layer)
{
	int32_t down;
	int32_t big;
	int32_t k;
	int32_t top;
	uint32_t rgb; /* 0xBBGGRR */

	if (!MOD_OPT_DAMAGE_COLORS || !(entry->icon & (ENTITY_TEXT_ADV | ENTITY_TEXT_DIS))) {
		return;
	}
	down = (entry->icon & ENTITY_TEXT_DIS) != 0;
	big = (entry->icon & ENTITY_TEXT_BIG) != 0;
	rgb = down ? 0x2c28ff : 0x48e030;
	/* past the number's right edge, and the outline of a critical one */
	x += entry->numDigits * 7 + (entry->icon & ENTITY_TEXT_CRIT ? 3 : 2);
	for (k = 0; k <= big; k++) {
		top = y + (!big ? 2 : k == down ? 1 : 4);
		modArrowRuns(ARROW_FILL, 6, k ? (rgb >> 1) & 0x7f7f7f : rgb, x, top, down, layer);
		modArrowRuns(ARROW_OUT, 7, 0x080810, x, top, down, layer);
	}
}

void renderEntityText(instanceId)
	int16_t instanceId;
{
	DVECTOR screenPos;
	EntityTextDataEntry *entry;
	long i;
	int32_t y;

	for (i = 0; i < MOD_ENTITY_TEXT_DRAW_COUNT[instanceId]; i++) {
		entry = &ENTITY_TEXT_DATA[instanceId].entries[MOD_ENTITY_TEXT_DRAW[instanceId][i]];
		/* MOD (smooth motion): the number moves between its last two ticks' places */
		y = modTickLerp(entry->y - entry->step, entry->y);

		/* In battle, the number follows its fighter. */
		if (GAME_STATE == 4) {
			getEntityScreenPos(ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[instanceId]],
					   0, &screenPos);
			modTypeArrows(entry, screenPos.vx + entry->x, screenPos.vy - 8 + y, 14 - i); /* MOD (type advantage) */
			if (entry->icon & ENTITY_TEXT_CRIT) {
				modCritNumber(entry->color, entry->numDigits, screenPos.vx + entry->x, screenPos.vy - 8 + y, entry->value, 14 - i);
			} else {
				drawEntityText(entry->color, entry->numDigits, screenPos.vx + entry->x, screenPos.vy - 8 + y, entry->value, 14 - i);
			}
		} else {
			modTypeArrows(entry, entry->x, y, 14 - i); /* MOD (type advantage) */
			if (entry->icon & ENTITY_TEXT_CRIT) {
				modCritNumber(entry->color, entry->numDigits, entry->x, y, entry->value, 14 - i);
			} else {
				drawEntityText(entry->color, entry->numDigits, entry->x, y, entry->value, 14 - i);
			}
		}

		if (ENTITY_TEXT_ICON(entry->icon) != 0) {
			if (GAME_STATE != 4) {
				drawEntityTextIcon(entry->x - 8, y,
						   ENTITY_TEXT_ICON_U[ENTITY_TEXT_ICON(entry->icon) - 1],
						   14 - i);
			} else {
				drawEntityTextIcon(screenPos.vx + entry->x - 8,
						   screenPos.vy - 8 + y,
						   ENTITY_TEXT_ICON_U[ENTITY_TEXT_ICON(entry->icon) - 1],
						   14 - i);
			}
		}
	}
}

void removeEntityText(int32_t id)
{
	EntityTextData *slot;
	int32_t i;

	slot = &ENTITY_TEXT_DATA[id];
	if (slot->activeElements != 0) {
		removeObject(OBJECT_ID_ENTITY_TEXT, id);
		slot->activeElements = 0;
		i = 0;
		while (i < 8) {
			slot->entries[i].frameId = 0xFF;
			slot->activeList[i] = 0xFF;
			i += 1;
		}
	}
}
