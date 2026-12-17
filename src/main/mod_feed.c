/*
 * Field quick care: Square opens the ranked needs list from any partner distance or facing.
 * Confirm/Cancel inside the list keep the selected control layout. Giving an item uses the normal
 * feeding/refusal flow; opening the list never consumes it. Field Confirm belongs to map interaction.
 * The Square badge keeps the condition ring's original position, scale and animation.
 */
#include <dw/mod_rules.h>
#include <libgs.h>

#include <dw/clock.h>
#include <dw/entity.h>
#include <dw/fade.h>
#include <dw/font.h>
#include <dw/input.h>
#include <dw/item.h>
#include <dw/level.h>
#include <dw/params.h>
#include <dw/partner.h>
#include <dw/script.h>
#include <dw/species.h>
#include <dw/types.h>
#include <dw/ui.h>
#include <dw/utils.h>
#include <dw/version.h>
#include <dw/world_object.h>
#include <text/main/mod_feed.h>

#define FEED_OBJECT_ID	0x1f9b	/* world object id: above the species ids (world_object.h) */
#define FEED_LIST_BOX	0	/* box 0: the game reads it as "a menu is open" (the triangle menu, the inventory) */
#define FEED_DESC_BOX	1
#define FEED_ROWS_SHOWN	5	/* rows of two items, as the 10-slot inventory */
#define PARTNER_NORMAL	1	/* PARTNER_STATE */
#define PARTNER_SLEEP	3	/* PARTNER_STATE: partnerTickSleep, as the triangle menu's Sleep */
#define PORT_POTTY	0x20
#define PARTNER_SCOLD	4	/* PARTNER_STATE: partnerTickPraiseScold, as the triangle menu's Scold */
#define PARTNER_FEEDING	5	/* PARTNER_STATE: partnerTickFeedItem */
#define FEED_SCOLD	0xFE	/* feedSlots entries from here up: a command, not an inventory slot */
#define FEED_SLEEP	0xFF
#define IS_COMMAND(slot)	((slot) >= FEED_SCOLD)
#define SCOLD_PENDING	1	/* ITEM_SCOLD_FLAG: a scolding now is a fair one */
#define FEED_FAVOURITE_COLOR	4	/* TEXT_COLORS: gold */
#define FEED_WARNING_COLOR	6	/* TEXT_COLORS: red */
#define FEED_COMMAND_COLOR	0	/* TEXT_COLORS: white */
#define FEED_DESC_V	0xC0	/* text area rows of the description and the note: under the 16 rows of names */
#define FEED_NOTE_V	0xCC

/* One tick of care availability; bubble.c clears it after updating the existing badge animation. */
int32_t MOD_FEED_HINT = 0;

/* FEED_QUEUING and FEED_LOADING: MENU is read in the background while the field keeps drawing (a blocking read
 * stood the picture still for about a third of a second on every Square) */
enum { FEED_OPENING, FEED_OPEN, FEED_CLOSING, FEED_GIVING, FEED_WATCHING, FEED_QUEUING, FEED_LOADING };

typedef struct {
	char *name;
	char *desc;
	uint8_t texX; /* the triangle menu's icon (MENU_OPTIONS): u, v - 0xC0 */
	uint8_t texY;
	int8_t partnerState;
} FeedCommand;

extern int32_t POLLED_INPUT;
extern int32_t POLLED_INPUT_PREVIOUS;
extern uint32_t CHANGED_INPUT;
extern int32_t IS_IN_MENU;
extern int8_t TAMER_STATE;
extern int8_t GAME_STATE;
extern int8_t PARTNER_STATE;
extern int8_t ITEM_SCOLD_FLAG;
extern uint8_t INVENTORY_POINTER;
extern TamerEntity TAMER_ENTITY;
extern char *ITEM_DESCS[];

