#include <string.h>

#include <dw/mod_options.h>
#include <dw/mod_rules.h>
#include <dw/mod_font.h>
#include <dw/main.h>
#include <dw/memmap.h>
#include <dw/font.h>
#include <dw/garbage.h>
#include <dw/input.h>
#include <dw/item.h>
#include <dw/line.h>
#include <dw/math.h>
#include <dw/params.h>
#include <dw/partner.h>
#include <dw/pstat.h>
#include <dw/script.h>
#include <dw/sound.h>
#include <dw/trigger.h>
#include <dw/ui.h>
#include <dw/lang.h>
#include <dw/version.h>
#include <dw/sjis.h>
#include <text/shop/script_menu.h>
#include <dw/ids.h>
#include <dw/species.h>
#include <dw/model.h>
#include <dw/entity.h>
#include <dw/file.h>
#include <dw/file_queue.h>

typedef struct {
	uint8_t data[8];
} SelectionBoxUVData;

typedef struct {
	int8_t data[8];
} SelectionBoxOffsetData;

typedef struct {
	char s[12];
} BoxLabel;

extern GsOT *ACTIVE_ORDERING_TABLE;
extern uint8_t ACTIVE_BGM_TRACK;
extern int8_t MOD_TFS_SAME_MAP; /* tfs_stream.c */
extern uint8_t NAMING_CURRENT_LETTER;
extern uint8_t MAIN_D_80134F8F;
extern uint8_t MAIN_D_80134F90;
extern int32_t CARD_PRICES[];
extern uint8_t SHOP_AMOUNT;
extern uint32_t POLLED_INPUT;
extern int16_t ITEM_MENU_DESCRIPTION_RECTS[];
extern int16_t SELECTION_CURSOR_WIDTHS[];
extern uint8_t *ACTIVE_SCRIPT;

void renderItemMenuSprite(uint8_t boxId, int32_t idx, int16_t x, int16_t y);
void renderItemMenuScrollBar(ItemMenuBox *box);
void renderItemMenuItemList(ItemMenuBox *box, int16_t x1, int16_t y1, int16_t x2, int16_t y2, int32_t flag);
void renderSelectionCursor(int32_t x, int32_t y, int16_t w, int16_t h, int32_t layer);
void setPosDataPolyFT4(POLY_FT4 *prim, int32_t x, int32_t y, int32_t w, int32_t h);
void setUVDataPolyFT4(POLY_FT4 *prim, int32_t u, int32_t v, int32_t w, int32_t h);
void *allocateArray(uint32_t size);
void freeArray(uint32_t *array);
uint8_t *padWithSpaces(uint8_t *str, int32_t width, int32_t used);
void terminateString(uint8_t *str, int32_t flag);
void itemMenuCursorMoveToTop(ItemMenuBox *box);
int32_t isXPressedAfterDialogue(void);
int32_t isKeyDown(int32_t mask);
int32_t createItemMenuAmountBox(RECT *origin);
int32_t createSingleCardShopMenu(RECT *origin);
ItemMenuBox *getItemMenuFromType(void);
int32_t createItemMenuDescriptionBox(ItemMenuBox *box, RECT *origin, uint8_t uiBoxId);
/* MOD (amounts) */
extern int32_t SHOP_ITEM_PRICE;
extern uint8_t MAX_SHOP_AMOUNT;
extern int32_t ITEM_MENU_SUB_TEXTBOX_LINE;
void renderItemSprite(ItemId itemId, int16_t x, int16_t y, int32_t depth);
void renderCardSprite(uint8_t spriteId, int16_t x, int16_t y, int32_t depth);
void renderInsetWithoutBox(uint8_t boxId, int16_t x, int16_t y, int16_t w, int16_t h);
void updateItemMenuSubTextboxLine(void);
void itemMenuCursorUp(ItemMenuBox *box, int32_t style);
void itemMenuCursorDown(ItemMenuBox *box, int32_t style);
static uint8_t MOJYA_GOT; /* the item the trade under the cursor gives */
static void openPackResults(void);
void itemMenuCursorTop(ItemMenuBox *box, int32_t startRow, int32_t style);
void itemMenuCursorBottom(ItemMenuBox *box, int32_t startRow, int32_t style);
void itemMenuCursorMoveToBottom(ItemMenuBox *box);
int32_t isItemMenuBoxBusy(ItemMenuBox *box);
void itemMenuCursorUp(ItemMenuBox *box, int32_t style);
void itemMenuCursorDown(ItemMenuBox *box, int32_t style);
static inline int32_t getActiveBGMFont(void);
static inline int32_t getActiveBGMVariant(void);
#if !VERSION_IS(US)
void renderKeeperBox(ItemMenuBox *box);
#else
void renderKeeperBox(ItemMenuBox *box, int8_t flag);
#endif
void tickMojyaTradeMenu(void);
void renderMojyaTradeMenu(void);
void tickCardMenu(void);
void renderCardMenu(void);
void tickBirdraTransportMenu(void);
void renderBirdraTransportMenu(void);
void updateNamingPreview(void);
void keeperScrollLeftToItem(uint8_t itemId);
void keeperScrollRightToItem(uint8_t itemId);
void tickJukeboxMenu(void);
void renderJukeboxMenu(void);
void tickNamingBox(void);
void renderNamingBox(void);
void fillNamingMenuStrings(void);
void tickItemKeeperWindow(void);
void renderKeeperBoxLeft(void);
void updateKeeperTextbox(int32_t boxIndex);
void renderKeeperBoxRight(void);
int32_t keeperMoveOne(void);
int32_t keeperMoveTen(void);
int32_t keeperMoveStack(void);
void updateMojyaTradeStrings(void);
void namingDeleteLast(void);
void terminateNamingBuffer(void);
void namingSelectionLeft(int16_t col, int16_t row, int16_t specialIdx);
void namingSelectionRight(int16_t col, int16_t row, int16_t specialIdx);
int32_t createMeritCardTradeDialogue(void);
void namingSelectionUp(int16_t column, int16_t row);
void namingSelectionDown(int16_t column, int16_t row);
void renderNamingUnderscore(uint8_t boxId, int16_t x, int16_t y, int16_t w);
void renderSelectionBox(void);
void renderKeeperTableBox(uint8_t boxId, int16_t x, int16_t y, int16_t w, int16_t h);
void getVRAMModeCoords(int32_t mode, int32_t *outX, int32_t *outClut);
void renderString(int32_t a, int32_t b, int32_t c, int32_t d, int32_t e, int32_t f, int32_t g, int32_t h, int32_t i);
void GsSortBoxFill(GsBOXF *bp, GsOT *otp, u_short pri);
void renderHorizontalLine(uint8_t boxId, int16_t x, int16_t y, int16_t w);
void drawString(char *str, int32_t x, int32_t y);
int32_t flipTextboxPage(uint8_t boxId);
void createTextbox(int32_t boxId, uint8_t flags, RECT *rect, RECT *origin, void *tick, void *render);
void showMapHeadTextbox(int32_t idx, uint8_t owner, uint8_t boxId, int32_t section);
uint8_t *getScriptSection(uint8_t *script, int32_t section);

static void *script_menu_text_order[] = {
	newGameStateMachine,
	initializeNamingBuffer,
	openMojyamonShop,
	tickBirdraTransport,
	openJukebox,
	tickItemKeeper,
	openMeritShop,
	openSellCardMenu,
	openBuyCardMenu,
	rollCardPack,
	openRecycleShop,
	renderNamingUnderscore,
	renderNameDisplayBox,
	renderSelectionBox,
	namingSelectionDown,
	namingSelectionUp,
	namingSelectionRight,
	namingSelectionLeft,
	terminateNamingBuffer,
	namingDeleteLast,
	updateNamingPreview,
	fillNamingMenuStrings,
	renderNamingBox,
	tickNamingBox,
	setupNameDisplayBox,
	setupNameSelectorBox,
	showNewGameSelection,
	showNewGameDialogue,
	setupNewGameDialogueBox,
	updateMojyaTradeStrings,
	renderMojyaTradeMenu,
	tickMojyaTradeMenu,
	renderBirdraTransportMenu,
	tickBirdraTransportMenu,
	renderJukeboxMenu,
	tickJukeboxMenu,
	renderKeeperBox,
	keeperScrollRightToItem,
	keeperScrollLeftToItem,
	keeperMoveStack,
	keeperMoveTen,
	keeperMoveOne,
	renderKeeperBoxRight,
	updateKeeperTextbox,
	renderKeeperBoxLeft,
	tickItemKeeperWindow,
	createMeritCardTradeDialogue,
	renderCardMenu,
	tickCardMenu,
	setMojyaItemTradedTrigger,
	createMojyaTradeMenu,
	mojyaTradeFillItemList,
	createBirdraTransportMenu,
	birdraFillTargetList,
	createJukeboxMenu,
	jukeboxFillTitleList,
	createItemKeepWindow,
	itemKeeperFillItemList,
	shopFillMeritItemList,
	shopFillSellCardList,
	createCardMenu,
	hasAnyCardToBuy,
	showCardTextbox,
	rollCard,
	fillRecycleShopItemList,
};

// clang-format off
uint8_t MAIN_D_801303B8[128] = {
	0x01, 0x00, 0x01, 0x01, 0x02, 0x00, 0x02, 0x01,
	0x03, 0x00, 0x03, 0x01, 0x04, 0x00, 0x04, 0x01,
	0x05, 0x00, 0x06, 0x00, 0x06, 0x01, 0x07, 0x00,
	0x08, 0x00, 0x09, 0x00, 0x0a, 0x00, 0x0a, 0x01,
	0x0b, 0x00, 0x0b, 0x01, 0x0b, 0x02, 0x0c, 0x00,
	0x0c, 0x01, 0x0d, 0x00, 0x0d, 0x01, 0x0e, 0x00,
	0x0e, 0x01, 0x0f, 0x00, 0x0f, 0x01, 0x0f, 0x02,
	0x10, 0x00, 0x11, 0x00, 0x12, 0x00, 0x13, 0x00,
	0x13, 0x01, 0x14, 0x00, 0x14, 0x01, 0x15, 0x00,
	0x15, 0x01, 0x16, 0x00, 0x16, 0x01, 0x17, 0x00,
	0x18, 0x00, 0x18, 0x01, 0x19, 0x00, 0x19, 0x01,
	0x1a, 0x00, 0x1b, 0x00, 0x1b, 0x01, 0x1c, 0x00,
	0x1c, 0x01, 0x1d, 0x00, 0x1d, 0x01, 0x1d, 0x02,
	0x1e, 0x00, 0x1e, 0x01, 0x1e, 0x02, 0x1e, 0x03,
	0x1e, 0x04, 0x1f, 0x02, 0x20, 0x02, 0x21, 0x00,
	0x21, 0x01, 0x21, 0x02, 0x21, 0x03, 0x00, 0x00,
};

uint8_t MOJYAMON_ITEMS_GIVE[12] = {
	0x2c, 0x29, 0x45, 0x27, 0x41, 0x11, 0x09, 0x01,
	0x3e, 0x00, 0x00, 0x00,
};

uint8_t MOJYAMON_ITEMS_GET[12] = {
	0x01, 0x09, 0x61, 0x16, 0x0b, 0x0e, 0x13, 0x14,
	0x15, 0x00, 0x00, 0x00,
};

NAMING_TEXT

char MAIN_D_80130450[] = "あいうえお";

HIRAGANA_KA_ROW_TEXT

char MAIN_D_80130468[] = "さしすせそ";

char MAIN_D_80130474[] = "たちつてと";

char MAIN_D_80130480[] = "なにぬねの";

char MAIN_D_8013048C[] = "はひふへほ";

char MAIN_D_80130498[] = "まみむめも";

char MAIN_D_801304A4[] = "や　ゆ　よ";

char MAIN_D_801304B0[] = "らりるれろ";

char *CHAR_PAGE3_LEFT[9] = {
	MAIN_D_80130450,
	MAIN_D_8013045C,
	MAIN_D_80130468,
	MAIN_D_80130474,
	MAIN_D_80130480,
	MAIN_D_8013048C,
	MAIN_D_80130498,
	MAIN_D_801304A4,
	MAIN_D_801304B0,
};

char MAIN_D_801304E0[] = "わ　を　ん";

char MAIN_D_801304EC[] = "がぎぐげご";

char MAIN_D_801304F8[] = "ざじずぜぞ";

char MAIN_D_80130504[] = "だぢづでど";

char MAIN_D_80130510[] = "ばびぶべぼ";

char MAIN_D_8013051C[] = "ぱぴぷぺぽ";

char MAIN_D_80130528[] = "ぁぃぅぇぉ";

char MAIN_D_80130534[] = "っゃゅょー";

char MAIN_D_80130540[] = "　　　　　";

char *CHAR_PAGE3_RIGHT[9] = {
	MAIN_D_801304E0,
	MAIN_D_801304EC,
	MAIN_D_801304F8,
	MAIN_D_80130504,
	MAIN_D_80130510,
	MAIN_D_8013051C,
	MAIN_D_80130528,
	MAIN_D_80130534,
	MAIN_D_80130540,
};

char MAIN_D_80130570[] = "アイウエオ";

char MAIN_D_8013057C[] = "カキクケコ";

char MAIN_D_80130588[] = "サシスセソ";

char MAIN_D_80130594[] = "タチツテト";

char MAIN_D_801305A0[] = "ナニヌネノ";

char MAIN_D_801305AC[] = "ハヒフヘホ";

char MAIN_D_801305B8[] = "マミムメモ";

char MAIN_D_801305C4[] = "ヤ　ユ　ヨ";

char MAIN_D_801305D0[] = "ラリルレロ";

char *CHAR_PAGE2_LEFT[9] = {
	MAIN_D_80130570,
	MAIN_D_8013057C,
	MAIN_D_80130588,
	MAIN_D_80130594,
	MAIN_D_801305A0,
	MAIN_D_801305AC,
	MAIN_D_801305B8,
	MAIN_D_801305C4,
	MAIN_D_801305D0,
};

char MAIN_D_80130600[] = "ワ　ヲ　ン";

char MAIN_D_8013060C[] = "ガギグゲゴ";

char MAIN_D_80130618[] = "ザジズゼゾ";

char MAIN_D_80130624[] = "ダヂヅデド";

char MAIN_D_80130630[] = "バビブベボ";

char MAIN_D_8013063C[] = "パピプペポ";

char MAIN_D_80130648[] = "ァィゥェォ";

char MAIN_D_80130654[] = "ッャュョー";

char *CHAR_PAGE2_RIGHT[9] = {
	MAIN_D_80130600,
	MAIN_D_8013060C,
	MAIN_D_80130618,
	MAIN_D_80130624,
	MAIN_D_80130630,
	MAIN_D_8013063C,
	MAIN_D_80130648,
	MAIN_D_80130654,
	MAIN_D_80130540,
};

char MAIN_D_80130684[] = "ＡＢＣＤＥ";

char MAIN_D_80130690[] = "ＦＧＨＩＪ";

char MAIN_D_8013069C[] = "ＫＬＭＮＯ";

char MAIN_D_801306A8[] = "ＰＱＲＳＴ";

char MAIN_D_801306B4[] = "ＵＶＷＸＹ";

char MAIN_D_801306C0[] = "Ｚ　　　　";


char *CHAR_PAGE1_LEFT[9] = {
	MAIN_D_80130684,
	MAIN_D_80130690,
	MAIN_D_8013069C,
	MAIN_D_801306A8,
	MAIN_D_801306B4,
	MAIN_D_801306C0,
	MAIN_D_80130540,
	MAIN_D_80130540,
	MAIN_D_80130540,
};

LOWERCASE_ROWS_TEXT

char MAIN_D_80130738[] = "０１２３４";

char MAIN_D_80130744[] = "５６７８９";

#if !VERSION_IS(US)
char *CHAR_PAGE1_RIGHT[9] = {
	MAIN_D_80130738,
	MAIN_D_80130744,
	MAIN_D_80130540,
	MAIN_D_80130540,
	MAIN_D_80130540,
	MAIN_D_80130540,
	MAIN_D_80130540,
	MAIN_D_80130540,
	MAIN_D_80130540,
};

char **NAMING_CHAR_PAGES[6] = {
	CHAR_PAGE3_LEFT,
	CHAR_PAGE3_RIGHT,
	CHAR_PAGE2_LEFT,
	CHAR_PAGE2_RIGHT,
	CHAR_PAGE1_LEFT,
	CHAR_PAGE1_RIGHT,
};

int16_t NAMING_CTRL_BOXES[18] = {
	0x000e, 0x0006, 0x0030, 0x001a, 0x0022, 0x0018, 0x001a, 0x0030,
	0x0018, 0x001a, 0x003e, 0x0018, 0x001a, 0x005a, 0x0018, 0x001a,
	0x0076, 0x0018,
};

uint16_t NAMING_ROLLOVER_CHARS[10] = {
	0x8000, 0x8000, 0x8000, 0x8001, 0x8002, 0x8003, 0x8003, 0x8004,
	0x8004, 0x0000,
};

uint16_t NAMING_ROLLOVER_CTRL[6] = {
	0x000a, 0x000f, 0x0014, 0x001e, 0x0028, 0x0000,
};
#else
char *CHAR_PAGE1_RIGHT[9] = {
	MAIN_D_801306F0,
	MAIN_D_801306FC,
	MAIN_D_80130708,
	MAIN_D_80130714,
	MAIN_D_80130720,
	MAIN_D_8013072C,
	MAIN_D_80130738,
	MAIN_D_80130744,
	MAIN_D_80130540,
};

/*
 * MOD (language): the name keyboard has three pages, as a phone's: ABC (the US letters and digits), ÁÑÇ (the accented
 * letters of the mod font, F0xx, docs/mods/font.md: the capitals on the left, the small letters, ß and the Catalan
 * middle dot on the right) and !?# (punctuation and symbols; the digits on the right). The page keys are where the
 * Japanese kana keys were (specials 0-2), L1 / R1 turn the page too. A name is two bytes a letter either way
 * (NAMING_BUFFER, the saves' 20 bytes); the memory card's title gets plain letters (main_menu.c modTitlePlayerName).
 */
static char KBD_ACCENT_UPPER_0[] = "\xF0\x50\xF0\x4C\xF0\x79\xF0\x82\xF0\x7E"; /* À Á Â Ã Ä */
static char KBD_ACCENT_UPPER_1[] = "\xF0\x51\xF0\x4D\xF0\x7A\xF0\x80\x81\x40"; /* È É Ê Ë ␣ */
static char KBD_ACCENT_UPPER_2[] = "\xF0\x84\xF0\x53\xF0\x7B\xF0\x54\x81\x40"; /* Ì Í Î Ï ␣ */
static char KBD_ACCENT_UPPER_3[] = "\xF0\x52\xF0\x4E\xF0\x7C\xF0\x83\xF0\x81"; /* Ò Ó Ô Õ Ö */
static char KBD_ACCENT_UPPER_4[] = "\xF0\x85\xF0\x4F\xF0\x7D\xF0\x55\x81\x40"; /* Ù Ú Û Ü ␣ */
static char KBD_ACCENT_UPPER_5[] = "\xF0\x57\xF0\x56\x81\x40\x81\x40\x81\x40"; /* Ç Ñ ␣ ␣ ␣ */

static char KBD_ACCENT_LOWER_0[] = "\xF0\x44\xF0\x40\xF0\x6C\xF0\x74\xF0\x71"; /* à á â ã ä */
static char KBD_ACCENT_LOWER_1[] = "\xF0\x45\xF0\x41\xF0\x6D\xF0\x72\x81\x40"; /* è é ê ë ␣ */
static char KBD_ACCENT_LOWER_2[] = "\xF0\x76\xF0\x47\xF0\x6E\xF0\x48\x81\x40"; /* ì í î ï ␣ */
static char KBD_ACCENT_LOWER_3[] = "\xF0\x46\xF0\x42\xF0\x6F\xF0\x75\xF0\x73"; /* ò ó ô õ ö */
static char KBD_ACCENT_LOWER_4[] = "\xF0\x77\xF0\x43\xF0\x70\xF0\x49\x81\x40"; /* ù ú û ü ␣ */
static char KBD_ACCENT_LOWER_5[] = "\xF0\x4B\xF0\x4A\xF0\x78\xF0\x5A\x81\x40"; /* ç ñ ß · ␣ */

