/*
 * MOD (options): what the title menu's OPTIONS change (main_menu.c draws and runs the menu; docs/mods/options.md).
 *
 * JAPANESE CONTROLS. The Japanese disc's code differs from the US one in three masks only (input.h): ○ confirms, ×
 * cancels, △ is the third button; whatever the code tests by its bit (△ opening the field menu) is the same on both.
 * With the option on, input.h's CONFIRM_BUTTON, CANCEL_BUTTON and ALT_BUTTON read MOD_OPT_BUTTONS and are the
 * Japanese disc's, so every screen answers as on that disc.
 * The text follows: the font draws each button glyph as the button that now does its job (modButtonGlyph, font.c), so
 * "×Select △Cancel" reads "○Select ×Cancel" without a text of its own; a △ painted green ({color 5}, the fishing help's
 * "submenu, under △") is the field menu's button and stays. A button glyph the text paints in its button's colour
 * (× cyan 6, △ green 5, ○ orange 10) takes the colour of the button it now is (modButtonColor). The dialogue box's
 * button (SYSTEM_W.TIM, three 16x12 frames pressing it, drawn by renderUIBox) is made a ○
 * from the disc's own frames: the cross is painted over with the button's face and a ring drawn where it was, in the
 * red of the PlayStation's ○ (its own CLUT, modButtonClut).
 *
 * DIGITAL CLOCK. The hour as HH:MM in the game's outlined digits under the clock (patch 0166, renderDigitalClock in clock.c), on or off.
 *
 * NEW STATUS BARS. The field's happiness and discipline bars as patches 0162-0164 draw them (one fill, red below the
 * midpoint, green from it, on a grey track), or off, as the original drew them (renderStatusBars, partner_impl.c).
 *
 * LANGUAGE. English or Spanish (docs/mods/language.md). The executable is built in both languages with every string
 * padded to the longer of its two texts, so the two builds differ only in those bytes: the disc carries the other
 * language's as runs (address, bytes; tools/langpatch.py), written over the strings when the language changes. The
 * files that have a copy in the language (the script text, textures with words in them, overlays) are read from it
 * (modLangFile); the script text is read again and FI_INFO.TIM uploaded again at once, ETCTIM.BIN is loaded
 * after the title anyway.
 *
 * MAP SIGNS. The signs painted in the map backgrounds in the language (the disc's copies of the .TFS files) or as the
 * disc has them (some still in Japanese).
 *
 * EXTENDED STORY. The story with the mods built onto the disc (new places, the city's new residents) or the original
 * one: the files the mods change are read from their copies as the original story has them (modStoryFile); the script
 * text is read again at once, the maps when they are next entered. A disc built without a story mod has no copies and
 * no choice.
 *
 * DIFFICULTY. EASY doubles the damage the partner deals and halves the damage it takes in the battles and tournaments
 * (MOD_DIFF_DAMAGE, applied by BTL_calculateDamage and STD_calculateDamage, and to the poison); NORMAL is the original.
 *
 * QUICK BATTLE START. A field battle starts the moment it is triggered: the BATTLE letters and the bubbles over who
 * joins and who flees run over the fight instead of holding it, BTL_REL is read ahead in the world and the rest loads
 * while the fight runs (btl.c, docs/mods/features/quick-battle-start.md); OFF is the original start.
 */
#include <dw/mod_options.h>
#include <dw/species.h>
#include <dw/mod_fps.h>
#include <dw/mod_font.h>
#include <lang_base.h>
#include <dw/main.h>
#include <string.h>
#include <dw/file_table.h>
#include <dw/file.h>
#include <dw/chinese.h>
#include <dw/species.h>
#include <libapi.h>

#include "common.h"

extern uint8_t COLORCODE_LOWBITS; /* font.c: the text's colour */

int32_t MOD_OPT_CHEATS = 0;
int32_t MOD_OPT_SHORTCUTS = 0;
int32_t MOD_OPT_FULL_FINISHER = 0;
int32_t MOD_OPT_BUTTONS = MOD_BUTTONS_US;
int32_t MOD_OPT_EVO_GUIDE = 1;
int32_t MOD_OPT_NEW_DIGIMON = 1;
int32_t MOD_OPT_NEW_CARDS = 1;
int16_t MOD_SWAP_FROM;
int16_t MOD_SWAP_TO;