void closeMenuOverlay(void);
int32_t isFileReadQueueIdle(void); /* file_queue.c */
int32_t tfsStreamBusy(void); /* tfs_stream.c */
void tamerSetState(int32_t state);
void startAnimation(Entity *entity, int32_t animId);
void setPartnerIdling(void);
void setCameraFollowPlayer(void);
void unsetCameraFollowPlayer(void);
void getEntityScreenPos(Entity *e, int32_t mode, DVECTOR *out);
void startFeedingItem(ItemId type);
void playSound(int32_t vabId, uint32_t note);
void drawString(char *str, int32_t x, int32_t y);
void renderString(int32_t color, int32_t x, int32_t y, int32_t w, int32_t h, int32_t u, int32_t v, int32_t layer,
                  int32_t shadow);
void renderSelectionCursor(int32_t x, int32_t y, int16_t w, int16_t h, int32_t layer);
void renderItemSprite(ItemId type, int16_t x, int16_t y, int32_t layer);
void renderItemAmount(int32_t color, int32_t n, int32_t x, int32_t y, int32_t value, int32_t layer);
void clearTextSubArea(RECT *rect);
void renderRectPolyFT4(int16_t posX, int16_t posY, uint8_t width, uint8_t height, uint8_t texX, uint8_t texY,
                       int16_t texturePage, int16_t clut, int32_t zIndex, int8_t flag);
u_short GetClut(int32_t x, int32_t y);

/* MOD (language): the texts are keyed, text/main/mod_feed.yaml (main.FEED_STR_*) */
static char FEED_SCOLD_NAME[] __attribute__((section(".menu_feed"))) = FEED_STR_SCOLD_NAME;
static char FEED_SCOLD_DESC[] __attribute__((section(".menu_feed"))) = FEED_STR_SCOLD_DESC;
static char FEED_SLEEP_NAME[] __attribute__((section(".menu_feed"))) = FEED_STR_SLEEP_NAME;
static char FEED_SLEEP_DESC[] __attribute__((section(".menu_feed"))) = FEED_STR_SLEEP_DESC;

/* by slot - FEED_SCOLD */
static FeedCommand FEED_COMMANDS[2] = {
	{ FEED_SCOLD_NAME, FEED_SCOLD_DESC, 0x00, 0x28, PARTNER_SCOLD }, /* MENU_OPTIONS[5] */
	{ FEED_SLEEP_NAME, FEED_SLEEP_DESC, 0x28, 0x28, PARTNER_SLEEP }, /* MENU_OPTIONS[6] */
};

static char FEED_NOTE_FAVOURITE[] __attribute__((section(".menu_feed"))) = FEED_STR_NOTE_FAVOURITE;
static char FEED_NOTE_MAY_NOT_CURE_SICK[] __attribute__((section(".menu_feed"))) = FEED_STR_NOTE_MAY_NOT_CURE_SICK;
static char FEED_NOTE_MAY_NOT_CURE_WOUND[] __attribute__((section(".menu_feed"))) = FEED_STR_NOTE_MAY_NOT_CURE_WOUND;

static uint8_t feedSlots[32]; /* the commands and the inventory slots shown, most urgent first */
static int32_t feedRanks[32];
static int32_t feedNoted; /* some entry has a note: the description box has its second line */
static int32_t feedCount;
static int32_t feedCursor;
static int32_t feedRowOffset;
static int32_t feedState;
static uint8_t feedMenuReading; /* file queue: 1 queued/reading, 0 complete */

/* the list's order, most urgent first (the cursor starts on it): a rank times 0x100 plus an order inside the rank */
#define RANK_SCOLD	1	/* walking away clears it */
#define RANK_CURE	2	/* the surest cure of what it has first */
#define RANK_POTTY	3
#define RANK_FOOD	4	/* its favourite first */
#define RANK_HEAL	5	/* HP or MP below 30% */
#define RANK_RECOVERY	7	/* optional recovery above the care threshold */
#define RANK_SLEEP	6	/* fed and cared for first: sleeping hungry or sick costs */

static int32_t isFavourite(ItemId type)
{
	return type == RAISE_ROW(PARTNER_ENTITY.digimonEntity.entity.type).favoriteFood;
}