static char KBD_SYMBOLS_0[] = "\x81\x42\x81\x43\x81\x75\x81\x76\x81\x7C"; /* . , ' " - */
static char KBD_SYMBOLS_1[] = "\x81\x49\x81\x48\xF0\x59\xF0\x58\x81\x46"; /* ! ? ¡ ¿ : */
static char KBD_SYMBOLS_2[] = "\x81\x47\x81\x7B\x81\x81\xF0\x61\xF0\x67"; /* ; + = / ~ */
static char KBD_SYMBOLS_3[] = "\xF0\x5D\xF0\x5E\xF0\x63\xF0\x64\xF0\x66"; /* ( ) [ ] * */
static char KBD_SYMBOLS_4[] = "\xF0\x5B\xF0\x5C\xF0\x5A\xF0\x62\xF0\x69"; /* « » · … – */
static char KBD_SYMBOLS_5[] = "\xF0\x5F\xF0\x60\xF0\x65\xF0\x68\x81\x5F"; /* & % # @ \ */
static char KBD_SYMBOLS_6[] = "\xF0\x6B\xF0\x86\xF0\x87\x81\x9B\x81\x7E"; /* ♪ ♥ ★ ○ △ */
static char KBD_SYMBOLS_7[] = "\x81\xA0\x81\xA2\x81\x40\x81\x40\x81\x40"; /* □ × ␣ ␣ ␣ */

static char KBD_DIGITS_0[] = "\x82\x4F\x82\x50\x82\x51\x82\x52\x82\x53"; /* 0 1 2 3 4 */
static char KBD_DIGITS_1[] = "\x82\x54\x82\x55\x82\x56\x82\x57\x82\x58"; /* 5 6 7 8 9 */

static char *KBD_ACCENT_UPPER[9] = {
	KBD_ACCENT_UPPER_0,
	KBD_ACCENT_UPPER_1,
	KBD_ACCENT_UPPER_2,
	KBD_ACCENT_UPPER_3,
	KBD_ACCENT_UPPER_4,
	KBD_ACCENT_UPPER_5,
	MAIN_D_80130540,
	MAIN_D_80130540,
	MAIN_D_80130540,
};

static char *KBD_ACCENT_LOWER[9] = {
	KBD_ACCENT_LOWER_0,
	KBD_ACCENT_LOWER_1,
	KBD_ACCENT_LOWER_2,
	KBD_ACCENT_LOWER_3,
	KBD_ACCENT_LOWER_4,
	KBD_ACCENT_LOWER_5,
	MAIN_D_80130540,
	MAIN_D_80130540,
	MAIN_D_80130540,
};

static char *KBD_SYMBOLS[9] = {
	KBD_SYMBOLS_0,
	KBD_SYMBOLS_1,
	KBD_SYMBOLS_2,
	KBD_SYMBOLS_3,
	KBD_SYMBOLS_4,
	KBD_SYMBOLS_5,
	KBD_SYMBOLS_6,
	KBD_SYMBOLS_7,
	MAIN_D_80130540,
};

static char *KBD_DIGITS[9] = {
	KBD_DIGITS_0,
	KBD_DIGITS_1,
	MAIN_D_80130540,
	MAIN_D_80130540,
	MAIN_D_80130540,
	MAIN_D_80130540,
	MAIN_D_80130540,
	MAIN_D_80130540,
	MAIN_D_80130540,
};

char **NAMING_CHAR_PAGES[6] = {
	CHAR_PAGE1_LEFT,
	CHAR_PAGE1_RIGHT,
	KBD_ACCENT_UPPER,
	KBD_ACCENT_LOWER,
	KBD_SYMBOLS,
	KBD_DIGITS,
};

#define NAMING_PAGES 3

/* MOD (language): the page keys' labels, the same in both languages */
/* arrays, not string literals: a literal lands in .rodata.*.str1.4, which the linker script does not count, so the next
 * file's data (font.c) overwrote the last five bytes of these labels */
static char NAMING_PAGE_LABEL_0[] = "ABC";
static char NAMING_PAGE_LABEL_1[] = "\xF0\x4C\xF0\x56\xF0\x57";
static char NAMING_PAGE_LABEL_2[] = "!?\xF0\x65";
static char *NAMING_PAGE_LABELS[NAMING_PAGES] = { NAMING_PAGE_LABEL_0, NAMING_PAGE_LABEL_1, NAMING_PAGE_LABEL_2 };

/* MOD (language): the labels' crops (x, y, width; each starts where the one before ended in the label row): the title,
 * the three page keys, Back and OK. The other languages' words do not fit 12-pixel cells, so their row is laid out in
 * pieces (NAMING_LABEL_PIECES), and layoutNamingLabels sets these widths from the words of the language shown */
int16_t NAMING_CTRL_BOXES[18] = {
#if MOD_LANG_BUILD != MOD_LANG_EN
	0x000e, 0x0006, 0x0034, 0x000e, 0x0022, 0x0024, 0x000e, 0x0030,
	0x0024, 0x000e, 0x003e, 0x0018, 0x000e, 0x005a, 0x0034, 0x000e,
	0x0076, 0x0018,
#else
	0x000e, 0x0006, 0x0030, 0x000e, 0x0022, 0x0024, 0x000e, 0x0030,
	0x0024, 0x000e, 0x003e, 0x0024, 0x000e, 0x005a, 0x0030, 0x000e,
	0x0076, 0x0018,
#endif
};

/* MOD (language): the label row ("Name" "ABC" "ÁÑÇ" "!?#" "Back" "OK") in pieces at these offsets in the original's
 * cells (layoutNamingLabels: where each word starts), or (PIECES_END first) in the keyboard's 12-pixel cells as the US
 * drew it */
uint16_t NAMING_LABEL_PIECES[7] = {
#if MOD_LANG_BUILD != MOD_LANG_EN
	0, 0x34, 0x58, 0x7c, 0x94, 0xc8, PIECES_END,
#else
	PIECES_END, PIECES_END, PIECES_END, PIECES_END, PIECES_END, PIECES_END, PIECES_END,
#endif
};

/* MOD (language): each row's key of the left column (the Japanese layout's) */
uint16_t NAMING_ROLLOVER_CHARS[10] = {
	0x8000, 0x8000, 0x8000, 0x8001, 0x8002, 0x8003, 0x8003, 0x8004,
	0x8004, 0x0000,
};

BoxLabel MAIN_D_801307B4 = { STR_IN_HAND };   /* MOD (text sources): keyed, text/shop/script_menu.yaml */

BoxLabel MAIN_D_801307C0 = { STR_KEEPING };
#endif

TRADE_LABEL_TEXT

NAMING_BUTTONS_TEXT

#if VERSION_IS(US)
uint16_t NAMING_ROLLOVER_CTRL[6] = {
	0x000a, 0x000f, 0x0014, 0x001e, 0x0028, 0x0000, /* MOD (language): the Japanese layout's, the page keys back */
};
#endif

SelectionBoxUVData NAMING_U02 = { {
	0x00, 0x04, 0x00, 0x04, 0x04, 0x04, 0x08, 0x08,
} };

SelectionBoxUVData NAMING_U13 = { {
	0x04, 0x00, 0x04, 0x00, 0x08, 0x08, 0x0c, 0x0c,
} };

SelectionBoxUVData NAMING_V01 = { {
	0xfb, 0xfb, 0xff, 0xff, 0xfb, 0xfb, 0xfb, 0xfb,
} };

SelectionBoxUVData NAMING_V23 = { {
	0xff, 0xff, 0xfb, 0xfb, 0xff, 0xff, 0xff, 0xff,
} };

SelectionBoxOffsetData NAMING_CTRL_X = { {
	0x00, 0x10, 0x00, 0x10, 0x04, 0x04, 0x00, 0x11,
} };

SelectionBoxOffsetData NAMING_Y = { {
	0x00, 0x00, 0x0e, 0x0e, 0x00, 0x0e, 0x00, 0x00,
} };

SelectionBoxOffsetData NAMING_CTRL_WIDTH = { {
	0x04, 0x04, 0x04, 0x04, 0x10, 0x10, 0x04, 0x04,
} };

SelectionBoxOffsetData NAMING_HEIGHT = { {
	0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0e, 0x0e,
} };

SelectionBoxOffsetData NAMING_CHAR_X = { {
#if !VERSION_IS(US)
	0x00, 0x1b, 0x00, 0x1b, 0x04, 0x04, 0x00, 0x1c,
#else
	0x00, 0x2d, 0x00, 0x2d, 0x04, 0x04, 0x00, 0x2e,
#endif
} };

SelectionBoxOffsetData NAMING_CHAR_WIDTH = { {
#if !VERSION_IS(US)
	0x04, 0x04, 0x04, 0x04, 0x1b, 0x1b, 0x04, 0x04,
#else
	0x04, 0x04, 0x04, 0x04, 0x2e, 0x2e, 0x04, 0x04,
#endif
} };
// clang-format on

#define NAMING_DELETE 3 /* MOD (language): the US too, after its page keys */
#define NAMING_OK 4
#define NAMING_LABELS 5
#if !VERSION_IS(US)
#define NAMING_PROMPT_TAMER STR_YOUR_NAME
#define NAMING_PROMPT_DIGIMON STR_DIGIMONS_NAME
#define NAMING_TITLE STR_NAME
#define NAMING_BUTTONS STR_BACK_OK
#else
#define NAMING_PROMPT_TAMER MAIN_D_801345F4
#define NAMING_PROMPT_DIGIMON (MAIN_D_801345F4 + 1)
#define NAMING_TITLE MAIN_D_801345F8
#define NAMING_BUTTONS MAIN_D_80134600
#endif

void openRecycleShop(void)
{
	uint8_t owner = readPStat(PSTAT_254);
	int32_t hasItems;

	switch (SCRIPT_STATE_2) {
	case 0:
		allocateItemMenuBox(&ITEM_MENU_LEFT, 0x9c, 6, 0xd2,
		                    0x18, 6, 0x5a);
		hasItems = fillRecycleShopItemList();
		SHOP_ACTION_SELECTED = 0;
		MAIN_D_80134F74 = 0;

		if (hasItems != 0) {
			showShopkeeperTextbox(0, owner, 0);
			SCRIPT_STATE_2 = 1;
			SCRIPT_NEXT_STATE_2 = 3;
			SCRIPT_TEXTBOX_MODE = 1;
		} else {
			showShopkeeperTextbox(1, owner, 0);
			SCRIPT_STATE_2 = 1;
			SCRIPT_NEXT_STATE_2 = 2;
			SCRIPT_TEXTBOX_MODE = 1;
		}
		/* fall through */
	case 1:
		break;
	case 2:
		destroyItemMenuBox(&ITEM_MENU_LEFT);
		ACTIVE_INSTRUCTION = 0;
		break;
	case 3:
		createShopBitsBox(1);
		showShopkeepSelection(3, 0xfd, 2, &SHOP_ACTION_SELECTED);
		SCRIPT_STATE_2 = 1;
		SCRIPT_NEXT_STATE_2 = 4;
		SCRIPT_TEXTBOX_MODE = 2;
		break;
	case 4:
		setInputRepeatMask(0x5000);
		ITEM_MENU_TYPE = 2;
		createItemMenu();
		showShopkeeperTextbox(8, owner, 0);
		SCRIPT_STATE_2 = 1;
		SCRIPT_TEXTBOX_MODE = 3;
		break;
	case 5:
	case 6:
		triggerBoxCloseFlag(2);
		if (MAIN_D_80134F74 != 0) {
			showShopkeeperTextbox(4, owner, 0);
		} else {
			showShopkeeperTextbox(5, owner, 0);
		}
		SCRIPT_STATE_2 = 1;
		SCRIPT_NEXT_STATE_2 = 2;
		SCRIPT_TEXTBOX_MODE = 1;
		break;
	case 7:
		setInputRepeatMask(0);
		triggerBoxCloseFlag(1);
		if (isPartnerBaby() != 0) {
			showShopkeeperTextbox(0xd, owner, 0);
		} else {
			showShopkeeperTextbox(10, owner, 0);
		}
		MAIN_D_80134F74 = 1;
		hasItems = fillRecycleShopItemList();
		if (hasItems != 0) {
			SCRIPT_NEXT_STATE_2 = 3;
		} else {
			SCRIPT_NEXT_STATE_2 = 9;
		}
		SCRIPT_STATE_2 = 1;
		SCRIPT_TEXTBOX_MODE = 1;
		break;
	case 8:
		setInputRepeatMask(0);
		triggerBoxCloseFlag(1);
		showShopkeeperTextbox(0xb, owner, 0);
		SCRIPT_STATE_2 = 1;
		SCRIPT_NEXT_STATE_2 = 3;
		SCRIPT_TEXTBOX_MODE = 1;
		break;
	case 9:
		setInputRepeatMask(0);
		triggerBoxCloseFlag(1);
		showShopkeeperTextbox(0xc, owner, 0);
		SCRIPT_STATE_2 = 1;
		SCRIPT_NEXT_STATE_2 = 6;
		SCRIPT_TEXTBOX_MODE = 1;
		break;
	}
}

/*
 * MOD (amounts): routine 14 without TRIGGER_3/TRIGGER_4 asks how many packs (the amount box, at most what the bits
 * buy, 99), charges them (MOD_ECON_PACK_PRICE; the script no longer takes the bits) and opens them: one pack as the
 * original, a card a dialogue box; more, all at once in the list of what they gave (openPackResults). CANCEL_BUTTON (△) buys nothing.
 */
void rollCardPack(void)
{
	int32_t n;

	switch (SCRIPT_STATE_2) {
	case 0:
		modLoadCardTable();
		SHOP_ITEM_PRICE = econAmt(isTriggerSet(TRIGGER_CARD_MACHINE) ? MOD_ECON_MACHINE_PRICE : MOD_ECON_PACK_PRICE);
		n = SHOP_ITEM_PRICE > 0 ? MONEY / SHOP_ITEM_PRICE : 99;
		if (n == 0) {
			playSound(0, 0xb);
			ACTIVE_INSTRUCTION = 0;
			break;
		}
		MAX_SHOP_AMOUNT = n > 99 ? 99 : n;
		openAmountBox(2);
		SCRIPT_STATE_2 = 1;
		SCRIPT_TEXTBOX_MODE = 0;
		break;
	case 1:
		break;
	case 9:
		setInputRepeatMask(0);
		MONEY -= SHOP_AMOUNT * SHOP_ITEM_PRICE;
		UPDATE_SHOP_BIT_BOX = 1;
		playShopSoundOnlyInSavannah();
		openPackResults();
		SCRIPT_STATE_2 = 1;
		break;
	case 10:
		destroyItemMenuBox(&ITEM_MENU_LEFT);
		MOD_PACK_RESULTS = 0;
		/* fallthrough */
	case 8:
		setInputRepeatMask(0);
		ACTIVE_INSTRUCTION = 0;
		break;
	}
}

/*
 * MOD (amounts): routine 3, the meat farm's counter (libraries/s207): p247 the food, p248 its price in hundreds of
 * bits. Asks how many (at most what the bits buy and the stack holds), charges and gives them. p249 is how many were
 * bought (0: none); TRIGGER_0, the script's "did not fit", is set when the inventory takes none.
 */
void buyFarmFood(void)
{
	int32_t i;
	int32_t n;
	int32_t room;

	switch (SCRIPT_STATE_2) {
	case 0:
		SHOP_ITEM_TYPE = readPStat(PSTAT_247);
		SHOP_ITEM_PRICE = readPStat(PSTAT_248) * 100;
		/* as giveItem: the item's own stack, else a free slot */
		room = 0;
		for (i = 0; i < INVENTORY.size; i++) {
			if (INVENTORY.types.array[i] == SHOP_ITEM_TYPE) {
				room = econCap(MOD_ECON_STACK_CAP, 255) - INVENTORY.amounts.array[i];
				break;
			}
			if (INVENTORY.types.array[i] == ITEM_NONE) {
				room = econCap(MOD_ECON_STACK_CAP, 255);
			}
		}
		n = MONEY / SHOP_ITEM_PRICE;
		if (n > room) {
			n = room;
		}
		writePStat(PSTAT_249, 0);
		unsetTrigger(0);
		if (n <= 0) {
			setTrigger(0);
			ACTIVE_INSTRUCTION = 0;
			break;
		}
		MAX_SHOP_AMOUNT = n > 99 ? 99 : n;
		openAmountBox(5);
		SCRIPT_STATE_2 = 1;
		SCRIPT_TEXTBOX_MODE = 0;
		break;
	case 9:
		MONEY -= SHOP_AMOUNT * SHOP_ITEM_PRICE;
		UPDATE_SHOP_BIT_BOX = 1;
		giveItem(SHOP_ITEM_TYPE, SHOP_AMOUNT);
		writePStat(PSTAT_249, SHOP_AMOUNT);
		/* fallthrough */
	case 8:
		setInputRepeatMask(0);
		ACTIVE_INSTRUCTION = 0;
		break;
	}
}

void openBuyCardMenu(void)
{
	uint8_t owner = readPStat(PSTAT_254);
	int32_t hasItems;

	switch (SCRIPT_STATE_2) {
	case 0:
		modLoadCardTable();
		allocateItemMenuBox(&ITEM_MENU_LEFT, 18, 6, 0xb2, 0x18, 6,
		                    0x5a);
		hasItems = hasAnyCardToBuy();
		if (hasItems != 0) {
			SCRIPT_STATE_2 = 3;
			SCRIPT_TEXTBOX_MODE = 0;
		} else {
			showMapHeadTextbox(1, owner, 0, 0x4d3);
			SCRIPT_STATE_2 = 1;
			SCRIPT_NEXT_STATE_2 = 2;
			SCRIPT_TEXTBOX_MODE = 1;
		}
		break;
	case 1:
		break;
	case 2:
		destroyItemMenuBox(&ITEM_MENU_LEFT);
		ACTIVE_INSTRUCTION = 0;
		break;
	case 3:
		setInputRepeatMask(0x5000);
		ITEM_MENU_TYPE = 3;
		createCardMenu();
		showMapHeadTextbox(0, owner, 0, 0x4d3);
		SCRIPT_STATE_2 = 1;
		SCRIPT_TEXTBOX_MODE = 3;
		break;
	case 4:
		setInputRepeatMask(0);
		triggerBoxCloseFlag(1);
		SCRIPT_STATE_2 = 2;
		break;
	}
}

void openSellCardMenu(void)
{
	uint8_t owner = readPStat(PSTAT_254);
	int32_t hasItems;

	switch (SCRIPT_STATE_2) {
	case 0:
		modLoadCardTable();
		allocateItemMenuBox(&ITEM_MENU_LEFT, (NUM_CARDS + 1) * 3, 6, 0xd2, 0x18,
		                    6, 0x5a);
		hasItems = shopFillSellCardList();
		SCRIPT_STATE_2 = 3;
		SCRIPT_TEXTBOX_MODE = 0;
		/* fall through */
	case 1:
		break;
	case 2:
		destroyItemMenuBox(&ITEM_MENU_LEFT);
		ACTIVE_INSTRUCTION = 0;
		break;
	case 3:
		setInputRepeatMask(0x5000);
		ITEM_MENU_TYPE = 4;
		createCardMenu();
		showMapHeadTextbox(8, owner, 0, 0x4d3);
		SCRIPT_STATE_2 = 1;
		SCRIPT_TEXTBOX_MODE = 3;
		break;
	case 4:
		setInputRepeatMask(0);
		triggerBoxCloseFlag(1);
		SCRIPT_STATE_2 = 2;
		break;
	}
}

