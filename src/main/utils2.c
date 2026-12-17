#include <dw/mod_wide.h>
#include <dw/ids.h>
#include <libetc.h>

#include <dw/mod_options.h>
#include <dw/mod_version.h>
#include <dw/mod_rules.h>
#include <dw/caps.h> /* MOD (caps) */
#include <dw/btl.h>
#include <dw/clock.h>
#include <dw/fade.h>
#include <dw/level.h>
#include <dw/file.h>
#include <dw/file_queue.h>
#include <dw/font.h>
#include <dw/line.h>
#include <dw/main.h>
#include <dw/map.h>
#include <dw/math.h>
#include <dw/mov.h>
#include <dw/params.h>
#include <dw/script.h>
#include <dw/sound.h>
#include <dw/species.h>
#include <dw/std.h>
#include <dw/tournament.h>
#include <dw/ui.h>
#include <dw/utils.h>
#include <dw/version.h>
#include <dw/vs.h> /* MOD (departed partner) */

int32_t modPacketFits(int32_t bytes); /* MOD (packet budget): dw/world_object.h */
#include <text/main/utils2.h>

#define shop_START		((char *)OVL_SHOP_BASE)

void reinitializeAfterTournament(void);
void thunkReinitializeAfterTournament(void);
void startTournament(void);
void *allocateArray(uint32_t size);
void freeArray(uint32_t *array);
void setMapObjectsFlag(int16_t start, int16_t count, int32_t flag);
void updateMapLightState(void);
void setMapLayerEnabled(uint8_t enabled);
int32_t isInvisible(Entity* entity);
int32_t isTamerOnScreen(void);
void startMovie(int32_t movieId);
void playMovie(int16_t movieId, int32_t shouldPlay);
void initializeFramebuffer(void);
void initStringFT4(POLY_FT4* poly);
void convertValueToDigits(int16_t n, int32_t value, int32_t *outCount,
			  int32_t *digits);
void renderSelectionCursor(int32_t x, int32_t y, int16_t w, int16_t h,
			   int32_t layer);
void loadStackedTIMFile(char *path);
void renderString(uint8_t color, int16_t x, int16_t y, int16_t w, int16_t h,
		  uint8_t u, uint8_t v, long layer, int32_t shadow);
void pauseFrame(void);
void renderItemSprite(ItemId type, int16_t x, int16_t y, int32_t layer);
void setItemTexture(POLY_FT4 *p, ItemId id);
uint8_t entityGetTechFromAnim(Entity *e, uint8_t anim);
void entityLookAtTile(Entity *entity, int8_t tileX, int8_t tileY);
void setEntityTextDigit(POLY_FT4* poly, int32_t x, int32_t y);
void removePauseBox(void);
void renderItemAmount(int32_t color, int16_t n, int16_t x, int16_t y,
		      int16_t value, int32_t layer);
void drawEntityText(int32_t color, int16_t n, int16_t x, int16_t y,
			int16_t value, int32_t layer);
int32_t hasMove(int32_t move);
void learnMove(int32_t move);
void unlearnMove(int32_t move);
void createPauseBox(void);
void handlePause(void);
void modLabMenu(uint32_t *input, uint32_t *previous); /* MOD: mod_lab.c */
void renderPauseBox(int32_t instanceId);
void setPosDataPolyFT4(POLY_FT4 *prim, int16_t posX, int16_t posY, int16_t width, int16_t height);
void setUVDataPolyFT4(POLY_FT4 *prim, int16_t xPos, int16_t yPos, int16_t width, int16_t height);
void drawEntityTextIcon(int16_t x, int16_t y, uint8_t u, int32_t otOffset);
int32_t STD_tournamentMain(uint16_t *arg);

extern uint8_t ITEM_CLUT_DATA[];
extern uint8_t MAP_LAYER_ENABLED;
extern RGB8 TEXT_COLORS[];
extern int32_t ACTIVE_FRAMEBUFFER;
extern GsOT GS_ORDERING_TABLE[2];
extern PACKET GS_WORK_BASES[2][0x14000];
extern char btl_START[];
extern char dget_START[];
extern char doo2_START[];
extern char dooa_START[];
extern char eab_START[];
extern char endi_START[];
extern char evl_START[];
extern char fish_START[];
extern char kar_START[];
extern char mov_START[];
extern char murd_START[];
extern char std_START[];
extern char trn_START[];
extern char trn2_START[];
extern char vs_START[];
extern char menu_START[];
extern char duel_START[]; /* MOD (card duels) */