/* the item's place in the list for the needs the partner has, 0 when it answers none (nothing it does not need) */
static int32_t needRank(ItemId type)
{
	uint32_t condition = PARTNER_PARA.condition;
	ItemFunction fn;
	const int16_t *fx;
	int32_t cure;
	int32_t hpShort;
	int32_t mpShort;
	int32_t heals;

	if (type == ITEM_NONE) {
		return 0;
	}
	fn = ITEM_FUNCTIONS[type];
	fx = itemFx(type);
	/* never what may make it sick, nor the Rain Plant (item 121) that Vegiemon's recruit asks for and regrows weeks later */
	if (MOD_FX(fx, MOD_FX_SICK_CHANCE) > 0 || (type == 121 && !isDigimonRecruited(DIGIMON_VEGIEMON))) {
		return 0;
	}
	if (fn == (ItemFunction)handleFood) {
		/* eating when not hungry costs happiness and discipline */
		return (condition & CONDITION_HUNGRY) ? RANK_FOOD * 0x100 + !isFavourite(type) : 0;
	}
	if (type == PORT_POTTY) {
		return (condition & CONDITION_POOPY) ? RANK_POTTY * 0x100 : 0;
	}
	if (fn == (ItemFunction)handleStatusItems) {
		cure = 0;
		if (condition & CONDITION_INJURED) {
			cure += MOD_FX(fx, MOD_FX_CURE_INJURY) * 100 / careDie(MOD_CARE_MEDICINE_INJURY_DIE);
		}
		if (condition & CONDITION_SICK) {
			cure += MOD_FX(fx, MOD_FX_CURE_SICK) * 100 / careDie(MOD_CARE_MEDICINE_SICK_DIE);
		}
		if (cure > 0) {
			return RANK_CURE * 0x100 + 0xFF - (cure > 0xFF ? 0xFF : cure);
		}
	}
	/* HP and MP: only what the field can use (itemColor 0 field, 2 both) */
	if (ITEM_PARA[type].itemColor != 0 && ITEM_PARA[type].itemColor != 2) {
		return 0;
	}
	hpShort = PARTNER_ENTITY.digimonEntity.stats.current.currentHP < PARTNER_ENTITY.digimonEntity.stats.base.hp;
	mpShort = PARTNER_ENTITY.digimonEntity.stats.current.currentMP < PARTNER_ENTITY.digimonEntity.stats.base.mp;
	heals = (fn == (ItemFunction)handleHPHealingItem || fn == (ItemFunction)handleRestore) ? 1 : 0;
	heals |= fn == (ItemFunction)handleMPHealingItem ? 2 : 0;
	if (fn == (ItemFunction)handleDoubleFloppy || fn == (ItemFunction)handleStatusItems) {
		heals |= (MOD_FX(fx, MOD_FX_HEAL_HP) > 0 ? 1 : 0) | (MOD_FX(fx, MOD_FX_HEAL_MP) > 0 ? 2 : 0);
	}
	heals &= (hpShort ? 1 : 0) | (mpShort ? 2 : 0);
	if (!heals) {
		return 0;
	}
	return (((heals & 1) && modResourceNeed(PARTNER_ENTITY.digimonEntity.stats.current.currentHP,
	                                     PARTNER_ENTITY.digimonEntity.stats.base.hp)) ||
	        ((heals & 2) && modResourceNeed(PARTNER_ENTITY.digimonEntity.stats.current.currentMP,
	                                     PARTNER_ENTITY.digimonEntity.stats.base.mp))) ?
	       RANK_HEAL * 0x100 : RANK_RECOVERY * 0x100;
}

static void feedAdd(uint8_t slot, int32_t rank)
{
	int32_t i;

	/* insertion by rank; equal ranks keep the inventory order */
	for (i = feedCount; i > 0 && feedRanks[i - 1] > rank; i--) {
		feedSlots[i] = feedSlots[i - 1];
		feedRanks[i] = feedRanks[i - 1];
	}
	feedSlots[i] = slot;
	feedRanks[i] = rank;
	feedCount++;
}