void openMeritShop(void)
{
	int32_t i;
	ItemMenuBox *box;
	int32_t row;
	int32_t top;
	int32_t selection = 0;
	uint8_t owner = readPStat(PSTAT_254);

	switch (SCRIPT_STATE_2) {
	case 0:
		modLoadCardTable();
		allocateItemMenuBox(&ITEM_MENU_LEFT, (NUM_CARDS + 1) * 3, 6, 0x9a, 0x18,
		                    6, 0x5a);
		allocateItemMenuBox(&ITEM_MENU_RIGHT, 0x100, 6, 0xb2, 0x18,
		                    6, 0x5a);
		showMapHeadTextbox(0, owner, 0, 0x4d4);
		SCRIPT_STATE_2 = 1;
		SCRIPT_NEXT_STATE_2 = 3;
		SCRIPT_TEXTBOX_MODE = 1;
		/* fall through */
	case 1:
		break;
	case 2:
		destroyItemMenuBox(&ITEM_MENU_RIGHT);
		destroyItemMenuBox(&ITEM_MENU_LEFT);
		ACTIVE_INSTRUCTION = 0;
		break;
	case 3:
		setInputRepeatMask(0);
		createShopBitsBox(0);
		showMapheadSelection(1, 0xfd, 3, &selection, 0x4d4);
		SCRIPT_STATE_2 = 1;
		SCRIPT_NEXT_STATE_2 = 4;
		SCRIPT_TEXTBOX_MODE = 2;
		break;
	case 4:
		setInputRepeatMask(0x5000);
		ITEM_MENU_TYPE = 6;
		shopFillSellCardList();
		createCardMenu();
		showMapHeadTextbox(5, owner, 0, 0x4d4);
		SCRIPT_STATE_2 = 1;
		SCRIPT_TEXTBOX_MODE = 3;
		break;
	case 5:
		setInputRepeatMask(0x5000);
		ITEM_MENU_TYPE = 7;
		shopFillMeritItemList();
		createItemMenu();
		showMapHeadTextbox(6, owner, 0, 0x4d4);
		SCRIPT_STATE_2 = 1;
		SCRIPT_TEXTBOX_MODE = 3;
		break;
	case 6:
		triggerBoxCloseFlag(2);
		SCRIPT_STATE_2 = 1;
		SCRIPT_NEXT_STATE_2 = 2;
		SCRIPT_TEXTBOX_MODE = 1;
		break;
	case 8:
		/* MOD (amounts): the card list stays open and refreshed, so the next trade is one button away */
		MERIT += SHOP_ITEM_PRICE * SHOP_AMOUNT;
		if (MERIT > econCap(MOD_ECON_MERIT_CAP, 32767)) { /* MOD (economy as data) */
			MERIT = econCap(MOD_ECON_MERIT_CAP, 32767);
		}
		UPDATE_SHOP_BIT_BOX = 1;
		setCardAmount(SHOP_ITEM_TYPE, getCardAmount(SHOP_ITEM_TYPE) - SHOP_AMOUNT);
		shopFillSellCardList();
		box = ITEM_MENU_LEFT;
		row = box->topRow + box->cursor;
		if (row >= box->itemCount) {
			row = box->itemCount > 0 ? box->itemCount - 1 : 0;
		}
		top = box->itemCount - box->visibleRows;
		if (top < 0) {
			top = 0;
		}
		if (box->topRow > top) {
			box->topRow = top;
		}
		box->cursor = row - box->topRow;
		box->prevTopRow = box->topRow;
		box->prevCursor = box->cursor;
		/* A shorter list must use contiguous texture rows, even after scrolling. */
		for (i = 0; i < box->visibleRows; i++) {
			box->itemRow[i] = i + 9;
		}
		updateItemMenuStrings(box, 9, 1);
		SCRIPT_STATE_2 = 1;
		playShopSoundOnlyInSavannah();
		break;
	case 10:
		setInputRepeatMask(0);
		triggerBoxCloseFlag(1);
		SCRIPT_STATE_2 = 3;
		SCRIPT_TEXTBOX_MODE = 0;
		break;
	case 0xc:
		/* MOD (amounts): as case 8; the rows the merit no longer pays for go dim */
		MERIT -= SHOP_ITEM_PRICE * SHOP_AMOUNT;
		UPDATE_SHOP_BIT_BOX = 1;
		giveItem(SHOP_ITEM_TYPE, SHOP_AMOUNT);
		shopFillMeritItemList();
		updateItemMenuStrings(getItemMenuFromType(), 9, 0);
		SCRIPT_STATE_2 = 1;
		playShopSoundOnlyInSavannah();
		break;
	}
}

void tickItemKeeper(void)
{
	int32_t selection = 0;
	uint8_t owner = readPStat(PSTAT_254);

	switch (SCRIPT_STATE_2) {
	case 0:
		allocateItemMenuBox(&ITEM_MENU_LEFT, NUM_ITEMS * 2, 5, 0x88, 0x28, /* MOD: was 0x100, a row per item */
		                    6, 0x4a);
		allocateItemMenuBox(&ITEM_MENU_RIGHT,
		                    INVENTORY.size << 1, 5, 0x88, 0x28,
		                    6, 0x4a);
		showMapHeadTextbox(0, owner, 0, 0x4d5);
		SCRIPT_STATE_2 = 1;
		SCRIPT_NEXT_STATE_2 = 3;
		SCRIPT_TEXTBOX_MODE = 1;
		break;
	case 1:
		break;
	case 2:
		destroyItemMenuBox(&ITEM_MENU_RIGHT);
		destroyItemMenuBox(&ITEM_MENU_LEFT);
		ACTIVE_INSTRUCTION = 0;
		break;
	case 3:
		MAIN_D_80134F90 = 0;
		showMapheadSelection(1, 0xfd, 2, &selection, 0x4d5);
		SCRIPT_STATE_2 = 1;
		SCRIPT_NEXT_STATE_2 = 4;
		SCRIPT_TEXTBOX_MODE = 2;
		break;
	case 4:
		setInputRepeatMask(0x5000 | CONFIRM_BUTTON | ALT_BUTTON);
		ITEM_MENU_TYPE = 5;
		itemKeeperFillItemList();
		createItemKeepWindow();
		showMapHeadTextbox(3, owner, 0, 0x4d5);
		SCRIPT_STATE_2 = 1;
		SCRIPT_TEXTBOX_MODE = 3;
		break;
	case 6:
		setInputRepeatMask(0);
		triggerBoxCloseFlag(1);
		triggerBoxCloseFlag(2);
		SCRIPT_STATE_2 = 5;
		break;
	case 5:
		showMapHeadTextbox(2, owner, 0, 0x4d5);
		SCRIPT_STATE_2 = 1;
		SCRIPT_NEXT_STATE_2 = 2;
		SCRIPT_TEXTBOX_MODE = 1;
		break;
	}
}

void openJukebox(void)
{
	uint8_t owner = readPStat(PSTAT_254);

	switch (SCRIPT_STATE_2) {
	case 0:
		allocateItemMenuBox(&ITEM_MENU_LEFT, 0x7e, 6, 0xd2, 0x18,
		                    6, 0x5a);
		jukeboxFillTitleList();
		showMapHeadTextbox(3, owner, 0, 0x4d6);
		SCRIPT_STATE_2 = 1;
		SCRIPT_NEXT_STATE_2 = 3;
		SCRIPT_TEXTBOX_MODE = 1;
		break;
	case 1:
		break;
	case 2:
		destroyItemMenuBox(&ITEM_MENU_LEFT);
		playBGM(ACTIVE_BGM_FONT);
		/* MOD (post-battle stall): the same map's palettes are resident; the header is not read again (a seek) */
		MOD_TFS_SAME_MAP = 1;
		readMapTFS(CURRENT_SCREEN_ID);
		MOD_TFS_SAME_MAP = 0;
		ACTIVE_INSTRUCTION = 0;
		break;
	case 3:
		setInputRepeatMask(0x5000);
		createJukeboxMenu();
		showMapHeadTextbox(0, owner, 0, 0x4d6);
		SCRIPT_STATE_2 = 1;
		SCRIPT_TEXTBOX_MODE = 3;
		break;
	case 4:
		setInputRepeatMask(0);
		triggerBoxCloseFlag(1);
		showMapHeadTextbox(1, owner, 0, 0x4d6);
		SCRIPT_STATE_2 = 1;
		SCRIPT_NEXT_STATE_2 = 2;
		SCRIPT_TEXTBOX_MODE = 1;
		break;
	}
}

void tickBirdraTransport(void)
{
	int32_t selection = 0;
	uint8_t owner = readPStat(PSTAT_254);

	switch (SCRIPT_STATE_2) {
	case 0:
		allocateItemMenuBox(&ITEM_MENU_LEFT, 0xc, 6, 0xd2, 0x18, 6,
		                    0x5a);
		birdraFillTargetList();
		showMapHeadTextbox(4, owner, 0, 0x4d6);
		SCRIPT_STATE_2 = 1;
		SCRIPT_NEXT_STATE_2 = 3;
		SCRIPT_TEXTBOX_MODE = 1;
		break;
	case 1:
		break;
	case 2:
		destroyItemMenuBox(&ITEM_MENU_LEFT);
		ACTIVE_INSTRUCTION = 0;
		break;
	case 3:
		createShopBitsBox(1);
		createBirdraTransportMenu();
		setInputRepeatMask(0x5000);
		SCRIPT_STATE_2 = 1;
		break;
	case 4:
		setInputRepeatMask(0);
		showMapheadSelection(7, 0xfd, 2, &selection, 0x4d6);
		SCRIPT_STATE_2 = 1;
		SCRIPT_NEXT_STATE_2 = 5;
		SCRIPT_TEXTBOX_MODE = 2;
		break;
	case 5: {
		uint8_t idx;
		int32_t row;

		triggerBoxCloseFlag(2);
		triggerBoxCloseFlag(1);

		row = (ITEM_MENU_LEFT->topRow + ITEM_MENU_LEFT->cursor) * 2;
		idx = ITEM_MENU_LEFT->buf[row];
		idx &= 0x7f;
		writePStat(PSTAT_247, BIRDRA_TRANSPORT_TARGETS[idx].mapId);
		writePStat(PSTAT_248, BIRDRA_TRANSPORT_TARGETS[idx].unk_0x1);
		ACTIVE_SCRIPT = getScript(0);
		SCRIPT_POINTER = getScriptSection(ACTIVE_SCRIPT, 0x4e3);
		MONEY -= SHOP_VARIABLE;
		SCRIPT_STATE_2 = 2;
		break;
	}
	case 6:
		setInputRepeatMask(0);
		triggerBoxCloseFlag(2);
		triggerBoxCloseFlag(1);
		showMapHeadTextbox(5, owner, 0, 0x4d6);
		SCRIPT_STATE_2 = 1;
		SCRIPT_NEXT_STATE_2 = 2;
		SCRIPT_TEXTBOX_MODE = 1;
		break;
	}
}

void openMojyamonShop(void)
{
	uint8_t owner = readPStat(PSTAT_254);

	switch (SCRIPT_STATE_2) {
	case 0:
		allocateItemMenuBox(&ITEM_MENU_LEFT, 6, 3, 0, 0, 0, 0);
		allocateItemMenuBox(&ITEM_MENU_RIGHT, 6, 3, 0, 0, 0, 0);
		mojyaTradeFillItemList();
		writePStat(PSTAT_249, 255);
		showMapHeadTextbox(8, owner, 0, 0x4d6);
		SCRIPT_STATE_2 = 1;
		SCRIPT_NEXT_STATE_2 = 3;
		SCRIPT_TEXTBOX_MODE = 1;
		break;
	case 1:
		break;
	case 2:
		destroyItemMenuBox(&ITEM_MENU_RIGHT);
		destroyItemMenuBox(&ITEM_MENU_LEFT);
		ACTIVE_INSTRUCTION = 0;
		break;
	case 3:
		setInputRepeatMask(0x5000);
		createMojyaTradeMenu();
		showMapHeadTextbox(9, owner, 0, 0x4d6);
		SCRIPT_STATE_2 = 1;
		SCRIPT_TEXTBOX_MODE = 3;
		break;
	case 4: {
		/* MOD (amounts): the exchange is one a day, so no amount is asked: it needs the item given and room for the
		   one got (a full inventory works when the whole stack given goes, case 5) */
		int32_t row;
		int32_t room;
		int32_t trade;

		row = (ITEM_MENU_LEFT->topRow + ITEM_MENU_LEFT->cursor) * 2;
		/* North Star is once per save; the other rows reset each day. */
		trade = ITEM_MENU_TYPE + row / 2;
		if (isTriggerSet(trade == 8 ? 13 : MOJYA_DAILY_FIRST + trade)) {
			setInputRepeatMask(0);
			triggerBoxCloseFlag(1);
			showMapHeadTextbox(trade == 8 ? 10 : 12, owner, 0, 0x4d6);
			SCRIPT_STATE_2 = 1;
			SCRIPT_NEXT_STATE_2 = 2;
			SCRIPT_TEXTBOX_MODE = 1;
			break;
		}
		SHOP_ITEM_TYPE = readPStat(PSTAT_249);
		MOJYA_GOT = ITEM_MENU_RIGHT->buf[row];
		room = econCap(MOD_ECON_STACK_CAP, 255) - getItemCount(MOJYA_GOT);
		MAX_SHOP_AMOUNT = getItemCount(SHOP_ITEM_TYPE);
		if (room < MAX_SHOP_AMOUNT) {
			MAX_SHOP_AMOUNT = room;
		}
		if (MAX_SHOP_AMOUNT == 0) {
			triggerBoxCloseFlag(1);
			showMapHeadTextbox(0xe, owner, 0, 0x4d6);
			SCRIPT_STATE_2 = 1;
			SCRIPT_NEXT_STATE_2 = 2;
			SCRIPT_TEXTBOX_MODE = 1;
			break;
		}
		SCRIPT_STATE_2 = 5;
		break;
	}
	case 5: {
		/* MOD (amounts): one of the item given (SHOP_ITEM_TYPE) for one of the one got (MOJYA_GOT),
		   the given first so that its slot is free; given back when the got does not fit */
		setInputRepeatMask(0);
		triggerBoxCloseFlag(1);
		removeItem(SHOP_ITEM_TYPE, 1);
		if (giveItem(MOJYA_GOT, 1) != 0) {
			setMojyaItemTradedTrigger();
			showMapHeadTextbox(0xd, owner, 0, 0x4d6);
		} else {
			giveItem(SHOP_ITEM_TYPE, 1);
			showMapHeadTextbox(0xe, owner, 0, 0x4d6);
		}

		SCRIPT_STATE_2 = 1;
		SCRIPT_NEXT_STATE_2 = 2;
		SCRIPT_TEXTBOX_MODE = 1;
		playShopSoundOnlyInSavannah();
		break;
	}
	case 6:
		setInputRepeatMask(0);
		triggerBoxCloseFlag(1);
		showMapHeadTextbox(13, owner, 0, 0x4d6);
		SCRIPT_STATE_2 = 1;
		SCRIPT_NEXT_STATE_2 = 2;
		SCRIPT_TEXTBOX_MODE = 1;
		break;
	}
}

void initializeNamingBuffer(uint8_t flags)
{
	if ((flags & 2) == 0) {
		NAMING_BOX_FLAG = 0;
		SCRIPT_STATE_2 = 0;
		NAMING_BUFFER[0] = 0;
	} else {
		closeBox(0);
		NAMING_BOX_FLAG = flags;
		SCRIPT_STATE_2 = 0x14;

		if ((NAMING_BOX_FLAG & 1) == 0) {
			strcpy(NAMING_BUFFER, DIGIMON_NAME(0));
		} else if (modPartnerNameIsSpecies(PARTNER_ENTITY.digimonEntity.entity.type)) {
			NAMING_BUFFER[0] = 0; /* MOD (optional name): an unnamed partner starts the keyboard empty */
		} else {
			strcpy(NAMING_BUFFER, PARTNER_ENTITY.name);
		}
	}

	ACTIVE_INSTRUCTION = SCRIPT_OP_CALL_ROUTINE;
	SCRIPT_TEXTBOX_MODE = 0;
}

int32_t lookPageQuiz(void);

/*
 * MOD (partner in mind): before Jijimon's first question, the player may say they already have a partner in mind and
 * pick it instead of answering. The choice holds what the questions can give and nothing else: each starter of the
 * list (MOD_QUIZ_STARTERS) that a cell of the grid in use names (MOD_QUIZ_CELLS with NEW DIGIMON on,
 * MOD_QUIZ_VANILLA_CELLS off), once each, in the list's order (tools/starter_quiz.py choices). The pick is written to
 * p254 as the answers' result would be, and the scene goes on exactly as after the seventh answer.
 *
 * A carousel in Jijimon's scene: the species stands beside him as the partner, its own model in the partner's buffer
 * and texture slot (free until the opening creates the partner, which reads them again), playing its idle; its name
 * above, an arrow at each side, the hint under it. Left and right go round. A model is read through the file queue,
 * its texture first and then its MMD, both into the partner's buffer while nothing is drawn from it: the name and the
 * arrows answer at once, the model follows once its reads land, and a read that lands for a species no longer chosen
 * is dropped. Leaving waits for a read in flight. Its state lives in this overlay past the seal (overlay.ld): no byte
 * of the main executable's heap.
 */
#define STARTER_ROT	0xf40	/* turned a little towards Jijimon */
#define STARTER_X	(-0x108)
#define STARTER_Y	0x96	/* Jijimon's ground */
#define STARTER_SCREEN_X	(-0x41)	/* where it stands on screen, from the centre */
#define STARTER_ARROW_DX	0x3e
#define STARTER_ARROW_Y	0x40
#define STARTER_NAME_Y	(-0x10)	/* close above the models, clear of the tallest (Kotemon) */
#define STARTER_HINT_Y	0x68
#define STARTER_TEXT_V	0x40	/* the name's row of the text area; the hint's is the next */
#define STARTER_HINT_V	0x4c
#define STARTER_OBJECT	0x19c	/* lookPageQuiz's page uses it the same way; the battle's bars never run here */
#define STARTER_WAIT	8	/* frames before a press counts: the one that answered Jijimon is not the carousel's */
#define STARTER_SETTLE	3	/* frames a choice stays before its read starts: a quick press-through reads nothing */

extern ModelComponent PARTNER_MODEL;
extern uint8_t PARTNER_MODEL_BUFFER[];
extern char MAIN_D_8011D484[];
extern char MAIN_D_801340E4[];
void invalidateColdAnimation(void);
void uploadModelTexture(void *textureData, ModelComponent *component);
void updateTMDTextureData(char *tmd, int32_t clutX, int32_t x, int32_t y, int32_t tpage);
void tickAnimation(Entity *entity);
void startAnimation(Entity *entity, uint8_t animId);
void tickFileReadQueue(int32_t unused);
void concatStrings(char *dst, char *src1, char *src2);

static struct {
	uint8_t list[MOD_QUIZ_COUNT]; /* starter-list indices */
	uint8_t n;
	uint8_t sel;
	uint8_t wait;
	uint8_t settle;
	uint8_t reading;  /* the file queue's flag */
	uint8_t phase;    /* 0 no read, 1 the texture's, 2 the model's */
	int8_t nudge;     /* the arrow last pressed, drawn out a little for a few frames: -n left, +n right */
	uint8_t frame;
	int16_t shown;    /* the species standing there, -1 none */
	int16_t loading;  /* the species being read */
	int16_t hintW;
	int16_t nameW;
	Entity *entity;   /* ENTITY_TABLE[1] before, and the partner's type, put back on leaving */
	int32_t type;
	/* Found on opening: a species' name and where its files lie come from its record in DIGI.DAT, and reading a
	 * record waits for the read in flight, a stall of the whole scene at each press */
	char names[MOD_QUIZ_COUNT][20];
	int32_t texAt[MOD_QUIZ_COUNT];    /* disc sectors */
	int32_t modelAt[MOD_QUIZ_COUNT];
	uint8_t texN[MOD_QUIZ_COUNT];     /* sectors */
	uint8_t modelN[MOD_QUIZ_COUNT];   /* 0: too big for the partner's buffer, or not found */
} starterPageState;

/* The hint's buttons (7, 8) and words (10, 11) in the menu overlay, loaded for the new game as for the Look page: this
 * overlay is the same bytes in every language, so it holds no words (mod_lab_menu.inc) */
extern char *const LOOK_PAGE_TEXT[];

/* The starter-list indices the questions can give, each once, in the list's order */
int32_t starterPageList(uint8_t *list)
{
	const uint8_t *cells = MOD_OPT_NEW_DIGIMON ? MOD_QUIZ_CELLS : MOD_QUIZ_VANILLA_CELLS;
	int32_t n = 0;
	int32_t i;
	int32_t c;

	for (i = 0; i < MOD_QUIZ_COUNT; i++) {
		for (c = 0; c < 45; c++) {
			if (cells[c] == i) {
				list[n++] = i;
				break;
			}
		}
	}
	return n;
}

static int32_t starterPageType(void)
{
	return MOD_QUIZ_STARTERS[starterPageState.list[starterPageState.sel]];
}

/* A button and what it does, as the Look page's hint draws them (playerKeyHint): the button in its own colour */
static int32_t starterPageKey(const char *btn, const char *str, int32_t x, int32_t color)
{
	setTextColor(color);
	drawStringMode((char *)btn, x, STARTER_HINT_V, FIT_TIGHT);
	x += measureStringMode((char *)btn, FIT_TIGHT) + 4;
	setTextColor(1);
	drawStringMode((char *)str, x, STARTER_HINT_V, FIT_TIGHT);
	return x + measureStringMode((char *)str, FIT_TIGHT) + 12;
}

/* the chosen one's name in its row of the text area */
static void starterPageName(void)
{
	RECT rect;
	char *name = starterPageState.names[starterPageState.sel];
	int32_t mode = fitStringMode(name, 256);

	setRECT(&rect, 0, STARTER_TEXT_V, 256, 12);
	clearTextSubArea(&rect);
	setTextColor(1);
	drawStringMode(name, 0, STARTER_TEXT_V, mode);
	starterPageState.nameW = measureStringMode(name, mode);
}