// clang-format off
void *REL_BIN_OFFSETS[18] = {
	btl_START,
	std_START,
	fish_START,
	evl_START,
	kar_START,
	vs_START,
	mov_START,
	doo2_START,
	dooa_START,
	trn_START,
	shop_START,
	dget_START,
	trn2_START,
	murd_START,
	endi_START,
	eab_START,
	menu_START,
	duel_START,
};

char MAIN_D_8012B9AC[12] = "BTL_REL.BIN";

char MAIN_D_8012B9B8[12] = "STD_REL.BIN";

char MAIN_D_8012B9C4[] = "FISH_REL.BIN";

char MAIN_D_8012B9D4[12] = "EVL_REL.BIN";

char MAIN_D_8012B9E0[12] = "KAR_REL.BIN";

char MAIN_D_8012B9EC[] = "VS_REL.BIN";

char MAIN_D_8012B9F8[12] = "MOV_REL.BIN";

char MAIN_D_8012BA04[] = "DOO2_REL.BIN";

char MAIN_D_8012BA14[] = "DOOA_REL.BIN";

char MAIN_D_8012BA24[12] = "TRN_REL.BIN";

char MAIN_D_8012BA30[] = "SHOP_REL.BIN";

char MAIN_D_8012BA40[] = "DGET_REL.BIN";

char MAIN_D_8012BA50[] = "TRN2_REL.BIN";

char MAIN_D_8012BA60[] = "MURD_REL.BIN";

char MAIN_D_8012BA70[] = "ENDI_REL.BIN";

char MAIN_D_8012BA80[12] = "EAB_REL.BIN";

char MOD_MENU_REL_NAME[] = "MENU_REL.BIN";

char MOD_DUEL_REL_NAME[] = "DUEL_REL.BIN";

char *REL_BIN_FILES[18] = {
	MAIN_D_8012B9AC,
	MAIN_D_8012B9B8,
	MAIN_D_8012B9C4,
	MAIN_D_8012B9D4,
	MAIN_D_8012B9E0,
	MAIN_D_8012B9EC,
	MAIN_D_8012B9F8,
	MAIN_D_8012BA04,
	MAIN_D_8012BA14,
	MAIN_D_8012BA24,
	MAIN_D_8012BA30,
	MAIN_D_8012BA40,
	MAIN_D_8012BA50,
	MAIN_D_8012BA60,
	MAIN_D_8012BA70,
	MAIN_D_8012BA80,
	MOD_MENU_REL_NAME,
	MOD_DUEL_REL_NAME,
};

PAUSE_TEXT
// clang-format on

uint32_t PAUSE_INPUT;
uint32_t PAUSE_INPUT_PREVIOUS;
uint8_t PAUSE_BOX_VISIBLE;
uint8_t PAUSE_STATE;
int32_t MAIN_D_80134E7C;
/* MOD (cheats): the Select hint's text width while it is on screen, 0 = hidden */
static int16_t MOD_PAUSE_HINT_WIDTH;

#define PAUSE_HINT_TEXT_Y	0xE4 /* a text-area row only the status page shares: modPauseHintShow keeps what was there */
#define PAUSE_HINT_TEXT_W	256
#define PAUSE_HINT_TEXT_H	12
#define PAUSE_HINT_BAR_LEFT	232 /* the box is centred left of the status bars */

static void *utils2_sbss_order[] = {
	&MAIN_D_80134E7C,
	&PAUSE_STATE,
	&PAUSE_BOX_VISIBLE,
	&PAUSE_INPUT_PREVIOUS,
	&PAUSE_INPUT,
};

/* MOD (critical hits): when MOD_ETEXT_TINT >= 0 (0xBBGGRR) the digits take that colour, moved by MOD_ETEXT_DX/DY */
int32_t MOD_ETEXT_TINT = -1;
int32_t MOD_ETEXT_DX;
int32_t MOD_ETEXT_DY;