static int32_t feedCollect(int32_t needsOnly)
{
	int32_t i;
	int32_t rank;

	feedCount = 0;
	if (modScoldAvailable(ITEM_SCOLD_FLAG)) {
		feedAdd(FEED_SCOLD, RANK_SCOLD * 0x100);
	}
	if (PARTNER_PARA.condition & CONDITION_SLEEPY) {
		feedAdd(FEED_SLEEP, RANK_SLEEP * 0x100);
	}
	for (i = 0; i < INVENTORY.size; i++) {
		if (INVENTORY.amounts.array[i] != 0 && (rank = needRank(INVENTORY.types.array[i])) != 0 &&
		    (!needsOnly || rank < RANK_RECOVERY * 0x100)) {
			feedAdd(i, rank);
		}
	}
	return feedCount;
}

/* the second line of the description: what to know before giving it, NULL for nothing (color in *color) */
static char *feedNote(int32_t i, int32_t *color)
{
	ItemId type;
	const int16_t *fx;

	if (IS_COMMAND(feedSlots[i])) {
		return NULL;
	}
	type = INVENTORY.types.array[feedSlots[i]];
	if (ITEM_FUNCTIONS[type] == (ItemFunction)handleFood && isFavourite(type)) {
		*color = FEED_FAVOURITE_COLOR;
		return FEED_NOTE_FAVOURITE;
	}
	fx = itemFx(type);
	if (ITEM_FUNCTIONS[type] == (ItemFunction)handleStatusItems) {
		*color = FEED_WARNING_COLOR;
		if ((PARTNER_PARA.condition & CONDITION_SICK) && MOD_FX(fx, MOD_FX_CURE_SICK) > 0 &&
		    MOD_FX(fx, MOD_FX_CURE_SICK) < careDie(MOD_CARE_MEDICINE_SICK_DIE)) {
			return FEED_NOTE_MAY_NOT_CURE_SICK;
		}
		if ((PARTNER_PARA.condition & CONDITION_INJURED) && MOD_FX(fx, MOD_FX_CURE_INJURY) > 0 &&
		    MOD_FX(fx, MOD_FX_CURE_INJURY) < careDie(MOD_CARE_MEDICINE_INJURY_DIE)) {
			return FEED_NOTE_MAY_NOT_CURE_WOUND;
		}
	}
	return NULL;
}

static char *feedName(int32_t i)
{
	return IS_COMMAND(feedSlots[i]) ? FEED_COMMANDS[feedSlots[i] - FEED_SCOLD].name
	                                : ITEM_NAME(INVENTORY.types.array[feedSlots[i]]);
}

static int32_t feedRows(void)
{
	return (feedCount + 1) / 2;
}

/* the names in the text area at the inventory's places by list index (column * 0x60, row * 0xC; 32 entries fill 16
 * rows), the description and its note under them (FEED_DESC_V, FEED_NOTE_V) */
static void feedDrawNames(void)
{
	int32_t i;
	char *name;

	clearTextArea();
	for (i = 0; i < feedCount; i++) {
		name = feedName(i);
		drawStringMode(name, (i & 1) * 0x60, (i / 2) * 0xC, fitStringMode(name, ITEM_FIELD_W));
	}
	DrawSync(0);
}

static void feedDrawDescription(void)
{
	RECT area;
	char *note;
	int32_t color;

	setRECT(&area, 0, FEED_DESC_V, 0xFC, 0x18);
	clearTextSubArea(&area);
	drawString(IS_COMMAND(feedSlots[feedCursor]) ? FEED_COMMANDS[feedSlots[feedCursor] - FEED_SCOLD].desc
	                                             : ITEM_DESCS[INVENTORY.types.array[feedSlots[feedCursor]]],
	           0, FEED_DESC_V);
	note = feedNote(feedCursor, &color);
	if (note != NULL) {
		drawString(note, 0, FEED_NOTE_V);
	}
	DrawSync(0);
}

