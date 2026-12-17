/* Private laboratory implementation; included by mod_lab.c. Ten texture rows fit below UV 256; createPauseBox restores its shared last row on return. */
#define MOD_LAB_BOX 5
#define MOD_LAB_TEXT_Y 0x84
#define MOD_LAB_OPTIONS 16
#define LAB_ROW_SHORTCUTS 6
#define LAB_ROW_FINISHER 14 /* MOD (cheat full finisher): a switch like the shortcuts row */
#define MOD_LAB_OPT_EVOLVE 3
#define PAD_SELECT 0x100
#define PAD_UP 0x1000
#define PAD_DOWN 0x4000
#define PAD_LEFT 0x8000
#define PAD_RIGHT 0x2000
#define PAD_L1 4
#define PAD_R1 8
#define PAD_TRIANGLE 0x10
#define PAD_CROSS 0x40
#define LAB_VISIBLE 8
#define LAB_ROWS 10
#define LAB_PITCH 18
#define LAB_WIDTH 288
#define LAB_HEIGHT 220
#define TEXT_ROW_Y(r) (MOD_LAB_TEXT_Y + (r) * 12)

extern UIBoxData UI_BOX_DATA[];
extern int32_t IS_SCRIPT_PAUSED;
extern int16_t EVOLUTION_TARGET;
extern uint8_t HAS_USED_EVOITEM, PAUSE_STATE;
extern int32_t HAS_IMMORTAL_HOUR, HAS_BUTTERFLY, BUTTERFLY_ID, CONDITION_BUBBLE_ID, CONDITION_BUBBLE_TYPE;
extern ScreenId TARGET_MAP;
extern uint8_t CURRENT_EXIT;
void pauseFrame(void);
void renderString(int32_t, int32_t, int32_t, int32_t, int32_t, int32_t, int32_t, int32_t, int32_t);
void drawLine2P(uint32_t, int32_t, int32_t, int32_t, int32_t, int32_t, uint32_t);
char *formatInteger(int32_t, char *, int32_t);
int32_t isFileReadQueueBusy(void);
void setFoodTimer(int16_t);
void setSleepTimes(PartnerPara *, int32_t);
void setSleepDisabled(int32_t);
void unsetButterfly(int32_t);
void unsetCameraFollowPlayer(void);
static int32_t modRosterIsPartner(int32_t type);

/* Retained for the field shortcut's set of added native partners. */
static int16_t MOD_LAB_EVO_TARGETS[] = { DIGIMON_MASTER_TYRANNOMON, DIGIMON_CHERRYMON,
    DIGIMON_KING_SUKAMON, DIGIMON_ICEMON, DIGIMON_METEORMON, DIGIMON_WARUMONZAEMON,
    DIGIMON_MYOTISMON, DIGIMON_SHOGUNGEKOMON, DIGIMON_MACHINEDRAMON, DIGIMON_JIJIMON, DIGIMON_ANALOGMAN };
#define MOD_LAB_EVO_FIXED ((int32_t)(sizeof(MOD_LAB_EVO_TARGETS) / sizeof(MOD_LAB_EVO_TARGETS[0])))

enum { LAB_HOME, LAB_VALUES, LAB_NUMBER, LAB_EVOLVE, LAB_MAPS, LAB_CONFIRM, LAB_MOVES };
int32_t MOD_LAB_VIEW, MOD_LAB_CURSOR, MOD_LAB_VALUE, MOD_LAB_TARGET;
int32_t MOD_CHEATS_CARD_MODE, MOD_CHEATS_CARD_DONE, MOD_CHEATS_TRANSITION;
static int32_t labAction;
int32_t MOD_LAB_ACTIVE; /* pauseFrame renders the frozen world while this static UI is open */
int32_t MOD_LAB_EVO_CHOICE; /* selected species id, exposed for playtests */
static int32_t labTop, labCount, labField, labPrevious, labPreviousCursor;
static int32_t labStep;
static uint16_t *labChoices; /* points into modLabMenu's stack, valid until the UI closes */
static char *modLabMessage;
/* What each text row last drew: a hash of its bytes (0 = empty, so the clear below means
 * "nothing drawn") and its width, all the renderer needs. Not a copy of the rows, to keep
 * the menu overlay within its sectors. */
static uint32_t labTextHash[LAB_ROWS];
static int16_t labTextWidth[LAB_ROWS];
static char *const LAB_HOME_TEXT[] = { LAB_STR_ADD_BITS, LAB_STR_SATIATE, LAB_STR_PARAMETERS,
    LAB_STR_EVOLVE, LAB_STR_TELEPORT, LAB_STR_HEAL, LAB_STR_SHORTCUTS_OFF, LAB_STR_SAVE_GAME, LAB_STR_LOAD_GAME, LAB_STR_MAIN_MENU, LAB_STR_OLD_AGE,
    LAB_STR_LEARN, LAB_STR_LEARN_ALL, LAB_STR_UNLOCK_CHART, LAB_STR_FINISHER_OFF, LAB_STR_CLOSE };
/* MOD (tamer looks): the names of the looks and of the hair colours, in the order of TAMER.DAT (tools/tamer_pack.py) */
char *const LAB_LOOK_TEXT[] = {
    LAB_STR_LOOK_ORIGINAL, LAB_STR_LOOK_BALD, LAB_STR_LOOK_CLASSIC, LAB_STR_LOOK_MESSY,
    LAB_STR_LOOK_QUIFF, LAB_STR_LOOK_CURTAINS, LAB_STR_LOOK_BUZZ, LAB_STR_LOOK_LONG, LAB_STR_LOOK_MULLET,
    LAB_STR_LOOK_PONYTAIL, LAB_STR_LOOK_PIGTAILS, LAB_STR_LOOK_BUN, LAB_STR_LOOK_BUNS };