void drawEntityText(int32_t color, int16_t n, int16_t x, int16_t y,
			int16_t value, int32_t layer)
{
	POLY_FT4 *prim;
	int32_t i;
	int32_t count;
	int32_t buf[6]; /* MOD (caps): was 4 */

	prim = (POLY_FT4 *)GsGetWorkBase();

	/* MOD (caps): a value wider than the box grows it to the left (the
	 * right edge stays); the original drew only the first n digits */
	x -= CAPS_SHIFT(n, value, 7);
	n = CAPS_DIGITS(n, value);
	/* MOD (packet budget): see dw/world_object.h */
	if (!modPacketFits(n * (int32_t)sizeof(POLY_FT4))) {
		return;
	}
	convertValueToDigits(n, value, &count, buf);

	for (i = count - 1; i >= 0; i--) {
		setEntityTextDigit(prim, 256, 484);
		if (MOD_ETEXT_TINT >= 0) {
			setRGB0(prim, MOD_ETEXT_TINT & 0xff, (MOD_ETEXT_TINT >> 8) & 0xff, (MOD_ETEXT_TINT >> 16) & 0xff);
		} else {
			setRGB0(prim, TEXT_COLORS[color].r, TEXT_COLORS[color].g,
				TEXT_COLORS[color].b);
		}
		/* MOD (digit outline): the glyphs are nine rows (BI_IN rows 55-63, as the clock draws them); the original
		 * drew eight and lost the bottom outline */
		setUVDataPolyFT4(prim, buf[i] * 8, 0xb7, 8, 9);
		setPosDataPolyFT4(prim, x + MOD_ETEXT_DX + (((n - 1) - i) * 7), y + MOD_ETEXT_DY, 8, 9);
		AddPrim(ACTIVE_ORDERING_TABLE->org + layer, prim++);
	}

	GsSetWorkBase((PACKET *)prim);
}

void renderItemAmount(int32_t color, int16_t n, int16_t x, int16_t y,
		      int16_t value, int32_t layer)
{
	POLY_FT4 *prim;
	int32_t i;
	int32_t count;
	int32_t buf[4];

	prim = (POLY_FT4 *)GsGetWorkBase();

	convertValueToDigits(n, value, &count, buf);

	for (i = count - 1; i >= 0; i--) {
		setEntityTextDigit(prim, 256, 484);
		setRGB0(prim, TEXT_COLORS[color].r, TEXT_COLORS[color].g,
			TEXT_COLORS[color].b);
		setUVDataPolyFT4(prim, buf[i] * 6 + 0x89, 0x9c, 6, 10);
		setPosDataPolyFT4(prim, x + (((n - 1) - i) * 6), y, 6,
				  10);
		AddPrim(ACTIVE_ORDERING_TABLE->org + layer, prim++);
	}

	GsSetWorkBase((PACKET *)prim);
}

void renderSelectionCursor(int32_t x, int32_t y, int16_t w, int16_t h,
			   int32_t layer)
{
	GsBOXF box;

	drawLine3P(0xb0b0b0, x, y + h - 1, x, y, x + w - 1, y, layer,
		   0);
	drawLine3P(0x121212, x + w, y, x + w, y + h, x, y + h, layer,
		   0);
	box.attribute = 0x40000000;
	box.r = box.g = box.b = 0x80;
	setRECT(&box, x + 1, y + 1, w - 1, h - 1);
	GsSortBoxFill(&box, ACTIVE_ORDERING_TABLE, (uint16_t)layer);
}

void renderString(uint8_t color, int16_t x, int16_t y, int16_t w, int16_t h,
		  uint8_t u, uint8_t v, long layer, int32_t shadow)
{
	POLY_FT4 *prim;

    if (MOD_LANG_IS_ZH(MOD_LANG)) { if (h == 11) h = 12; shadow = 0; }

	prim = (POLY_FT4 *)GsGetWorkBase();
	initStringFT4(prim);
	setRGB0(prim, TEXT_COLORS[color].r, TEXT_COLORS[color].g,
		TEXT_COLORS[color].b);
	setUVDataPolyFT4(prim, u, v, w, h);
	setPosDataPolyFT4(prim, x, y, w, h);
	AddPrim(ACTIVE_ORDERING_TABLE->org + layer, prim++);
	if (shadow != 0) {
		initStringFT4(prim);
		setRGB0(prim, 0, 0, 0);
		setUVDataPolyFT4(prim, u, v, w, h);
		setPosDataPolyFT4(prim, x + 1, y + 1, w, h);
		AddPrim(ACTIVE_ORDERING_TABLE->org + layer, prim++);
	}
	GsSetWorkBase((PACKET *)prim);
}

void renderItemSprite(ItemId type, int16_t x, int16_t y, int32_t layer) /* MOD: was u8 */
{
	POLY_FT4 *prim;
	int16_t width;
	int16_t height;

	prim = (POLY_FT4 *)GsGetWorkBase();
	SetPolyFT4(prim);
	prim->tpage = getTPage(0, 0, 320, 0);
	setItemTexture(prim, type);

	width = prim->u1 - prim->u0;
	height = prim->v2 - prim->v0;
	setRGB0(prim, 0x80, 0x80, 0x80);
	setPosDataPolyFT4(prim, x, y, width, height);
	AddPrim(ACTIVE_ORDERING_TABLE->org + layer, prim++);
	GsSetWorkBase((PACKET *)prim);
}