static void feedRenderList(int32_t boxId)
{
	UIBoxData *box = &UI_BOX_DATA[boxId];
	int32_t i;
	int32_t row;
	int32_t x;
	int32_t y;
	ItemId type;
	FeedCommand *command;
	int32_t color;

	for (i = feedRowOffset * 2; i < feedCount && i < (feedRowOffset + FEED_ROWS_SHOWN) * 2; i++) {
		row = i / 2 - feedRowOffset;
		x = box->finalPos.x + ((i & 1) ? 0x9A : 0xA);
		y = box->finalPos.y + 8 + row * 0x12;
		if (IS_COMMAND(feedSlots[i])) {
			/* the triangle menu's icon, 20 x 20 centred on the 16 x 16 item icon */
			command = &FEED_COMMANDS[feedSlots[i] - FEED_SCOLD];
			renderRectPolyFT4(x - 2, y - 2, 0x14, 0x14, command->texX, command->texY + 0xC0, 0x1E,
			                  GetClut(0x100, 0xD + 0x1F0), 6 - boxId, 0);
			renderString(FEED_COMMAND_COLOR, x + 0x13, y + 2, 0x60, 0xC, (i & 1) * 0x60, (i / 2) * 0xC, 6 - boxId, 1);
			continue;
		}
		type = INVENTORY.types.array[feedSlots[i]];
		renderItemSprite(type, x, y, 6 - boxId);
		color = ITEM_PARA[type].itemColor == 0xFF ? 8 : ITEM_PARA[type].itemColor + 5;
		if (ITEM_FUNCTIONS[type] == (ItemFunction)handleFood && isFavourite(type)) {
			color = FEED_FAVOURITE_COLOR;
		}
		renderString(color, x + 0x13, y + 2, 0x60,
		             0xC, (i & 1) * 0x60, (i / 2) * 0xC, 6 - boxId, 1);
		renderItemAmount(0, 2, x + 0x79, y + 4, INVENTORY.amounts.array[feedSlots[i]], 6 - boxId);
	}
	row = feedCursor / 2 - feedRowOffset;
	renderSelectionCursor(box->finalPos.x + ((feedCursor & 1) ? 0x97 : 7), box->finalPos.y + 7 + row * 0x12, 0x8A,
	                      0x12, 6 - boxId);
	box->rowOffset = feedRowOffset;
}

static void feedRenderDescription(int32_t boxId)
{
	UIBoxData *box = &UI_BOX_DATA[boxId];
	int32_t color;

	renderString(9, box->finalPos.x + 0x1A, box->finalPos.y + 8, 0xFC, 0xC, 0, FEED_DESC_V, 6 - boxId, 1);
	if (feedNoted && feedNote(feedCursor, &color) != NULL) {
		renderString(color, box->finalPos.x + 0x1A, box->finalPos.y + 0x14, 0xFC, 0xC, 0, FEED_NOTE_V, 6 - boxId,
		             1);
	}
}

static void feedOpenBoxes(void)
{
	RECT finalPos;
	RECT startPos;
	DVECTOR xy;
	UIBoxData *box = &UI_BOX_DATA[FEED_LIST_BOX];
	int32_t shown;
	uint8_t features;

	shown = feedRows() < FEED_ROWS_SHOWN ? feedRows() : FEED_ROWS_SHOWN;
	features = 2;
	box->rowOffset = 0;
	box->visibleRows = FEED_ROWS_SHOWN;
	box->totalRows = feedRows();
	if (feedRows() > FEED_ROWS_SHOWN) {
		features |= 4; /* the scroll bar */
	}
	setRECT(&finalPos, -0x98, -0x68, 0x130, 0x14 + shown * 0x12);
	getEntityScreenPos(&PARTNER_ENTITY.digimonEntity.entity, 1, &xy);
	setRECT(&startPos, xy.vx - 5, xy.vy - 5, 10, 10);
	createAnimatedUIBox(FEED_LIST_BOX, 0, features, &finalPos, &startPos, NULL, (RenderFunction)feedRenderList);
	setRECT(&startPos, finalPos.x + 8, finalPos.y + 0xE, 0x10, 0x10);
	setRECT(&finalPos, -0x98, finalPos.y + finalPos.h + 2, 0x130, feedNoted ? 0x28 : 0x1C);
	createAnimatedUIBox(FEED_DESC_BOX, 0, 2, &finalPos, &startPos, NULL, (RenderFunction)feedRenderDescription);
}