char *const LAB_HAIR_TEXT[] = {
    LAB_STR_HAIR_BROWN, LAB_STR_HAIR_DARK_BROWN, LAB_STR_HAIR_BLACK, LAB_STR_HAIR_CHESTNUT,
    LAB_STR_HAIR_BLOND, LAB_STR_HAIR_LIGHT_BLOND, LAB_STR_HAIR_GINGER, LAB_STR_HAIR_RED,
    LAB_STR_HAIR_BURGUNDY, LAB_STR_HAIR_PINK, LAB_STR_HAIR_LAVENDER, LAB_STR_HAIR_PURPLE,
    LAB_STR_HAIR_NAVY, LAB_STR_HAIR_BLUE, LAB_STR_HAIR_TURQUOISE, LAB_STR_HAIR_GREEN, LAB_STR_HAIR_LIME,
    LAB_STR_HAIR_GREY, LAB_STR_HAIR_SILVER, LAB_STR_HAIR_WHITE };
/* The Player view's Look page (game_menu.c): its two row names, its two hints, what its three buttons do and the two buttons;
 * then the new game's partner list's two words (script_menu.c starterPageOpen: SHOP is one file for every language, so its
 * words come from here; the lab hint below uses the same literals) */
char *const LOOK_PAGE_TEXT[] = { LAB_STR_HAIRSTYLE, LAB_STR_HAIR_COLOUR, LAB_STR_SIMPLE_ADJUST, LAB_STR_LOOK_TURN,
                                 LAB_STR_LOOK_OPEN, LAB_STR_LOOK_SAVE, LAB_STR_LOOK_EXIT,
                                 LAB_STR_KEY_CONFIRM, LAB_STR_KEY_CANCEL, LAB_STR_LOOK_FACE,
                                 LAB_STR_CHOOSE, LAB_STR_BACK,
                                 LAB_STR_PERKS_OPEN, LAB_STR_KEY_SQUARE }; /* MOD (tamer perks): the Perks page's button */

static char *appendStr(char *dst, const char *src)
{
    while (*src) *dst++ = *src++;
    *dst = '\0';
    return dst;
}

/* FNV-1a over the bytes, never 0 for a nonempty row */
static uint32_t labHash(const char *s)
{
    uint32_t h = 0x811c9dc5;
    if (!*s) return 0;
    while (*s) h = (h ^ (uint8_t)*s++) * 0x01000193;
    return h | 1;
}

static char *labInt(char *p, int32_t value)
{
    char digits[16];
    if (value < 0) { p = appendStr(p, "-"); value = -value; }
    return appendStr(p, formatInteger(value, digits, 1));
}

/* Every selectable field is an int16_t. Bounds use the active species' care rules. */
typedef struct {
    char *name;
    uint16_t offset;
    int16_t min, max;
    int8_t care; /* the care rule of the minimum (the maximum is the next one), -1 none */
    uint8_t group; /* 0 PartnerPara, 1 Stats */
} LabField; /* 12 bytes a row: the menu overlay is full to the sector */
#define LAB_P(name, field, lo, hi, cmin, cmax) { name, __builtin_offsetof(PartnerPara, field), lo, hi, cmin, 0 }
#define LAB_S(name, field, lo, hi) { name, __builtin_offsetof(Stats, field), lo, hi, -1, 1 }
static const LabField LAB_FIELDS[] = {
    LAB_P(LAB_STR_DISCIPLINE, discipline, 0, 100, MOD_CARE_LIM_DISC_MIN, MOD_CARE_LIM_DISC_MAX),
    LAB_P(LAB_STR_HAPPINESS, happiness, -100, 100, MOD_CARE_LIM_HAPPY_MIN, MOD_CARE_LIM_HAPPY_MAX),
    LAB_P(LAB_STR_WEIGHT, weight, 1, 99, MOD_CARE_LIM_WEIGHT_MIN, MOD_CARE_LIM_WEIGHT_MAX),
    LAB_P(LAB_STR_MISTAKES, careMistakes, 0, 999, -1, -1),
    LAB_P(LAB_STR_BATTLES, battles, 0, 9999, -1, -1),
    LAB_P(LAB_STR_EVO_HOURS, evoTimer, 0, 32767, -1, -1),
    LAB_P(LAB_STR_AGE, age, 0, 999, -1, -1),
    LAB_P(LAB_STR_LIFETIME, remainingLifetime, 1, 32767, -1, -1), /* 0 is death at the next tick: the home row asks first */
    LAB_P(LAB_STR_VIRUS, virusBar, 0, 100, -1, -1),
    LAB_P(LAB_STR_TIREDNESS, tiredness, 0, 100, MOD_CARE_LIM_TIRED_MIN, MOD_CARE_LIM_TIRED_MAX),
    LAB_P(LAB_STR_ENERGY, energyLevel, 0, 32767, -1, -1),
    LAB_P(LAB_STR_FOOD, foodLevel, 0, 1440, -1, -1),
    LAB_S(LAB_STR_HP_MAX, base.hp, 1, HPMP_CAP),
    LAB_S(LAB_STR_MP_MAX, base.mp, 1, HPMP_CAP),
    LAB_S(LAB_STR_OFFENSE, base.off, 1, STAT_CAP),
    LAB_S(LAB_STR_DEFENSE, base.def, 1, STAT_CAP),
    LAB_S(LAB_STR_SPEED, base.speed, 1, STAT_CAP),
    LAB_S(LAB_STR_BRAINS, base.brain, 1, STAT_CAP),
    LAB_S(LAB_STR_HP_CURRENT, current.currentHP, 0, HPMP_CAP),
    LAB_S(LAB_STR_MP_CURRENT, current.currentMP, 0, HPMP_CAP),
};
#define LAB_FIELD_COUNT ((int32_t)(sizeof(LAB_FIELDS) / sizeof(LAB_FIELDS[0])))