/* an arrow at a side of the species, pointing away from it (dir -1 left, 1 right) */
static void starterPageArrow(int32_t dir)
{
	int32_t k;
	int32_t x = STARTER_SCREEN_X + dir * STARTER_ARROW_DX;
	int32_t out = starterPageState.nudge * dir > 0 ? 3 : 0;

	for (k = 0; k < 7; k++) {
		drawLine2P(0x73f6ff, x + dir * (out + 6 - k), STARTER_ARROW_Y - k, x + dir * (out + 6 - k), STARTER_ARROW_Y + k,
		           5, 0);
	}
}

static void starterPageRender(void)
{
	renderString(0, STARTER_SCREEN_X - starterPageState.nameW / 2, STARTER_NAME_Y, starterPageState.nameW, 0xc, 0,
	             STARTER_TEXT_V, 5, 1);
	starterPageArrow(-1);
	starterPageArrow(1);
	renderString(0, STARTER_SCREEN_X - starterPageState.hintW / 2, STARTER_HINT_Y, starterPageState.hintW, 0xc, 0,
	             STARTER_HINT_V, 5, 1);
}

static void starterPageModelTick(int32_t instanceId)
{
	(void)instanceId;
	tickAnimation(ENTITY_TABLE[1]);
}

/* nothing more stands there, and no read is left in flight */
static void starterPageHide(int32_t drain)
{
	if (starterPageState.shown >= 0) {
		removeEntity(starterPageState.shown, 1);
		starterPageState.shown = -1;
	}
	while (drain && starterPageState.reading) {
		tickFileReadQueue(0);
	}
	if (!starterPageState.reading) {
		starterPageState.phase = 0;
	}
}

/* where a species' texture and model lie on the disc (loadDigimonTexture, readDigimonModel) */
static void starterPageFind(int32_t i, int32_t type)
{
	FileLookup lookup;
	char path[32];
	char *file;
	int32_t sector;
	int32_t size;

	starterPageState.modelN[i] = 0;
	getDigimonTextureRef(type, &file, &sector, &size);
	if (!lookupFileTable(&lookup, file)) {
		return;
	}
	starterPageState.texAt[i] = CdPosToInt(&lookup.pos) + sector;
	starterPageState.texN[i] = size;
	if (!isPartnerModelFit(type) || !getDigimonModelRef(type, &file, &sector, &size)) {
		return;
	}
	if (file == NULL) { /* an original's CHDAT\MMDn\NAME.MMD, as loadMMD names it */
		concatStrings(path, MAIN_D_8011D484, getDigimonModelName(type));
		concatStrings(path, path, MAIN_D_801340E4);
		path[9] = type / 30 + '0';
		file = path;
		sector = 0;
		size = -1;
	}
	if (!lookupFileTable(&lookup, file)) {
		return;
	}
	if (size < 0) {
		size = lookup.size;
	}
	if (size > PARTNER_MMD_MAX) {
		return;
	}
	starterPageState.modelAt[i] = CdPosToInt(&lookup.pos) + sector;
	starterPageState.modelN[i] = (size + 0x7FF) >> 11;
}

/* the next read of the chosen species' model (1: queued) */
static int32_t starterPageRead(void)
{
	CdlLOC pos;
	int32_t i = starterPageState.sel;
	int32_t n = starterPageState.phase == 1 ? starterPageState.texN[i] : starterPageState.modelN[i];

	CdIntToPos(starterPageState.phase == 1 ? starterPageState.texAt[i] : starterPageState.modelAt[i], &pos);
	starterPageState.reading = 1;
	return addFileReadRequest(SPECIES_FILE_NAME, PARTNER_MODEL_BUFFER, &starterPageState.reading, 0, 0, &pos,
	                          n << 11) >= 0;
}

/* the model's reads, a step a frame */
static void starterPageLoad(void)
{
	ModelComponent *m = &PARTNER_MODEL;
	int32_t type = starterPageType();
	Entity *e;

	if (starterPageState.reading) {
		return;
	}
	if (starterPageState.phase != 0 && starterPageState.loading != type) {
		starterPageState.phase = 0; /* landed for a species no longer chosen */
	}
	if (starterPageState.phase == 0) {
		if (starterPageState.shown == type || starterPageState.settle < STARTER_SETTLE ||
		    starterPageState.modelN[starterPageState.sel] == 0) {
			return;
		}
		starterPageState.loading = type;
		starterPageState.phase = 1;
		if (!starterPageRead()) {
			starterPageState.reading = 0;
			starterPageState.phase = 0;
		}
		return;
	}
	if (starterPageState.phase == 1) { /* the texture into the partner's slot (initializePartnerModel) */
		invalidateColdAnimation();
		MOD_PARTNER_SHOWN = 0;
		m->pixelPage = 0x15;
		m->clutPage = 0x7A01;
		m->pixelOffsetX = 0;
		m->pixelOffsetY = 0x80;
		m->modelId = 0;
		m->mmdPtr = PARTNER_MODEL_BUFFER;
		uploadModelTexture(PARTNER_MODEL_BUFFER, m);
		starterPageState.phase = 2;
		if (!starterPageRead()) {
			starterPageState.reading = 0;
			starterPageState.phase = 0;
		}
		return;
	}
	m->modelPtr = (TMDModel *)((char *)m->mmdPtr + ((long *)m->mmdPtr)[0]);
	m->animTablePtr = (long *)((char *)m->mmdPtr + ((long *)m->mmdPtr)[1]);
	GsMapModelingData((u_long *)&m->modelPtr->flags);
	updateTMDTextureData((char *)m->modelPtr, m->pixelPage, m->pixelOffsetX, m->pixelOffsetY, m->clutPage - 0x7A00);
	initializeDigimonObject(type, 1, starterPageModelTick);
	e = ENTITY_TABLE[1];
	e->isOnMap = 1;
	e->isOnScreen = 1;
	setEntityPosition(1, STARTER_X, STARTER_Y, 0);
	setEntityRotation(1, 0, STARTER_ROT, 0);
	setupEntityMatrix(1);
	startAnimation(e, 0);
	starterPageState.shown = type;
	starterPageState.phase = 0;
}

static void starterPageOpen(void)
{
	RECT rect;
	int32_t x;

	memset(&starterPageState, 0, sizeof starterPageState); /* it lies outside the overlay's file (overlay.ld) */
	starterPageState.n = starterPageList(starterPageState.list);
	for (x = 0; x < starterPageState.n; x++) {
		memcpy(starterPageState.names[x], DIGIMON_NAME(MOD_QUIZ_STARTERS[starterPageState.list[x]]), 19);
		starterPageState.names[x][19] = 0;
		starterPageFind(x, MOD_QUIZ_STARTERS[starterPageState.list[x]]);
	}
	starterPageState.sel = 0;
	starterPageState.wait = 0;
	starterPageState.settle = STARTER_SETTLE;
	starterPageState.reading = 0;
	starterPageState.phase = 0;
	starterPageState.nudge = 0;
	starterPageState.shown = -1;
	starterPageState.entity = ENTITY_TABLE[1];
	starterPageState.type = PARTNER_ENTITY.digimonEntity.entity.type;
	ENTITY_TABLE[1] = (Entity *)&PARTNER_ENTITY;
	starterPageName();
	setRECT(&rect, 0, STARTER_HINT_V, 256, 12);
	clearTextSubArea(&rect);
	x = starterPageKey(LOOK_PAGE_TEXT[7], LOOK_PAGE_TEXT[10], 0, MOD_OPT_BUTTONS ? 10 : 6);
	x = starterPageKey(LOOK_PAGE_TEXT[8], LOOK_PAGE_TEXT[11], x, MOD_OPT_BUTTONS ? 6 : 5);
	starterPageState.hintW = x - 12;
	setInputRepeatMask(0xa000); /* left and right go on while held */
	addObject(STARTER_OBJECT, 0, NULL, (RenderFunction)starterPageRender);
}

/* A frame of the carousel: 0 while it stays, 1 for a pick, 2 to go back to Jijimon's question */
static int32_t starterPageTick(void)
{
	int32_t i = starterPageState.sel;
	int32_t n = starterPageState.n;

	starterPageState.frame++;
	if (starterPageState.settle < 0xff) {
		starterPageState.settle++;
	}
	if (starterPageState.nudge != 0) {
		starterPageState.nudge -= starterPageState.nudge > 0 ? 1 : -1;
	}
	starterPageLoad();
	if (starterPageState.wait < STARTER_WAIT) {
		starterPageState.wait++;
		return 0;
	}
	if (isKeyDown(CONFIRM_BUTTON)) {
		playSound(0, 3);
		return 1;
	}
	if (isKeyDown(CANCEL_BUTTON)) {
		playSound(0, 4);
		return 2;
	}
	if (isKeyDown(0x8000)) {
		i = (i + n - 1) % n;
		starterPageState.nudge = -6;
	} else if (isKeyDown(0x2000)) {
		i = (i + 1) % n;
		starterPageState.nudge = 6;
	}
	if (i != starterPageState.sel) {
		starterPageState.sel = i;
		starterPageState.settle = 0;
		starterPageHide(0);
		starterPageName();
		playSound(0, 2);
	}
	return 0;
}

static void starterPageClose(void)
{
	starterPageHide(1);
	setInputRepeatMask(0);
	removeObject(STARTER_OBJECT, 0);
	ENTITY_TABLE[1] = starterPageState.entity;
	PARTNER_ENTITY.digimonEntity.entity.type = starterPageState.type;
}

int32_t newGameStateMachine(void)
{
	static uint8_t answers[7];
	static uint8_t question;
	int32_t i;
	int32_t sel = 0;

	if (SCRIPT_STATE_2 >= 0x30) { /* MOD (tamer looks): boy or girl, and the Look page (game_menu.c) */
		return lookPageQuiz();
	}
	switch (SCRIPT_STATE_2) {
	case 0:
		setTrigger(TRIGGER_49);
#if !VERSION_IS(US)
		strcpy(DIGIMON_NAME(0), "？？？");
#else
		if (!isTriggerSet(642)) /* MOD (New Game Plus, trigger 642): the tamer keeps the name */
			DIGIMON_NAME(0)[0] = '\0'; /* MOD (language): was a copy of &MAIN_D_80134600[7], the NUL past "BackOK" */
#endif
		setupNewGameDialogueBox();
		showNewGameDialogue(0x10, 2);
#if VERSION_IS(US)
		DRAW_STRING2_IS_FIXED_WIDTH = 0;
#endif
		break;
#if !VERSION_IS(US)
	case 1:
		break;
#endif
	case 2:
		question = 0;
		/* MOD (partner in mind): after his word on the questions, whether a partner is in mind; not in New Game Plus */
		showNewGameDialogue(0x23, isTriggerSet(642) ? 0x23 : 0x29);
		break;
	/* MOD (partner in mind): MAPHEAD 1238 line 0x3d (text/en.json name.quiz.choose.ask, whether a Digimon is already
	 * had), answered with line 0x3e's No/Yes: No first, where the cursor starts. No: question 1; Yes: the page of the
	 * partners the questions can give. Cancel answers nothing here, as on every new-game question (trigger 0x31 is set).
	 * Leaving the page asks again, the cursor back on No. */
	case 0x29:
		showNewGameDialogue(0x3d, 0x2a);
		break;
	case 0x2a:
		showNewGameSelection(0x3e, 0x2b);
		break;
	case 0x2b: /* no */
		SCRIPT_STATE_2 = 0x23;
		break;
	case 0x2c: /* yes: the carousel, in Jijimon's scene */
		closeBox(0);
		starterPageOpen();
		SCRIPT_STATE_2 = 0x2e;
		break;
	case 0x2e:
		sel = starterPageTick();
		if (sel != 0) {
			starterPageClose();
			setupNewGameDialogueBox();
			if (sel == 1) { /* the pick: as the seventh answer's result */
				writePStat(PSTAT_254, starterPageState.list[starterPageState.sel]);
				showNewGameDialogue(0x39, 0x30);
			} else {
				SCRIPT_STATE_2 = 0x29;
			}
		}
		break;
	case 0x23:
		if (question == 7) {
			writePStat(PSTAT_254, modQuizResult(answers));
			showNewGameDialogue(0x39, 0x30); /* MOD (tamer looks): was 0x12; boy or girl first */
		} else {
			showNewGameDialogue(0x24 + question * 3, 0x24);
		}
		break;
	case 0x24:
		showNewGameDialogue(0x25 + question * 3, 0x25);
		break;
	case 0x25:
		showMapheadSelection(0x26 + question * 3, 0xfe, 3, &sel, 0x4d6);
		SCRIPT_STATE_2 = 1;
		SCRIPT_NEXT_STATE_2 = 0x26;
		SCRIPT_TEXTBOX_MODE = 2;
		break;
	case 0x26:
	case 0x27:
	case 0x28:
		answers[question++] = SCRIPT_STATE_2 - 0x26;
		SCRIPT_STATE_2 = 0x23;
		break;
	case 0x12:
		showNewGameDialogue(0x1a, 0x13);
		break;
	case 0x13:
		closeBox(0);
		SCRIPT_STATE_2 = 0x14;
		break;
	case 0x14:
		setInputRepeatMask(0xf000);
		setupNameSelectorBox();
		setupNameDisplayBox();
#if VERSION_IS(US)
		DRAW_STRING2_IS_FIXED_WIDTH = 1;
#endif
		SCRIPT_STATE_2 = 1;
		break;
	case 0x15:
		setInputRepeatMask(0);

		if ((NAMING_BOX_FLAG & 1) == 0) {
			strcpy(DIGIMON_NAME(0), NAMING_BUFFER);
		} else if (NAMING_BUFFER[0] == 0) {
			/* MOD (optional name): no name, the species' (a new game's: the starter the answers chose, as main.c) */
			if ((NAMING_BOX_FLAG & 2) != 0) {
				modPartnerNameSetSpecies(PARTNER_ENTITY.digimonEntity.entity.type);
			} else {
				modPartnerNameSetSpecies(modNewGameStarter());
			}
		} else {
			strcpy(PARTNER_ENTITY.name, NAMING_BUFFER);
		}

		if ((NAMING_BOX_FLAG & 2) != 0) {
			triggerBoxCloseFlag(1);
			triggerBoxCloseFlag(2);
#if VERSION_IS(US)
			DRAW_STRING2_IS_FIXED_WIDTH = 0;
#endif
			SCRIPT_STATE_2 = 0x16;
		} else {
			triggerBoxCloseFlag(1);
			triggerBoxCloseFlag(2);
#if VERSION_IS(US)
			DRAW_STRING2_IS_FIXED_WIDTH = 0;
#endif
			SCRIPT_STATE_2 = 0x16;
		}
		break;
	case 0x16:
		if ((NAMING_BOX_FLAG & 2) != 0) {
			for (i = 0; i < 6; i++) {
				if (UI_BOX_DATA[1].state != 0) {
					return 0;
				}
			}

			return 1;
		}

		setupNewGameDialogueBox();

		if ((NAMING_BOX_FLAG & 1) == 0) {
			showNewGameDialogue(0x1b, 0x17);
		} else {
			showNewGameDialogue(0x1e, 0x1b);
		}
		break;
	case 0x17:
		showNewGameSelection(0x1c, 0x18);
		break;
	case 0x18:
		showNewGameDialogue(0x21, 0x20); /* MOD (optional name): was 0x1d -> 0x1a; first, does the player name it? */
		break;
	case 0x19:
		SCRIPT_STATE_2 = 0x13;
		break;
	case 0x1a:
		NAMING_BOX_FLAG |= 1;
		NAMING_BUFFER[0] = 0;
		SCRIPT_STATE_2 = 0x13;
		break;
	case 0x1b:
		showNewGameSelection(0x1c, 0x1c);
		break;
	case 0x1c:
		showNewGameDialogue(0x1f, 0x1e);
		break;
	case 0x1d:
		SCRIPT_STATE_2 = 0x13;
		break;
	case 0x1e:
		showNewGameDialogue(0x20, 0x1f);
		break;
	case 0x1f:
		closeBox(0);
		unsetTrigger(TRIGGER_49);
		return 1;
	/* MOD (optional name): "Do you want to give your Digimon a name?" (MAPHEAD 1238 lines 0x21 and 0x22, text/en.json
	 * name.*). Yes: the original's question and keyboard; No: the species' name, and on to Jijimon's last words */
	case 0x20:
		showNewGameSelection(0x22, 0x21);
		break;
	case 0x21:
		showNewGameDialogue(0x1d, 0x1a);
		break;
	case 0x22:
		NAMING_BOX_FLAG |= 1;
		modPartnerNameSetSpecies(modNewGameStarter());
		SCRIPT_STATE_2 = 0x1e;
		break;
	}

	return 0;
}

int32_t hasAnyCardToBuy(void)
{
	uint8_t *buf;
	uint8_t i;
	uint16_t id;
	int32_t any;
	uint8_t spriteId;

	any = 0;
	buf = ITEM_MENU_LEFT->buf;
	ITEM_MENU_LEFT->itemCount = 0;
	for (i = 0; i < 6; i++) {
		ITEM_MENU_LEFT->itemCount++;
		id = MOD_CARD_STOCK[i];
		if (!modCardIsReal(id)) id = CARD_NONE; /* Hide existing new stock without consuming it. */
		*buf++ = id;
		*buf++ = id >> 8;
		if (id != CARD_NONE) {
			spriteId = CARD_DATA[id].spriteId;
			if ((CARD_PRICES[spriteId] <= MONEY) && ((uint32_t)getCardAmount(id) < (uint32_t)econAmt(MOD_ECON_CARD_MAX))) {
				*buf++ = 1;
			} else {
				*buf++ = 0;
			}
			any = 1;
		} else {
			*buf++ = 0;
		}
	}

	return any;
}

void showCardTextbox(void)
{
	int32_t cardId;
	uint8_t n;
	uint8_t line;

	cardId = readPStat(PSTAT_249) & 0xff;
	n = getCardAmount(cardId);
	if (n == 0) {
		if (CARD_DATA[cardId].spriteId == 0) {
			line = 2;
		} else if (CARD_DATA[cardId].spriteId == 1) {
			line = 3;
		} else {
			line = 4;
		}
	} else if (n < 6) {
		line = 5;
	} else {
		line = 6;
	}

	if (n < econAmt(MOD_ECON_CARD_MAX)) {
		n++;
		setCardAmount(cardId, n);
	}

	n = CARD_DATA[cardId].digimonId;
	writePStat(PSTAT_249, n);
	showMapHeadTextbox(line, 0xfd, 0, 0x4d3);
}

int32_t shopFillSellCardList(void)
{
	uint8_t *buf = ITEM_MENU_LEFT->buf;
	uint16_t id;
	uint8_t amount;

	/* Only owned cards occupy rows; the buffer still stores the original card IDs. */
	ITEM_MENU_LEFT->itemCount = 0;
	for (id = 1; id < NUM_CARDS; id++) {
		amount = modCardIsReal(id) ? getCardAmount(id) : 0;   /* the album-only cards 0 and 65 are never sold */
		if (amount != 0) {
			*buf++ = id;
			*buf++ = id >> 8;
			*buf++ = amount;
			ITEM_MENU_LEFT->itemCount++;
		}
	}
	/* An empty list must never offer the previous trade again. */
	*buf++ = 0xff;
	*buf++ = 0xff;
	*buf = 0;
	return ITEM_MENU_LEFT->itemCount != 0;
}

int32_t fillRecycleShopItemList(void)
{
	uint8_t *buf;
	uint8_t i;
	uint8_t count;
	uint8_t itemId;

	buf = ITEM_MENU_LEFT->buf;
	ITEM_MENU_LEFT->itemCount = 0;
	for (i = 0; i < 0x4e; i++) {
		count = SCRIPT_STATE_PTR->smth[i + 6];
		if (count != 0) {
			ITEM_MENU_LEFT->itemCount++;
			itemId = RECYCLABLE_ITEMS[i];
			*buf++ = itemId;
			if (ITEM_PARA[itemId].value <= MONEY) {
				count |= 0x80;
			}
			*buf++ = count;
		}
	}

	if (ITEM_MENU_LEFT->itemCount != 0) {
		return 1;
	}

	return 0;
}