int32_t modSpeciesAllowed(int32_t type)
{
	return MOD_OPT_NEW_DIGIMON || isVanillaSpecies(type);
}
int32_t MOD_OPT_TOUCHED = 0;
int32_t MOD_LANG = MOD_LANG_BASE;
int32_t MOD_OPT_SIGNS = 1;
int32_t MOD_OPT_STORY = 1;
int32_t MOD_OPT_DIFFICULTY = MOD_DIFF_NORMAL;
int32_t MOD_OPT_QUICK_BATTLE = 1;
int32_t MOD_OPT_WALK_ROOKIE = 0; /* WALK AS ROOKIE: the field shows the partner's Rookie, a fight its real form; OFF by default */
int32_t MOD_OPT_STRENGTH = 1; /* DANGER ALERT: a mark above each wild Digimon in the field (mod_strength.c), ON */
int32_t MOD_OPT_WILD_EVO = 1; /* WILD EVOLVE: wild Digimon can evolve mid-battle (battle_main.c weInit), ON */
int32_t MOD_OPT_WEATHER = 1; /* WEATHER: rain, storm, blizzard, mist and sandstorm on the outdoor screens (overworld.c modWeatherOf), ON */
int32_t MOD_OPT_DAMAGE_COLORS = 1; /* DAMAGE COLORS: type advantage colours the damage number (entity_text.c), ON */
int32_t MOD_STORY_ARRIVE = 0;

/* the colour the text draws a button glyph in (the US disc's: × cyan, △ green, ○ orange); -1 = not a button */
static int32_t buttonColor(uint16_t code)
{
	switch (code) {
	case 0x81A2:
		return 6;
	case 0x817E:
		return 5;
	case 0x819B:
		return 10;
	}
	return -1;
}

int32_t modButtonColor(uint16_t code, int32_t color)
{
	if (MOD_OPT_BUTTONS == MOD_BUTTONS_JP && color == buttonColor(code)) {
		return buttonColor(modButtonGlyph(code));
	}
	return color;
}

uint16_t modButtonGlyph(uint16_t code)
{
	if (MOD_OPT_BUTTONS != MOD_BUTTONS_JP) {
		return code;
	}
	if (code == 0x817E && COLORCODE_LOWBITS == 5) {
		return code; /* a green △: the field menu's button, △ on both discs */
	}
	switch (code) {
	case 0x81A2: /* × confirms: ○ */
		return 0x819B;
	case 0x817E: /* △ cancels: × */
		return 0x81A2;
	case 0x819B: /* ○, the third button: △ */
		return 0x817E;
	}
	return code;
}

/*
 * The button frames: u 0x4C, v 0xB7 of the UI texture page (320, 0), 4 bpp, CLUT (96, 500); in SYSTEM_W.TIM (at
 * (320, 128)) VRAM words 19..30, rows 55..66. The US disc draws a × there (index 0xC its light blue, 0xD its dark blue,
 * a 6x5 box in each frame), the Japanese disc a ○ (a flat 8x5 ellipse in its oranges 7, 0xE, 0xF); 3 is the face.
 * The other button is made from the disc's frames: the disc's ink painted over with the face and ours drawn where it
 * was, in indices 0xC and 0xD of a CLUT of our own (the frames' one with those two made our colours): on the US disc a
 * red ○ ring, on the Japanese disc a blue ×. The base (which button the disc draws) is told by the frames themselves.
 */
#define FRAMES_X	19	/* VRAM words from the TIM's left edge */
#define FRAMES_Y	55	/* rows from its top */
#define FRAMES_WORDS	12	/* 3 frames of 16 texels */
#define FRAMES_ROWS	12
#define INK_LIGHT	0xC
#define INK_DARK	0xD
#define FACE		0x3
#define FRAMES_CLUT_Y	12	/* CLUT (96, 500): row 12 of the TIM's 16 */
/*
 * Our button's CLUT lives in the page's filler (u 0x80..0xBF of v 0xE6, all index 15: nothing draws it) at VRAM
 * (352, 230); with the disc's button shown the filler is put back.
 */
#define MADE_CLUT_X	352
#define MADE_CLUT_Y	230
#define RING_LIGHT	0x359F	/* (248, 96, 104) */
#define RING_DARK	0x1CD4	/* (160, 48, 56) */
#define CROSS_LIGHT	0x7ECE	/* (112, 176, 248) */
#define CROSS_DARK	0x6988	/* (64, 96, 208) */