static int16_t *modLabFieldPtr(int32_t field)
{
    const LabField *f = &LAB_FIELDS[field];
    uint8_t *base = f->group ? (uint8_t *)&PARTNER_ENTITY.digimonEntity.stats : (uint8_t *)&PARTNER_PARA;
    return (int16_t *)(base + f->offset);
}

static int32_t modLabBound(int32_t field, int32_t maximum)
{
    const LabField *f = &LAB_FIELDS[field];
    int32_t value = f->care >= 0 ? careGet(f->care + (maximum != 0)) : -1;
    if (value == -1) value = maximum ? f->max : f->min;
    if (maximum) {
        if (field == 10) value = RAISE_ROW(PARTNER_ENTITY.digimonEntity.entity.type).energyCap;
        if (field >= 18) value = (&PARTNER_ENTITY.digimonEntity.stats.base.hp)[field - 18];
    }
    return value;
}

static int32_t modLabClamp(int32_t field, int32_t value)
{
    int32_t lo = modLabBound(field, 0), hi = modLabBound(field, 1);
    return value < lo ? lo : value > hi ? hi : value;
}

static void modLabSetValue(int32_t field, int32_t value)
{
    Stats *s = &PARTNER_ENTITY.digimonEntity.stats;
    *modLabFieldPtr(field) = modLabClamp(field, value);
    if (s->current.currentHP > s->base.hp) s->current.currentHP = s->base.hp;
    if (s->current.currentMP > s->base.mp) s->current.currentMP = s->base.mp;
}

static void modLabHeal(void)
{
    Stats *s = &PARTNER_ENTITY.digimonEntity.stats;
    s->current.currentHP = s->base.hp;
    s->current.currentMP = s->base.mp;
}

static void modLabSatiate(void)
{
    int32_t type = PARTNER_ENTITY.digimonEntity.entity.type;
    int32_t awake;
    modLabHeal();
    setFoodTimer(type);
    setSleepTimes(&PARTNER_PARA, type);
    awake = PARTNER_PARA.hoursAwakeDefault;
    if (awake < 1 || awake > 23) awake = 16;
    PARTNER_PARA.sleepyHour = (HOUR + awake) % 24;
    PARTNER_PARA.sleepyMinute = MINUTE;
    PARTNER_PARA.wakeupHour = (PARTNER_PARA.sleepyHour + PARTNER_PARA.hoursAsleepDefault) % 24;
    PARTNER_PARA.wakeupMinute = MINUTE;
    PARTNER_PARA.timeAwakeToday = awake * 6;
    PARTNER_PARA.condition &= ~0x7f;
    PARTNER_PARA.energyLevel = RAISE_ROW(type).energyCap;
    PARTNER_PARA.poopLevel = RAISE_ROW(type).poopTimer;
    PARTNER_PARA.poopingTimer = -1;
    PARTNER_PARA.tiredness = PARTNER_PARA.subTiredness = PARTNER_PARA.tirednessHungerTimer = 0;
    PARTNER_PARA.starvationTimer = PARTNER_PARA.emptyStomachTimer = PARTNER_PARA.refusedFavFood = 0;
    PARTNER_PARA.sicknessCounter = PARTNER_PARA.sicknessTries = PARTNER_PARA.sicknessTimer = 0;
    PARTNER_PARA.injuryTimer = PARTNER_PARA.missedSleepHours = PARTNER_PARA.tirednessSleepTimer = 0;
    PARTNER_PARA.happiness = modLabBound(1, 1);
    setSleepDisabled(1);
    if (HAS_BUTTERFLY == 0) { unsetButterfly(BUTTERFLY_ID); HAS_BUTTERFLY = -1; }
    if (CONDITION_BUBBLE_ID >= 0) removeConditionBubble(CONDITION_BUBBLE_ID);
    CONDITION_BUBBLE_TYPE = -1;
    if (partnerGetState() == 1) updateConditionAnimation();
}

/* The next tick runs the natural death; a just-woken partner's protected hour must not delay it. */
static void modLabOldAge(void)
{
    PARTNER_PARA.remainingLifetime = 0;
    HAS_IMMORTAL_HOUR = 0;
}

static int32_t modLabNewSpecies(int32_t type)
{
    return type >= NUM_PARTNER_DIGIMON || !isVanillaSpecies(type);
}

/* The bytes of the old fixed-width centering padding of map captions at s: a space, a full-width space or none (0). */
static __attribute__((noinline)) int32_t modLabPad(const char *s)
{
    return *s == ' ' ? 1 : (uint8_t)s[0] == 0x81 && (uint8_t)s[1] == 0x40 ? 2 : 0;
}

/*
 * The Digimon and map lists are in alphabetical order. A name can be in a DIGI.DAT record, read from the disc into a
 * small cache, so each row's sort key is taken once as it is added: its first LAB_KEY - 1 bytes with no padding and
 * the letters as capitals (not the second byte of a two-byte glyph), by id, in the save extension area, which only a
 * card operation uses and none runs while the lab is open (memmap.h).
 */