uint16_t rollCard(void)
{
	int32_t count;
	int32_t i;
	int32_t pick;
	uint8_t rarity;

	int32_t *cut;

	/* MOD (economy as data): the rarity is the first whose "below" mark the roll (of 100) is under; the card
	 * machine's marks (TRIGGER_CARD_MACHINE) or the packs' */
	cut = &MOD_ECON[isTriggerSet(TRIGGER_CARD_MACHINE) ? MOD_ECON_MACHINE_CUT0 : MOD_ECON_CARD_CUT0];
	rarity = randomLimit(100);
	if (rarity < cut[0]) {
		rarity = 0;
	} else if (rarity < cut[1]) {
		rarity = 1;
	} else if (rarity < cut[2]) {
		rarity = 2;
	} else if (rarity < cut[3]) {
		rarity = 3;
	} else {
		rarity = 4;
	}

	count = 0;
	for (i = 0; i < NUM_CARDS; i++) {
		if (modCardIsReal(i) && rarity == CARD_DATA[i].spriteId) count++;
	}
	if (!count) return CARD_NONE; /* Authored rarities are validated at build time. */
	pick = randomLimit(count);
	for (i = 0; i < NUM_CARDS; i++) {
		if (modCardIsReal(i) && rarity == CARD_DATA[i].spriteId && pick-- == 0) return i;
	}
	return CARD_NONE;
}
void createCardMenu(void)
{
	RECT rect;
	RECT origin;
	uint8_t flags;
	ItemMenuBox *result;
	uint8_t boxId;
	int16_t *src;

	flags = 0xf1;
	if (ITEM_MENU_TYPE == 4) {
		boxId = 0xfd;
	} else {
		boxId = readPStat(PSTAT_254);
	}

	setupBoxOrigin(boxId, &origin);
	result = getItemMenuFromType();
	src = &ITEM_MENU_POS[ITEM_MENU_TYPE * 4];
	setRECT(&rect, src[0], src[1], src[2], src[3]);
	createTextbox(1, flags, &rect, &origin, tickCardMenu, renderCardMenu);
	registerTextbox(1, 9, 6, 1, 0);
	initItemMenuBox(result, 1, 9);
	updateItemMenuStrings(result, 9, 1);
	SHOP_VARIABLE = 0;
}

int32_t shopFillMeritItemList(void)
{
	int32_t any;
	int32_t hasFreeSlot;
	uint8_t *out;
	uint8_t i;
	uint8_t item;
	uint8_t size;

	any = 0;
	hasFreeSlot = 0;
	size = INVENTORY.size;
	out = ITEM_MENU_RIGHT->buf;
	ITEM_MENU_RIGHT->itemCount = 0;

	for (i = 0; i < size; i++) {
		if (INVENTORY.types.array[i] == ITEM_NONE) {
			hasFreeSlot = 1;
			break;
		}
	}

	for (item = 0; item < 0x80; item++) {
		if (ITEM_PARA[item].meritValue == 0) {
			continue;
		}

		ITEM_MENU_RIGHT->itemCount++;
		*out++ = item;

		if (ITEM_PARA[item].meritValue > MERIT) {
			*out++ = 0;
			continue;
		}

		if (hasFreeSlot != 0) {
			*out++ = 1;
			any = 1;
			continue;
		}

		for (i = 0; i < size; i++) {
			if ((INVENTORY.types.array[i] == item) &&
			    (INVENTORY.amounts.array[i] != econCap(MOD_ECON_STACK_CAP, 255))) {
				*out++ = 1;
				any = 1;
				goto next;
			}
		}

		*out++ = 0;
next:;
	}

	return any;
}

void itemKeeperFillItemList(void)
{
	uint8_t i;
	int32_t hasFreeSlot;
	uint8_t *out;
	uint8_t j;
	uint8_t size;
	uint8_t c;

	hasFreeSlot = 0;
	out = ITEM_MENU_LEFT->buf;
	ITEM_MENU_LEFT->itemCount = 0;
	size = INVENTORY.size;

	for (i = 0; i < size; i++) {
		if (INVENTORY.types.array[i] == ITEM_NONE) {
			hasFreeSlot = 1;
			break;
		}
	}

	for (j = 0; j < NUM_ITEMS; j++) { /* MOD: was 0x80; the items past them too (keeperCount) */
		c = *keeperCount(j);
		if (c == 0) {
			continue;
		}

		ITEM_MENU_LEFT->itemCount++;
		*out++ = j;

		if (hasFreeSlot != 0) {
			*out++ = c | 0x80;
			continue;
		}

		for (i = 0; i < size; i++) {
			if ((INVENTORY.types.array[i] == j) && (INVENTORY.amounts.array[i] != econCap(MOD_ECON_STACK_CAP, 255))) {
				*out++ = c | 0x80;
				goto next;
			}
		}

		*out++ = c;
next:;
	}

	out = ITEM_MENU_RIGHT->buf;
	ITEM_MENU_RIGHT->itemCount = 0;

	for (j = 0; j < size; j++) {
		ITEM_MENU_RIGHT->itemCount++;
		if (INVENTORY.types.array[j] != ITEM_NONE) {
			i = INVENTORY.types.array[j];
			c = INVENTORY.amounts.array[j];
			*out++ = i;
			if (i < NUM_ORIGINAL_ITEMS + NUM_KEEPER_SAVED && *keeperCount(i) != econCap(MOD_ECON_STACK_CAP, 255)) { /* MOD: keeperCount, items past 128 too; no room to save a fourth */
				*out++ = c | 0x80;
			} else {
				*out++ = c;
			}
		} else {
			*out++ = 0xff;
			*out++ = 0;
		}
	}
}

void createItemKeepWindow(void)
{
	RECT rect;
	RECT origin;
	uint8_t flags;

	flags = 0xe1;
	setupBoxOrigin(readPStat(PSTAT_254), &origin);
	setRECT(&rect, -152, -98, 148, 127);
	createTextbox(1, flags, &rect, &origin, tickItemKeeperWindow, renderKeeperBoxLeft);
	registerTextbox(1, 9, 6, 1, 1);
	initItemMenuBox(ITEM_MENU_LEFT, 1, 0xa);
	updateKeeperTextbox(0);
	setupBoxOrigin(0xfd, &origin);
	setRECT(&rect, 0, -98, 148, 127);
	createTextbox(2, flags, &rect, &origin, 0, renderKeeperBoxRight);
	registerTextbox(2, 9, 6, 1, 2);
	initItemMenuBox(ITEM_MENU_RIGHT, 2, 0xa);
	updateKeeperTextbox(1);
}

static inline int32_t getActiveBGMFont(void)
{
	return ACTIVE_BGM_FONT;
}

static inline int32_t getActiveBGMVariant(void)
{
	return ACTIVE_BGM_TRACK;
}

void jukeboxFillTitleList(void)
{
	uint8_t *buf;
	uint8_t i;
	uint8_t track;
	int32_t unlocked;

	unlocked = isTriggerSet(TRIGGER_50);
	buf = ITEM_MENU_LEFT->buf;
	ITEM_MENU_LEFT->itemCount = 0;
	for (i = 0; i < 0x3f; i++) {
		if (unlocked != 0) {
			ITEM_MENU_LEFT->itemCount++;
			*buf++ = i;
			buf++;
		} else if (i != 0x3e && i != 0x3e) {
			ITEM_MENU_LEFT->itemCount++;
			*buf++ = i;
			buf++;
		}
	}

	for (i = 0; i < ITEM_MENU_LEFT->itemCount; i++) {
		track = ITEM_MENU_LEFT->buf[i * 2];
		if (MAIN_D_801303B8[track * 2] == getActiveBGMFont() && MAIN_D_801303B8[track * 2 + 1] == getActiveBGMVariant()) {
			writePStat(PSTAT_249, i);
			MAIN_D_80134F8F = i;
			return;
		}
	}

	writePStat(PSTAT_249, 0xff);
	MAIN_D_80134F8F = 0xff;
	stopBGM();
}

void createJukeboxMenu(void)
{
	RECT rect;
	RECT origin;
	int32_t i;
	int32_t scroll;
	uint8_t flags;
	uint8_t item;

	flags = 0xf1;
	setupBoxOrigin(readPStat(0xfe), &origin);
	setRECT(&rect, -0x47, -0x62, 0xde, 0x81);
	createTextbox(1, flags, &rect, &origin, tickJukeboxMenu, renderJukeboxMenu);
	registerTextbox(1, 9, 6, 1, 0);

	if (ITEM_MENU_LEFT->isOpen == 0) {
		ITEM_MENU_LEFT->isOpen = 1;
		ITEM_MENU_LEFT->boxId = 1;
		item = readPStat(0xf9);

		for (i = 0; i < ITEM_MENU_LEFT->itemCount; i++) {
			if (item == ITEM_MENU_LEFT->buf[i * 2]) {
				goto found;
			}
		}

		i = 0;

found:
		scroll = i - ITEM_MENU_LEFT->visibleRows;
		if (scroll < 0) {
			ITEM_MENU_LEFT->topRow = 0;
			ITEM_MENU_LEFT->cursor = i;
		} else {
			ITEM_MENU_LEFT->topRow = scroll + 1;
			ITEM_MENU_LEFT->cursor = ITEM_MENU_LEFT->visibleRows - 1;
		}

		ITEM_MENU_LEFT->prevTopRow = ITEM_MENU_LEFT->topRow;
		ITEM_MENU_LEFT->prevCursor = ITEM_MENU_LEFT->cursor;

		for (i = 0; i < ITEM_MENU_LEFT->visibleRows; i++) {
			ITEM_MENU_LEFT->itemRow[i] = i + 9;
		}
	}

	updateItemMenuStrings(ITEM_MENU_LEFT, 9, 2);
}

void birdraFillTargetList(void)
{
	uint8_t *buf;
	uint8_t i;

	buf = ITEM_MENU_LEFT->buf;
	ITEM_MENU_LEFT->itemCount = 0;
	for (i = 0; i < 6; i++) {
		if (isTriggerSet(BIRDRA_TRANSPORT_TARGETS[i].trigger) != 0) {
			ITEM_MENU_LEFT->itemCount++;
			if (BIRDRA_TRANSPORT_TARGETS[i].cost <= MONEY) {
				*buf++ = i | 0x80;
				buf++;
			} else {
				*buf++ = i;
				buf++;
			}
		}
	}
}

void createBirdraTransportMenu(void)
{
	RECT rect;
	RECT origin;
	uint8_t flags;

	flags = 0xf1;
	setupBoxOrigin(readPStat(PSTAT_254), &origin);
	setRECT(&rect, -71, -100, 222, 129);
	createTextbox(1, flags, &rect, &origin, tickBirdraTransportMenu, renderBirdraTransportMenu);
	registerTextbox(1, 9, 6, 1, 0);
	initItemMenuBox(ITEM_MENU_LEFT, 1, 9);
	updateItemMenuStrings(ITEM_MENU_LEFT, 9, 3);
	SHOP_VARIABLE = 0;
}

void mojyaTradeFillItemList(void)
{
	uint8_t *buf;
	uint8_t *buf2;
	uint8_t idx;
	uint8_t item;
	uint8_t i;

	ITEM_MENU_TYPE = readPStat(PSTAT_249) * 3;
	idx = ITEM_MENU_TYPE;
	buf = ITEM_MENU_LEFT->buf;
	ITEM_MENU_LEFT->itemCount = 3;
	buf2 = ITEM_MENU_RIGHT->buf;
	ITEM_MENU_RIGHT->itemCount = 3;
	for (i = 0; i < 3; i++, idx++) {
		item = MOJYAMON_ITEMS_GIVE[idx];
		if (getItemCount(item) != 0) {
			*buf++ = item | 0x80;
			buf++;
		} else {
			*buf++ = item;
			buf++;
		}
		*buf2++ = MOJYAMON_ITEMS_GET[idx];
		buf2++;
	}
}

void createMojyaTradeMenu(void)
{
	RECT rect;
	RECT origin;
	uint8_t flags;

	flags = 0xe1;
	setupBoxOrigin(readPStat(PSTAT_254), &origin);
	setRECT(&rect, -88, -80, 223, 83);
	createTextbox(1, flags, &rect, &origin, tickMojyaTradeMenu, renderMojyaTradeMenu);
	registerTextbox(1, 9, 4, 1, 0);
	initItemMenuBox(ITEM_MENU_LEFT, 1, 0xa);
	updateMojyaTradeStrings();
}

void setMojyaItemTradedTrigger(void)
{
	int32_t trigger;

	trigger = ITEM_MENU_TYPE + (ITEM_MENU_LEFT->topRow + ITEM_MENU_LEFT->cursor) + 5;
	setTrigger(MOJYA_DAILY_FIRST + trigger - 5);
	setTrigger(trigger);
	for (trigger = 5; trigger < 0xe; trigger++) {
		if (isTriggerSet(trigger) == 0) {
			return;
		}
	}

	setTrigger(0xe);
}

void tickCardMenu(void)
{
	ItemMenuBox *box;
	RECT rect;
	int16_t *src;

	box = getItemMenuFromType();
	if (isItemMenuBoxBusy(box) != 0) {
		return;
	}

	if (UI_BOX_DATA[3].state != 0) {
		return;
	}

	if (UI_BOX_DATA[1].state != 1) {
		return;
	}

	if (isXPressedAfterDialogue() == 0) {
		return;
	}

	if (SHOP_VARIABLE != 0) {
		return;
	}

	if (isKeyDown(CONFIRM_BUTTON) && box->itemCount != 0) {
		src = &ITEM_MENU_DESCRIPTION_RECTS[ITEM_MENU_TYPE * 4];
		if (ITEM_MENU_TYPE == 3) {
			setRECT(&rect, src[0], src[1], src[2], src[3]);
			createSingleCardShopMenu(&rect);
		} else if (ITEM_MENU_TYPE == 6) {
			createMeritCardTradeDialogue();
		} else {
			setRECT(&rect, src[0], src[1], src[2], src[3]);
			createItemMenuAmountBox(&rect);
		}
	} else if (isKeyDown(CANCEL_BUTTON)) {
		if (ITEM_MENU_TYPE != 6) {
			SCRIPT_STATE_2 = 4;
		} else {
			SCRIPT_STATE_2 = 0xa;
		}
		playSound(0, 4);
	} else if (isKeyDown(0x1000) && box->itemCount != 0) {
		if (POLLED_INPUT & 8) {
			itemMenuCursorTop(box, 9, 1);
		} else {
			itemMenuCursorUp(box, 1);
		}
	} else if (isKeyDown(0x4000) && box->itemCount != 0) {
		if (POLLED_INPUT & 8) {
			itemMenuCursorBottom(box, 9, 1);
		} else {
			itemMenuCursorDown(box, 1);
		}
	}
}

void renderCardMenu(void)
{
	int16_t bx;
	int16_t by;
	ItemMenuBox *box;
	int16_t x;
	int16_t y;
	int16_t x2;
	int16_t y2;
	int16_t w;

	bx = UI_BOX_DATA[1].finalPos.x;
	by = UI_BOX_DATA[1].finalPos.y;
	renderItemMenuSprite(1, 0, bx + 8, by + 5);
	if (ITEM_MENU_TYPE != 6) {
		renderItemMenuSprite(1, 1, bx + 0x80, by + 5);
		if (ITEM_MENU_TYPE == 4) {
			renderItemMenuSprite(1, 3, bx + 0xb6, by + 5);
		}
	} else {
		renderItemMenuSprite(1, 3, bx + 0x80, by + 5);
	}
	box = getItemMenuFromType();
	renderItemMenuScrollBar(box);
	y = by + box->cursor * 0x12 + 0x11;
draw:
	w = SELECTION_CURSOR_WIDTHS[ITEM_MENU_TYPE];
	if (box->itemCount != 0) {
		renderSelectionCursor(bx + 5, y, w, 0x12, 5);
	}
	x = bx + 0x1a;
	y = by + 0x13;
	x2 = bx + 8;
	y2 = by + 0x12;
	renderItemMenuItemList(box, x, y, x2, y2, 1);
}

/* MOD (amounts): how many copies of the card under the cursor, never more than the merit cap can take */
int32_t createMeritCardTradeDialogue(void)
{
	ItemMenuBox *box;
	int32_t off;
	int32_t most;

	box = getItemMenuFromType();
	off = (box->topRow + box->cursor) * 3;
	SHOP_ITEM_TYPE = modCardRowId(box, box->topRow + box->cursor);

	if (SHOP_ITEM_TYPE != CARD_NONE && box->buf[off + 2] != 0) {
		SHOP_ITEM_PRICE = CARD_DATA[SHOP_ITEM_TYPE].meritValue;
		most = (econCap(MOD_ECON_MERIT_CAP, 32767) - MERIT + SHOP_ITEM_PRICE - 1) / SHOP_ITEM_PRICE;
		if (most > box->buf[off + 2]) {
			most = box->buf[off + 2];
		}
		if (most > 0) {
			MAX_SHOP_AMOUNT = most;
			openAmountBox(3);

			return 1;
		}
	}

	playSound(0, 0xb);

	return 0;
}

void tickItemKeeperWindow(void)
{
	ItemMenuBox *box;
	RECT rect;
	int32_t a;
	int32_t b;

	a = isItemMenuBoxBusy(ITEM_MENU_LEFT);
	b = isItemMenuBoxBusy(ITEM_MENU_RIGHT);
	if (a == 1) {
		return;
	}

	if (b == 1) {
		return;
	}

	if (UI_BOX_DATA[3].state != 0) {
		return;
	}

	if (UI_BOX_DATA[1].state != 1) {
		return;
	}

	if (UI_BOX_DATA[2].state != 1) {
		return;
	}

	if (isXPressedAfterDialogue() == 0) {
		return;
	}

	if (SCRIPT_STATE_2 != 1) {
		return;
	}

	if (MAIN_D_80134F90 == 0) {
		box = ITEM_MENU_LEFT;
	} else {
		box = ITEM_MENU_RIGHT;
	}

	if (isKeyDown(CANCEL_BUTTON)) {
		SCRIPT_STATE_2 = 6;
		playSound(0, 4);
	} else if (isKeyDown(0x8000)) {
		MAIN_D_80134F90 = 0;
		playSound(0, 2);
	} else if (isKeyDown(0x2000)) {
		MAIN_D_80134F90 = 1;
		playSound(0, 2);
	} else if (box->itemCount != 0) {
		if (isKeyDown(CONFIRM_BUTTON)) {
			keeperMoveOne();
			playSound(0, 3);
		} else if (isKeyDown(ALT_BUTTON)) {
			keeperMoveTen();
			playSound(0, 3);
		} else if (isKeyDown(0x80)) {
			keeperMoveStack();
			playSound(0, 3);
		} else if (isKeyDown(0x1000)) {
			if (POLLED_INPUT & 8) {
				itemMenuCursorMoveToTop(box);
				updateKeeperTextbox(MAIN_D_80134F90);
			} else {
				itemMenuCursorUp(box, 0);
			}
		} else if (isKeyDown(0x4000)) {
			if (POLLED_INPUT & 8) {
				itemMenuCursorMoveToBottom(box);
				updateKeeperTextbox(MAIN_D_80134F90);
			} else {
				itemMenuCursorDown(box, 0);
			}
		} else if (isKeyDown(0x800)) {
			setRECT(&rect, 5, 0x20, 0x80, 0x12);
			createItemMenuDescriptionBox(box, &rect,
			                             (uint8_t)(MAIN_D_80134F90 + 1));
			playSound(0, 3);
		}
	}
}

void renderKeeperBoxLeft(void)
{
#if !VERSION_IS(US)
	renderKeeperBox(ITEM_MENU_LEFT);
#else
	renderKeeperBox(ITEM_MENU_LEFT, 0);
#endif
}

/* Headings are drawn separately. Start Chinese header rows with a break: their
 * translated text can end before the native byte offsets used to chain list rows. */
void updateKeeperTextbox(int32_t boxIndex)
{
	if (boxIndex == 0) {
		showMapHeadTextbox(4, 0xff, 1, 0x4d5);
		TEXTBOX_DATA.box[1].writeCount--;
		TEXTBOX_LINES_PTR[MOD_LANG_IS_ZH(MOD_LANG) ? 0x240 : 0x246] = 0xd;
		TEXTBOX_LINES_PTR[MOD_LANG_IS_ZH(MOD_LANG) ? 0x3c0 : 0x3c6] = 0xd;
		updateItemMenuStrings(ITEM_MENU_LEFT, 0xa, 0);
	} else {
		showMapHeadTextbox(5, 0xff, 2, 0x4d5);
		TEXTBOX_DATA.box[2].writeCount--;
		TEXTBOX_LINES_PTR[MOD_LANG_IS_ZH(MOD_LANG) ? 0x260 : 0x266] = 0xd;
		TEXTBOX_LINES_PTR[MOD_LANG_IS_ZH(MOD_LANG) ? 0x3e0 : 0x3e6] = 0xd;
		updateItemMenuStrings(ITEM_MENU_RIGHT, 0xa, 0);
	}
}