static uint16_t FRAMES_DISC[FRAMES_ROWS * FRAMES_WORDS];
static uint16_t FRAMES_MADE[FRAMES_ROWS * FRAMES_WORDS];
static int32_t FRAMES_READY = 0;
static int32_t FRAMES_BASE = MOD_BUTTONS_US; /* the layout whose button the disc draws (MOD_BUTTONS_JP: a ○) */
static uint16_t MADE_CLUT[16];
static uint16_t MADE_CLUT_FILLER[16];

/* our buttons, 6x5 in the place of the disc's: L light, D dark, . the face */
static const char RING[5][7] = {
	".DLLD.",
	"DL..LD",
	"L....L",
	"DL..LD",
	".DLLD.",
};
static const char CROSS[5][7] = {
	"LD..DL",
	".LDDL.",
	"..LL..",
	".LDDL.",
	"LD..DL",
};

static int32_t texel(uint16_t *f, int32_t x, int32_t y)
{
	return (f[y * FRAMES_WORDS + x / 4] >> (4 * (x & 3))) & 0xF;
}

static void setTexel(uint16_t *f, int32_t x, int32_t y, int32_t c)
{
	uint16_t *w = &f[y * FRAMES_WORDS + x / 4];

	*w = (*w & ~(0xF << (4 * (x & 3)))) | (c << (4 * (x & 3)));
}

/* the disc's ink in a frame: the US × (0xC, 0xD) or, with `jp`, the Japanese ○ (7, 0xE, 0xF) */
static int32_t isInk(int32_t c, int32_t jp)
{
	return jp ? c == 0x7 || c == 0xE || c == 0xF : c == INK_LIGHT || c == INK_DARK;
}

/*
 * Which button the frames `f` draw: MOD_BUTTONS_US (a 6x5 × in each frame), MOD_BUTTONS_JP (an 8x5 ○ in each), -1
 * neither. With `made`, FRAMES_MADE becomes the frames with the other button: the ink painted over with the face and
 * ours drawn in its place (the ○ ring where the × was, the × in the middle of the ○'s 8 columns).
 */
static int32_t framesButton(uint16_t *f, int32_t made)
{
	int32_t jp, frame, x, y, c, x0, y0, x1, y1;

	for (jp = 0; jp < 2; jp++) {
		for (x = 0; x < FRAMES_ROWS * FRAMES_WORDS; x++) {
			FRAMES_MADE[x] = f[x];
		}
		for (frame = 0; frame < 3; frame++) {
			x0 = y0 = 99;
			x1 = y1 = -1;
			for (y = 0; y < FRAMES_ROWS; y++) {
				for (x = frame * 16; x < frame * 16 + 16; x++) {
					c = texel(FRAMES_MADE, x, y);
					if (isInk(c, jp)) {
						setTexel(FRAMES_MADE, x, y, FACE);
						x0 = x < x0 ? x : x0;
						y0 = y < y0 ? y : y0;
						x1 = x > x1 ? x : x1;
						y1 = y > y1 ? y : y1;
					} else if (isInk(c, !jp)) {
						break;
					}
				}
				if (x < frame * 16 + 16) {
					break;
				}
			}
			if (y < FRAMES_ROWS || x1 - x0 != (jp ? 7 : 5) || y1 - y0 != 4) {
				break;
			}
			for (y = 0; made && y < 5; y++) {
				for (x = 0; x < 6; x++) {
					c = jp ? CROSS[y][x] : RING[y][x];
					if (c != '.') {
						setTexel(FRAMES_MADE, x0 + jp + x, y0 + y, c == 'L' ? INK_LIGHT : INK_DARK);
					}
				}
			}
		}
		if (frame == 3) {
			return jp ? MOD_BUTTONS_JP : MOD_BUTTONS_US;
		}
	}
	return -1;
}

/* the frames of SYSTEM_W's TIM `img` (at (320, 128)) into `f`; 0 when `img` is not that TIM */
static int32_t takeFrames(GsIMAGE *img, uint16_t *f)
{
	uint16_t *src;
	int32_t x, y;

	if (img->px != 320 || img->py != 128 || (img->pmode & 7) != 0 || img->pw < FRAMES_X + FRAMES_WORDS ||
	    img->ph < FRAMES_Y + FRAMES_ROWS) {
		return 0;
	}
	src = (uint16_t *)img->pixel;
	for (y = 0; y < FRAMES_ROWS; y++) {
		for (x = 0; x < FRAMES_WORDS; x++) {
			f[y * FRAMES_WORDS + x] = src[(FRAMES_Y + y) * img->pw + FRAMES_X + x];
		}
	}
	return 1;
}