#define LAB_KEY 16
#define LAB_KEYS ((uint8_t (*)[LAB_KEY])SAVE_EXT_ADDR)
_Static_assert(LAB_KEY * NUM_DIGIMON <= SAVE_EXT_MAX && LAB_KEY * NUM_SCREENS <= SAVE_EXT_MAX, "lab sort keys");
static __attribute__((noinline)) void modLabAdd(int32_t id)
{
    uint8_t *k = LAB_KEYS[id];
    const uint8_t *s = (uint8_t *)(MOD_LAB_VIEW == LAB_EVOLVE ? DIGIMON_NAME(id) : getScreenCaption(id));
    uint32_t c;
    int32_t n, trail = 0;
    labChoices[labCount++] = id;
    while ((n = modLabPad((char *)s))) s += n;
    for (n = 1; n < LAB_KEY && (c = *s++); n++) {
        if (trail) trail = 0;
        else if (c >= 0x80) trail = 1;
        else if (c - 'a' < 26u) c -= 32;
        *k++ = c;
    }
    *k = 0;
}

/* 1 when a's key comes before b's (byte order); the techniques list adds keys too but is not sorted. */
static __attribute__((noinline)) int32_t modLabBefore(int32_t a, int32_t b)
{
    const uint8_t *x = LAB_KEYS[a], *y = LAB_KEYS[b];
    while (*x && *x == *y) x++, y++;
    return *x < *y;
}

static void modLabList(int32_t view)
{
    int32_t i, j, first, id;
    modWalkDrain(); /* MOD (walk form): the keys share the world scratch with the walk stage's read */
    labCount = 0;
    MOD_LAB_VIEW = view;
    MOD_LAB_CURSOR = labTop = 0;
    if (view == LAB_MOVES) {
        /* MOD (cheat techniques): every technique that has a name */
        for (i = 0; i < NUM_MOVE_NAMES; i++) if (MOVE_NAMES[i] && MOVE_NAMES[i][0]) modLabAdd(i);
    } else if (view == LAB_EVOLVE) {
        for (i = 1; i < NUM_ORIGINAL_DIGIMON; i++) {
            if (modRosterIsPartner(i)) modLabAdd(i);
        }
        /* The partner index is ordered by id; no duplicate added native species. */
        for (i = 0; i < getSpeciesPartnerCount(); i++) {
            id = getSpeciesPartnerId(i);
            if (id >= NUM_ORIGINAL_DIGIMON && modRosterIsPartner(id)) modLabAdd(id);
        }
    } else {
        for (i = 0; i < NUM_ORIGINAL_SCREENS; i++) {
            MapEntry *e = getScreenEntry(i);
            char filename[16];
            if (!e->filename[0]) continue;
            appendStr(appendStr(filename, e->filename), ".MAP");
            /* Zero background images is valid (Mount Infinity, 3D rooms). */
            if (modFileOnDisc(filename)) modLabAdd(i);
        }
        first = findNewScreen(-1, 1);
        if (first >= 0) {
            id = first;
            do {
                modLabAdd(id);
                id = findNewScreen(id, 1);
            } while (id >= 0 && id != first && labCount < NUM_SCREENS);
        }
    }
    /* Digimon and maps by the name shown (insertion sort: stable, ties keep the id order); techniques by id. */
    if (view != LAB_MOVES) for (i = 1; i < labCount; i++) {
        id = labChoices[i];
        for (j = i; j > 0 && modLabBefore(id, labChoices[j - 1]); j--) labChoices[j] = labChoices[j - 1];
        labChoices[j] = id;
    }
    id = view == LAB_EVOLVE ? PARTNER_ENTITY.digimonEntity.entity.type : view == LAB_MOVES ? 0 : CURRENT_SCREEN;
    for (i = 0; i < labCount; i++) if (labChoices[i] == id) MOD_LAB_CURSOR = i;
}

static int32_t modLabRowCount(void)
{
    return MOD_LAB_VIEW == LAB_HOME ? MOD_LAB_OPTIONS : MOD_LAB_VIEW == LAB_VALUES ? LAB_FIELD_COUNT : labCount;
}

/* Copy only whole encoded glyphs, then fit to the texture width in every font. */
static void modLabFit(char *s, int32_t width)
{
    char *p, *last;
    while (measureStringMode(s, FIT_VANILLA) > width) {
        last = s;
        for (p = s; *p; ) {
            last = p;
            p += (uint8_t)*p >= 0x80 ? 2 : 1;
        }
        if (last == s) { *s = 0; break; }
        *last = 0;
    }
}

/* Map captions carry the old fixed-width centering padding. Keep only the actual label. */
static void modLabTrimLabel(char *s)
{
    char *start = s, *p, *end;
    int32_t space;
    while ((space = modLabPad(start))) start += space;
    if (start != s) memmove(s, start, strlen(start) + 1);
    end = s;
    for (p = s; *p; ) {
        space = modLabPad(p);
        p += (uint8_t)*p >= 0x80 ? 2 : 1;
        if (!space) end = p;
    }
    *end = 0;
}

static int32_t modLabStage(int32_t id)
{
    int32_t level = DIGI_PARA(id).level;
    if (level) return level;
    /* Original unused rows: the canonical stages are in content/species/{62,122,123,126}-*.json. */
    switch (id) {
    case 122: return LEVEL_ROOKIE;
    case 62: case 123: case 126: return LEVEL_ULTIMATE;
    default: return 0;
    }
}