/* MOD: the 128-cell sheet (320,0) has no free cell, so items past the disc's 128 have a page of their own: one more
 * 4 bpp TIM at the end of ETCTIM.BIN (tools/item_icon_art.py) puts their icons in the free corner of the CLUT strip,
 * VRAM 240..255 x 488..503, four 16x16 cells in a row; loadStackedTIMFile uploads it with the sheet. Same palette
 * rows (ITEM_CLUT_DATA). Callers set the sheet's tpage first; it is replaced here for those items (fishing's bait
 * sprites draw the sheet on their own, but bait is never a new item). */
#define MOD_ITEM_ICONS_X	240
#define MOD_ITEM_ICONS_Y	488
_Static_assert(NUM_ITEMS - NUM_ORIGINAL_ITEMS <= 4, "the page of new item icons holds four cells");

void setItemTexture(POLY_FT4 *prim, ItemId type) /* MOD: was u8 */
{
	uint8_t u;
	uint8_t v;
	uint8_t w;
	uint8_t h;

	if (type >= NUM_ORIGINAL_ITEMS) {
		prim->tpage = getTPage(0, 0, MOD_ITEM_ICONS_X & ~63, MOD_ITEM_ICONS_Y & ~255);
		u = (MOD_ITEM_ICONS_X & 63) * 4 + (type - NUM_ORIGINAL_ITEMS) * 16;
		v = MOD_ITEM_ICONS_Y & 255;
	} else {
		u = (type % 16) * 16;
		v = (type / 16) * 16;
	}
	if (u == 0xf0) {
		w = 15;
	} else {
		w = 16;
	}
	if (v == 0xf0) {
		h = 15;
	} else {
		h = 16;
	}
	setUVDataPolyFT4(prim, u, v, w, h);
	setClut(prim, 0xe0, ITEM_CLUT_DATA[type] + 0x1e8);
}

int32_t hasMove(int32_t move)
{
	if (!IS_GRID_MOVE(move)) { /* MOD (new technique rows): a finisher has no bit, and 64..87 are the new rows' */
		return 0;
	}
	move = MOVE_BIT(move);
	if (PARTNER_ENTITY.learnedMoves[move / 32] & (1 << (move % 32))) {
		return 1;
	}

	return 0;
}

/* MOD (technique lists): a list entry replaced since the save leaves its slot selected with a technique that was
 * never learned. The selection is dropped; a partner left with none takes its first learned technique, and one
 * that has learned nothing of its list keeps what it had. Resident: the MENU overlay, which calls it, is full */
void dropUnlearnedSelections(void)
{
	uint8_t *moves = DIGI_PARA(SAVED_STATE.partnerType).moves;
	uint8_t *equipped = PARTNER_ENTITY.digimonEntity.stats.base.moves;
	uint8_t kept[3];
	int32_t finisher;
	int32_t i;
	int32_t k;

	/* MOD (technique lists): the finisher slot is set only by a new life or an evolution, so a save made while the
	 * list had no finisher would keep none. It is the list's last one, and no other slot may hold it */
	for (k = 15; k >= 0 && (uint32_t)(moves[k] - 0x3a) > 0x70 - 0x3a; k--) {
	}
	finisher = k < 0 ? 0xff : 0x2e + k;
	equipped[3] = finisher;
	for (i = 0; i < 3; i++) {
		if (equipped[i] == finisher) equipped[i] = 0xff;
		kept[i] = equipped[i];
		k = equipped[i] - 0x2e;
		if ((uint32_t)k < 16 && IS_GRID_MOVE(moves[k]) && !hasMove(moves[k])) equipped[i] = 0xff;
	}
	if (equipped[0] == 0xff && equipped[1] == 0xff && equipped[2] == 0xff) {
		for (k = 0; k < 16 && !hasMove(moves[k]); k++) {
		}
		if (k < 16) {
			equipped[0] = 0x2e + k;
		} else {
			for (i = 0; i < 3; i++) equipped[i] = kept[i];
		}
	}
	for (i = 0; i < 4; i++) SAVED_STATE.partnerStats.base.moves[i] = equipped[i];
}

void learnMove(int32_t move)
{
	if (move == 0x2C || move == 0x30) {
		PARTNER_ENTITY.learnedMoves[1] |= 0x1000;
		PARTNER_ENTITY.learnedMoves[1] |= 0x10000;
	} else if (move == 0x37 || move == 0x39) {
		PARTNER_ENTITY.learnedMoves[1] |= 0x800000;
		PARTNER_ENTITY.learnedMoves[1] |= 0x2000000;
	} else if (IS_GRID_MOVE(move)) { /* MOD (new technique rows): a finisher has no bit */
		move = MOVE_BIT(move);
		PARTNER_ENTITY.learnedMoves[move / 32] |= 1 << (move % 32);
	}
}