/* the disc's button or ours: ours when the layout is not the one whose button the disc draws */
static int32_t madeShown(void)
{
	return FRAMES_READY && MOD_OPT_BUTTONS != FRAMES_BASE;
}

static void uploadFrames(void)
{
	RECT rect;

	if (!FRAMES_READY) {
		return;
	}
	setRECT(&rect, 320 + FRAMES_X, 128 + FRAMES_Y, FRAMES_WORDS, FRAMES_ROWS);
	LoadImage(&rect, (u_long *)(madeShown() ? FRAMES_MADE : FRAMES_DISC));
	setRECT(&rect, MADE_CLUT_X, MADE_CLUT_Y, 16, 1);
	LoadImage(&rect, (u_long *)(madeShown() ? MADE_CLUT : MADE_CLUT_FILLER));
}

uint16_t modButtonClut(void)
{
	if (madeShown()) {
		return GetClut(MADE_CLUT_X, MADE_CLUT_Y);
	}
	return GetClut(96, 500);
}

void modButtonsTimLoaded(GsIMAGE *img)
{
	uint16_t *src;
	int32_t x;

	if (!takeFrames(img, FRAMES_DISC)) {
		return;
	}
	src = (uint16_t *)img->pixel;
	FRAMES_READY = 0;
	if (img->cw < 16 || img->ch <= FRAMES_CLUT_Y || ((img->pmode >> 3) & 1) == 0) {
		return;
	}
	for (x = 0; x < 16; x++) {
		MADE_CLUT[x] = ((uint16_t *)img->clut)[FRAMES_CLUT_Y * img->cw + x];
		MADE_CLUT_FILLER[x] = src[(MADE_CLUT_Y - 128) * img->pw + (MADE_CLUT_X - 320) + x];
	}
	FRAMES_BASE = framesButton(FRAMES_DISC, 1);
	MADE_CLUT[INK_LIGHT] = FRAMES_BASE == MOD_BUTTONS_JP ? CROSS_LIGHT : RING_LIGHT;
	MADE_CLUT[INK_DARK] = FRAMES_BASE == MOD_BUTTONS_JP ? CROSS_DARK : RING_DARK;
	FRAMES_READY = FRAMES_BASE >= 0;
	if (madeShown()) {
		uploadFrames();
	}
}

/*
 * At boot, before the saved options (modBootOptions): the disc's own button tells the base. A Japanese disc (its ○ in
 * SYSTEM_W.TIM) starts with JAPANESE CONTROLS on; a save's options still win (modCardOptions, a Continue).
 */
void modButtonsBoot(void)
{
	GsIMAGE img;

	static char path[] = "\\ETCDAT\\SYSTEM_W.TIM";

	readFile(path, GENERAL_BUFFER);
	GsGetTimInfo((u_long *)GENERAL_BUFFER + 1, &img);
	if (takeFrames(&img, FRAMES_DISC) && framesButton(FRAMES_DISC, 0) == MOD_BUTTONS_JP) {
		MOD_OPT_BUTTONS = MOD_BUTTONS_JP;
	}
}

void modSetButtons(int32_t layout)
{
	MOD_OPT_BUTTONS = layout == MOD_BUTTONS_JP ? MOD_BUTTONS_JP : MOD_BUTTONS_US;
	uploadFrames();
}

/* MOD (language): the disc has the file (its FILE_OFFSET_TABLE entry got a sector: build-disc.py wrote it) */
int32_t modFileOnDisc(char *name)
{
    FileEntry *entry = findFileEntry(name);
    return entry && entry->sector;
}

/*
 * MOD (language): a file's copy in the language, and a map background's (.TFS, and the .MAP whose sprites cover a sign)
 * with its signs translated (the Spanish copy also has them in Spanish; MAP SIGNS ORIGINAL reads the disc's .TFS), from
 * the table tools/build-full.sh writes (LANG_FILES: the name, its Spanish copy, its copy with English signs); the file
 * itself when the disc has no such copy. A row is the name's FNV-1a hash and the copies' rows in the language file
 * slot (LANG_SLOT, file_table_us.c: the active language's copies, written with the language), from
 * tools/gen_lang_files.py, which refuses a hash two names of the disc share.
 */