/* Keep the stage and new marker visible even when a long name needs fitting. */
static void modLabEntry(char *out, int32_t id, int32_t evolution)
{
    char name[96], suffix[48];
    char *p = suffix;
    int32_t level;
    suffix[0] = 0;
    appendStr(name, evolution ? DIGIMON_NAME(id) : getScreenCaption(id));
    if (!evolution) modLabTrimLabel(name);
    if (evolution) {
        level = modLabStage(id);
        if (level >= 1 && level <= 6) p = appendStr(p, LEVEL_TEXT[level]); /* as the roster captions write it */
    }
    if (!evolution) {
        p = appendStr(p, " - "); p = appendStr(p, getScreenEntry(id)->filename);
    }
    if (evolution ? modLabNewSpecies(id) : isNewScreen(id)) appendStr(p, LAB_STR_NEW_MARK);
    modLabFit(name, 248 - measureStringMode(suffix, FIT_VANILLA));
    appendStr(appendStr(out, name), suffix);
}

/* Each view's title; the number editor and the confirmation take theirs from the row chosen. */
static char *const LAB_VIEW_TITLE[] = { LAB_STR_TITLE, LAB_STR_PARAMETERS, NULL, LAB_STR_EVOLVE, LAB_STR_TELEPORT, NULL, LAB_STR_LEARN };

static void modLabDrawText(void)
{
    RECT area;
    char lines[LAB_ROWS][96];
    char *p;
    int32_t row, n, id, count = modLabRowCount();
    int32_t firstRow = 1, visible = 8;
    if (MOD_LAB_CURSOR < labTop) labTop = MOD_LAB_CURSOR;
    if (MOD_LAB_CURSOR >= labTop + visible) labTop = MOD_LAB_CURSOR - visible + 1;
    memset(lines, 0, sizeof(lines));
    appendStr(lines[0], MOD_LAB_VIEW == LAB_NUMBER ? LAB_FIELDS[labField].name :
        MOD_LAB_VIEW == LAB_CONFIRM ? LAB_HOME_TEXT[labPreviousCursor] : LAB_VIEW_TITLE[MOD_LAB_VIEW]);
    if (MOD_LAB_VIEW == LAB_NUMBER) {
        labInt(lines[3], MOD_LAB_VALUE);
        p = appendStr(lines[5], LAB_STR_RANGE); p = labInt(p, modLabBound(labField, 0));
        p = appendStr(p, LAB_STR_TO_RANGE); labInt(p, modLabBound(labField, 1));
        p = appendStr(lines[6], LAB_STR_SIMPLE_STEP); p = labInt(p, labStep); appendStr(p, LAB_STR_STEP_ARROWS);
        appendStr(lines[7], LAB_STR_SIMPLE_ADJUST);
    } else if (MOD_LAB_VIEW == LAB_CONFIRM) {
        appendStr(lines[1], MOD_LAB_TARGET == 1 ? LAB_STR_ASK_SAVE : MOD_LAB_TARGET == 4 ? LAB_STR_ASK_OLD_AGE : LAB_STR_ASK_TITLE);
        if (MOD_LAB_TARGET == 3) appendStr(lines[3], LAB_STR_UNSAVED);
    } else for (row = 0; row < visible; row++) {
        n = labTop + row;
        if (n >= count) break;
        p = lines[row + firstRow];
        if (MOD_LAB_VIEW == LAB_HOME) appendStr(p, n == LAB_ROW_SHORTCUTS && MOD_OPT_SHORTCUTS ? LAB_STR_SHORTCUTS_ON :
            n == LAB_ROW_FINISHER && MOD_OPT_FULL_FINISHER ? LAB_STR_FINISHER_ON : LAB_HOME_TEXT[n]);
        else if (MOD_LAB_VIEW == LAB_VALUES) {
            p = appendStr(p, LAB_FIELDS[n].name); p = appendStr(p, ": "); labInt(p, *modLabFieldPtr(n));
        } else {
            id = labChoices[n];
            if (MOD_LAB_VIEW == LAB_MOVES) appendStr(p, MOVE_NAMES[id]);
            else modLabEntry(p, id, MOD_LAB_VIEW == LAB_EVOLVE);
        }
    }
    p = appendStr(lines[9], "\x81\xa2 ");
    p = appendStr(p, MOD_LAB_VIEW == LAB_NUMBER ? LAB_STR_SAVE : MOD_LAB_VIEW == LAB_CONFIRM ? LAB_STR_DO_IT : LAB_STR_CHOOSE);
    p = appendStr(p, "    \x81\x7e "); appendStr(p, MOD_LAB_VIEW == LAB_NUMBER || MOD_LAB_VIEW == LAB_CONFIRM ? LAB_STR_SIMPLE_CANCEL : LAB_STR_BACK);
    if (modLabMessage) { lines[9][0] = 0; appendStr(lines[9], modLabMessage); }
    for (row = 0; row < LAB_ROWS; row++) {
        uint32_t hash;
        modLabFit(lines[row], 248);
        hash = labHash(lines[row]);
        if (labTextHash[row] == hash) continue;
        setRECT(&area, 0, TEXT_ROW_Y(row), 256, 12); clearTextSubArea(&area);
        drawString(lines[row], 0, TEXT_ROW_Y(row));
        labTextHash[row] = hash;
        labTextWidth[row] = measureStringMode(lines[row], FIT_VANILLA);
    }
    DrawSync(0);
}

/* The title, body and controls have their own space, regardless of how many rows a view uses; the number editor
 * spreads its rows around its box. */
static const uint8_t LAB_ROW_Y[2][LAB_ROWS] = {
    { 12, 44, 62, 80, 98, 116, 134, 152, 170, 206 },
    { 12, 44, 62, 76, 98, 116, 148, 169, 170, 206 },
};
#define modLabRowY(row) LAB_ROW_Y[MOD_LAB_VIEW == LAB_NUMBER][row]