uint8_t entityGetTechFromAnim(Entity *e, uint8_t anim)
{
	/* The flat attack queues animation zero, outside the technique slots.
	 * Reading before moves[] can turn its spit into a finisher and lock AI. */
	if (anim == 0 && (uint8_t)e->flatSprite < 4) {
		return 0x79;
	}
	if (anim < 0x2e || anim >= 0x3e) {
		return 0xff;
	}
	if ((e->type == 0x3cL) && (anim == 0x3c)) {
		return 0x70;
	}
	return DIGI_PARA(e->type).moves[anim - 0x2e];
}

void entityLookAtTile(Entity *entity, int8_t tileX, int8_t tileY)
{
	VECTOR loc;

	loc.vx = (tileX - 50) * 100 + 50;
	loc.vy = 0;
	loc.vz = (50 - tileY) * 100 - 50;
	entityLookAtLocation(entity, &loc);
}

void drawEntityTextIcon(int16_t x, int16_t y, uint8_t u, int32_t otOffset)
{
	POLY_FT4 *prim;

	/* MOD (packet budget): see dw/world_object.h */
	if (!modPacketFits(sizeof(POLY_FT4))) {
		return;
	}
	prim = (POLY_FT4 *)GsGetWorkBase();
	setEntityTextDigit(prim, 0x100, 0x1E6);
	setRGB0(prim, 0x80, 0x80, 0x80);
	setUVDataPolyFT4(prim, u, 0xB8, 8, 8);
	setPosDataPolyFT4(prim, x, y, 8, 8);
	AddPrim(&ACTIVE_ORDERING_TABLE->org[otOffset], prim++);
	GsSetWorkBase((PACKET *)prim);
}

int32_t isInvisible(Entity* entity)
{
	if (entity == NULL || entity->isOnScreen == 0 || entity->isOnMap == 0) {
		return 1;
	}

	return 0;
}

void modBtlPreloadDrop(void); /* MOD (quick battle start), btl.c */
void modWalkReal(int32_t hold); /* MOD (walk form), model.c */
void modWalkDrain(void);

void loadDynamicLibrary(Overlay lib, uint8_t *isComplete, uint8_t isAsync,
			FileCallback callback, void *param)
{
	uint8_t *nv;

	modWalkDrain(); /* MOD (walk form): an overlay may be read over the walk stage */
	if (lib != BTL_REL) {
		modBtlPreloadDrop(); /* MOD (quick battle start), btl.c */
		if (lib != MENU_REL && lib != EVL_REL) {
			/* MOD (walk form): the overlays (gym, shop, fishing, tournaments...) see the real model. Not the menus nor
			 * EVL, which the tamer's looks also read (evolution asks for the model itself, evl.c) */
			modWalkReal(1);
		}
	}
	if (lib == TRN_REL || lib == TRN2_REL) {
		modTamerColdPrefetch(9); /* MOD (tamer looks): the gym's gesture, read with the gym and not when it starts */
	}
	if (!isAsync) {
		readFile(REL_BIN_FILES[lib - 1], (nv = REL_BIN_OFFSETS[lib - 1]));
	} else {
		/* MOD (file table): found through FILE_OFFSET_TABLE like readFile. CdSearchFile sees only the first sector of
		   the root directory, which the mod's disc outgrows (TRN_REL, TRN2_REL and VS_REL were in the second: a gym
		   waited for TRN forever), and it would read a translated overlay's English copy */
		if (addFileReadRequestLookup(REL_BIN_FILES[lib - 1], (nv = REL_BIN_OFFSETS[lib - 1]), isComplete,
					     (FileRequestCallback)callback, param) < 0) {
			addFileReadRequestPath(REL_BIN_FILES[lib - 1], nv, isComplete, (FileRequestCallback)callback, param);
		}
	}
}

void startMovie(int32_t movieId)
{
	uint8_t isComplete;

	CdInit();
	ResetGraph(0);
	SetGraphDebug(0);
	loadDynamicLibrary(MOV_REL, &isComplete, 0, NULL, NULL);
	MOV_playMovie(movieId);
	ResetGraph(3);
}

/* MOD (cheats): the hint appears exactly when Select opens the menu (modLabMenu's guard). The pause can
 * interrupt a screen using the row, so its pixels wait in the caller's `saved` until modPauseHintHide */
/* The version row is shared by menus/dialogue. Keep its 4-bit pixels on the pause
 * stack, like the hint row: no resident buffer and no text writes during render. */