typedef struct __attribute__((packed)) {
	uint32_t hash : 24;
	uint16_t copy;
	uint16_t original; /* Spanish, English signs: a row of LANG_SLOT, 0xFFFF none */
} LangFileRow;
_Static_assert(sizeof(LangFileRow) == 7, "language routes use seven bytes");

static LangFileRow LANG_FILE_TABLE[] = {
#include <lang_files.h>
	{ 0, 0xFFFF, 0xFFFF },
};

static char MOD_LANG_NAME[FILE_NAME_MAX + 1]; /* the copy's name, ended (an entry's has no NUL at 12 letters) */


char *modLangFile(char *name)
{
	LangFileRow *row;
	uint32_t hash;
	int32_t tfs;
	int32_t copy;
	int32_t digit;
	uint32_t key;

	hash = fileNameHash(name);
	for (row = LANG_FILE_TABLE; row->hash; row++) {
		if (row->hash != hash) {
			continue;
		}
		tfs = strlen(name) > 4 && (!strcmp(name + strlen(name) - 4, ".TFS") || !strcmp(name + strlen(name) - 4, ".MAP")); /* a background or its sprites */
		if (tfs && !MOD_OPT_SIGNS) {
			return name;
		}
		copy = !MOD_OPT_STORY && row->original != 0xFFFF ? row->original : row->copy;
		if (copy == 0xFFFF || (uint32_t)copy >= LANG_SLOT.count || (!tfs && MOD_LANG == MOD_LANG_EN)) {
			return name;
		}
        key = LANG_SLOT.entries[copy].nameHash;
        MOD_LANG_NAME[0] = '@';
        for (digit = 0; digit < 8; digit++) MOD_LANG_NAME[digit+1] = "0123456789ABCDEF"[(key >> (28-digit*4)) & 15];
        MOD_LANG_NAME[9] = 0;
		return LANG_SLOT.entries[copy].sector != 0 ? MOD_LANG_NAME : name;
	}
	return name;
}

/*
 * MOD (story): a file's copy as the original story has it, with EXTENDED STORY off: the same name with its first letter
 * an underscore (_G.SCN for DG.SCN, _AYO03.MAP for MAYO03.MAP; tools/dws/variants.py names them), when the disc has it.
 * A rule, not a table: a hundred copies would cost the executable's heap their rows and names. lookupFileTable looks
 * the language's copy up first, and the copy of a language's copy follows the same rule (LE012.TFS, _E012.TFS): the
 * original story in Spanish needs no language rows of its own.
 */
static char MOD_STORY_NAME[16];

char *modStoryFile(char *name)
{
	if (MOD_OPT_STORY || name[0] == '@' || name[0] == '\0' || strlen(name) >= sizeof(MOD_STORY_NAME)) {
		return name;
	}
	strcpy(MOD_STORY_NAME, name);
	MOD_STORY_NAME[0] = '_';
	return modFileOnDisc(MOD_STORY_NAME) ? MOD_STORY_NAME : name;
}

int32_t modStoryChoice(void)
{
	return modFileOnDisc("_G.SCN");
}

/* MOD (language): the patch that turns the executable's strings into each language */
static char LANG_PATCH_FILE[] = "LANGEN.BIN";
static char *langPatchFile(int32_t lang)
{
    static const char codes[] = "ENESPTFRDEITJACAZHIDZT";
    LANG_PATCH_FILE[4] = codes[lang * 2];
    LANG_PATCH_FILE[5] = codes[lang * 2 + 1];
    return LANG_PATCH_FILE;
}

uint32_t MOD_LANGUAGE_AVAILABLE;
int32_t modLanguageAt(int32_t index)
{
    int32_t lang;
    if (MOD_LANGUAGE_AVAILABLE == 0) {
        for (lang = 0; lang < MOD_LANGS; lang++) {
            if (lang == MOD_LANG || modFileOnDisc(langPatchFile(lang))) MOD_LANGUAGE_AVAILABLE |= 1u << lang;
        }
    }
    for (lang = 0; lang < MOD_LANGS; lang++) {
        if ((MOD_LANGUAGE_AVAILABLE & (1u << lang)) && index-- == 0) return lang;
    }
    return -1;
}