static void modLabFill(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, int32_t g, int32_t b, int32_t order)
{
    GsBOXF box;
    box.attribute = 0; box.r = r; box.g = g; box.b = b;
    setRECT(&box, x, y, w, h); GsSortBoxFill(&box, ACTIVE_ORDERING_TABLE, order);
}

/* The number editor's box (4 sides), then its left and right arrows: x0, y0, x1, y1 from the box's corner */
static const uint8_t LAB_NUMBER_LINES[8][4] = {
    { 0, 0, 160, 0 }, { 0, 30, 160, 30 }, { 0, 0, 0, 30 }, { 160, 0, 160, 30 },
    { 18, 10, 13, 15 }, { 13, 15, 18, 20 }, { 142, 10, 147, 15 }, { 147, 15, 142, 20 },
};

static void modLabRender(int32_t instanceId)
{
    RECT *pos = &UI_BOX_DATA[MOD_LAB_BOX].finalPos;
    int32_t row, x, y;
    int32_t form = MOD_LAB_VIEW == LAB_NUMBER || MOD_LAB_VIEW == LAB_CONFIRM;
    int32_t selected = 1 + MOD_LAB_CURSOR - labTop;
    modLabFill(-160, -120, 320, 240, 0, 0, 0, 7 - instanceId);
    /* Same panel as the game, with a distinct header and a separate control footer. */
    drawLine2P(0x778b97, pos->x + 12, pos->y + 34, pos->x + LAB_WIDTH - 12, pos->y + 34, 0, 0);
    drawLine2P(0x778b97, pos->x + 12, pos->y + 196, pos->x + LAB_WIDTH - 12, pos->y + 196, 0, 0);
    /* Texture UVs are bytes: a width of 256 wraps to zero. */
    for (row = 0; row < LAB_ROWS; row++) {
        if (!labTextHash[row]) continue;
        x = pos->x + 16;
        y = pos->y + modLabRowY(row);
        if (form && row > 0 && row < 9) x = -labTextWidth[row] / 2;
        renderString(0, x, y, 248, 12, 0, TEXT_ROW_Y(row), 0, 1);
    }
    if (!form) {
        y = pos->y + modLabRowY(selected);
        modLabFill(pos->x + 10, y - 3, LAB_WIDTH - 20, 18, 61, 81, 100, 0);
    } else if (MOD_LAB_VIEW == LAB_NUMBER) {
        const uint8_t *l = LAB_NUMBER_LINES[0];
        x = pos->x + 64; y = pos->y + 67;
        for (row = 0; row < 8; row++, l += 4)
            drawLine2P(row < 4 ? 0x9daeb8 : 0xeeeeee, x + l[0], y + l[1], x + l[2], y + l[3], 0, 0);
    }
}

static __attribute__((noinline)) void modLabFrames(int32_t frames)
{
    while (frames-- > 0) pauseFrame();
}

/* Confirmations stage navigation only after the lab has closed and pause has ended. */
static int32_t modLabPerform(void)
{
    int32_t type = MOD_LAB_TARGET;
    if (partnerGetState() != 1 || tamerGetState() != 0 || EVOLUTION_TARGET != -1 || isFileReadQueueBusy()) {
        modLabMessage = LAB_STR_MSG_NOT_NOW; return 0;
    }
    if (labPrevious == LAB_HOME) {
        if (type == 4) modLabOldAge(); else labAction = type;
    } else if (labPrevious == LAB_EVOLVE) {
        if (!isPartnerModelFit(type)) { modLabMessage = LAB_STR_MSG_TOO_BIG; return 0; }
        if (type == PARTNER_ENTITY.digimonEntity.entity.type) { modLabMessage = LAB_STR_MSG_ALREADY; return 0; }
        EVOLUTION_TARGET = type; HAS_USED_EVOITEM = 0;
        tamerSetState(6); partnerSetState(13);
    } else {
        TARGET_MAP = type; CURRENT_EXIT = 0;
        tamerSetState(5); unsetCameraFollowPlayer(); stopGameTime();
    }
    PAUSE_STATE = 0;
    return 1;
}

extern int32_t CURRENT_MENU, TARGET_MENU, MAIN_STATE, MAIN_MENU_ACTION, CHECKED_MEMORY_CARD;
extern int32_t MEMORY_CARD_ID, MEMORY_CARD_SLOT, MEMORY_CARD_OPERATION;
extern char *SLOT_ACTION_TITLES[], *SLOT_ACTION_QUESTIONS[];
void loadMenuOverlay(void);
void closeMenuOverlay(void);
void tickMainMenu(void);
void renderMainMenu(int32_t);
void pollInputMenu(void);

/* Wait until confirm and cancel are up, so the next screen does not take the same press. */
static __attribute__((noinline)) void modLabRelease(void)
{
    while (PadRead(1) & (CONFIRM_BUTTON | CANCEL_BUTTON)) VSync(0);
    pollInputMenu();
}