static void feedCloseBoxes(void)
{
	RECT rect;
	DVECTOR xy;

	getEntityScreenPos(&PARTNER_ENTITY.digimonEntity.entity, 1, &xy);
	setRECT(&rect, xy.vx - 5, xy.vy - 5, 10, 10);
	removeAnimatedUIBox(FEED_DESC_BOX, &rect);
	removeAnimatedUIBox(FEED_LIST_BOX, &rect);
}

/* the tamer stops, the clock stops, the partner waits: as the triangle menu opens */
static void feedEnterMenu(void)
{
	tamerSetState(1);
	startAnimation(&TAMER_ENTITY.entity, 0);
	unsetCameraFollowPlayer();
	IS_IN_MENU = 1;
	stopGameTime();
	setPartnerIdling();
	playSound(0, 3);
}

static void feedMoveCursor(int32_t cursor)
{
	if (cursor < 0 || cursor >= feedCount || cursor == feedCursor) {
		return;
	}
	playSound(0, 2);
	feedCursor = cursor;
	if (feedCursor / 2 < feedRowOffset) {
		feedRowOffset = feedCursor / 2;
	}
	if (feedCursor / 2 >= feedRowOffset + FEED_ROWS_SHOWN) {
		feedRowOffset = feedCursor / 2 - FEED_ROWS_SHOWN + 1;
	}
	if (!IS_COMMAND(feedSlots[feedCursor])) {
		INVENTORY_POINTER = feedSlots[feedCursor]; /* removeOneSelectedItem takes the used unit from this slot */
	}
	feedDrawDescription();
}

static int32_t feedOpen(void);
static void feedShow(void);