int32_t modLanguageCount(void)
{
    int32_t count = 0;
    while (modLanguageAt(count) >= 0) count++;
    return count;
}

extern char MAIN_D_8012CE64[]; /* main.c: "\\ETCDAT\\FI_INFO.TIM" */
void tickFileReadQueue(int32_t unused);
int32_t isFileReadQueueBusy(void);
int32_t readFile(char *path, void *buffer);
int32_t loadTIMFile(char *path, void *buffer);
void modFontScriptsChanged(void);
void loadMenuOverlay(void); /* main_menu.c */

void modSetLanguage(int32_t lang)
{
	uint32_t *run;
	uint32_t count;
	uint32_t len;

	lang = lang >= 0 && lang < MOD_LANGS ? lang : MOD_LANG_EN;
	if (lang == MOD_LANG || !modFileOnDisc(langPatchFile(lang))) { /* a disc in one language: no choice */
		return;
	}
	while (isFileReadQueueBusy()) {
		tickFileReadQueue(0);
	}
	DrawSync(0);
    if (MOD_LANG_IS_ZH(lang)) {
        if (!modProbeRam()) return;
        /* One Chinese to the other: the next container replaces the names, so a partner named after its species
         * takes the Latin name first, and zhStart gives it the new script's name (the font also comes back). */
        if (MOD_LANG_IS_ZH(MOD_LANG)) {
            MOD_FONT = zhPreviousFont();
            MOD_LANG = MOD_LANG_EN;
        }
        readFileSectors(langPatchFile(lang), (void *)ZH_BASE, 0, ZH_PREFIX_SIZE / 2048);
        run = (uint32_t *)ZH_BASE;
        if (run[0] != ZH_MAGIC || run[1] != 1 || run[2] != ZH_PREFIX_SIZE) return;
        count = 0x811C9DC5;
        for (len = 32; len < ZH_PREFIX_SIZE; len++) count = (count ^ ((uint8_t *)run)[len]) * 0x01000193;
        if (count != run[7]) return;
        FlushCache();
        if (!zhStart(lang)) return;
    } else {
	readFile(langPatchFile(lang), GENERAL_BUFFER); /* free at the title: the next loads put their own files there */
	run = (uint32_t *)GENERAL_BUFFER;
	if (run[0] != 0x504C5744) { /* "DWLP" */
		return;
	}
	count = run[1];
	run += 2;
	while (count-- > 0) {
		len = run[1];
		memcpy((void *)run[0], &run[2], len);
		run += 2 + (len + 3) / 4;
	}
	}
    if (MOD_LANG_IS_ZH(MOD_LANG) && !MOD_LANG_IS_ZH(lang)) MOD_FONT = zhPreviousFont();
	MOD_LANG = lang;
    if (MOD_LANG_IS_ZH(lang)) MOD_FONT = MOD_FONT_NEW;
	/*
	 * the title's and the card menus' own strings (NEW GAME, the slots, Yes / No...) are MENU_REL's, read in the
	 * language it had then: read it again, in the new language's copy (modLangFile), or the menus stay in the old one
	 * while the executable's cuts of them (YES_NO_PIECES, YES_NO_CROPS) are already the new one's ("Yes N" / "o").
	 * Every caller runs from MENU_REL (the language picker, OPTIONS, the options read from the card or a save), so
	 * that is the overlay at OVL_MENU_BASE. The copies differ only in their strings (tools/langpatch.py overlay checks
	 * the code), so the code that called this is read again byte for byte; its data are constant but the lab's text
	 * (mod_lab.c), which nothing holds across a language change.
	 */
	loadMenuOverlay();
	modFontScriptsChanged(); /* the script text of the language */
	loadTIMFile(MAIN_D_8012CE64, GENERAL_BUFFER); /* the triangle menu's labels */
}

void modSetSigns(int32_t translated)
{
	MOD_OPT_SIGNS = translated != 0; /* the next map reads its background */
}

/* MOD (story): EXTENDED STORY on or off; the script text of that story is read again (the maps when entered) */
void modSetStory(int32_t extended)
{
	extended = extended != 0;
	if (extended == MOD_OPT_STORY || !modStoryChoice()) { /* a disc without the copies: no choice */
		return;
	}
	MOD_OPT_STORY = extended;
	modFontScriptsChanged();
}