static void modLabCardMenu(int32_t action)
{
    int32_t oldState = MAIN_STATE, oldCard = MEMORY_CARD_ID, oldSlot = MEMORY_CARD_SLOT;
    char *oldTitle = SLOT_ACTION_TITLES[action - 1], *oldQuestion = SLOT_ACTION_QUESTIONS[action - 1];
    MOD_LAB_ACTIVE = 1;
    MOD_CHEATS_CARD_MODE = action; MOD_CHEATS_CARD_DONE = 0;
    if (action == 1) MAIN_STATE = 1;
    modLabRelease();
    loadMenuOverlay();
    SLOT_ACTION_TITLES[action - 1] = action == 1 ? LAB_STR_SAVE_GAME : LAB_STR_LOAD_GAME;
    SLOT_ACTION_QUESTIONS[action - 1] = action == 1 ? LAB_STR_ASK_SAVE : LAB_STR_ASK_LOAD;
    CHECKED_MEMORY_CARD = 0x10; CURRENT_MENU = -2;
    MAIN_MENU_ACTION = action == 1 ? 0 : 1;
    MEMORY_CARD_OPERATION = 0;
    TARGET_MENU = action == 2 ? 0x14 : oldCard < 0 || oldSlot < 0 ? 0xA : 0x29;
    addObject(5000, 0, NULL, (RenderFunction)renderMainMenu);
    while (CURRENT_MENU != -1) {
        /* The title/new-game branches are exits here, never a request to start over. */
        if (TARGET_MENU == 0 || (action == 1 && TARGET_MENU == 0x13)) TARGET_MENU = 9;
        pollInputMenu(); tickMainMenu(); pauseFrame();
    }
    removeObject(5000, 0);
    SLOT_ACTION_TITLES[action - 1] = oldTitle; SLOT_ACTION_QUESTIONS[action - 1] = oldQuestion;
    /* The resident lab entry restores KAR after all MENU code returns. */
    modLabRelease();
    MAIN_STATE = oldState;
    if (!MOD_CHEATS_CARD_DONE) { MEMORY_CARD_ID = oldCard; MEMORY_CARD_SLOT = oldSlot; }
    if (MOD_CHEATS_CARD_DONE == 2) MOD_CHEATS_TRANSITION = 1;
    MOD_CHEATS_CARD_MODE = 0; MOD_LAB_ACTIVE = 0;
}