#define PAUSE_HINT_WORDS (PAUSE_HINT_TEXT_W / 4 * PAUSE_HINT_TEXT_H / 2)
#define PAUSE_VERSION_WORDS (0x100 / 4 * 0xC / 2)
static uint8_t MOD_PAUSE_VERSION_VISIBLE;

/* clearTextSubArea converts the rectangle to VRAM words in place. */
static void modPauseTextSave(u_long *saved, int16_t y)
{
	RECT area;

	DrawSync(0);
	setRECT(&area, TEXT_VRAM_X, TEXT_VRAM_Y + y, 0x100 / 4, 12);
	StoreImage(&area, saved);
	DrawSync(0);
	/* StoreImage reads the rectangle; its height is still 12. */
	area.x = 0;
	area.y = y;
	area.w = 0x100;
	clearTextSubArea(&area);
}

static void modPauseTextRestore(u_long *saved, int16_t y)
{
	RECT area;

	setRECT(&area, 0, y, 0x100, 12);
	clearTextSubArea(&area); /* also forget the last glyph's cell */
	LoadImage(&area, saved);
	DrawSync(0);
}

static void modPauseHintShow(u_long *saved)
{
	if (IS_SCRIPT_PAUSED != 1) {
		return;
	}
	MOD_PAUSE_VERSION_VISIBLE = MOD_VERSION_TEXT[0];
	if (MOD_PAUSE_VERSION_VISIBLE) {
		modPauseTextSave(saved + PAUSE_HINT_WORDS, MOD_VERSION_ROW);
		modVersionDraw();
	}
	if (MOD_OPT_CHEATS) {
		modPauseTextSave(saved, PAUSE_HINT_TEXT_Y);
		MOD_PAUSE_HINT_WIDTH = drawStringMode(LAB_STR_PAUSE_HINT, 0, PAUSE_HINT_TEXT_Y, FIT_VANILLA);
	}
}

static void modPauseHintHide(u_long *saved)
{
	if (MOD_PAUSE_HINT_WIDTH != 0) {
		MOD_PAUSE_HINT_WIDTH = 0;
		modPauseTextRestore(saved, PAUSE_HINT_TEXT_Y);
	}
	if (MOD_PAUSE_VERSION_VISIBLE) {
		MOD_PAUSE_VERSION_VISIBLE = 0;
		modPauseTextRestore(saved + PAUSE_HINT_WORDS, MOD_VERSION_ROW);
	}
}

void handlePause(void)
{
	u_long hintPixels[PAUSE_HINT_WORDS + PAUSE_VERSION_WORDS];

	if (PAUSE_BOX_VISIBLE != 0) {
		removePauseBox();
		PAUSE_BOX_VISIBLE = 0;
	}
	if ((readPStat(0) == 3 || IS_GAMETIME_RUNNING == 0) && GAME_STATE == 0) {
		return;
	}
	if (FADE_PROTECTION == 1) {
		return;
	}
	PAUSE_INPUT = PadRead(1);
	if ((PAUSE_INPUT & 0x800) && !(PAUSE_INPUT_PREVIOUS & 0x800)) {
		PAUSE_STATE = (PAUSE_STATE + 1) & 1;
	}
	PAUSE_INPUT_PREVIOUS = PAUSE_INPUT;
	if (PAUSE_STATE != 0) {
		createPauseBox();
		modPauseHintShow(hintPixels);
		pauseFrame();
		pauseFrame();
		PAUSE_BOX_VISIBLE++;
	}
	while (PAUSE_STATE != 0) {
		PAUSE_INPUT = PadRead(1);
		if ((PAUSE_INPUT & 0x800) && !(PAUSE_INPUT_PREVIOUS & 0x800)) {
			PAUSE_STATE = (PAUSE_STATE + 1) & 1;
		}
		/* MOD: SELECT while paused opens the lab menu (mod_lab.c) */
		if (MOD_OPT_CHEATS && IS_SCRIPT_PAUSED == 1 && (PAUSE_INPUT & 0x100) && !(PAUSE_INPUT_PREVIOUS & 0x100)) {
			PAUSE_INPUT_PREVIOUS = PAUSE_INPUT;
			modPauseHintHide(hintPixels);
			modLabMenu(&PAUSE_INPUT, &PAUSE_INPUT_PREVIOUS);
			MAIN_D_80134E7C = 0;
			if (PAUSE_STATE != 0) {
				createPauseBox();
				modPauseHintShow(hintPixels);
				pauseFrame();
				pauseFrame();
			} else {
				PAUSE_BOX_VISIBLE = 0;
			}
			continue;
		}
		PAUSE_INPUT_PREVIOUS = PAUSE_INPUT;
	}
	modPauseHintHide(hintPixels);
}