static void feedTick(int32_t instanceId)
{
	int32_t pressed = POLLED_INPUT & ~POLLED_INPUT_PREVIOUS;

	(void)instanceId;
	switch (feedState) {
	case FEED_QUEUING:
		/* queued behind nothing: a read ahead of the battle would make loadDynamicLibrary wait for it, and a
		 * background tile read would make the queue wait (tfsStreamCheckTarget) */
		if (isFileReadQueueIdle() && !tfsStreamBusy()) {
			feedMenuReading = 0;
			loadDynamicLibrary(MENU_REL, &feedMenuReading, 1, NULL, NULL);
			feedState = FEED_LOADING;
		}
		break;
	case FEED_LOADING:
		if (!feedMenuReading) {
			feedShow();
		}
		break;
	case FEED_OPENING:
		if (UI_BOX_DATA[FEED_LIST_BOX].state == 1 && UI_BOX_DATA[FEED_DESC_BOX].state == 1) {
			feedState = FEED_OPEN;
		}
		break;
	case FEED_OPEN:
		if (pressed & 0x1000) {
			feedMoveCursor(feedCursor - 2);
		} else if (pressed & 0x4000) {
			/* down from the right column onto a last row with one item: to that item */
			feedMoveCursor(feedCursor + 2 < feedCount ? feedCursor + 2 : (feedCursor & 1) ? feedCursor + 1 : -1);
		} else if ((pressed & 0x8000) && (feedCursor & 1)) {
			feedMoveCursor(feedCursor - 1);
		} else if ((pressed & 0x2000) && !(feedCursor & 1)) {
			feedMoveCursor(feedCursor + 1);
		} else if (pressed & CONFIRM_BUTTON) {
			playSound(0, 3);
			feedCloseBoxes();
			feedState = FEED_GIVING;
		} else if (pressed & CANCEL_BUTTON) {
			playSound(0, 4);
			feedCloseBoxes();
			feedState = FEED_CLOSING;
		}
		break;
	case FEED_WATCHING:
		/* the item handed over: once the partner took it or refused it, a refusal a scolding answers opens the menu
		 * again, Scold first */
		if (PARTNER_STATE == PARTNER_FEEDING) {
			break;
		}
		if (ITEM_SCOLD_FLAG != SCOLD_PENDING || PARTNER_STATE != PARTNER_NORMAL || TAMER_STATE != 0 || !feedOpen()) {
			removeObject(FEED_OBJECT_ID, 0);
		}
		break;
	case FEED_CLOSING:
		if (UI_BOX_DATA[FEED_LIST_BOX].state == 0 && UI_BOX_DATA[FEED_DESC_BOX].state == 0) {
			removeObject(FEED_OBJECT_ID, 0);
			closeMenuOverlay();
			tamerSetState(0);
			setCameraFollowPlayer();
			IS_IN_MENU = 0;
			startGameTime();
		}
		break;
	case FEED_GIVING:
		if (UI_BOX_DATA[FEED_LIST_BOX].state == 0 && UI_BOX_DATA[FEED_DESC_BOX].state == 0) {
			if (IS_COMMAND(feedSlots[feedCursor])) {
				removeObject(FEED_OBJECT_ID, 0);
				/* the tamer, the camera and the clock as the triangle menu's command has them */
				int32_t state = FEED_COMMANDS[feedSlots[feedCursor] - FEED_SCOLD].partnerState;
				closeMenuOverlay();
				partnerSetState(state);
				IS_IN_MENU = 0;
				startGameTime();
				break;
			}
			closeMenuOverlay();
			INVENTORY_POINTER = feedSlots[feedCursor];
			startFeedingItem(INVENTORY.types.array[feedSlots[feedCursor]]); /* clock back on, tamer and partner */
			feedState = FEED_WATCHING;
		}
		break;
	}
}

/* the box opens with what the partner's condition asks for: 0 when there is nothing to offer */
static int32_t feedOpen(void)
{
	if (feedCollect(0) == 0) {
		return 0;
	}
	/* UI-only notes and command captions live in MENU, not the field heap: the list opens once it is read */
	feedEnterMenu();
	feedState = FEED_QUEUING;
	return 1;
}

/* MENU is read: draw the list and open its boxes */
static void feedShow(void)
{
	int32_t i;
	int32_t color;

	feedCursor = 0; /* the most urgent */
	feedRowOffset = 0;
	feedState = FEED_OPENING;
	feedNoted = 0;
	for (i = 0; i < feedCount; i++) {
		feedNoted |= feedNote(i, &color) != NULL;
	}
	if (!IS_COMMAND(feedSlots[0])) {
		INVENTORY_POINTER = feedSlots[0];
	}
	feedDrawNames();
	feedDrawDescription();
	feedOpenBoxes();
}

/* Only ordinary field walking calls this, after map interaction has taken priority. */
int32_t modFeedTick(void)
{
	if (GAME_STATE != 0 || IS_IN_MENU != 0 || TAMER_STATE != 0 || IS_SCRIPT_PAUSED != 1 || FADE_PROTECTION != 0 ||
	    UI_BOX_DATA[FEED_LIST_BOX].state != 0 || UI_BOX_DATA[FEED_LIST_BOX].frame != 0 ||
	    UI_BOX_DATA[FEED_DESC_BOX].state != 0 || UI_BOX_DATA[FEED_DESC_BOX].frame != 0 ||
	    PARTNER_STATE != PARTNER_NORMAL || TAMER_ITEM.worldItem.type != ITEM_NONE) {
		return 0;
	}
	MOD_FEED_HINT = feedCollect(1) != 0;
	/* A simultaneous Confirm goes to talking/training, never to both actions. */
	if ((CHANGED_INPUT & CONFIRM_BUTTON) != 0 || (CHANGED_INPUT & 0x80) == 0 || !feedOpen()) {
		return 0;
	}
	addObject(FEED_OBJECT_ID, 0, feedTick, NULL);
	return 1;
}