void renderKeeperBoxRight(void)
{
#if !VERSION_IS(US)
	renderKeeperBox(ITEM_MENU_RIGHT);
#else
	renderKeeperBox(ITEM_MENU_RIGHT, 1);
#endif
}

int32_t keeperMoveOne(void)
{
	uint8_t item;
	int32_t off;
	uint8_t amount;

	if (MAIN_D_80134F90 == 0) {
		off = (ITEM_MENU_LEFT->topRow + ITEM_MENU_LEFT->cursor) * 2;
		item = ITEM_MENU_LEFT->buf[off];
		if (item == 0xff) {
			return 0;
		}

		amount = ITEM_MENU_LEFT->buf[off + 1];
		if ((amount & 0x80) == 0) {
			return 0;
		}

		if (getItemCount(item) >= econCap(MOD_ECON_STACK_CAP, 255)) {
			return 0;
		}

		*keeperCount(item) -= 1;
		giveItem(item, 1);
		itemKeeperFillItemList();
		keeperScrollLeftToItem(item);
		keeperScrollRightToItem(item);
	} else {
		off = (ITEM_MENU_RIGHT->topRow + ITEM_MENU_RIGHT->cursor) * 2;
		item = ITEM_MENU_RIGHT->buf[off];
		if (item == 0xff) {
			return 0;
		}

		amount = ITEM_MENU_RIGHT->buf[off + 1];
		if ((amount & 0x80) == 0) {
			return 0;
		}

		if (getItemCount(item) == 0) {
			return 0;
		}

		removeItem(item, 1);
		*keeperCount(item) += 1;
		itemKeeperFillItemList();
		keeperScrollRightToItem(item);
		keeperScrollLeftToItem(item);
	}

	return 1;
}

int32_t keeperMoveTen(void)
{
	uint8_t item;
	uint8_t amount;
	int32_t off;
	uint8_t count;

	if (MAIN_D_80134F90 == 0) {
		off = (ITEM_MENU_LEFT->topRow + ITEM_MENU_LEFT->cursor) * 2;
		item = ITEM_MENU_LEFT->buf[off];
		if (item == 0xff) {
			return 0;
		}

		amount = ITEM_MENU_LEFT->buf[off + 1];
		if ((amount & 0x80) == 0) {
			return 0;
		}

		amount &= 0x7f;
		if (amount < 0xa) {
			return 0;
		}

		count = getItemCount(item);
		if (count >= 0x5a) {
			return 0;
		}

		*keeperCount(item) -= 0xa;
		giveItem(item, 0xa);
		itemKeeperFillItemList();
		keeperScrollLeftToItem(item);
		keeperScrollRightToItem(item);
	} else {
		off = (ITEM_MENU_RIGHT->topRow + ITEM_MENU_RIGHT->cursor) * 2;
		item = ITEM_MENU_RIGHT->buf[off];
		if (item == 0xff) {
			return 0;
		}

		amount = ITEM_MENU_RIGHT->buf[off + 1];
		if ((amount & 0x80) == 0) {
			return 0;
		}

		amount &= 0x7f;
		if (amount < 0xa) {
			return 0;
		}

		count = *keeperCount(item);
		if (count >= 0x5a) {
			return 0;
		}

		removeItem(item, 0xa);
		*keeperCount(item) += 0xa;
		itemKeeperFillItemList();
		keeperScrollRightToItem(item);
		keeperScrollLeftToItem(item);
	}

	return 1;
}

int32_t keeperMoveStack(void)
{
	uint8_t amount;
	uint8_t item;
	int32_t off;
	uint8_t cap;

	if (MAIN_D_80134F90 == 0) {
		off = (ITEM_MENU_LEFT->topRow + ITEM_MENU_LEFT->cursor) * 2;
		item = ITEM_MENU_LEFT->buf[off];
		if (item == 0xff) {
			return 0;
		}

		amount = ITEM_MENU_LEFT->buf[off + 1];
		if ((amount & 0x80) == 0) {
			return 0;
		}

		amount &= 0x7f;
		cap = econCap(MOD_ECON_STACK_CAP, 255) - getItemCount(item);
		if (cap < amount) {
			amount = cap;
		}

		*keeperCount(item) -= amount;
		giveItem(item, amount);
		itemKeeperFillItemList();
		keeperScrollLeftToItem(item);
		keeperScrollRightToItem(item);
	} else {
		off = (ITEM_MENU_RIGHT->topRow + ITEM_MENU_RIGHT->cursor) * 2;
		item = ITEM_MENU_RIGHT->buf[off];
		if (item == 0xff) {
			return 0;
		}

		amount = ITEM_MENU_RIGHT->buf[off + 1];
		if ((amount & 0x80) == 0) {
			return 0;
		}

		amount &= 0x7f;
		cap = econCap(MOD_ECON_STACK_CAP, 255) - *keeperCount(item);
		if (cap < amount) {
			amount = cap;
		}

		removeItem(item, amount);
		*keeperCount(item) += amount;
		itemKeeperFillItemList();
		keeperScrollRightToItem(item);
		keeperScrollLeftToItem(item);
	}

	return 1;
}

void keeperScrollLeftToItem(uint8_t itemId)
{
	int32_t i;
	int32_t top;
	int32_t d;
	int32_t visible;
	int32_t cursor;
	int32_t count;

	ITEM_MENU_LEFT->prevTopRow = ITEM_MENU_LEFT->topRow;
	ITEM_MENU_LEFT->prevCursor = ITEM_MENU_LEFT->cursor;
	visible = ITEM_MENU_LEFT->visibleRows;
	top = ITEM_MENU_LEFT->topRow;
	cursor = ITEM_MENU_LEFT->cursor;
	count = ITEM_MENU_LEFT->itemCount;

	for (i = 0; i < count * 2; i += 2) {
		if (itemId == ITEM_MENU_LEFT->buf[i]) {
			i >>= 1;
			goto found;
		}
	}

	if (count == 0) {
		ITEM_MENU_LEFT->topRow = 0;
		ITEM_MENU_LEFT->cursor = 0;
		goto end;
	}

	i = top + cursor;
	if (i >= count) {
		i = count - 1;
	}

	if (top + visible >= count && top != 0) {
		ITEM_MENU_LEFT->topRow--;
		goto end;
	}

found:
	if (i >= top && i < top + visible) {
		ITEM_MENU_LEFT->cursor = i - top;
		goto end;
	}

	d = i - visible;
	if (d < 0) {
		ITEM_MENU_LEFT->topRow = 0;
		ITEM_MENU_LEFT->cursor = i;
	} else {
		ITEM_MENU_LEFT->topRow = d + 1;
		ITEM_MENU_LEFT->cursor = visible - 1;
	}

end:
	updateKeeperTextbox(0);
}

void keeperScrollRightToItem(uint8_t item)
{
	int32_t i;
	int32_t scroll;

	ITEM_MENU_RIGHT->prevTopRow = ITEM_MENU_RIGHT->topRow;
	ITEM_MENU_RIGHT->prevCursor = ITEM_MENU_RIGHT->cursor;

	for (i = 0; i < ITEM_MENU_RIGHT->itemCount * 2; i += 2) {
		if (item == ITEM_MENU_RIGHT->buf[i]) {
			i >>= 1;
			if (i >= ITEM_MENU_RIGHT->topRow && i < ITEM_MENU_RIGHT->topRow + ITEM_MENU_RIGHT->visibleRows) {
				ITEM_MENU_RIGHT->cursor = i - ITEM_MENU_RIGHT->topRow;
				break;
			}

			scroll = i - ITEM_MENU_RIGHT->visibleRows;
			if (scroll < 0) {
				ITEM_MENU_RIGHT->topRow = 0;
				ITEM_MENU_RIGHT->cursor = i;
			} else {
				ITEM_MENU_RIGHT->topRow = scroll + 1;
				ITEM_MENU_RIGHT->cursor = ITEM_MENU_RIGHT->visibleRows - 1;
			}
			break;
		}
	}

	updateKeeperTextbox(1);
}

#if !VERSION_IS(US)
void renderKeeperBox(ItemMenuBox *box)
#else
void renderKeeperBox(ItemMenuBox *box, int8_t flag)
#endif
{
	GsBOXF rect;
	int32_t x;
	int32_t clut;
#if VERSION_IS(US)
	BoxLabel label1;
	BoxLabel label2;
	int32_t color;
#endif
	int16_t y;
	uint8_t boxId;
	TextBoxData *tbox;
	int16_t bx;
	int16_t by;
	int16_t x2;

	boxId = box->boxId;
#if VERSION_IS(US)
	label1 = MAIN_D_801307B4;
	label2 = MAIN_D_801307C0;
#endif
	bx = UI_BOX_DATA[boxId].finalPos.x;
	by = UI_BOX_DATA[boxId].finalPos.y;
	renderKeeperTableBox(boxId, 4, 0x15, 0x67, 0xb);
	renderItemMenuSprite(boxId, 0, bx + 8, by + 0x17);
	renderKeeperTableBox(boxId, 0x6b, 0x15, 0x25, 0xb);
	renderItemMenuSprite(boxId, 3, bx + 0x6e, by + 0x17);
	renderItemMenuScrollBar(box);
	y = by + box->cursor * 0x12 + 0x21;
draw:
	renderSelectionCursor(bx + 5, y, 0x80, 0x12, 6 - boxId);
	tbox = &TEXTBOX_DATA.box[boxId];
	getVRAMModeCoords(tbox->vramMode, &x, &clut);
	y = 0x6c;
	y += tbox->backPage * tbox->vramRows * 12;
#if !VERSION_IS(US)
	renderString(0, bx + 0x38, by + 5, 0x24, 0xc, x, y, 6 - boxId, 1);
#else
	/* MOD (keeper titles): a title wider than its 56-60 pixel slot (Guardado, Im Besitz, In deposito...) takes the room it
	 * needs, up to 96 pixels, and stays centred over the box */
	{
		char *title = flag != 0 ? label1.s : label2.s;
		int32_t base = flag != 0 ? 0x38 : 0x3c;
		int32_t mode = fitStringMode(title, 0x60);
		int32_t w = measureStringMode(title, mode) + 2;

		color = w > base ? (w > 0x60 ? 0x60 : w) : base;
		drawStringMode(title, x, y, mode);
		renderString(0, bx + 0x2d + base / 2 - color / 2, by + 7, color, 0xc, x, y, 6 - boxId, 1);
	}
#endif
	if (MAIN_D_80134F90 == boxId - 1) {
		rect.attribute = 0x40000000;
		rect.r = rect.g = 0x80;
		rect.b = 0xff;
		rect.x = bx + 4;
		rect.y = by + 3;
		rect.w = 0x8c;
		rect.h = 0x12;
		GsSortBoxFill(&rect, ACTIVE_ORDERING_TABLE, 6 - boxId);
	}
	/* MOD (bank icons): each row gets its item's icon at the box's edge; the names shift right 12 pixels */
	x2 = bx + 0x14;
	y = by + 0x24;
	renderItemMenuItemList(box, x2, y, bx + 4, by + 0x23, 0);
}

void tickJukeboxMenu(void)
{
	uint8_t cur;
	int32_t offset;

	if (isItemMenuBoxBusy(ITEM_MENU_LEFT) != 0) {
		return;
	}

	if (UI_BOX_DATA[0].state != 1) {
		return;
	}

	if (UI_BOX_DATA[1].state != 1) {
		return;
	}

	if (isXPressedAfterDialogue() == 0) {
		return;
	}

	cur = readPStat(PSTAT_249);
	if (cur != MAIN_D_80134F8F) {
		MAIN_D_80134F8F = cur;
		stopBGM();
		playMusic(MAIN_D_801303B8[cur * 2], MAIN_D_801303B8[cur * 2 + 1]);
	}

	if (isKeyDown(CONFIRM_BUTTON)) {
		offset = (ITEM_MENU_LEFT->topRow + ITEM_MENU_LEFT->cursor) * 2;
		cur = ITEM_MENU_LEFT->buf[offset];
		writePStat(PSTAT_249, cur);
		showMapHeadTextbox(2, readPStat(PSTAT_254), 0, 0x4d6);
		SCRIPT_STATE_2 = 1;
		SCRIPT_TEXTBOX_MODE = 3;
		updateItemMenuStrings(ITEM_MENU_LEFT, 9, 2);
		playSound(0, 3);
	} else if (isKeyDown(CANCEL_BUTTON)) {
		SCRIPT_STATE_2 = 4;
		playSound(0, 4);
	} else if (isKeyDown(0x1000)) {
		if (POLLED_INPUT & 8) {
			itemMenuCursorTop(ITEM_MENU_LEFT, 9, 2);
		} else {
			itemMenuCursorUp(ITEM_MENU_LEFT, 2);
		}
	} else if (isKeyDown(0x4000)) {
		if (POLLED_INPUT & 8) {
			itemMenuCursorBottom(ITEM_MENU_LEFT, 9, 2);
		} else {
			itemMenuCursorDown(ITEM_MENU_LEFT, 2);
		}
	}
}

/* MOD (language): the jukebox's TITLE header's y in the box; the Spanish TÍTULO is 9 rows tall (the accent), 2 higher */
int16_t JUKEBOX_TITLE_Y =
#if MOD_LANG_BUILD != MOD_LANG_EN
	3;
#else
	5;
#endif

void renderJukeboxMenu(void)
{
	int16_t bx;
	int16_t by;
	int16_t y;
	int16_t x;

	bx = UI_BOX_DATA[1].finalPos.x;
	by = UI_BOX_DATA[1].finalPos.y;
	renderItemMenuSprite(1, 4, bx + 8, by + 5);
	renderItemMenuSprite(1, 5, bx + 0x26, by + JUKEBOX_TITLE_Y);
	renderItemMenuScrollBar(ITEM_MENU_LEFT);
	y = by + ITEM_MENU_LEFT->cursor * 0x12 + 0x11;
draw:
	renderSelectionCursor(bx + 5, y, 0xca, 0x12, 5);
	x = bx + 8;
	y = by + 0x13;
	renderItemMenuItemList(ITEM_MENU_LEFT, x, y, 0, 0, 2);
}

void tickBirdraTransportMenu(void)
{
	uint8_t item;
	int32_t offset;

	if (isItemMenuBoxBusy(ITEM_MENU_LEFT) != 0) {
		return;
	}

	if (UI_BOX_DATA[0].state != 1) {
		return;
	}

	if (UI_BOX_DATA[1].state != 1) {
		return;
	}

	if (isXPressedAfterDialogue() == 0) {
		return;
	}

	if (SHOP_VARIABLE != 0) {
		return;
	}

	if (isKeyDown(CONFIRM_BUTTON)) {
		offset = (ITEM_MENU_LEFT->topRow + ITEM_MENU_LEFT->cursor) * 2;
		item = ITEM_MENU_LEFT->buf[offset];
		if ((item & 0x80) != 0) {
			showMapHeadTextbox(6, readPStat(PSTAT_254), 0, 0x4d6);
			SHOP_VARIABLE = BIRDRA_TRANSPORT_TARGETS[item & 0x7f].cost;
			SCRIPT_STATE_2 = 1;
			SCRIPT_NEXT_STATE_2 = 4;
			SCRIPT_TEXTBOX_MODE = 1;
			playSound(0, 3);
		} else {
			playSound(0, 0xb);
		}
	} else if (isKeyDown(CANCEL_BUTTON)) {
		SCRIPT_STATE_2 = 6;
		playSound(0, 4);
	} else if (isKeyDown(0x1000)) {
		if (POLLED_INPUT & 8) {
			itemMenuCursorTop(ITEM_MENU_LEFT, 9, 3);
		} else {
			itemMenuCursorUp(ITEM_MENU_LEFT, 3);
		}
	} else if (isKeyDown(0x4000)) {
		if (POLLED_INPUT & 8) {
			itemMenuCursorBottom(ITEM_MENU_LEFT, 9, 3);
		} else {
			itemMenuCursorDown(ITEM_MENU_LEFT, 3);
		}
	}
}

void renderBirdraTransportMenu(void)
{
	int16_t bx;
	int16_t by;
	int16_t y;
	int16_t x;

	bx = UI_BOX_DATA[1].finalPos.x;
	by = UI_BOX_DATA[1].finalPos.y;
	renderItemMenuSprite(1, 6, bx + 8, by + 5);
	renderItemMenuSprite(1, 2, bx + 0xa2, by + 5);
	renderItemMenuScrollBar(ITEM_MENU_LEFT);
	y = by + ITEM_MENU_LEFT->cursor * 0x12 + 0x11;
draw:
	renderSelectionCursor(bx + 5, y, 0xca, 0x12, 5);
	x = bx + 8;
	y = by + 0x13;
	renderItemMenuItemList(ITEM_MENU_LEFT, x, y, 0, 0, 2);
}

void tickMojyaTradeMenu(void)
{
	uint8_t item;
	int32_t offset;

	if (isItemMenuBoxBusy(ITEM_MENU_LEFT) != 0) {
		return;
	}

	if (UI_BOX_DATA[0].state != 1) {
		return;
	}

	if (UI_BOX_DATA[1].state != 1) {
		return;
	}

	if (isXPressedAfterDialogue() == 0) {
		return;
	}

	if (readPStat(PSTAT_249) != 0xff) {
		return;
	}

	if (isKeyDown(CONFIRM_BUTTON)) {
		offset = (ITEM_MENU_LEFT->topRow + ITEM_MENU_LEFT->cursor) * 2;
		item = ITEM_MENU_LEFT->buf[offset];
		if ((item & 0x80) != 0) {
			writePStat(PSTAT_249, (item & 0x7f));
			SCRIPT_STATE_2 = 4; /* MOD (amounts): no question and no amount box, the exchange is always one (was a Yes / No) */
			playSound(0, 3);
		} else {
			playSound(0, 0xb);
		}
	} else if (isKeyDown(CANCEL_BUTTON)) {
		SCRIPT_STATE_2 = 6;
		playSound(0, 4);
	} else if (isKeyDown(0x1000)) {
		if (POLLED_INPUT & 8) {
			itemMenuCursorMoveToTop(ITEM_MENU_LEFT);
			updateMojyaTradeStrings();
		} else {
			itemMenuCursorUp(ITEM_MENU_LEFT, 4);
		}
	} else if (isKeyDown(0x4000)) {
		if (POLLED_INPUT & 8) {
			itemMenuCursorMoveToBottom(ITEM_MENU_LEFT);
			updateMojyaTradeStrings();
		} else {
			itemMenuCursorDown(ITEM_MENU_LEFT, 4);
		}
	}
}

void renderMojyaTradeMenu(void)
{
	uint32_t x;
	int32_t clut;
	int16_t bx;
	int16_t by;
	int16_t y;
	int16_t x2;
	uint8_t id;
	TextBoxData *box;

	id = ITEM_MENU_LEFT->boxId;
	bx = UI_BOX_DATA[1].finalPos.x;
	by = UI_BOX_DATA[1].finalPos.y;
	renderHorizontalLine(1, 4, 0x15, 0xd7);
	box = &TEXTBOX_DATA.box[id];
	getVRAMModeCoords(box->vramMode, (int32_t *)&x, &clut);
	y = 0x6c;
	y += box->backPage * box->vramRows * 12;
#if !VERSION_IS(US)
	renderString(0, bx + 0x14, by + 5, 0x3c, 0xc, x, y, 5, 1);
	renderString(0, bx + 0x7a, by + 5, 0x3c, 0xc, x + 0x3c, y, 5, 1);
#else
	DRAW_STRING_PIECES(MAIN_D_801307CC, x, y, 0, 0x42);
	renderString(0, bx + 0x14, by + 5, 0x42, 0xc, x, y, 5, 1);
	renderString(0, bx + 0x7a, by + 5, 0x4e, 0xc, x + 0x42, y, 5, 1);
#endif
	y = by + ITEM_MENU_LEFT->cursor * 0x12 + 0x19;
draw:
	renderSelectionCursor(bx + 5, y, 0xd4, 0x12, 5);
	x2 = bx + 8;
	y = by + 0x1b;
	renderItemMenuItemList(ITEM_MENU_LEFT, x2, y, 0, 0, 2);
}

void updateMojyaTradeStrings(void)
{
	showMapHeadTextbox(0xf, 0xff, 1, 0x4d6);

	--TEXTBOX_DATA.box[1].writeCount;
	TEXTBOX_LINES_PTR[MOD_LANG_IS_ZH(MOD_LANG) ? 0x240 : 0x254] = 0xd;
	TEXTBOX_LINES_PTR[MOD_LANG_IS_ZH(MOD_LANG) ? 0x340 : 0x354] = 0xd;

	updateItemMenuStrings(ITEM_MENU_LEFT, 0xa, 4);
}