void removePauseBox(void)
{
	if (MAIN_D_80134E7C != 0) {
		removeStaticUIBox(5);
		MAIN_D_80134E7C = 0;
		playSound(0, 3);
	}
}

void createPauseBox(void)
{
	RECT pos;

	if (MAIN_D_80134E7C != 1) {
		drawString(MAIN_D_80134430, 0x78, 0xF0);
#if !VERSION_IS(US)
		setRECT(&pos, -0x1A, -0xE, 0x30, 0x18);
#else
		setRECT(&pos, -0x1A, -0xE, 0x38, 0x18);
#endif
		createStaticUIBox(5, 1, 0, &pos, NULL, renderPauseBox);
		MAIN_D_80134E7C = 1;
		playSound(0, 3);
	}
}

void renderPauseBox(instanceId)
	int16_t instanceId;
{
	GsBOXF box;
	RECT *pos;

	box.attribute = 0x40000000;
	box.r = box.g = box.b = 0;
	setRECT(&box, -MOD_SCREEN_HALF, -0x78, MOD_SCREEN_W, 0xF0);
	GsSortBoxFill(&box, ACTIVE_ORDERING_TABLE, 7 - instanceId);
	pos = &UI_BOX_DATA[5].finalPos;
#if !VERSION_IS(US)
	renderString(0, pos->x + 6, pos->y + 6, 0x24, 0xC, 0x78, 0xF0, 0, 1);
#else
	renderString(0, pos->x + 6, pos->y + 6, 0x2A, 0xC, 0x78, 0xF0, 0, 1);
#endif
	if (MOD_PAUSE_VERSION_VISIBLE) {
		modVersionRenderAt(MOD_VERSION_PAUSE_TOP);
	}
	if (MOD_PAUSE_HINT_WIDTH != 0) {
		RECT hint;

		hint.w = MOD_PAUSE_HINT_WIDTH + 16;
		hint.h = 0x18;
		hint.x = (PAUSE_HINT_BAR_LEFT - hint.w) / 2 - 0xA0;
		hint.y = 0x56;
		renderString(0, hint.x + 8, hint.y + 6, MOD_PAUSE_HINT_WIDTH, PAUSE_HINT_TEXT_H, 0, PAUSE_HINT_TEXT_Y, 0, 1);
		renderUIBoxPlain(&hint, 1, 1);
	}
}

void thunkReinitializeAfterTournament(void)
{
	reinitializeAfterTournament();
}

void setMapLayerEnabled(uint8_t enabled)
{
	MAP_LAYER_ENABLED = enabled;
}

void loadStackedTIMFile(char *path)
{
	GsIMAGE img;
	uint8_t *p;

	p = GENERAL_BUFFER;
	readFile(path, p);
	while (*(int32_t *)p == 0x10) {
		p = (uint8_t *)(p + 4);
		GsGetTimInfo((u_long *)p, &img);
		p += ((img.pw * img.ph) / 2 + 4) * 4;
		LoadImage((RECT *)&img.px, img.pixel);
		modButtonsTimLoaded(&img); /* MOD (options): the dialogue box's button follows the layout */
		if ((img.pmode >> 3) & 1) {
			LoadImage((RECT *)&img.cx, img.clut);
			p += ((img.cw * img.ch) / 2 + 3) * 4;
		}
	}
}

void playMovie(int16_t movieId, int32_t shouldPlay)
{
	if (shouldPlay) {
		startMovie(movieId);
		initializeFramebuffer();
	}
}

void unlearnMove(int32_t move)
{
	int32_t i = 0;
	uint16_t mask;

	for (i = 0; i < 4; i++) {
		if (move == entityGetTechFromAnim(ENTITY_TABLE[1],
						  PARTNER_ENTITY.digimonEntity.stats.base.moves[i])) {
			PARTNER_ENTITY.digimonEntity.stats.base.moves[i] = 0xff;
			break;
		}
	}
	if (IS_NEW_MOVE(move)) { /* MOD (new technique rows) */
		move = MOVE_BIT(move);
		PARTNER_ENTITY.learnedMoves[move / 32] &= ~(1u << (move % 32));
		return;
	}
	if (move == 0x2c || move == 0x30) {
		mask = 0x1000;
	} else if (move == 0x37 || move == 0x39) {
		mask = 0;
	} else {
		mask = 1 << (move % 32);
	}
	mask = mask ^ 0xffff;
	PARTNER_ENTITY.learnedMoves[move / 32] &= mask;
}