void modQuickSaveService(void);
void modLabMenuLoaded(uint32_t *input, uint32_t *previous)
{
    uint16_t choices[NUM_DIGIMON > NUM_SCREENS ? NUM_DIGIMON : NUM_SCREENS];
    uint32_t pressed;
    RECT pos;
    int32_t count, step, done = 0;
    if (!input) { modQuickSaveService(); return; } /* MOD (quick saves) */
    if (!MOD_OPT_CHEATS || IS_SCRIPT_PAUSED != 1) return;
    MOD_LAB_ACTIVE = 1;
    labChoices = choices;
    MOD_LAB_VIEW = LAB_HOME; MOD_LAB_CURSOR = labTop = 0;
    modLabMessage = NULL; labAction = 0;
    removeStaticUIBox(MOD_LAB_BOX);
    setRECT(&pos, 0, MOD_LAB_TEXT_Y, 256, LAB_ROWS * 12); clearTextSubArea(&pos);
    /* MENU scratch is not BIOS-zeroed and may contain another overlay. */
    memset(labTextHash, 0, sizeof(labTextHash));
    modLabDrawText();
    setRECT(&pos, -LAB_WIDTH / 2, -LAB_HEIGHT / 2, LAB_WIDTH, LAB_HEIGHT);
    createStaticUIBox(MOD_LAB_BOX, 1, 0, &pos, NULL, modLabRender);
    playSound(0, 3); modLabFrames(12);
    while (!done) {
        *input = PadRead(1); pressed = *input & ~*previous; *previous = *input;
        if (!pressed) { VSync(0); continue; }
        modLabMessage = NULL;
        if (pressed & PAD_SELECT) break;
        if (pressed & CANCEL_BUTTON) {
            if (MOD_LAB_VIEW == LAB_HOME) break;
            if (MOD_LAB_VIEW == LAB_NUMBER) { MOD_LAB_VIEW = LAB_VALUES; MOD_LAB_CURSOR = labField; }
            else if (MOD_LAB_VIEW == LAB_CONFIRM) { MOD_LAB_VIEW = labPrevious; MOD_LAB_CURSOR = labPreviousCursor; }
            else { MOD_LAB_CURSOR = MOD_LAB_VIEW == LAB_VALUES ? 2 : MOD_LAB_VIEW == LAB_EVOLVE ? 3 : 4; MOD_LAB_VIEW = LAB_HOME; }
            labTop = 0;
        } else if (MOD_LAB_VIEW == LAB_NUMBER) {
            if (pressed & CONFIRM_BUTTON) {
                modLabSetValue(labField, MOD_LAB_VALUE); MOD_LAB_VIEW = LAB_VALUES; MOD_LAB_CURSOR = labField; labTop = 0;
                modLabMessage = LAB_STR_APPLIED;
            } else {
                if (pressed & PAD_UP) { if (labStep < 10000) labStep *= 10; }
                else if (pressed & PAD_DOWN) { if (labStep > 1) labStep /= 10; }
                else if (pressed & PAD_RIGHT) MOD_LAB_VALUE = modLabClamp(labField, MOD_LAB_VALUE + labStep);
                else if (pressed & PAD_LEFT) MOD_LAB_VALUE = modLabClamp(labField, MOD_LAB_VALUE - labStep);
            }
        } else if (MOD_LAB_VIEW == LAB_CONFIRM) {
            if (pressed & CONFIRM_BUTTON) done = modLabPerform();
        } else if (pressed & CONFIRM_BUTTON) {
            if (MOD_LAB_VIEW == LAB_HOME) {
                switch (MOD_LAB_CURSOR) {
                case 0:
                    step = econCap(MOD_ECON_MONEY_CAP, 2147483647);
                    MONEY = MONEY > step - 10000 ? step : MONEY + 10000;
                    modLabMessage = LAB_STR_MSG_BITS; break;
                case 1:
                    if (partnerGetState() != 1 || tamerGetState() != 0) modLabMessage = LAB_STR_MSG_NOT_NOW;
                    else { modLabSatiate(); modLabMessage = LAB_STR_SATISFIED; }
                    break;
                case 2: MOD_LAB_VIEW = LAB_VALUES; MOD_LAB_CURSOR = labTop = 0; break;
                case 3: modLabList(LAB_EVOLVE); break;
                case 4: modLabList(LAB_MAPS); break;
                case 5: modLabHeal(); modLabMessage = LAB_STR_MSG_HEALED; break;
                case LAB_ROW_SHORTCUTS:
                    MOD_OPT_SHORTCUTS = !MOD_OPT_SHORTCUTS;
                    if (MOD_OPT_SHORTCUTS) modLabMessage = LAB_STR_SHORTCUTS_HELP;
                    break;
                case 7: case 8: case 9: case 10: /* save, load (no question), main menu, old age: targets 1 to 4 */
                    labPrevious = LAB_HOME; labPreviousCursor = MOD_LAB_CURSOR;
                    MOD_LAB_TARGET = MOD_LAB_CURSOR - 6;
                    if (MOD_LAB_TARGET == 2) done = modLabPerform(); else MOD_LAB_VIEW = LAB_CONFIRM;
                    break;
                case 11: modLabList(LAB_MOVES); break;
                case 12:
                    for (step = 0; step < NUM_MOVE_NAMES; step++) if (MOVE_NAMES[step] && MOVE_NAMES[step][0]) learnMove(step);
                    modLabMessage = LAB_STR_MSG_LEARNED; break;
                case 13:
                    for (step = 1; step < NUM_DIGIMON; step++) setDigimonRaised(step);
                    modLabMessage = LAB_STR_MSG_UNLOCKED; break;
                case LAB_ROW_FINISHER: MOD_OPT_FULL_FINISHER = !MOD_OPT_FULL_FINISHER; break;
                case 15: done = 1; break;
                }
            } else if (MOD_LAB_VIEW == LAB_VALUES) {
                labField = MOD_LAB_CURSOR; MOD_LAB_VALUE = modLabClamp(labField, *modLabFieldPtr(labField)); MOD_LAB_VIEW = LAB_NUMBER; labStep = 1;
            } else if (labCount && MOD_LAB_VIEW == LAB_MOVES) {
                learnMove(labChoices[MOD_LAB_CURSOR]); modLabMessage = LAB_STR_MSG_LEARNED;
            } else if (labCount) {
                labPrevious = MOD_LAB_VIEW; labPreviousCursor = MOD_LAB_CURSOR;
                MOD_LAB_TARGET = labChoices[MOD_LAB_CURSOR];
                if (MOD_LAB_VIEW == LAB_EVOLVE) MOD_LAB_EVO_CHOICE = MOD_LAB_TARGET;
                done = modLabPerform();
            }
        } else {
            count = modLabRowCount();
            step = (pressed & (PAD_LEFT | PAD_RIGHT | PAD_L1 | PAD_R1)) ? 10 : 1;
            /* MOD (cheat lists wrap): one step up from the first row lands on the last, and the other way round */
            if (count > 0 && step == 1 && (pressed & PAD_UP) && MOD_LAB_CURSOR == 0) MOD_LAB_CURSOR = count;
            if (count > 0 && step == 1 && (pressed & PAD_DOWN) && MOD_LAB_CURSOR == count - 1) MOD_LAB_CURSOR = -1;
            if (pressed & (PAD_UP | PAD_LEFT | PAD_L1)) MOD_LAB_CURSOR -= step;
            if (pressed & (PAD_DOWN | PAD_RIGHT | PAD_R1)) MOD_LAB_CURSOR += step;
            if (count > 0) { if (MOD_LAB_CURSOR < 0) MOD_LAB_CURSOR = 0; if (MOD_LAB_CURSOR >= count) MOD_LAB_CURSOR = count - 1; }
        }
        playSound(0, (pressed & CONFIRM_BUTTON) ? 3 : (pressed & CANCEL_BUTTON) ? 4 : 2);
        modLabDrawText(); modLabFrames(2);
    }
    removeStaticUIBox(MOD_LAB_BOX);
    setRECT(&pos, 0, MOD_LAB_TEXT_Y, 256, LAB_ROWS * 12); clearTextSubArea(&pos);
    labChoices = NULL;
    playSound(0, 4); modLabFrames(8);
    MOD_LAB_ACTIVE = 0;
    if (labAction == 1 || labAction == 2) modLabCardMenu(labAction);
    if (labAction == 3) {
        modLabRelease(); MOD_CHEATS_TRANSITION = 2;
    }
}

void unloadMapParts(void);
void clearDroppedItems(void);
void checkFishingMap(int32_t, int32_t);
void clearTextArea(void);
void modCheatsCleanup(void)
{
    int32_t i;
    unloadMapParts(); clearDroppedItems(); checkFishingMap(0, 0);
    if (CONDITION_BUBBLE_ID >= 0) removeConditionBubble(CONDITION_BUBBLE_ID);
    CONDITION_BUBBLE_ID = CONDITION_BUBBLE_TYPE = -1;
    if (HAS_BUTTERFLY == 0) unsetButterfly(BUTTERFLY_ID);
    HAS_BUTTERFLY = -1;
    for (i = 0; i < 6; i++) removeStaticUIBox(i);
    clearTextArea();
}