void setupNewGameDialogueBox(void)
{
	int32_t i;
	RECT rect2;
	RECT rect1;
	DVECTOR screenPos;
	uint8_t flags;

	flags = 0x81;
#if VERSION_IS(US)
	DRAW_STRING2_IS_FIXED_WIDTH = 0;
#endif
	for (i = 2; i < 10; i++) {
		if (ENTITY_TABLE[i]->type == 0x75) {
			getEntityScreenPos(ENTITY_TABLE[i], 1, &screenPos);
		}
	}

	setRECT(&rect1, screenPos.vx, screenPos.vy, 10, 10);
	setRECT(&rect2, -130, -78, 262, 59);
	createTextbox(0, flags, &rect2, &rect1, tickScriptDialogueBox, renderScriptDialogueBox);
	registerTextbox(0, 0, 4, 1, 0);
}

void showNewGameDialogue(int32_t textId, uint16_t nextState)
{
	showMapHeadTextbox(textId, 0xfe, 0, 0x4d6);

	SCRIPT_STATE_2 = 1;
	SCRIPT_NEXT_STATE_2 = nextState;
	SCRIPT_TEXTBOX_MODE = 1;
}

void showNewGameSelection(int32_t textId, uint16_t nextState)
{
	int32_t sel = 0;

	showMapheadSelection(textId, 0xfe, 2, &sel, 0x4d6);

	SCRIPT_STATE_2 = 1;
	SCRIPT_NEXT_STATE_2 = nextState;
	SCRIPT_TEXTBOX_MODE = 2;
}

#if FONT_SWITCH
/* MOD (language): the original cells of a label's first `n` bytes as drawString2Pieces counts them (a space: the cell of
 * the glyph before it, `*space`) */
static int32_t namingLabelCells(const char *s, int32_t n, int32_t *space)
{
	const char *end;
	int32_t cells;
	uint16_t glyph;
	uint8_t ch;

	end = s + n;
	cells = 0;
	while (s < end && *s != '\0') {
		ch = *s++;
		if (isAsciiEncoded((char *)&ch) != 0) {
			glyph = swapShortBytes(ch == '\'' ? 0x8175 : ch == '"' ? 0x8176 : convertAsciiToJis(ch));
		} else {
			glyph = ch + ((uint8_t)*s++ << 8);
		}
		if (glyph != 0x4081) {
			*space = glyphCell(glyph);
		}
		cells += *space;
	}
	return cells;
}

/*
 * MOD (language): the label row's pieces and crops from the words of the language shown. fillNamingMenuStrings writes
 * the title, the three page keys and NAMING_BUTTONS (Back's word, then "OK") into one row; each word starts where the
 * one before ended in the original's cells, so its piece starts there and its crop is as wide as its cells. Fixed
 * offsets made for one language's words cut another's in the wrong places ("NomeAB", "agarOK").
 */
static void layoutNamingLabels(void)
{
	int32_t cells[6];
	int32_t space;
	int32_t back;
	int32_t pos;
	int32_t k;

	space = 0xc;
	back = strlen(NAMING_BUTTONS);
	back = back >= 2 ? back - 2 : back;
	cells[0] = namingLabelCells(NAMING_TITLE, 0x40, &space);
	for (k = 0; k < NAMING_PAGES; k++) {
		cells[k + 1] = namingLabelCells(NAMING_PAGE_LABELS[k], 0x40, &space);
	}
	cells[4] = namingLabelCells(NAMING_BUTTONS, back, &space);
	cells[5] = namingLabelCells(NAMING_BUTTONS + back, 0x40, &space);
	pos = 0;
	for (k = 0; k < 6; k++) {
		NAMING_LABEL_PIECES[k] = pos & ~3;
		NAMING_CTRL_BOXES[k * 3 + 2] = cells[k];
		pos += cells[k];
	}
}
#endif

void setupNameSelectorBox(void)
{
	int32_t i;
	uint8_t flags;
	RECT rect2;
	RECT rect1;
	DVECTOR screenPos;

#if VERSION_IS(US)
	DRAW_STRING2_IS_FIXED_WIDTH = 1;
#endif
	if ((NAMING_BOX_FLAG & 2) == 0) {
		flags = 0xc1;
	} else {
		flags = 0xe1;
	}

	for (i = 2; i < 10; i++) {
		if (ENTITY_TABLE[i]->type == 0x75) {
			getEntityScreenPos(ENTITY_TABLE[i], 1, &screenPos);
		}
	}

	setRECT(&rect1, screenPos.vx, screenPos.vy, 10, 10);
	setRECT(&rect2, -145, -91, 290, 138);
	createTextbox(1, flags, &rect2, &rect1, tickNamingBox, renderNamingBox);
#if FONT_SWITCH
	/* MOD (language): the label row in pieces when the language's words are wider than its cells */
	if (NAMING_LABEL_PIECES[0] != PIECES_END) {
		layoutNamingLabels();
		textboxRowPieces(1, 0, NAMING_LABEL_PIECES);
	}
#endif
	registerTextbox(1, 1, 7, 1, 0);

	SHOP_AMOUNT = 0;
	NAMING_SELECTOR = 0;
	fillNamingMenuStrings();
}

void setupNameDisplayBox(void)
{
	int32_t i;
	uint8_t flags;
	RECT rect2;
	RECT rect1;
	DVECTOR screenPos;

	if ((NAMING_BOX_FLAG & 2) == 0) {
		flags = 0xc1;
	} else {
		flags = 0xe1;
	}

	for (i = 2; i < 10; i++) {
		if (ENTITY_TABLE[i]->type == 0x75) {
			getEntityScreenPos(ENTITY_TABLE[i], 1, &screenPos);
		}
	}

	setRECT(&rect1, screenPos.vx, screenPos.vy, 10, 10);
	setRECT(&rect2, -145, 60, 149, 42);
	createTextbox(2, flags, &rect2, &rect1, 0, renderNameDisplayBox);
	registerTextbox(2, 0, 1, 0, 0);

	NAMING_CURRENT_LETTER = strlen(NAMING_BUFFER) >> 1;
	if (NAMING_CURRENT_LETTER == 6) {
		--NAMING_CURRENT_LETTER;
	}

	updateNamingPreview();
}

void tickNamingBox(void)
{
	int16_t col;
	int16_t row;
	char *str;
	char **rows;
	int16_t idx;
	uint16_t special;
	uint8_t hi;
	uint8_t lo;

	if (flipTextboxPage(1) != 0) {
		return;
	}
	if (UI_BOX_DATA[1].state != 1) {
		return;
	}
	if (UI_BOX_DATA[2].state != 1) {
		return;
	}
	if (isXPressedAfterDialogue() == 0) {
		return;
	}
	row = NAMING_SELECTOR / 5;
	col = NAMING_SELECTOR % 5;
	special = NAMING_SELECTOR & 0x7fff;
	if (isKeyDown(0x80)) {
		NAMING_BUFFER[0] = 0;
		NAMING_CURRENT_LETTER = 0;
		updateNamingPreview();
		playSound(0, 3);
		return;
	}
	if (isKeyDown(CONFIRM_BUTTON)) {
		if ((NAMING_SELECTOR & 0x8000) == 0) {
			if (row < 9) {
				rows = NAMING_CHAR_PAGES[SHOP_AMOUNT * 2];
			} else {
				row -= 9;
				rows = NAMING_CHAR_PAGES[SHOP_AMOUNT * 2 + 1];
			}
			str = rows[row];
			col *= 2;
			hi = str[col + 0];
			lo = str[col + 1];
			if (hi == 0x81 && lo == 0x40 && NAMING_CURRENT_LETTER == 0) {
				playSound(0, 0xb);
				return;
			}
			idx = NAMING_CURRENT_LETTER * 2;
			NAMING_BUFFER[idx + 0] = hi;
			NAMING_BUFFER[idx + 1] = lo;
			NAMING_BUFFER[idx + 2] = 0;
			if (NAMING_CURRENT_LETTER != 5) {
				NAMING_CURRENT_LETTER++;
			}
			updateNamingPreview();
			if (NAMING_BUFFER[10] != 0 && NAMING_CURRENT_LETTER == 5) {
				NAMING_SELECTOR = 0x8000 | NAMING_OK;
			}
			playSound(0, 3);
			return;
		}
		switch (special) {
		case 0: /* MOD (language): the US has the page keys too */
		case 1:
		case 2:
			SHOP_AMOUNT = special;
			fillNamingMenuStrings();
			playSound(0, 3);
			break;
		case NAMING_DELETE:
			namingDeleteLast();
			break;
		case NAMING_OK:
			if (NAMING_BUFFER[0] == 0 && (NAMING_BOX_FLAG & 1) == 0) {
				playSound(0, 0xb);
				return;
			}
			if (NAMING_BUFFER[0] != 0) { /* MOD (optional name): the partner's may be left empty */
				terminateNamingBuffer();
			}
			playSound(0, 3);
			SCRIPT_STATE_2 = 0x15;
			break;
		}
	} else if (isKeyDown(ALT_BUTTON)) {
		NAMING_SELECTOR = 0x8000;
		playSound(0, 2);
	} else if (isKeyDown(CANCEL_BUTTON)) {
		namingDeleteLast();
	} else if (isKeyDown(0x800)) {
		NAMING_SELECTOR = 0x8000 | NAMING_OK;
		playSound(0, 2);
#if VERSION_IS(US)
	} else if (isKeyDown(0x4) || isKeyDown(0x8)) {
		/* MOD (language): L1 / R1 turn the keyboard's page */
		SHOP_AMOUNT = (SHOP_AMOUNT + (isKeyDown(0x8) ? 1 : NAMING_PAGES - 1)) % NAMING_PAGES;
		fillNamingMenuStrings();
		playSound(0, 3);
#endif
	} else if (isKeyDown(0x8000)) {
		namingSelectionLeft(col, row, special);
	} else if (isKeyDown(0x2000)) {
		namingSelectionRight(col, row, special);
	} else if (isKeyDown(0x1000)) {
		namingSelectionUp(col, row);
	} else if (isKeyDown(0x4000)) {
		namingSelectionDown(col, row);
	}
}

GARBAGE(renderNamingBox, 16);

void renderNamingBox(void)
{
	TextBoxData *box;
	int32_t k;
	int32_t i;
	int16_t bx;
	int16_t by;
	int16_t x;
	int16_t y;
	int16_t texY;
	int16_t ty;
	int16_t *lbl;
	int16_t texX;
	int32_t j;

	renderSelectionBox();
	bx = UI_BOX_DATA[1].finalPos.x;
	by = UI_BOX_DATA[1].finalPos.y;
	box = &TEXTBOX_DATA.box[1];
	texY = box->backPage * box->vramRows * 12;
	texY += box->vramRow * 12;
	texX = 0;
	lbl = NAMING_CTRL_BOXES;
	for (j = 0; j < NAMING_LABELS; j++, lbl += 3) {
		renderString(0, bx + lbl[0], by + lbl[1], lbl[2], 12, texX, texY, 5, 1);
		texX += lbl[2];
	}
	if (NAMING_BUFFER[0] == 0 && (NAMING_BOX_FLAG & 1) == 0) { /* MOD (optional name): the partner's OK is never grey */
		ty = 0xd;
	} else {
		ty = 0;
	}
	renderString(ty, bx + lbl[0], by + lbl[1], lbl[2], 12, texX, texY, 5, 1);
	y = by + 6;
	ty = texY + 12;
	for (i = 0; i < 3; i++, ty += 12) {
		texX = 0;
		for (j = 0; j < 3; j++, y += 14) {
			x = bx + 0x4e;
			for (k = 0; k < 5; k++, x += 18, texX += 12) {
				renderString(0, x, y, 12, 12, texX, ty, 5, 1);
			}
		}
	}
	y = by + 6;
	for (i = 0; i < 3; i++, ty += 12) {
		texX = 0;
		for (j = 0; j < 3; j++, y += 14) {
			x = bx + 0xbe;
			for (k = 0; k < 5; k++, x += 18, texX += 12) {
				renderString(0, x, y, 12, 12, texX, ty, 5, 1);
			}
		}
	}
}

void fillNamingMenuStrings(void)
{
	uint8_t *buf;
	char **table;
	int32_t j;
	uint32_t len;
	int32_t page;
	int32_t row;
	TextBoxData *box;
	uint8_t *line;

	box = &TEXTBOX_DATA.box[1];
	buf = TEXTBOX_LINES_PTR + box->vramRow * 64;
	buf = (uint8_t *)((uint32_t)buf + (box->backPage ^ 1) * box->vramRows * 64);
	line = buf;
	*buf++ = 1;
	*buf++ = 7;
	strcpy(buf, NAMING_TITLE);
	len = strlen(NAMING_TITLE);
	buf += len;
#if VERSION_IS(US)
	/* MOD (language): the page keys, the current one in the highlight colour */
	for (row = 0; row < NAMING_PAGES; row++) {
		*buf++ = 1;
		*buf++ = row == SHOP_AMOUNT ? 6 : 1;
		strcpy(buf, NAMING_PAGE_LABELS[row]);
		buf += strlen(NAMING_PAGE_LABELS[row]);
	}
#endif
	*buf++ = 1;
	*buf++ = 1;
	strcpy(buf, NAMING_BUTTONS);
	len = strlen(NAMING_BUTTONS);
	buf += len;
	*buf++ = 0xd;
	*buf++ = 0;
	line += 0x40;
	page = SHOP_AMOUNT * 2;
	for (row = 0; row < 2; row++) {
		table = NAMING_CHAR_PAGES[page + row];
		for (j = 0; j < 9; j += 3) {
			buf = line + row * 0xc0 + (j / 3) * 64;
			strcpy(buf, table[j]);
			len = strlen(table[j]);
			buf += len;
			strcpy(buf, table[j + 1]);
			len = strlen(table[j + 1]);
			buf += len;
			strcpy(buf, table[j + 2]);
			len = strlen(table[j + 2]);
			buf += len;
			*buf++ = 0xd;
			*buf++ = 0;
		}
	}
	buf -= 2;
	*buf = 0;
	box->pageReady = 1;
	box->writeCount++;
}

void updateNamingPreview(void)
{
	uint8_t *out;
	int32_t len;

	out = TEXTBOX_LINES_PTR;
	*out++ = 1;
	*out++ = 1;

	if ((NAMING_BOX_FLAG & 1) == 0) {
		strcpy(out, NAMING_PROMPT_TAMER);
		len = strlen(NAMING_PROMPT_TAMER);
	} else {
		strcpy(out, NAMING_PROMPT_DIGIMON);
#if !VERSION_IS(US)
		len = strlen(NAMING_PROMPT_DIGIMON);
#else
		len = strlen((int32_t)MAIN_D_801345F4 + 1);
#endif
	}

	out += len;
	strcpy(out, NAMING_BUFFER);
	len = strlen(NAMING_BUFFER);
	out += len;
	out = padWithSpaces(out, 6, len);
	terminateString(out, 1);
	out = TEXTBOX_LINES_PTR;
#if !VERSION_IS(US)
	drawString2(out, 0, 0);
#else
	drawString2(out, 0, 0, 1);
#endif
}

void namingDeleteLast(void)
{
	if (NAMING_BUFFER[0] != 0) {
		if (NAMING_CURRENT_LETTER == 0) {
			NAMING_BUFFER[0] = 0;
		} else {
#if !VERSION_IS(US)
			NAMING_BUFFER[NAMING_CURRENT_LETTER * 2] = 0;
			NAMING_CURRENT_LETTER--;
#else
			NAMING_CURRENT_LETTER--;
			NAMING_BUFFER[NAMING_CURRENT_LETTER * 2] = 0;
#endif
		}

		updateNamingPreview();
		playSound(0, 3);
	}
}

void terminateNamingBuffer(void)
{
	int32_t pos;

	for (pos = 0; pos < 0xc; pos += 2) {
		if (NAMING_BUFFER[pos + 2] == 0) {
			break;
		}
	}

	while (pos != 0) {
		if ((uint8_t)NAMING_BUFFER[pos] != 0x81) {
			break;
		}

		if ((uint8_t)NAMING_BUFFER[pos + 1] != 0x40) {
			break;
		}

		pos -= 2;
	}

	NAMING_BUFFER[pos + 2] = 0;
}

void namingSelectionLeft(int16_t col, int16_t row, int16_t specialIdx)
{
	if ((NAMING_SELECTOR & 0x8000) == 0) {
		if (row < 9) {
			if (col == 0) {
				NAMING_SELECTOR = NAMING_ROLLOVER_CHARS[row];
			} else {
				--col;
				NAMING_SELECTOR = col + (row * 5);
			}
		} else {
			if (col == 0) {
				row -= 9;
				col = 4;
			} else {
				--col;
			}

			NAMING_SELECTOR = col + (row * 5);
		}
	} else {
		NAMING_SELECTOR = NAMING_ROLLOVER_CTRL[specialIdx] + 0x31;
	}

	playSound(0, 2);
}

void namingSelectionRight(int16_t col, int16_t row, int16_t specialIdx)
{
	if ((NAMING_SELECTOR & 0x8000) == 0) {
		if (row < 9) {
			if (col == 4) {
				row += 9;
				col = 0;
			} else {
				++col;
			}

			NAMING_SELECTOR = col + (row * 5);
		} else if (col == 4) {
			NAMING_SELECTOR = NAMING_ROLLOVER_CHARS[row - 9];
		} else {
			++col;
			NAMING_SELECTOR = col + (row * 5);
		}
	} else {
		NAMING_SELECTOR = NAMING_ROLLOVER_CTRL[specialIdx];
	}

	playSound(0, 2);
}

void namingSelectionUp(int16_t column, int16_t row)
{
	if ((NAMING_SELECTOR & 0x8000) == 0) {
		if (row < 9) {
			if (row == 0) {
				row = 8;
			} else {
				--row;
			}
		} else if (row == 9) {
			row = 17;
		} else {
			--row;
		}

		NAMING_SELECTOR = column + row * 5;
	} else if (NAMING_SELECTOR == 0x8000) {
		NAMING_SELECTOR = 0x8000 | NAMING_OK;
	} else {
		--NAMING_SELECTOR;
	}

	playSound(0, 2);
}

void namingSelectionDown(int16_t column, int16_t row)
{
	if ((NAMING_SELECTOR & 0x8000) == 0) {
		if (row < 9) {
			if (row == 8) {
				row = 0;
			} else {
				++row;
			}
		} else if (row == 0x11) {
			row = 9;
		} else {
			++row;
		}

		NAMING_SELECTOR = column + row * 5;
	} else if (NAMING_SELECTOR == (0x8000 | NAMING_OK)) {
		NAMING_SELECTOR = 0x8000;
	} else {
		++NAMING_SELECTOR;
	}

	playSound(0, 2);
}

void renderSelectionBox(void)
{
	GsOT_TAG *tag;
	SelectionBoxUVData u0;
	SelectionBoxUVData u1;
	SelectionBoxUVData v0;
	SelectionBoxUVData v1;
	SelectionBoxOffsetData xOffset;
	SelectionBoxOffsetData yOffset;
	SelectionBoxOffsetData width;
	SelectionBoxOffsetData height;
	SelectionBoxOffsetData altXOffset;
	SelectionBoxOffsetData altWidth;
	uint32_t idx;
	int16_t bx;
	int16_t by;
	int16_t baseX;
	uint16_t tpage;
	uint16_t clut;
	POLY_FT4 *prim;
	int32_t i;
	int16_t baseY;

	tpage = GetTPage(0, 0, 896, 448);
	clut = GetClut(256, 508);
	u0 = NAMING_U02;
	u1 = NAMING_U13;
	v0 = NAMING_V01;
	v1 = NAMING_V23;
	xOffset = NAMING_CTRL_X;
	yOffset = NAMING_Y;
	width = NAMING_CTRL_WIDTH;
	height = NAMING_HEIGHT;
	altXOffset = NAMING_CHAR_X;
	altWidth = NAMING_CHAR_WIDTH;

	bx = UI_BOX_DATA[1].finalPos.x;
	by = UI_BOX_DATA[1].finalPos.y;

	if ((NAMING_SELECTOR & 0x8000) == 0) {
		baseY = NAMING_SELECTOR / 5;
		baseX = NAMING_SELECTOR % 5;

		if (baseY < 9) {
			baseX = (bx + (baseX * 18)) + 0x4a;
			baseY = (by + (baseY * 14)) + 2;
		} else {
			baseX = (bx + (baseX * 18)) + 0xba;
			baseY = (by + ((baseY - 9) * 14)) + 2;
		}
	} else {
		idx = ((NAMING_SELECTOR & 0x7fff) * 3) + 3;
		baseX = (bx + NAMING_CTRL_BOXES[idx]) - 4;
#if !VERSION_IS(US)
		baseY = (by + NAMING_CTRL_BOXES[idx + 1]) - 4;
#else
		baseY = (by + (&NAMING_CTRL_BOXES[1])[idx]) - 4;
#endif
	}

	tag = ACTIVE_ORDERING_TABLE->org;

	for (i = 0; i < 8; i++) {
		prim = (POLY_FT4 *)GsGetWorkBase();
		SetPolyFT4(prim);
		setUV4(prim, u0.data[i], v0.data[i], u1.data[i], v0.data[i], u0.data[i], v1.data[i], u1.data[i], v1.data[i]);

		if ((NAMING_SELECTOR & 0x8000) == 0) {
			setPosDataPolyFT4(prim, baseX + xOffset.data[i], baseY + yOffset.data[i], width.data[i], height.data[i]);
		} else {
			setPosDataPolyFT4(prim, baseX + altXOffset.data[i], baseY + yOffset.data[i], altWidth.data[i], height.data[i]);
		}

		setRGB0(prim, 0x80, 0x80, 0x80);
		prim->tpage = tpage;
		prim->clut = clut;
		AddPrim(&tag[5], prim);
		prim++;
		GsSetWorkBase((PACKET *)prim);
	}
}