#if VERSION_EQUAL_OR_NEWER(JP_TRIAL)
int32_t isTamerOnScreen(void)
{
	if (ENTITY_TABLE[0]->isOnScreen == 1) {
		return 1;
	}

	return 0;
}
#endif

void updateMapLightState(void)
{
	int32_t i;
	MapLightUpdateData *p;

	p = MAP_LIGHT_UPDATE_DATA;
	for (i = 0; i <= 0; i++, p++) {
		if ((p->mapId == CURRENT_SCREEN_ID) && /* MOD (screens beyond 255): was & 0xFF, so 255 + 0xb7 matched */
		    ((p->trigger == 0xFFFF) || (isTriggerSet(p->trigger) != 0))) {
			if ((HOUR >= 7) && (HOUR < 0x13)) {
				if (p->mode == 0) {
					setMapObjectsFlag(p->startId, p->count, 0);
				} else {
					setMapObjectsFlag(p->startId, p->count, 1);
				}
			} else if (p->mode == 1) {
				setMapObjectsFlag(p->startId, p->count, 0);
			} else {
				setMapObjectsFlag(p->startId, p->count, 1);
			}
		}
	}
}

/*
 * MOD (cup rules): the rivals are drawn by the arena itself (STD_pickOpponents, in the STD overlay): the pool that was
 * built here cost the field its memory all the time. `t` is the cup and room for the seven species.
 */
/* MOD (cup win triggers): the trigger a won cup sets, or -1. The original cups are 15..37 (id + 15); the eight Field
 * cups (30..37) and the Dark, Holy, Aqua, Blade and Gaia cups (38..42) took free ids, and so did cups 23..29. */
int32_t modCupWonTrigger(int32_t cup)
{
	static const uint8_t field[8] = { 57, 62, 63, 85, 99, 102, 119, 138 };

	static const uint8_t early[7] = { 145, 146, 156, 157, 177, 183, 184 }; /* cups 23..29 */

	if (cup < 23) {
		return cup + 15;
	}
	if (cup >= 38 && cup <= 42) {
		return cup - 38 + 314;
	}
	if (cup >= 30 && cup <= 37) {
		return field[cup - 30];
	}
	return cup >= 23 && cup <= 29 ? early[cup - 23] : -1;
}

void startTournament(void)
{
	struct {
		uint16_t cup; /* MOD (portraits): the opponents may be species >= 256 (was u8) */
		uint16_t opponents[7];
	} t;
	int16_t result;
	int16_t expected;
	uint8_t id;
	uint8_t isComplete;

	id = readPStat(3);
	t.cup = id;
	stopBGM();
	loadDynamicLibrary(STD_REL, &isComplete, 0, NULL, NULL);
	result = STD_tournamentMain(&t.cup);
	thunkReinitializeAfterTournament();
	/* MOD (original game bug): gameLoop resumes the frame STD interrupted
	 * with STD's last, already sent ordering table; its applyDrawOffset
	 * would then link a DR_OFFSET tag to itself (endless GPU list). Start
	 * a fresh frame, as tamerTickBattle does after BTL. No DrawSync is
	 * needed: STD's last frame already waited for this buffer's list. */
	ACTIVE_FRAMEBUFFER = GsGetActiveBuff();
	GsSetWorkBase(GS_WORK_BASES[ACTIVE_FRAMEBUFFER]);
	GsClearOt(0, 0, GS_ORDERING_TABLE + ACTIVE_FRAMEBUFFER);
	ACTIVE_ORDERING_TABLE = GS_ORDERING_TABLE + ACTIVE_FRAMEBUFFER;
	unsetTrigger(0x25);
	id = readPStat(3);
	if (id != MOD_TOURNAMENT[MOD_TR_WIN_SPECIAL_CUP]) {
		expected = MOD_TOURNAMENT[MOD_TR_WIN_RESULT];
	} else {
		expected = MOD_TOURNAMENT[MOD_TR_WIN_SPECIAL_RESULT];
	}
	if (result == expected) {
		TOURNAMENTS_WON++;
		departedLifeCount(1); /* MOD (departed partner) */
		TOURNAMENTS_WON = enforceStatsLimits(0x11, TOURNAMENTS_WON);
		if (modCupWonTrigger(id) >= 0) {
			setTrigger(modCupWonTrigger(id));
		}
	} else {
		TOURNAMENTS_LOST++;
	}
	TOURNAMENT_WINS += result;
	TOURNAMENT_WINS = enforceStatsLimits(0x12, TOURNAMENT_WINS);
	TOURNAMENTS_LOST = enforceStatsLimits(0x13, TOURNAMENTS_LOST);
	writePStat(0xff, result);
}