/* MOD (battle item list): in a fight the bag shows only what can be thrown. The real bag waits here while the list is
 * open; closing puts it back, the usable items in the order the list left them (Move and Sort still count). */
ItemId MOD_BAG_TYPES[30];
uint8_t MOD_BAG_AMOUNTS[30];
uint8_t MOD_BAG_HELD;
uint8_t MOD_CHALLENGE_NO_BAG; /* MOD (resident challenges): set by BTL_battleMain for a challenge (battle_main.c) */

static int32_t isBattleItem(ItemId type)
{
	return (type != ITEM_NONE) && ((ITEM_PARA[type].itemColor == 1) || (ITEM_PARA[type].itemColor == 2));
}

void drawInventoryText(void);

void modBagFilterForBattle(void)
{
	int32_t i;
	int32_t n;

	if (MOD_BAG_HELD != 0) {
		return;
	}
	MOD_BAG_HELD = MOD_CHALLENGE_NO_BAG ? 2 : 1; /* MOD (resident challenges): 2 = nothing shown */
	n = 0;
	for (i = 0; i < INVENTORY.size; i++) {
		MOD_BAG_TYPES[i] = INVENTORY.types.array[i];
		MOD_BAG_AMOUNTS[i] = INVENTORY.amounts.array[i];
	}
	for (i = 0; i < INVENTORY.size; i++) {
		if (MOD_BAG_HELD == 1 && isBattleItem(MOD_BAG_TYPES[i])) {
			INVENTORY.types.array[n] = MOD_BAG_TYPES[i];
			INVENTORY.amounts.array[n] = MOD_BAG_AMOUNTS[i];
			INVENTORY.names.array[n] = n;
			n++;
		}
	}
	for (; n < INVENTORY.size; n++) {
		INVENTORY.types.array[n] = ITEM_NONE;
		INVENTORY.amounts.array[n] = 0;
		INVENTORY.names.array[n] = 0xff;
	}
	/* The names are blitted from the text area, which a fight leaves as the last bag menu drew it (the whole bag, in
	 * its own order): draw it again for the list that was just built. */
	drawInventoryText();
}

void modBagRestoreAfterBattle(void)
{
	int32_t i;
	int32_t n;
	ItemId held;
	int32_t shown;

	if (MOD_BAG_HELD == 0) {
		return;
	}
	shown = MOD_BAG_HELD == 1; /* 2: nothing was shown, the bag comes back as it was */
	MOD_BAG_HELD = 0;
	held = INVENTORY.types.array[INVENTORY_POINTER];
	n = 0;
	for (i = 0; i < INVENTORY.size; i++) {
		if (shown && isBattleItem(MOD_BAG_TYPES[i])) {
			while ((n < INVENTORY.size) && (INVENTORY.types.array[n] == ITEM_NONE)) {
				n++;
			}
			if (n < INVENTORY.size) {
				MOD_BAG_TYPES[i] = INVENTORY.types.array[n];
				MOD_BAG_AMOUNTS[i] = INVENTORY.amounts.array[n];
				n++;
			} else {
				MOD_BAG_TYPES[i] = ITEM_NONE;
				MOD_BAG_AMOUNTS[i] = 0;
			}
		}
	}
	for (i = 0; i < INVENTORY.size; i++) {
		INVENTORY.types.array[i] = MOD_BAG_TYPES[i];
		INVENTORY.amounts.array[i] = MOD_BAG_AMOUNTS[i];
		INVENTORY.names.array[i] = (MOD_BAG_TYPES[i] != ITEM_NONE) ? i : 0xff;
		if ((held != ITEM_NONE) && (MOD_BAG_TYPES[i] == held)) {
			INVENTORY_POINTER = i; /* the throw that follows reads the slot by number */
		}
	}
}

void modBagForget(void)
{
	MOD_BAG_HELD = 0;
}