void renderNameDisplayBox(void)
{
	int16_t x;
	int16_t y;
	int16_t sx;
	int16_t v;
	int16_t i;
	int16_t y6;

	x = UI_BOX_DATA[2].finalPos.x;
	y = UI_BOX_DATA[2].finalPos.y;
	sx = x + 7;
	y6 = y + 6;
	if ((NAMING_BOX_FLAG & 1) == 0) {
		v = 0x48;
	} else {
		v = 0x54;
	}
	renderString(0, sx, y6, v, 0xc, 0, 0, 4, 1);
	sx = x + 0x3a;
	y6 = y + 0x14;
	for (i = 0; i < 6; i++, sx += 0xe, v += 0xc) {
		renderString(0, sx, y6, 0xc, 0xc, v, 0, 4, 1);
	}
#if !VERSION_IS(US)
	renderNamingUnderscore(2, NAMING_CURRENT_LETTER * 0xe + 0x3b, 0x22, 0xc);
#else
	renderNamingUnderscore(2, NAMING_CURRENT_LETTER * 0xc + 4, 0x10, 0xc);
#endif
}

void renderNamingUnderscore(uint8_t boxId, int16_t x, int16_t y, int16_t w)
{
	uint32_t color;

	x += UI_BOX_DATA[boxId].finalPos.x;
	y += UI_BOX_DATA[boxId].finalPos.y;
	boxId = 6 - boxId;
	color = 0x20202;
	drawLine2P(color, x, y, (x + w) - 1, y, boxId, 0);
	y++;
	color = 0x10c0c0;
	drawLine2P(color, x, y, (x + w) - 1, y, boxId, 0);
	y++;
	color = 0x20202;
	drawLine2P(color, x, y, (x + w) - 1, y, boxId, 0);
}

/*
 * MOD (amounts): how many, asked in an amount box drawn like the shop's (box 3, script_common.c): UP / DOWN one,
 * by ten with ALT, round from 1 to the most (modAmountStep), □ the most, CONFIRM_BUTTON (✕) takes it, CANCEL_BUTTON (△) none.
 *   (1 was Mojyamon's trades; they are one a day and no longer ask)
 *   2, card packs (rollCardPack): "Card pack", the price, the amount and what they cost; ✕ goes to case 9, △ to 8
 *   3, cards for merit and 4, items for merit (openMeritShop): as 2 with the card or the item; ✕ goes to case 8 or 0xc,
 *      △ back to the list, which stays open behind the box
 *   5, the meat farm's food (buyFarmFood): as 4; ✕ goes to case 9, △ to 8
 * The text is one row (ITEM_MENU_SUB_TEXTBOX_LINE: the dialogue box's spare page), in columns: the name at 0, the price at
 * 0x60, the amount at 0x9c and the cost at 0xb4 (as the shop's).
 */
static uint8_t AMOUNT_KIND;
static const uint8_t AMOUNT_CONFIRM_STATE[] = { 0, 0, 9, 8, 0xc, 9 };
static const uint8_t AMOUNT_CANCEL_STATE[] = { 0, 0, 8, 1, 1, 8 };

static uint8_t *amountName(uint8_t *out, char *name)
{
	int32_t code;

	code = textFitCode(name, ITEM_FIELD_W);
	if (code != 1) {
		*out++ = code;
		*out++ = 0xff;
	}
	strcpy(out, name);

	return out + strlen(name);
}

static void amountBoxString(void)
{
	uint8_t *out;

	out = TEXTBOX_LINES_PTR + (ITEM_MENU_SUB_TEXTBOX_LINE << 6);
	if (AMOUNT_KIND == 2) {
		out = amountName(out, isTriggerSet(TRIGGER_CARD_MACHINE) ? STR_CARD_ONE : STR_CARD_PACK);
	} else if (AMOUNT_KIND == 3) {
		out = amountName(out, DIGIMON_NAME(CARD_DATA[SHOP_ITEM_TYPE].digimonId));
	} else {
		out = amountName(out, ITEM_NAME(SHOP_ITEM_TYPE));
	}
	*out++ = 0x18;
	*out++ = 0;
	out = intToStringSJIS(out, SHOP_ITEM_PRICE, 5, 0);
	*out++ = 0x19;
	*out++ = 0;
	out = intToStringSJIS(out, SHOP_AMOUNT, 2, 0);
	*out++ = 0x1a;
	*out++ = 0;
	out = intToStringSJIS(out, SHOP_ITEM_PRICE * SHOP_AMOUNT, 6, 0);
	*out++ = 0;
	*out = 0;
	TEXTBOX_DATA.box[3].pageReady = 1;
	TEXTBOX_DATA.box[3].writeCount++;
}

static void tickAmountBox(void)
{
	if (UI_BOX_DATA[3].state != 1) {
		return;
	}

	if (isXPressedAfterDialogue() == 0) {
		return;
	}

	if (modAmountStep() != 0) {
		amountBoxString();
		return;
	}

	if (isKeyDown(0x80)) {
		SHOP_AMOUNT = MAX_SHOP_AMOUNT;
		playSound(0, 2);
		amountBoxString();
		return;
	}

	if (isKeyDown(CONFIRM_BUTTON)) {
		SCRIPT_STATE_2 = AMOUNT_CONFIRM_STATE[AMOUNT_KIND];
		playSound(0, 3);
	} else if (isKeyDown(CANCEL_BUTTON)) {
		SCRIPT_STATE_2 = AMOUNT_CANCEL_STATE[AMOUNT_KIND];
		playSound(0, 4);
	} else {
		return;
	}
	triggerBoxCloseFlag(3);
}

static void renderAmountBox(void)
{
	int16_t x;
	int16_t y;
	int16_t v;

	x = UI_BOX_DATA[3].finalPos.x;
	y = UI_BOX_DATA[3].finalPos.y;
	v = TEXTBOX_DATA.box[3].vramRow * 12;
	renderHorizontalLine(3, 4, 0x17, 0x7a);
	renderInsetWithoutBox(3, 0x55, 0x2a, 0x1a, 0xe);
	renderString(0, x + 0x1a, y + 7, 0x60, 0xc, 0, v, 3, 1);
	renderHorizontalLine(3, 0xc, 0x3c, 0x6a);
	if (AMOUNT_KIND == 2) {
		renderCardSprite(0, x + 10, y + 7, 3);
	} else if (AMOUNT_KIND == 3) {
		renderCardSprite(CARD_DATA[SHOP_ITEM_TYPE].spriteId, x + 10, y + 7, 3);
	} else {
		renderItemSprite(SHOP_ITEM_TYPE, x + 8, y + 5, 3);
	}
	renderString(0, x + 0x4a, y + 0x1b, 0x3c, 0xc, 0x60, v, 3, 1);
	renderString(0, x + 0x59, y + 0x2b, 0x18, 0xc, 0x9c, v, 3, 1);
	renderString(0, x + 0x40, y + 0x41, 0x48, 0xc, 0xb4, v, 3, 1);
}

void openAmountBox(int32_t kind)
{
	RECT rect;
	RECT origin;

	AMOUNT_KIND = kind;
	SHOP_AMOUNT = 1;
	NAMING_CURRENT_LETTER = 1;
	setInputRepeatMask(0x5000);
	/* the trade's question changes the dialogue box's page, so its row is past the list's (9..16 with both pages) */
	updateItemMenuSubTextboxLine();
	setupBoxOrigin(readPStat(PSTAT_254), &origin);
	setRECT(&rect, -0x41, -0x2a, 0x82, 0x53);
	createTextbox(3, 0xc1, &rect, &origin, tickAmountBox, renderAmountBox);
	registerTextbox(3, ITEM_MENU_SUB_TEXTBOX_LINE, 1, 0, 0);
	amountBoxString();
	playSound(0, 3);
}

/*
 * MOD (amounts): what a purchase of packs gave, all at once: every card a row (the card list's: rarity, name, colour 7
 * and NEW when it was not in the collection before the purchase, how many came), the rarest first; a head with how
 * many cards and how many new. The first rows come in one by one with a sound (a new card's is brighter), ✕ or △ shows
 * them all; then UP / DOWN scroll, the card under the cursor shown at the left at half size (its picture, CARD.ALL,
 * read as the Player screen's card list reads it, loadCardImage, to VRAM 576,256, free on the field; but into the
 * end of TEXTURE_BUFFER, whose start holds the list, allocateArray's), turning over as
 * it comes, and ✕ or △ closes (rollCardPack's case 10). The cards are counted into the
 * collection as the original's dialogue boxes count them (showCardTextbox: up to MOD_ECON_CARD_MAX copies).
 */
uint8_t MOD_PACK_RESULTS;
static uint8_t PACK_SHOWN;
static uint8_t PACK_TICK;
static uint16_t PACK_ART;  /* the card whose picture is shown (0xffff none) */
static uint8_t PACK_FLIP; /* 0..4: the picture turns over as it comes */
static uint8_t PACK_HEAD_W; /* the head's width in pixels */
extern char MAIN_D_80123E78[]; /* "\\CARD\\CARD.ALL" */
extern uint32_t ARRAY_SECTION_OFFSET;
int32_t readFileSectors(char *path, void *buffer, int32_t offset, int32_t sectors);
extern uint16_t MOD_CARD_ART[64];
static uint8_t PACK_ART_OK; /* PACK_ART's picture reached VRAM: never draw what did not */
static char PACK_CARD2_PATH[] = "\\CARD\\CARD2.ALL"; /* an array: a literal can land in an uncounted .rodata.*.str1.4 */

/*
 * The picture of card id into VRAM (576,256, CLUT 448,511) as modLoadCardImage's file and
 * sectors, read through whatever TEXTURE_BUFFER holds free above the array stack, a few
 * sectors at a time: the list and other menus' arrays below it can leave less than its
 * 14 sectors free, and the old one-piece load then left the last card seen on screen.
 * Pixel rows go up two at a time so every upload starts word-aligned (a row is 150 bytes).
 */
static int32_t loadPackArt(int32_t id)
{
	char *path;
	uint8_t *buf;
	uint32_t *head;
	RECT rect;
	int32_t first, room, sec, n, row, rows, rowBytes, pix, at;

	if ((uint32_t)id >= NUM_CARDS) return 0;
	if (id >= 1 && id <= 64 && MOD_OPT_NEW_CARDS && MOD_CARD_ART[id - 1] != 0xffff)
		id = MOD_CARD_ART[id - 1] + 66;
	path = id < 66 ? MAIN_D_80123E78 : PACK_CARD2_PATH;
	first = (id < 66 ? id : id - 66) * 14;
	room = ((int32_t)TEXTURE_BUFFER_SIZE - (int32_t)ARRAY_SECTION_OFFSET) / 0x800;
	if (room < 2) return 0;
	if (room > 14) room = 14;
	buf = TEXTURE_BUFFER + TEXTURE_BUFFER_SIZE - room * 0x800;

	readFileSectors(path, buf, first, room);
	head = (uint32_t *)buf;
	if (head[0] != 0x10 || (head[1] & 8) == 0) return 0; /* a CLUT TIM */
	pix = 8 + head[2];                                    /* the pixel block */
	if (pix + 12 > room * 0x800) return 0;
	DrawSync(0);
	LoadImage((RECT *)(buf + 12), (uint32_t *)(buf + 20));
	rect = *(RECT *)(buf + pix + 4);
	rowBytes = rect.w * 2;
	pix += 12;
	rows = rect.h;
	sec = 0;
	for (row = 0; row < rows; row += n) {
		at = pix + row * rowBytes;
		if (at + 2 * rowBytes > (sec + room) * 0x800) {
			sec = at / 0x800;
			if (sec + room > 14) sec = 14 - room;
			DrawSync(0);
			readFileSectors(path, buf, first + sec, room);
		}
		n = ((sec + room) * 0x800 - at) / rowBytes;
		n &= ~1;
		if (n > rows - row) n = rows - row;
		if (n <= 0) return 0;
		rect.h = n;
		DrawSync(0);
		LoadImage(&rect, (uint32_t *)(buf + at - sec * 0x800));
		rect.y += n;
	}
	DrawSync(0);
	return 1;
}

static void tickPackResults(void)
{
	ItemMenuBox *box;

	box = ITEM_MENU_LEFT;
	if (UI_BOX_DATA[1].state != 1 || isItemMenuBoxBusy(box) != 0) {
		return;
	}

	if (PACK_SHOWN < box->itemCount && PACK_SHOWN < box->visibleRows) {
		if (isKeyDown(CONFIRM_BUTTON | CANCEL_BUTTON)) {
			PACK_SHOWN = 0xff;
		} else if (++PACK_TICK >= 4) {
			PACK_TICK = 0;
			playSound(0, (box->buf[PACK_SHOWN * 3 + 2] & 0x80) ? 3 : 2);
			PACK_SHOWN++;
		}
		return;
	}
	PACK_SHOWN = 0xff;
	if (modCardRowId(box, box->topRow + box->cursor) != PACK_ART) {
		PACK_ART = modCardRowId(box, box->topRow + box->cursor);
		PACK_ART_OK = loadPackArt(PACK_ART);
		PACK_FLIP = 0;
	} else if (PACK_FLIP < 4) {
		PACK_FLIP++;
	}

	if (isKeyDown(CONFIRM_BUTTON | CANCEL_BUTTON)) {
		triggerBoxCloseFlag(1);
		playSound(0, 4);
		SCRIPT_STATE_2 = 10;
	} else if (isKeyDown(0x1000)) {
		itemMenuCursorUp(box, 1);
	} else if (isKeyDown(0x4000)) {
		itemMenuCursorDown(box, 1);
	}
}

static void renderPackResults(void)
{
	ItemMenuBox *box;
	TextBoxData *text;
	int32_t u;
	int32_t w;
	int16_t v;
	int16_t bx;
	int16_t by;
	uint16_t count;

	box = ITEM_MENU_LEFT;
	text = &TEXTBOX_DATA.box[1];
	bx = UI_BOX_DATA[1].finalPos.x;
	by = UI_BOX_DATA[1].finalPos.y;
	getVRAMModeCoords(text->vramMode, &u, &w);
	v = (9 + text->backPage * text->vramRows) * 12;
	renderString(0, bx + (0xde - PACK_HEAD_W) / 2, by + 7, PACK_HEAD_W, 0xc, u, v, 5, 1); /* the head centred */
	renderHorizontalLine(1, 4, 0x15, 0xd7); /* under it, clear of the letters and of the cursor (0x19) */
	renderItemMenuScrollBar(box);
	count = box->itemCount;
	if (PACK_SHOWN < count) {
		box->itemCount = PACK_SHOWN;
	} else {
		renderSelectionCursor(bx + 5, by + box->cursor * 0x12 + 0x19, 0xca, 0x12, 5);
	}
	renderItemMenuItemList(box, bx + 0x1a, by + 0x1b, bx + 8, by + 0x1a, 1);
	box->itemCount = count;

	if (PACK_ART != CARD_NONE && PACK_ART_OK && UI_BOX_DATA[1].state == 1) {
		POLY_FT4 *prim;

		w = (75 * PACK_FLIP + 2) / 4;
		prim = (POLY_FT4 *)GsGetWorkBase();
		SetPolyFT4(prim);
		setRGB0(prim, 0x80, 0x80, 0x80);
		prim->tpage = GetTPage(1, 0, 576, 256);
		prim->clut = GetClut(448, 511);
		setUVDataPolyFT4(prim, 0, 0, 150, 180);
		setPosDataPolyFT4(prim, bx - 0x50 + (75 - w) / 2, by + 0x14, w, 90);
		AddPrim(ACTIVE_ORDERING_TABLE->org + 5, prim++);
		GsSetWorkBase((PACKET *)prim);
	}
}

static void openPackResults(void)
{
	RECT rect;
	RECT origin;
	uint8_t *got;
	uint8_t *out;
	int32_t i;
	int32_t r;
	int32_t n;
	int32_t fresh;
	int32_t per;

	/* the list first: the arrays are a stack (allocateArray), got is freed above it */
	/* At most 99 three-card packs: keep the list below the image staging area. */
	allocateItemMenuBox(&ITEM_MENU_LEFT, 99 * 3 * 3, 5, 0xd2, 0x1c, 6, 0x56);
	got = (uint8_t *)allocateArray(NUM_CARDS * 2);   /* how many came, the copies before */
	for (i = 0; i < NUM_CARDS; i++) {
		got[i] = 0;
		got[NUM_CARDS + i] = getCardAmount(i);
	}
	per = isTriggerSet(TRIGGER_CARD_MACHINE) ? 1 : 3; /* cards a unit: the machine's one, a pack's three */
	for (i = SHOP_AMOUNT * per; i > 0; i--) {
		r = rollCard();
		if (r == CARD_NONE) continue;
		if (got[r] < 99) {
			got[r]++;
		}
		n = getCardAmount(r);
		if (n < econAmt(MOD_ECON_CARD_MAX)) {
			setCardAmount(r, n + 1);
		}
	}

	out = ITEM_MENU_LEFT->buf;
	fresh = 0;
	for (r = 0; r < 5; r++) {
		for (i = 0; i < NUM_CARDS; i++) {
			if (got[i] != 0 && CARD_DATA[i].spriteId == r) {
				n = got[NUM_CARDS + i] == 0;
				fresh += n;
				*out++ = i;
				*out++ = i >> 8;
				*out++ = got[i] | (n << 7);
			}
		}
	}
	freeArray((uint32_t *)got);
	ITEM_MENU_LEFT->itemCount = (out - ITEM_MENU_LEFT->buf) / 3;

	/* the head: row 9 of both pages, the box's first, before the rows of cards (drawn from it on, a row ends at 0xd) */
	for (r = 9; r < 9 + 2 * 6; r += 6) {
		out = TEXTBOX_LINES_PTR + (r << 6);
		out = intToStringSJIS(out, SHOP_AMOUNT * per, 3, 1);
		strcpy(out, STR_PACK_CARDS);
		out += strlen(STR_PACK_CARDS);
		out = intToStringSJIS(out, fresh, 2, 1);
		strcpy(out, STR_PACK_NEW);
		out += strlen(STR_PACK_NEW);
		*out = 0;
		/* the row is drawn by drawString2: with the original font its spaces are 8 pixels, not the glyph's 4 ("6 nova") */
		PACK_HEAD_W = measureString2((char *)TEXTBOX_LINES_PTR + (r << 6));
		*out = 0xd;
	}

	MOD_PACK_RESULTS = 1;
	ITEM_MENU_TYPE = 4;
	PACK_SHOWN = 0;
	PACK_TICK = 0;
	PACK_ART = CARD_NONE;
	PACK_ART_OK = 0;
	triggerBoxCloseFlag(0);
	setInputRepeatMask(0x5000);
	setupBoxOrigin(readPStat(PSTAT_254), &origin);
	setRECT(&rect, -0x44, -0x40, 0xde, 0x7a);
	createTextbox(1, 0xe1, &rect, &origin, tickPackResults, renderPackResults);
	registerTextbox(1, 9, 6, 1, 0);
	initItemMenuBox(ITEM_MENU_LEFT, 1, 0xa);
	updateItemMenuStrings(ITEM_MENU_LEFT, 0xa, 1);
}
