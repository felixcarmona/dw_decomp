/*
 * MOD (species): Digimon species beyond the disc's 180 (include/dw/species.h,
 * docs/mods/ids.md "Species beyond 180").
 */
#include <dw/traits.h>
#include <dw/ids.h>
#include <string.h>
#include <dw/entity.h>
#include <dw/file.h>
#include <dw/main.h>
#include <dw/level.h>
#include <dw/memmap.h>
#include <dw/mod_rules.h>
#include <dw/script.h>
#include <dw/sound.h>
#include <dw/species.h>
#include <dw/utils.h>
#include <dw/mod_options.h>
#include <dw/chinese.h>
#include <dw/clock.h>
#include <dw/vs.h>

#include "common.h"

extern int8_t GAME_STATE;
extern int16_t EVOLUTION_TARGET;
extern ModelComponent NPC_MODELS[5];
extern int8_t ITEM_TAKE_DISTANCE[NUM_ORIGINAL_DIGIMON];
extern SkeletonBone *DIGIMON_SKELETONS[NUM_ORIGINAL_DIGIMON];
extern char *PTR_DIGIMON_FILE_NAMES[NUM_ORIGINAL_DIGIMON];
extern uint8_t DIGIMON_VBALL_SOUND_ID[NUM_ORIGINAL_DIGIMON];
extern int16_t ORIGINAL_DIGIMON_TYPES[NUM_ORIGINAL_DIGIMON];
extern uint8_t SPECIES_BATTLE_MUSIC[NUM_ORIGINAL_DIGIMON];
void tickFileReadQueue(int32_t unused);
int32_t isFileReadQueueBusy(void);

int32_t SPECIES_COUNT;
int32_t SPECIES_RECORD_READS;
uint8_t SPECIES_RAISED_BITS[NUM_DIGIMON / 8];
uint8_t SPECIES_RECRUITED_BITS[NUM_DIGIMON / 8];
/* Written from content/tables/city-residents.json by the balance build. */
const uint8_t CITY_RESIDENTS[14] = {0};

static int32_t SPECIES_RECORDS_SECTOR;
/* MOD (record originals): the originals carried by their DIGI.DAT record (species.h) */
static uint8_t SPECIES_RECORD_ORIGINALS[SPECIES_RECORD_ORIGINALS_BYTES];
static int32_t SPECIES_INDEX_SECTOR;
static int32_t SPECIES_PARTNER_COUNT;
static uint16_t SPECIES_PARTNER_IDS[SPECIES_MAX_PARTNERS]; /* the partner list of DIGI.DAT, for the lab menu */
static int32_t SPECIES_FIRST_MEGA;
static SpeciesRecord SPECIES_CACHE[SPECIES_CACHE_SLOTS];
static int16_t SPECIES_CACHE_ID[SPECIES_CACHE_SLOTS];
static uint16_t SPECIES_CACHE_AGE[SPECIES_CACHE_SLOTS];
static uint16_t SPECIES_CACHE_CLOCK;
static int32_t SPECIES_LAST_SLOT;
static uint32_t SPECIES_SECTOR[0x800 / 4];
static SVECTOR CONDITION_FX_COPY __attribute__((aligned(4)));
static uint32_t SPECIES_FALLBACK_PORTRAIT;
static uint32_t SPECIES_CITY_SECTOR; /* optional header extension at 0x38 */
static uint32_t SPECIES_MEDALS_SECTOR; /* MOD (medal view): optional, SPECIES_HEADER_MEDALS */
static uint32_t SPECIES_CHART_SECTOR; /* MOD (chart) */
static uint8_t SPECIES_PORTRAIT_BUFFER[SPECIES_PORTRAIT_SIZE] __attribute__((aligned(4)));
static EvolutionPath NO_EVOLUTION_PATH;
/* what the per-partner rows read for a type that is no partner (zeroes, like the tables past the originals' rows) */
/* what an id that is no species reads (the original read the bytes past DIGIMON_DATA) */
static DigimonPara NO_PARA = { "?" };
static RaiseData NO_RAISE;
static EvoRequirements NO_EVO_REQS;
static EvoStatsGains NO_EVO_GAINS;

static uint8_t SPECIES_VANILLA[SPECIES_VANILLA_BYTES];
static int8_t SPECIES_HAS_VANILLA;
/* MOD (canon levels): {id, level with NEW DIGIMON on, off} (SPECIES_HEADER_LEVEL_OFF) */
static uint8_t SPECIES_LEVEL_SWAP[SPECIES_LEVEL_SWAP_MAX][3];
static int32_t SPECIES_LEVEL_SWAPS;
static void readSpeciesSector(int32_t sector);

/* Only active scalar rows stay resident; both move lists remain in DIGI.DAT. */
typedef struct {
	uint16_t type, move, power;
	uint8_t cost, element;
} SpeciesMoveBalance;
static SpeciesMoveBalance SPECIES_MOVE_BALANCE[SPECIES_BALANCE_SWAP_MAX];
static int32_t SPECIES_MOVE_BALANCES;
static Move SPECIES_MOVE_COPY;

/* the partner's finisher name in the current language: key (type + 1) | MOD_LANG << 12 */
static int32_t SPECIES_FINISHER_NAME_KEY;
static char SPECIES_FINISHER_NAME[28];
extern char *MOVE_NAMES[];

SpeciesRecord *modFinisherRecord(int32_t type, int32_t move, int32_t flag)
{
	SpeciesRecord *rec = getSpeciesRecord(type);

	return (rec != NULL && rec->finisherTech == move && (rec->finisherFlags & flag)) ? rec : NULL;
}

char *modMoveName(int32_t type, int32_t move)
{
	SpeciesRecord *rec = getSpeciesRecord(type);
	int32_t key = (type + 1) | MOD_LANG << 12;

	/* any move reads the name (battle load primes it with 0), only the finisher's shows it */
	if (rec == NULL || rec->finisherName == 0) return MOVE_NAMES[move];
	if (SPECIES_FINISHER_NAME_KEY != key) {
		SPECIES_FINISHER_NAME_KEY = key;
		readSpeciesSector(rec->finisherNameSector + MOD_LANG * rec->finisherNameStride);
		memcpy(SPECIES_FINISHER_NAME, (uint8_t *)SPECIES_SECTOR + rec->finisherNameOffset, sizeof(SPECIES_FINISHER_NAME));
	}
	return rec->finisherTech == move ? SPECIES_FINISHER_NAME : MOVE_NAMES[move];
}

Move *modSpeciesMove(int32_t type, int32_t move)
{
	int32_t i;
	SpeciesMoveBalance *b;
	SpeciesRecord *rec = modFinisherRecord(type, move, SPECIES_FINISHER_PRESENT);

	if (rec != NULL) return &rec->finisherMove;
	for (i = 0; i < SPECIES_MOVE_BALANCES; i++) {
		b = &SPECIES_MOVE_BALANCE[i];
		if (b->type != type || b->move != move) continue;
		SPECIES_MOVE_COPY = MOVE_DATA[move];
		SPECIES_MOVE_COPY.power = b->power;
		SPECIES_MOVE_COPY.mpCost = b->cost;
		SPECIES_MOVE_COPY.special = b->element;
		return &SPECIES_MOVE_COPY;
	}
	return &MOVE_DATA[move];
}

static void applySpeciesMoveBalance(int32_t sector)
{
	int32_t i, count, type;
	uint8_t *row;
	SpeciesMoveBalance *b;
	SPECIES_MOVE_BALANCES = 0;
	if (!sector) return;
	readSpeciesSector(sector);
	count = *(uint16_t *)SPECIES_SECTOR;
	if (count > SPECIES_BALANCE_SWAP_MAX) count = SPECIES_BALANCE_SWAP_MAX;
	for (i = 0; i < count; i++) {
		row = (uint8_t *)SPECIES_SECTOR + 2 + i * 44;
		type = row[0] | row[1] << 8;
		if (type >= NUM_ORIGINAL_DIGIMON) continue;
		row += 2 + (MOD_OPT_NEW_DIGIMON ? 0 : 21);
		memcpy(DIGIMON_DATA[type].moves, row, 16);
		b = &SPECIES_MOVE_BALANCE[SPECIES_MOVE_BALANCES++];
		b->type = type;
		b->move = row[16];
		b->power = row[17] | row[18] << 8;
		b->cost = row[19];
		b->element = row[20];
	}
}

void modApplySpeciesLevels(void)
{
	int32_t i;
	int32_t j;
	uint16_t *row;
	int16_t *target;

	for (i = 0; i < SPECIES_LEVEL_SWAPS; i++) {
		DIGIMON_DATA[SPECIES_LEVEL_SWAP[i][0]].level = SPECIES_LEVEL_SWAP[i][MOD_OPT_NEW_DIGIMON ? 1 : 2];
	}
	/* Read targets on demand: the shared sector buffer costs no additional heap. */
	if (!SPECIES_INDEX_SECTOR) return;
	readSpeciesSector(0);
	row = (uint16_t *)((uint8_t *)SPECIES_SECTOR + SPECIES_HEADER_STATS_OFF);
	j = *row++;
	if (j > SPECIES_STATS_SWAP_MAX) j = SPECIES_STATS_SWAP_MAX;
	for (i = 0; i < j; i++, row += 13) {
		int32_t k;
		if (row[0] >= NUM_ORIGINAL_DIGIMON) continue;
		target = &EVOLUTION_STATS_GAINS[row[0]].hp;
		for (k = 0; k < 6; k++) target[k] = row[1 + (MOD_OPT_NEW_DIGIMON ? 0 : 6) + k];
	}
	/* Explicit on/off path and requirement rows live in a separate sector. */
	i = ((uint32_t *)SPECIES_SECTOR)[SPECIES_HEADER_EVOLUTION_OFF / 4];
	j = ((uint32_t *)SPECIES_SECTOR)[SPECIES_HEADER_BALANCE_OFF / 4];
	applySpeciesMoveBalance(j);
	if (!i) return;
	readSpeciesSector(i);
	row = (uint16_t *)SPECIES_SECTOR;
	j = *row++;
	if (j > SPECIES_EVOLUTION_SWAP_MAX) j = SPECIES_EVOLUTION_SWAP_MAX;
	for (i = 0; i < j; i++, row += 51) {
		int32_t k;
		int16_t *path;
		if (row[0] < 1 || row[0] > 62) continue;
		path = &EVOLUTION_PATHS[row[0] - 1].from[0];
		for (k = 0; k < 11; k++) path[k] = row[1 + (MOD_OPT_NEW_DIGIMON ? 0 : 11) + k];
		target = &EVOLUTION_REQS[row[0]].digimon;
		for (k = 0; k < 14; k++) target[k] = row[23 + (MOD_OPT_NEW_DIGIMON ? 0 : 14) + k];
	}
}

int32_t modNativeItemTargetLevel(int32_t type)
{
	int32_t level = DIGI_PARA(type).level;

	/* Item evolutions always require the stage immediately before the target. */
	return level;
}

int32_t isVanillaSpecies(int32_t type)
{
	if (!SPECIES_HAS_VANILLA) {
		return 1;
	}
	return (uint32_t)type < NUM_DIGIMON && ((SPECIES_VANILLA[type >> 3] >> (type & 7)) & 1);
}

/* Shared by MENU and DOOA; evolution and battle can replace MENU before rebirth. Keep resident. */
int32_t getSpeciesVanillaAs(int32_t type)
{
	SpeciesRecord *rec;

	rec = getSpeciesRecord(type);
	return (rec != NULL && (rec->flags & SPECIES_FLAG_PARTNER)) ? rec->vanillaAs : 0;
}

int32_t getSpeciesTechEffect(int32_t type, int32_t move)
{
	SpeciesRecord *rec;
	int32_t tech;

	tech = DIGI_PARA(type).moves[move - 0x2e];
	rec = getSpeciesRecord(type);
	/* no own effect leaves both fields 0 (tools/species.py), and chunk 0 for technique 0 is technique 0's own */
	if (rec != NULL && rec->ownEffectTech == tech) {
		tech = rec->ownEffectChunk;
	} else if (IS_NEW_MOVE(tech)) { /* MOD (new technique rows) */
		tech = modNewMoveChunk(tech);
	}
	return tech + 0x100;
}

int32_t modBoost(int32_t type, int32_t move, int32_t cost)
{
	Move *mv = modSpeciesMove(type, move);
	int32_t boosted = DIGI_PARA(type).boostedTech == move + 1;
	int32_t value;

	if (cost) {
		value = mv->mpCost;
		if (boosted) value -= (value + 2) / 4; /* a quarter less, rounded; 1 stays 1 */
		if (type == PARTNER_ENTITY.digimonEntity.entity.type) value = modTraitCost(MOD_TRAITS, value); /* MOD (traits): Frugal, the partner's (VS clears MOD_TRAITS); the chart shows other species */
	} else {
		value = mv->power;
		if (boosted) value += value / 8 + 30;
	}
	return value;
}

int32_t isRecordOriginal(int32_t type)
{
	if ((uint32_t)type >= NUM_ORIGINAL_DIGIMON) {
		return 0;
	}
	return (SPECIES_RECORD_ORIGINALS[type >> 3] >> (type & 7)) & 1;
}

EvolutionPath *getEvolutionPath(int32_t type)
{
	SpeciesRecord *rec;

	if (type >= 1 && type < NUM_EVOLVING_DIGIMON) {
		return &EVOLUTION_PATHS[type - 1]; /* a record original among them keeps its row: the links fill it */
	}
	if ((rec = getSpeciesRecord(type)) != NULL &&
	    (rec->flags & SPECIES_FLAG_PARTNER)) {
		/* in the cache slot: kept while the species is the partner (isSpeciesInUse) */
		return &rec->evoPaths;
	}
	return &NO_EVOLUTION_PATH;
}

static void readSpeciesSector(int32_t sector)
{
	/* never in the middle of an asynchronous read (evolution, sounds, overlays) */
	while (isFileReadQueueBusy()) {
		tickFileReadQueue(0);
	}
	readFileSectors(SPECIES_FILE_NAME, SPECIES_SECTOR, sector, 1);
}

/* 1 while a model of the type is in use: its record must stay in the cache */
static int32_t isSpeciesInUse(int32_t type)
{
	int32_t i;

	if (PARTNER_ENTITY.digimonEntity.entity.type == type || EVOLUTION_TARGET == type ||
	    EVO_SEQUENCE_DATA.digimonId == type || MOD_PARTNER_SHOWN == type) { /* MOD (walk form): the Rookie drawn */
		return 1;
	}
	for (i = 0; i < 5; i++) {
		if (NPC_MODELS[i].useCount != 0 && NPC_MODELS[i].digiType == type) {
			return 1;
		}
	}
	return 0;
}

void resetSpeciesFlags(void)
{
	int32_t i;

	for (i = 0; i < NUM_DIGIMON / 8; i++) {
		SPECIES_RAISED_BITS[i] = 0;
		SPECIES_RECRUITED_BITS[i] = 0;
	}
}

int32_t isDigimonRecruited(int32_t type)
{
	if ((uint32_t)type < NUM_RECRUITABLE_DIGIMON) {
		return isTriggerSet((uint16_t)(TRIGGER_RECRUITED_BASE + type)) != 0;
	}
	if ((uint32_t)type >= NUM_DIGIMON) {
		return 0;
	}
	return (SPECIES_RECRUITED_BITS[type >> 3] >> (type & 7)) & 1;
}

void setDigimonRecruited(int32_t type)
{
	if ((uint32_t)type < NUM_RECRUITABLE_DIGIMON) {
		setTrigger((uint16_t)(TRIGGER_RECRUITED_BASE + type));
	} else if ((uint32_t)type < NUM_DIGIMON) {
		SPECIES_RECRUITED_BITS[type >> 3] |= 1 << (type & 7);
	}
}

/* the partner rows of a new species: its record's partner block (a non-partner has zero rows) */
RaiseData *getSpeciesRaise(int32_t type)
{
	SpeciesRecord *rec;

	rec = getSpeciesRecord(type);
	return (rec != NULL && (rec->flags & SPECIES_FLAG_PARTNER)) ? &rec->raise : &NO_RAISE;
}

RaiseData *raiseRow(int32_t type)
{
	if ((uint32_t)type < NUM_ORIGINAL_DIGIMON) {
		return &RAISE_DATA[type];
	}
	return getSpeciesRaise(type);
}

EvoRequirements *getSpeciesEvoReqs(int32_t type)
{
	SpeciesRecord *rec;

	rec = getSpeciesRecord(type);
	return (rec != NULL && (rec->flags & SPECIES_FLAG_PARTNER)) ? &rec->evoReqs : &NO_EVO_REQS;
}

EvoStatsGains *getSpeciesEvoGains(int32_t type)
{
	SpeciesRecord *rec;

	rec = getSpeciesRecord(type);
	return (rec != NULL && (rec->flags & SPECIES_FLAG_PARTNER)) ? &rec->evoGains : &NO_EVO_GAINS;
}

EvoRequirements *evoReqRow(int32_t type)
{
	if ((uint32_t)type < NUM_ORIGINAL_DIGIMON) {
		return &EVOLUTION_REQS[type];
	}
	return getSpeciesEvoReqs(type);
}

EvoStatsGains *evoGainsRow(int32_t type)
{
	if ((uint32_t)type < NUM_ORIGINAL_DIGIMON) {
		return &EVOLUTION_STATS_GAINS[type];
	}
	return getSpeciesEvoGains(type);
}

int32_t getItemTakeDistance(int32_t type)
{
	SpeciesRecord *rec;

	if (type >= 1 && type < NUM_ORIGINAL_DIGIMON) {
		return ITEM_TAKE_DISTANCE[type - 1]; /* the originals' table is by type - 1 */
	}
	rec = getSpeciesRecord(type);
	return (rec != NULL && (rec->flags & SPECIES_FLAG_PARTNER)) ? rec->itemTakeDistance : 10;
}

/* the VLALL voice of a partner type (15 for the tamer, 0 or a non-partner) */
int32_t getPartnerVlallSoundId(int32_t type)
{
	SpeciesRecord *rec;

	if (type <= 0) {
		return 15;
	}
	if (type < NUM_ORIGINAL_DIGIMON) {
		return DIGIMON_VLALL_SOUND_ID[type];
	}
	rec = getSpeciesRecord(type);
	return (rec != NULL && (rec->flags & SPECIES_FLAG_PARTNER)) ? rec->vlallId : 15;
}

static int16_t EXTRA_PARENT[SPECIES_EXTRA_PARENTS];		/* 0: unused */
static DigimonId EXTRA_TO[SPECIES_EXTRA_PARENTS][SPECIES_EXTRA_TARGETS];	/* 0: empty */

int32_t getEvolutionExtraTargets(int32_t type, DigimonId **targets)
{
	int32_t k;
	int32_t n;

	for (k = 0; k < SPECIES_EXTRA_PARENTS; k++) {
		if (EXTRA_PARENT[k] == type && type > 0) {
			for (n = 0; n < SPECIES_EXTRA_TARGETS && EXTRA_TO[k][n] > 0; n++) {
			}
			*targets = EXTRA_TO[k];
			return n;
		}
	}
	return 0;
}

/* MOD (chart lists): the Baby II of extra list k (0: none) and its targets */
int32_t getEvolutionExtraParent(int32_t k, DigimonId **targets)
{
	*targets = EXTRA_TO[k];
	return EXTRA_PARENT[k];
}

/* a Baby II's Rookie target with every "to" slot taken: into its extra list */
static void addExtraTarget(int32_t orig, int32_t other)
{
	int32_t k;
	int32_t j;

	if (DIGIMON_DATA[orig].level != 2) {
		return;
	}
	for (k = 0; k < SPECIES_EXTRA_PARENTS && EXTRA_PARENT[k] != orig && EXTRA_PARENT[k] != 0; k++) {
	}
	if (k == SPECIES_EXTRA_PARENTS) {
		return;
	}
	EXTRA_PARENT[k] = orig;
	for (j = 0; j < SPECIES_EXTRA_TARGETS && EXTRA_TO[k][j] != other && EXTRA_TO[k][j] > 0; j++) {
	}
	if (j < SPECIES_EXTRA_TARGETS) {
		EXTRA_TO[k][j] = other;
	}
}

static void addEvolutionLink(int32_t orig, int32_t other, int32_t isFrom)
{
	EvolutionPath *path;
	DigimonId *list;
	int32_t n;
	int32_t j;

	if (orig < 1 || orig >= NUM_EVOLVING_DIGIMON) {
		return;
	}
	path = &EVOLUTION_PATHS[orig - 1];
	list = isFrom ? path->from : path->to;
	n = isFrom ? 5 : 6;
	for (j = 0; j < n && list[j] != other; j++) {
	}
	if (j < n) {
		return;
	}
	for (j = 0; j < n && list[j] != -1; j++) {
	}
	if (j < n) {
		list[j] = other;
	} else if (!isFrom) {
		addExtraTarget(orig, other); /* MOD (evolution) */
	}
}

/*
 * MOD (record originals): the record's rows over the resident tables of an original it carries (at boot; the
 * record stays on the disc, read into the cache when its model, skeleton or paths are needed).
 */
static void copyRecordOriginal(int32_t type)
{
	SpeciesRecord *rec;

	rec = getSpeciesRecord(type);
	if (rec == NULL) {
		return;
	}
	DIGIMON_DATA[type] = rec->para;
	DIGIMON_VBALL_SOUND_ID[type] = rec->vballId;
	SPECIES_BATTLE_MUSIC[type] = rec->battleMusic;
	if (type <= 0xb0) {
		ORIGINAL_DIGIMON_TYPES[type] = rec->originalType;
	}
	if (rec->flags & SPECIES_FLAG_PARTNER) {
		RAISE_DATA[type] = rec->raise;
		EVOLUTION_REQS[type] = rec->evoReqs;
		EVOLUTION_STATS_GAINS[type] = rec->evoGains;
		ITEM_TAKE_DISTANCE[type - 1] = rec->itemTakeDistance;
		DIGIMON_VLALL_SOUND_ID[type] = rec->vlallId;
	}
}

void initializeSpecies(void)
{
	SpeciesHeader *header;
	FileLookup lookup;
	int32_t count;
	int32_t i;
	SpeciesPartnerList *partners;
	SpeciesLinks *links;
	uint8_t hasRecordOriginals;

	SPECIES_COUNT = NUM_ORIGINAL_DIGIMON;
	SPECIES_RECORD_READS = 0;
	SPECIES_INDEX_SECTOR = 0;
	SPECIES_FALLBACK_PORTRAIT = 0;
	SPECIES_CHART_SECTOR = 0;
	SPECIES_CITY_SECTOR = 0;
	SPECIES_MEDALS_SECTOR = 0;
	SPECIES_PARTNER_COUNT = 0;
	SPECIES_FIRST_MEGA = 0;
	SPECIES_LEVEL_SWAPS = 0;
	for (i = 0; i < SPECIES_RECORD_ORIGINALS_BYTES; i++) {
		SPECIES_RECORD_ORIGINALS[i] = 0;
	}
	resetSpeciesFlags();
	for (i = 0; i < 16; i++) {
		NO_PARA.moves[i] = 0xFF;
	}
	for (i = 0; i < 5; i++) {
		NO_EVOLUTION_PATH.from[i] = -1;
	}
	for (i = 0; i < 6; i++) {
		NO_EVOLUTION_PATH.to[i] = -1;
	}
	SPECIES_CACHE_CLOCK = 0;
	SPECIES_LAST_SLOT = 0;
	for (i = 0; i < SPECIES_CACHE_SLOTS; i++) {
		SPECIES_CACHE_ID[i] = -1;
		SPECIES_CACHE_AGE[i] = 0;
	}
	if (lookupFileTable(&lookup, SPECIES_FILE_NAME) == 0 || lookup.size < 0x800) {
		return;
	}
	readSpeciesSector(0);
	header = (SpeciesHeader *)SPECIES_SECTOR;
	if (header->magic[0] != 'D' || header->magic[1] != 'I' || header->magic[2] != 'G' ||
	    header->magic[3] != 'I' || header->version != SPECIES_VERSION ||
	    header->recordSize != SPECIES_RECORD_SIZE || header->firstRecord != 0) {
		return;
	}
	count = header->count;
	if (count > NUM_DIGIMON) {
		count = NUM_DIGIMON;
	}
	/* MOD (record originals): a file of 180 ids is read when it carries originals */
	hasRecordOriginals = 0;
	for (i = 0; i < SPECIES_RECORD_ORIGINALS_BYTES; i++) {
		hasRecordOriginals |= ((uint8_t *)SPECIES_SECTOR)[SPECIES_HEADER_RECORD_ORIGINALS + i];
	}
	if (count < NUM_ORIGINAL_DIGIMON || (count == NUM_ORIGINAL_DIGIMON && hasRecordOriginals == 0)) {
		return;
	}
	for (i = 0; i < SPECIES_RECORD_ORIGINALS_BYTES; i++) {
		SPECIES_RECORD_ORIGINALS[i] = ((uint8_t *)SPECIES_SECTOR)[SPECIES_HEADER_RECORD_ORIGINALS + i];
	}
	SPECIES_HAS_VANILLA = 0;
	for (i = 0; i < SPECIES_VANILLA_BYTES; i++) {
		SPECIES_VANILLA[i] = ((uint8_t *)SPECIES_SECTOR)[SPECIES_HEADER_VANILLA + i];
		SPECIES_HAS_VANILLA |= SPECIES_VANILLA[i] != 0;
	}
	/* MOD (canon levels): the originals' levels with NEW DIGIMON on and off */
	for (i = 0; i < ((uint8_t *)SPECIES_SECTOR)[SPECIES_HEADER_LEVEL_OFF] && i < SPECIES_LEVEL_SWAP_MAX; i++) {
		SPECIES_LEVEL_SWAP[i][0] = ((uint8_t *)SPECIES_SECTOR)[SPECIES_HEADER_LEVEL_OFF + 1 + i * 3];
		SPECIES_LEVEL_SWAP[i][1] = ((uint8_t *)SPECIES_SECTOR)[SPECIES_HEADER_LEVEL_OFF + 2 + i * 3];
		SPECIES_LEVEL_SWAP[i][2] = ((uint8_t *)SPECIES_SECTOR)[SPECIES_HEADER_LEVEL_OFF + 3 + i * 3];
	}
	SPECIES_LEVEL_SWAPS = i;
	SPECIES_FALLBACK_PORTRAIT = header->fallbackPortrait;
	SPECIES_CHART_SECTOR = header->chartSector;
	SPECIES_CITY_SECTOR = ((uint32_t *)header)[14];
	SPECIES_MEDALS_SECTOR = ((uint32_t *)header)[SPECIES_HEADER_MEDALS / 4];
	SPECIES_RECORDS_SECTOR = header->recordsSector;
	SPECIES_INDEX_SECTOR = header->indexSector;
	SPECIES_COUNT = count;
	/* the partner list (first Mega) and the evolution links with the original species */
	readSpeciesSector(SPECIES_INDEX_SECTOR);
	partners = (SpeciesPartnerList *)SPECIES_SECTOR;
	SPECIES_PARTNER_COUNT = partners->count > SPECIES_MAX_PARTNERS ? SPECIES_MAX_PARTNERS : partners->count;
	SPECIES_FIRST_MEGA = partners->firstMega;
	for (i = 0; i < SPECIES_PARTNER_COUNT; i++) {
		SPECIES_PARTNER_IDS[i] = partners->ids[i];
	}
	readSpeciesSector(SPECIES_INDEX_SECTOR + 1);
	links = (SpeciesLinks *)SPECIES_SECTOR;
	for (i = 0; i < links->count && i < SPECIES_MAX_LINKS; i++) {
		if (links->link[i][1] & SPECIES_LINK_FROM) {
			addEvolutionLink(links->link[i][0], links->link[i][1] & ~SPECIES_LINK_FROM, 1);
		} else {
			addEvolutionLink(links->link[i][0], links->link[i][1], 0);
		}
	}
	for (i = 1; i < NUM_ORIGINAL_DIGIMON; i++) {
		if (isRecordOriginal(i)) {
			copyRecordOriginal(i);
		}
	}
	modApplySpeciesLevels();
}

int32_t getSpeciesPartnerCount(void)
{
	return SPECIES_PARTNER_COUNT;
}

/* the n-th partner species id of DIGI.DAT (0 <= n < getSpeciesPartnerCount()) */
int32_t getSpeciesPartnerId(int32_t n)
{
	if (n < 0 || n >= SPECIES_PARTNER_COUNT) {
		return -1;
	}
	return SPECIES_PARTNER_IDS[n];
}

int32_t getFirstMegaSpecies(void)
{
	return SPECIES_FIRST_MEGA;
}

SpeciesRecord *getSpeciesRecord(int32_t type)
{
	int32_t i;
	int32_t slot;
	int32_t oldest;
	int32_t age;

	if ((type < NUM_ORIGINAL_DIGIMON && !isRecordOriginal(type)) || type >= SPECIES_COUNT) {
		return NULL;
	}
	SPECIES_CACHE_CLOCK++;
	/* the slot of the last hit first: the partner is asked for several times a frame */
	i = SPECIES_LAST_SLOT;
	if (SPECIES_CACHE_ID[i] == type) {
		SPECIES_CACHE_AGE[i] = SPECIES_CACHE_CLOCK;
		return (SPECIES_CACHE[i].flags & SPECIES_FLAG_DEFINED) ? &SPECIES_CACHE[i] : NULL;
	}
	for (i = 0; i < SPECIES_CACHE_SLOTS; i++) {
		if (SPECIES_CACHE_ID[i] == type) {
			SPECIES_CACHE_AGE[i] = SPECIES_CACHE_CLOCK;
			SPECIES_LAST_SLOT = i;
			return (SPECIES_CACHE[i].flags & SPECIES_FLAG_DEFINED) ? &SPECIES_CACHE[i] : NULL;
		}
	}
	/* a free slot, else the least recently used one whose species is not in use */
	slot = -1;
	oldest = -1;
	for (i = 0; i < SPECIES_CACHE_SLOTS; i++) {
		if (SPECIES_CACHE_ID[i] == -1) {
			slot = i;
			break;
		}
		age = (uint16_t)(SPECIES_CACHE_CLOCK - SPECIES_CACHE_AGE[i]);
		if (age > oldest && !isSpeciesInUse(SPECIES_CACHE_ID[i])) {
			oldest = age;
			slot = i;
		}
	}
	if (slot == -1) {
		slot = 0;
		for (i = 1; i < SPECIES_CACHE_SLOTS; i++) {
			if ((uint16_t)(SPECIES_CACHE_CLOCK - SPECIES_CACHE_AGE[i]) >
			    (uint16_t)(SPECIES_CACHE_CLOCK - SPECIES_CACHE_AGE[slot])) {
				slot = i;
			}
		}
	}
	readSpeciesSector(SPECIES_RECORDS_SECTOR + type / SPECIES_RECORDS_PER_SECTOR);
	memcpy(&SPECIES_CACHE[slot], (SpeciesRecord *)SPECIES_SECTOR + type % SPECIES_RECORDS_PER_SECTOR,
	       SPECIES_RECORD_SIZE);
	SPECIES_RECORD_READS++;
	SPECIES_CACHE_ID[slot] = type;
	SPECIES_CACHE_AGE[slot] = SPECIES_CACHE_CLOCK;
	SPECIES_LAST_SLOT = slot;
	return (SPECIES_CACHE[slot].flags & SPECIES_FLAG_DEFINED) ? &SPECIES_CACHE[slot] : NULL;
}

/* MOD (heap): out of line, not static inline in params.h: inlined at each of its call sites it cost the main
 * executable 2,000 bytes more (and the overlays more again) */
DigimonPara *digimonPara(int32_t type)
{
	if ((uint32_t)type < NUM_ORIGINAL_DIGIMON) {
		return &DIGIMON_DATA[type];
	}
	return getSpeciesPara(type);
}

DigimonPara *getSpeciesPara(int32_t type)
{
	SpeciesRecord *rec;

	rec = getSpeciesRecord(type);
	if (rec == NULL) {
		return &NO_PARA;
	}
	return MOD_LANG_IS_ZH(MOD_LANG) ? zhSpeciesPara(&rec->para, type) : &rec->para;
}

int32_t isValidDigimonType(int32_t type)
{
	SpeciesRecord *rec;

	if ((uint32_t)type < NUM_ORIGINAL_DIGIMON && !isRecordOriginal(type)) {
		return 1;
	}
	rec = getSpeciesRecord(type);
	return rec != NULL && (rec->modelName[0] != '\0' || rec->modelSize != 0);
}

int32_t isPartnerModelFit(int32_t type)
{
	SpeciesRecord *rec;

	if ((uint32_t)type < NUM_ORIGINAL_DIGIMON && !isRecordOriginal(type)) {
		return 1; /* the originals and the partner-only files of the mods fit the original size */
	}
	rec = getSpeciesRecord(type);
	return rec != NULL && rec->modelSize <= PARTNER_MMD_MAX;
}

SkeletonBone *getDigimonSkeleton(int32_t type)
{
	SpeciesRecord *rec;

	if (((uint32_t)type < NUM_ORIGINAL_DIGIMON && !isRecordOriginal(type)) || (rec = getSpeciesRecord(type)) == NULL) {
		return DIGIMON_SKELETONS[type];
	}
	return rec->bones;
}

int32_t getDigimonVballId(int32_t type)
{
	SpeciesRecord *rec;

	if (((uint32_t)type < NUM_ORIGINAL_DIGIMON && !isRecordOriginal(type)) || (rec = getSpeciesRecord(type)) == NULL) {
		return DIGIMON_VBALL_SOUND_ID[type];
	}
	return rec->vballId | (rec->vballHigh << 8);
}

extern uint8_t SPECIES_BATTLE_MUSIC[NUM_ORIGINAL_DIGIMON];

int32_t getSpeciesBattleMusic(int32_t type)
{
	SpeciesRecord *rec;

	if ((uint32_t)type < NUM_ORIGINAL_DIGIMON) {
		return SPECIES_BATTLE_MUSIC[type];
	}
	if ((rec = getSpeciesRecord(type)) == NULL) {
		return 1;
	}
	return rec->battleMusic;
}

int32_t getDigimonModelRef(int32_t type, char **file, int32_t *sector, int32_t *size)
{
	SpeciesRecord *rec;

	if ((uint32_t)type < NUM_ORIGINAL_DIGIMON && !isRecordOriginal(type)) {
		*file = NULL;
		*sector = 0;
		*size = 0;
		return 1;
	}
	rec = getSpeciesRecord(type);
	if (rec == NULL) {
		return 0;
	}
	if (rec->modelName[0] != '\0') {
		/* an original model under another id: the path is built from modelName */
		*file = NULL;
		*sector = 0;
		*size = 0;
		return 1;
	}
	*file = SPECIES_FILE_NAME;
	*sector = rec->modelSector;
	*size = rec->modelSize;
	return rec->modelSize != 0;
}

/* the 4-letter model name of a type (CHDAT\MMDn\NAME.MMD) */
char *getDigimonModelName(int32_t type)
{
	SpeciesRecord *rec;

	if (((uint32_t)type < NUM_ORIGINAL_DIGIMON && !isRecordOriginal(type)) || (rec = getSpeciesRecord(type)) == NULL) {
		return PTR_DIGIMON_FILE_NAMES[type];
	}
	return rec->modelName;
}

#define TAMER_LOOK_FILE		"TAMER.DAT"

int32_t getDigimonTextureRef(int32_t type, char **file, int32_t *sector, int32_t *sectors)
{
	SpeciesRecord *rec;

	if (((uint32_t)type < NUM_ORIGINAL_DIGIMON && !isRecordOriginal(type)) || (rec = getSpeciesRecord(type)) == NULL) {
		/* ALLTIM.TIM: entry `type`, 9 sectors each */
		*file = "ALLTIM.TIM";
		*sector = type * 9;
		*sectors = 9;
		return 1;
	}
	*file = rec->texFile == SPECIES_TEX_ARCHIVE ? SPECIES_FILE_NAME : "ALLTIM.TIM";
	*sector = rec->texSector;
	*sectors = rec->texSectors;
	return 1;
}

int8_t *getTrainingAnimRow(int8_t (*table)[2], int32_t type, int32_t which)
{
	SpeciesRecord *rec;

	if (((uint32_t)type < NUM_ORIGINAL_DIGIMON && !isRecordOriginal(type)) || (rec = getSpeciesRecord(type)) == NULL) {
		return table[type];
	}
	return which == 0 ? rec->trainingAnims : rec->training2Anims;
}

/* MOD (dcb-import): effect origins (include/dw/species.h, SpeciesEffectOrigin) */
extern SVECTOR CONDITION_FX_OFFSETS[177];
int32_t getOriginalType(int32_t type);

int16_t *getSpeciesEffectOrigin(int32_t type, int16_t *borrowed)
{
	SpeciesRecord *rec;
	SpeciesEffectOrigin *o;
	int32_t i;

	rec = getSpeciesRecord(type);
	if (rec == NULL) {
		return borrowed;
	}
	for (i = 0; i < rec->numEffectOrigins && i < SPECIES_EFFECT_ORIGINS; i++) {
		o = &rec->effectOrigins[i];
		if (o->from[0] != borrowed[0]) {
			continue;
		}
		if (o->from[1] == SPECIES_ANY_OFFSET ||
		    (o->from[1] == borrowed[1] && o->from[2] == borrowed[2] && o->from[3] == borrowed[3])) {
			/* lives in the record cache slot, which is kept while the model is in use */
			return o->to;
		}
	}
	return borrowed;
}

SVECTOR *getConditionFxOffset(int32_t type)
{
	SpeciesRecord *rec;

	rec = getSpeciesRecord(type);
	if (rec != NULL && (rec->flags & SPECIES_FLAG_COND_FX)) {
		/* the record's x, y, z, bone are 2-aligned: the GTE loads an SVECTOR with LWC2, which needs 4 (the
		 * condition bubble of a hungry WarGrowlmon crashed on it) */
		CONDITION_FX_COPY.vx = rec->conditionFx[0];
		CONDITION_FX_COPY.vy = rec->conditionFx[1];
		CONDITION_FX_COPY.vz = rec->conditionFx[2];
		CONDITION_FX_COPY.pad = rec->conditionFx[3];
		return &CONDITION_FX_COPY;
	}
	return &CONDITION_FX_OFFSETS[getOriginalType(type)];
}

/*
 * MOD (portraits): the icon of a species. The record of the type is read like the cache does (the originals'
 * records 0..179 exist in DIGI.DAT too, so a partner-only original can have an icon), then the sector of the
 * icon; the CLUT and the 32x32 image are copied to `dest`.
 */
int32_t getSpeciesPortrait(int32_t type, void *dest)
{
	SpeciesRecord *rec;
	uint32_t ref;
	int32_t own;

	if (SPECIES_INDEX_SECTOR == 0) {
		return -1;
	}
	ref = 0;
	if (type >= NUM_ORIGINAL_DIGIMON && (rec = getSpeciesRecord(type)) != NULL) {
		ref = rec->portrait;
	} else if (type > 0 && type < NUM_ORIGINAL_DIGIMON) {
		readSpeciesSector(SPECIES_RECORDS_SECTOR + type / SPECIES_RECORDS_PER_SECTOR);
		ref = ((SpeciesRecord *)SPECIES_SECTOR + type % SPECIES_RECORDS_PER_SECTOR)->portrait;
	}
	own = ref != 0;
	if (!own) {
		ref = SPECIES_FALLBACK_PORTRAIT;
	}
	if (ref == 0) {
		memset(dest, 0, SPECIES_PORTRAIT_SIZE);
		return 0;
	}
	readSpeciesSector(ref & 0xFFFFFF);
	memcpy(dest, (uint8_t *)SPECIES_SECTOR + (ref >> 24) * SPECIES_PORTRAIT_SIZE, SPECIES_PORTRAIT_SIZE);
	return own;
}

void loadSpeciesPortrait(int32_t type, int32_t x, int32_t y, int32_t rows, int32_t clutX, int32_t clutY)
{
	RECT rect;

	if (getSpeciesPortrait(type, SPECIES_PORTRAIT_BUFFER) < 0) {
		return;
	}
	setRECT(&rect, clutX, clutY, 16, 1);
	LoadImage(&rect, (u_long *)SPECIES_PORTRAIT_BUFFER);
	setRECT(&rect, x, y, 8, rows);
	LoadImage(&rect, (u_long *)(SPECIES_PORTRAIT_BUFFER + 0x20));
	DrawSync(0);
}

uint8_t *readSpeciesChart(int32_t k, int32_t city)
{
	uint32_t sector;

	sector = city == 2 ? SPECIES_MEDALS_SECTOR : city ? SPECIES_CITY_SECTOR : SPECIES_CHART_SECTOR;
	if (SPECIES_INDEX_SECTOR == 0 || sector == 0) {
		return NULL;
	}
	readSpeciesSector(sector + k);
	return (uint8_t *)SPECIES_SECTOR;
}

/* MOD (chart page in one read): every CD read pays a seek, about 60 ms, whatever its length */
int32_t readSpeciesChartSectors(int32_t k, int32_t count, void *buffer, int32_t city)
{
	uint32_t sector;

	sector = city ? SPECIES_CITY_SECTOR : SPECIES_CHART_SECTOR;
	if (SPECIES_INDEX_SECTOR == 0 || sector == 0) {
		return 0;
	}
	while (isFileReadQueueBusy()) {
		tickFileReadQueue(0);
	}
	readFileSectors(SPECIES_FILE_NAME, buffer, sector + k, count);
	return 1;
}

/*
 * MOD (cold animations): see COLD_ANIM_FLAG in species.h. Returns where the animation's first word is, or NULL when it cannot
 * be played (not the partner, a model not in DIGI.DAT, a bad entry): the caller then starts nothing, as for a missing slot.
 */
uint8_t COLD_ANIM_BUFFER[COLD_ANIM_MAX];

/*
 * MOD (cold animations with 8 MB of RAM): a console has 2 MB, mirrored through the 8 MB window, so a word and the same word 2 MB
 * up are one. With real RAM there, the partner's cold part stays above 2 MB and its animations start without the disc; a clip
 * past COLD_CACHE_SECTORS still reads the disc, as everything does with 2 MB (MOD_COLD_CACHE_TYPE -1).
 */
#define COLD_CACHE		((uint8_t *)0x80200000)
#define COLD_CACHE_SECTORS	32 /* 64 KB: largest import 61,304 B, plus 4,232 B */
#define COLD_CACHE_MIN_TYPE	180
#define RAM_PROBE_VALUE		0x5AA5C33Cu

static uint32_t RAM_PROBE;
int32_t MOD_COLD_CACHE_TYPE = -1;	/* the species in the cache, 0 none yet, -1 no RAM above 2 MB */

int32_t modProbeRam(void)
{
	volatile uint32_t *low = &RAM_PROBE;
	volatile uint32_t *high = (volatile uint32_t *)((uint8_t *)&RAM_PROBE + 0x200000);

	*low = RAM_PROBE_VALUE;
	*high = ~RAM_PROBE_VALUE;
	if (*low != RAM_PROBE_VALUE || *high != ~RAM_PROBE_VALUE) {
		return 0;
	}
	MOD_COLD_CACHE_TYPE = 0;
	return 1;
}

/* From the partner's normal field tick: once for each species, while nothing else is reading */
void refreshColdCache(void)
{
	int32_t type = modShownType(&PARTNER_ENTITY.digimonEntity.entity); /* MOD (walk form): the model's, not the partner's */
	char *file;
	int32_t sector;
	int32_t size;

	if (MOD_COLD_CACHE_TYPE < 0 || MOD_COLD_CACHE_TYPE == type || type < COLD_CACHE_MIN_TYPE || isFileReadQueueBusy()) {
		return;
	}
	MOD_COLD_CACHE_TYPE = type;
	if (getDigimonModelRef(type, &file, &sector, &size) && file != NULL) {
		readFileSectors(file, COLD_CACHE, sector + ((size + 0x7FF) >> 11), COLD_CACHE_SECTORS);
	}
}

/*
 * MOD (cold animations with 2 MB): in the world a cold clip no longer stops the game for the disc. The partner holds its pose,
 * with the clip as its animation and a frame count nothing reaches, so whatever waits for the clip keeps waiting; the file queue
 * reads the clip, tickAnimation asks here each tick, and it starts when it has arrived. The clip shares COLD_ANIM_BUFFER with the
 * one being played, so the animation does not advance meanwhile.
 */
uint32_t MOD_COLD_PENDING;		/* the table entry the partner waits for, 0 none */
static uint32_t COLD_READY;		/* the entry COLD_ANIM_BUFFER holds until overwritten */
static uint8_t COLD_READ_BUSY;		/* the file queue's flag */
static uint8_t COLD_PENDING_ANIM;
void startAnimation(Entity *entity, uint8_t animId);
int32_t addFileReadRequestSection(char *path, uint8_t *buffer, int32_t offset, int32_t sectors, uint8_t *isRunning, int32_t a, int32_t b);

/* A model load changes the meaning of every table entry, even for the same species. */
void invalidateColdAnimation(void)
{
	COLD_READY = 0;
	MOD_COLD_PENDING = 0;
	MOD_COLD_CACHE_TYPE = -(MOD_COLD_CACHE_TYPE < 0);
}

/* tickAnimation, for an entity whose animation is off */
void tickColdAnimation(Entity *entity)
{
	if (entity == (Entity *)&PARTNER_ENTITY.digimonEntity.entity && MOD_COLD_PENDING != 0 && !COLD_READ_BUSY) {
		startAnimation(entity, COLD_PENDING_ANIM);
	}
}

/* MOD (tamer looks): see species.h */
#define TAMER_COLD_BUFFER	(TAMER_MODEL_BUFFER + TAMER_MMD_MAX - TAMER_COLD_MAX)
#define TAMER_COLD_CACHE	((uint8_t *)0x80210000) /* with RAM above 2 MB: right after the partner's cache */
extern uint8_t TAMER_MODEL_BUFFER[];
void uploadModelTexture(void *textureData, void *component);
void modSmoothMapReset(void);
uint8_t MOD_TAMER_STATE[TAMER_STATE_SIZE] __attribute__((section(".sbss"), aligned(4)));
/* MOD (walk form): model.c's WALK AS ROOKIE state (that file's small data is not linked) */
int16_t MOD_PARTNER_SHOWN;
int16_t MOD_WALK_SWAP_VBLANKS;
static uint32_t TAMER_COLD_READY;	/* the entry the buffer's tail holds */
static uint16_t TAMER_COLD_SECTOR;	/* 0: the loaded tamer has no cold entries */
static uint8_t TAMER_COLD_CACHED;

/* The loader and the relinking live in the EVL overlay's tail (config/us/overlay.ld, look_ui): that memory is free
 * in the world, and the overlay is read when a look is asked for and its tail is not there. */
#define LOOK_UI_MAGIC	0x4B4F4F4C
extern const uint32_t lookPageMagic[]; /* game_menu.c, in the tail (an array here: not addressed through gp) */
int32_t lookTamerLoad(void *component);
void lookTamerRelook(void);
void concatStrings(char *dst, char *src1, char *src2);
extern char MAIN_D_8011D484[];
extern char MAIN_D_801340E4[];
#define LOOK_TIM_PALETTE	20	/* the first palette row inside a TIM */
#define LOOK_HAIR_ROW	1	/* the hair's palette row (tools/tamer_looks/wig.py) */
#define LOOK_LEVELS	0xC0	/* in the file's first sector: the brightness of each of the row's sixteen tones */
void lookHairPalette(uint16_t *row, uint8_t *rgb, uint8_t *levels);
/* A garment (tools/tamer_looks/shirts.py, legs.py, shoes.py): objects read behind a look's model, which has none of
 * them. A backpack (backpacks.py) is a garment with no objects: its polygons go into the shirt's torso. A garment's
 * first sector: */
#define LOOK_SHIRT_OBJECTS	11	/* of the garments together */
#define LOOK_SHIRT_TABLE	0x04	/* per object where its corners, normals and polygons are */
#define LOOK_SHIRT_SEAT	0x3C	/* trousers: the texel of plain cloth the seat is drawn with (u, v) */
#define LOOK_SHIRT_RECIPE	0x40
#define LOOK_SHIRT_RECTS	0x90
#define LOOK_SHIRT_PIXELS	0xA0
#define LOOK_SHAFT		0x600	/* shoes: a boot's leg: u16 polygons (0: none), then its corners, normals and polygons */
#define LOOK_SHAFT_CORNERS	11
#define LOOK_SHAFT_BYTES	320
#define LOOK_PACK		0x400	/* a backpack: u16 polygons (0: none), their bytes, corners, 0; then corners, normals, polygons */
#define LOOK_SHIRT_ROOM		2	/* a shirt's flags (byte 3): its torso keeps room for a backpack, */
#define LOOK_SHIRT_STRAPS	4	/* and one more drawing follows its own: its trunk with a backpack's straps */
#define LOOK_SHIRT_OWN		16	/* any garment: the tamer's own, which keeps its colours with colour 0 */
#define LOOK_SHIRT_SLEEVES	32	/* a shirt whose arms are drawn in the row two below its own, in the same tones */
#define LOOK_SEAT_PRIMS	16	/* a shirt's last polygons are the seat: the trousers' cloth when they are not the original's */
LookShirtRecipe lookShirtRecipe[LOOK_GARMENTS];
uint16_t lookShirtRow[LOOK_GARMENTS][16];
void lookShirtPalette(uint16_t *row, LookShirtRecipe *recipe, uint8_t *rgb);
/* the shirt: the torso, the upper arms, the forearms; the trousers: each thigh and shin; the shoes: the feet; then how
 * many each garment has (the backpack none), its palette row, and where its count and its directory are in the file's first sector (in u16s) */
const uint16_t lookShirtObjects[LOOK_SHIRT_OBJECTS + 4 * LOOK_GARMENTS] = { 0, 2, 3, 5, 6, 8, 9, 11, 12, 10, 13,
	5, 4, 2, 0, 2, 5, 7, 3, 0x68, 0x6D, 0x6E, 0x6F, 0x200, 0xA0, 0x240, 0x120 };
/* The original tamer's cap in a cloth colour (the hair colour's byte, with no hairstyle): its nine greys of wool, from
 * the light to the shade; the letters of its band stay. It is drawn in the hair's palette row. */
const LookShirtRecipe lookCapRecipe = { { 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
	                                { 0, 0, 0, 0, 0, 0, 0, 255, 224, 192, 160, 128, 100, 72, 44, 16 }, { 0 } };
#define LOOK_CAP(texture) \
	if (MOD_TAMER_HAIR && head[0x69]) { \
		lookShirtPalette((uint16_t *)((texture) + LOOK_TIM_PALETTE + 32 * LOOK_HAIR_ROW), (LookShirtRecipe *)&lookCapRecipe, \
		                 (uint8_t *)head + LOOK_CLOTH + LOOK_CLOTH_SIZE * (MOD_TAMER_HAIR % head[0x69])); \
	}
#define LOOK_GARMENT_OBJECTS(g)	lookShirtObjects[LOOK_SHIRT_OBJECTS + (g)]
#define LOOK_GARMENT_ROW(g)	lookShirtObjects[LOOK_SHIRT_OBJECTS + LOOK_GARMENTS + (g)]
#define LOOK_GARMENT_COUNT(g)	lookShirtObjects[LOOK_SHIRT_OBJECTS + 2 * LOOK_GARMENTS + (g)]
#define LOOK_GARMENT_DIR(g)	lookShirtObjects[LOOK_SHIRT_OBJECTS + 3 * LOOK_GARMENTS + (g)]

void modLookOverlay(void)
{
	if (lookPageMagic[0] != LOOK_UI_MAGIC) {
		loadDynamicLibrary(EVL_REL, NULL, 0, NULL, NULL);
	}
}

/* The texture and the resident model of the chosen look; 0 = load the disc's tamer (the original with his own
 * face, or no file) */
int32_t modLoadTamerLook(void *component)
{
	TAMER_COLD_SECTOR = 0;
	/* nothing chosen at all: no need of the overlay (it tells the original tamer in colours he does not show itself) */
	if ((((uint32_t *)MOD_TAMER_STATE)[0] | ((uint32_t *)MOD_TAMER_STATE)[1] | ((uint32_t *)MOD_TAMER_STATE)[2]) == 0) {
		return 0;
	}
	modLookOverlay();
	return lookTamerLoad(component);
}

void modTamerRelook(void)
{
	modLookOverlay();
	lookTamerRelook();
}

/* The hair's palette row for a colour: tone i shows colour * level / 128. Tone 0 is the transparent one; the others
 * carry the top bit so that black hair is never read as transparent. */
void lookHairPalette(uint16_t *row, uint8_t *rgb, uint8_t *levels)
{
	int32_t i;
	int32_t k;
	uint32_t c;
	uint32_t v;

	row[0] = 0;
	for (i = 1; i < 16; i++) {
		v = 0x8000;
		for (k = 0; k < 3; k++) {
			c = (((rgb[k] * levels[i]) >> 7) + 4) >> 3;
			v |= (c > 31 ? 31 : c) << (5 * k);
		}
		row[i] = v;
	}
}

/* The skin in another tone: each of its colours times the tone's red, green and blue (of 128). The skin is some tones
 * of the hands' and neck's palette row, of the face's and of the original sleeves' (a bit per tone), and the tones a
 * garment's recipe gives it (bare arms and legs). */
const uint8_t lookSkinTones[TAMER_SKIN_COUNT - 1][3] = { { 132, 137, 151 }, { 120, 112, 105 }, { 106, 93, 84 }, { 86, 70, 63 },
	                                                 { 59, 48, 46 } };
const uint16_t lookSkinRows[8] = { 0x43BF, 0, 0, 0, 0x2000, 0, 0x23FE, 0 };
uint32_t lookSkinColour(uint32_t c)
{
	const uint8_t *f;
	uint32_t out = c & 0x8000;
	uint32_t v;
	int32_t k;

	if (MOD_TAMER_SKIN == 0 || MOD_TAMER_SKIN >= TAMER_SKIN_COUNT || (c & 0x7FFF) == 0) {
		return c;
	}
	f = lookSkinTones[MOD_TAMER_SKIN - 1];
	for (k = 0; k < 15; k += 5) {
		v = (((c >> k) & 31) * *f++ + 64) >> 7;
		out |= (v > 31 ? 31 : v) << k;
	}
	return out;
}

void lookSkinTexture(uint8_t *texture)
{
	uint16_t *row = (uint16_t *)(texture + LOOK_TIM_PALETTE);
	int32_t i;

	for (i = 0; i < 128; i++, row++) {
		if ((lookSkinRows[i >> 4] >> (i & 15)) & 1) {
			*row = lookSkinColour(*row);
		}
	}
}

/* A garment's palette row for a cloth colour (its shade, the colour, its light and the second colour: LOOK_CLOTH). Per
 * tone the recipe says whether it stays, is a fixed colour, or lies between two of those at a level of 128: from the
 * shade (0) through the colour (128) to the light (255), or from black to the second colour or to the shade. */
void lookShirtPalette(uint16_t *row, LookShirtRecipe *recipe, uint8_t *rgb)
{
	int32_t i;
	int32_t k;
	int32_t w;
	uint32_t c;
	uint32_t v;
	const uint8_t *a;
	const uint8_t *b;

	for (i = 0; i < 16; i++) {
		w = recipe->levels[i];
		switch (recipe->ways[i]) {
		case 0:
			continue;
		case 3:
			row[i] = recipe->fixed[i] | 0x8000;
			continue;
		case 5: /* bare skin */
			row[i] = lookSkinColour(recipe->fixed[i] | 0x8000);
			continue;
		case 1:
			a = rgb;
			if (w > 128) {
				a = rgb + 3;
				w -= 128;
			}
			b = a + 3;
			break;
		default:
			a = NULL;
			b = recipe->ways[i] == 2 ? rgb + 9 : rgb;
			break;
		}
		v = 0x8000;
		for (k = 0; k < 3; k++) {
			c = ((a != NULL ? a[k] * (128 - w) : 0) + b[k] * w) >> 10;
			v |= (c > 31 ? 31 : c) << (5 * k);
		}
		row[i] = v;
	}
}

/* Small hands, the girl's: each hand's corners five eighths as far from the wrist. The model has just been read: its objects
 * still hold offsets from their table. */
#define LOOK_HANDS	((1 << 4) | (1 << 7))	/* the objects that are hands */
void lookTamerHands(void)
{
	uint32_t *object = (uint32_t *)(TAMER_MODEL_BUFFER + *(uint32_t *)TAMER_MODEL_BUFFER + 12);
	int16_t *v;
	int32_t i;
	int32_t n;

	if (!MOD_TAMER_HANDS) {
		return;
	}
	for (i = 0; i < 8; i++, object += 7) {
		if ((LOOK_HANDS >> i) & 1) {
			v = (int16_t *)((uint8_t *)(object - 7 * i) + object[0]);
			for (n = object[1] * 4; n > 0; n--, v++) {
				*v = (*v * 5) >> 3;
			}
		}
	}
}

int32_t lookTamerLoad(void *component)
{
	uint16_t *head = (uint16_t *)TAMER_MODEL_BUFFER;
	/* a garment's first sector: nothing is in the buffer's tail while a tamer loads, and the geometry read behind
	 * the model, in whole sectors, never reaches the tail's second sector */
	uint8_t *first = TAMER_COLD_BUFFER + 0x800;
	uint16_t table[LOOK_SHIRT_OBJECTS * 6];
	uint16_t at[LOOK_GARMENTS + 1]; /* where each garment's geometry goes, in 4-byte words from the buffer's start */
	uint16_t sectors[LOOK_GARMENTS][2];
	uint8_t *texture;
	uint8_t *pixels;
	uint8_t *from;
	uint8_t *rect;
	uint8_t *to;
	uint16_t *row;
	uint16_t *t;
	uint32_t *object;
	uint32_t *entry;
	uint32_t *prim;
	uint16_t *pack;
	uint32_t seat;
	int32_t worn[LOOK_GARMENTS];
	int32_t slim;
	int32_t room;
	int32_t sector;
	int32_t words;
	int32_t tim;
	int32_t cold;
	int32_t g;
	int32_t i;
	int32_t k;
	int32_t n;
	char path[32];

	TAMER_COLD_SECTOR = 0;
	TAMER_COLD_READY = 0;
	TAMER_COLD_CACHED = 0;
	if (!modFileOnDisc(TAMER_LOOK_FILE)) {
		return 0;
	}
	readFileSectors(TAMER_LOOK_FILE, head, 0, 1);
	for (g = 0, k = 0; g < LOOK_GARMENTS; g++) {
		worn[g] = MOD_TAMER_STATE[3 + 2 * g] < head[LOOK_GARMENT_COUNT(g)] ? MOD_TAMER_STATE[3 + 2 * g] : 0;
		k |= worn[g] | MOD_TAMER_STATE[4 + 2 * g];
	}
	if (worn[0] == 0 && (worn[3] != 0 || MOD_TAMER_STATE[10] != 0)) {
		/* the original shirt has its backpack in it: under another one, one of another colour, or none, it is one
		 * of the two shirts that follow those he chooses from, the same hoodie without it */
		worn[0] = head[0x68] + (worn[3] == TAMER_PACK_NONE);
	}
	if (MOD_TAMER_LOOK == 0 && k == 0) {
		/* the original tamer with another face, cap colour, skin or small hands: the disc's model, and his texture with that face; these textures
		 * follow the looks' own */
		k = MOD_TAMER_FACE < head[7] ? MOD_TAMER_FACE : 0;
		if (k == 0 && !MOD_TAMER_STATE[11] && !MOD_TAMER_HAIR) {
			return 0;
		}
		modSmoothMapReset();
		texture = malloc3(0x4800);
		readFileSectors(TAMER_LOOK_FILE, texture, k == 0 ? head[0x6C] : head[3] + 9 * (head[7] - 1 + k), 9);
		LOOK_CAP(texture);
		lookSkinTexture(texture);
		uploadModelTexture(texture, component);
		free3(texture);
		concatStrings(path, MAIN_D_8011D484, getDigimonModelName(0));
		concatStrings(path, path, MAIN_D_801340E4);
		readFile(path, TAMER_MODEL_BUFFER);
		lookTamerHands();
		return 1;
	}
	if (MOD_TAMER_LOOK == 0) { /* the original tamer in other clothes: his model without them */
		sector = head[0x6A];
		words = head[0x6B];
		tim = MOD_TAMER_FACE == 0 || MOD_TAMER_FACE >= head[7] ? head[0x6C] : head[3] + 9 * (head[7] - 1 + MOD_TAMER_FACE);
	} else {
		sector = head[8 + 2 * (MOD_TAMER_LOOK - 1)];
		words = head[9 + 2 * (MOD_TAMER_LOOK - 1)];
		tim = head[3] + (MOD_TAMER_FACE < head[7] ? MOD_TAMER_FACE * 9 : 0); /* one texture per face */
	}
	if (MOD_TAMER_LOOK > head[2] || head[6] == 0 || head[0x68] == 0 || head[0x69] == 0 || head[0x6D] == 0 ||
	    head[0x6E] == 0 || head[0x6F] == 0) {
		return 0;
	}
	cold = head[4];
	if (MOD_COLD_CACHE_TYPE >= 0) {
		readFileSectors(TAMER_LOOK_FILE, TAMER_COLD_CACHE, cold, head[5]);
		TAMER_COLD_CACHED = 1;
	}
	modSmoothMapReset();
	texture = malloc3(0x4800);
	readFileSectors(TAMER_LOOK_FILE, texture, tim, 9);
	if (MOD_TAMER_LOOK != 0) {
		lookHairPalette((uint16_t *)(texture + LOOK_TIM_PALETTE + 32 * LOOK_HAIR_ROW),
		                (uint8_t *)head + 0x80 + 3 * (MOD_TAMER_HAIR % head[6]), (uint8_t *)head + LOOK_LEVELS);
	} else {
		LOOK_CAP(texture);
	}
	/* each garment: its drawing over the texture, its colour in its palette row. The backpack's first sector is read
	 * last and stays: its polygons are taken from it further down. */
	pixels = texture + 8 + *(uint32_t *)(texture + 8) + 12;
	at[0] = words;
	seat = 0;
	slim = 0;
	room = 0;
	for (g = 0, t = table; g < LOOK_GARMENTS; g++) {
		sectors[g][0] = head[LOOK_GARMENT_DIR(g) + 2 * worn[g]];
		sectors[g][1] = head[LOOK_GARMENT_DIR(g) + 2 * worn[g] + 1];
		readFileSectors(TAMER_LOOK_FILE, first, sectors[g][0], 1);
		if (g == 1 && (worn[g] != 0 || MOD_TAMER_STATE[6] != 0)) {
			seat = *(uint16_t *)(first + LOOK_SHIRT_SEAT);
			slim = first[3] & 1;
		}
		n = first[2];
		if (g == 0) {
			room = first[3] & LOOK_SHIRT_ROOM;
			if ((first[3] & LOOK_SHIRT_STRAPS) && worn[3] != TAMER_PACK_NONE) {
				n++;
			}
		}
		for (i = 0; i < LOOK_GARMENT_OBJECTS(g) * 6; i++) {
			*t++ = ((uint16_t *)(first + LOOK_SHIRT_TABLE))[i];
		}
		from = first + LOOK_SHIRT_PIXELS;
		for (i = 0; i < n; i++) {
			rect = first + LOOK_SHIRT_RECTS + 4 * i; /* first byte of a row, first row, bytes, rows */
			for (k = 0; k < rect[3]; k++, from += rect[2]) {
				memcpy(pixels + (rect[1] + k) * 128 + rect[0], from, rect[2]);
			}
		}
		memcpy(&lookShirtRecipe[g], first + LOOK_SHIRT_RECIPE, sizeof(lookShirtRecipe[g]));
		row = (uint16_t *)(texture + LOOK_TIM_PALETTE + 32 * LOOK_GARMENT_ROW(g));
		k = MOD_TAMER_STATE[4 + 2 * g];
		if (!(first[3] & LOOK_SHIRT_OWN) || k != 0) {
			lookShirtPalette(row, &lookShirtRecipe[g], (uint8_t *)head + LOOK_CLOTH + LOOK_CLOTH_SIZE * (k % head[0x69]));
			if (first[3] & LOOK_SHIRT_SLEEVES) {
				memcpy(row + 33, row + 1, 12);
				row[43] = row[0];
			}
		}
		memcpy(lookShirtRow[g], row, sizeof(lookShirtRow[g]));
		if (at[g] * 4 + (sectors[g][1] << 11) > TAMER_MMD_MAX) {
			free3(texture);
			return 0;
		}
		at[g + 1] = at[g] + (*(uint16_t *)first + 3) / 4;
	}
	lookSkinTexture(texture);
	uploadModelTexture(texture, component);
	free3(texture);
	readFileSectors(TAMER_LOOK_FILE, TAMER_MODEL_BUFFER, sector, (words * 4 + 0x7FF) >> 11);
	object = (uint32_t *)(TAMER_MODEL_BUFFER + *(uint32_t *)TAMER_MODEL_BUFFER + 12);
	pack = (uint16_t *)(first + LOOK_PACK);
	for (g = 0, t = table, n = 0; g < LOOK_GARMENTS - 1; g++) {
		to = TAMER_MODEL_BUFFER + at[g] * 4;
		readFileSectors(TAMER_LOOK_FILE, to, sectors[g][0] + 1, sectors[g][1]);
		if (g == 0 && seat != 0) {
			/* the seat under other trousers: their palette row, the next one, and one texel of their cloth. It is the
			 * torso's last polygons: with no depth buffer, polygons that share a bucket of the ordering table are drawn
			 * last to first, so the seat, inside the shirt, goes under its hem instead of over it */
			prim = (uint32_t *)(to + t[4]);
			for (i = LOOK_SEAT_PRIMS; i < t[5]; i++) {
				prim += 1 + ((prim[0] >> 8) & 0xFF);
			}
			for (i = 0; i < LOOK_SEAT_PRIMS; i++) {
				k = (prim[0] >> 24) & 8 ? 4 : 3; /* a quad or a triangle: so many texture coordinates */
				prim[1] += 0x400000;
				while (k > 0) {
					prim[k] = (prim[k] & 0xFFFF0000) | seat;
					k--;
				}
				prim += 1 + ((prim[0] >> 8) & 0xFF);
			}
		}
		if (g == 0 && room && pack[0] != 0) {
			/* the backpack: into the room the torso keeps for it, its first corners and normals and right before its
			 * polygons */
			memcpy(to + t[0], pack + 4, pack[2] * 8);
			memcpy(to + t[2], (uint8_t *)(pack + 4) + pack[2] * 8, pack[2] * 8);
			t[4] -= pack[1];
			memcpy(to + t[4], (uint8_t *)(pack + 4) + pack[2] * 16, pack[1]);
			t[5] += pack[0];
		}
		if (g == 0 && slim) { /* a boot's leg is in the shoes' first sector: once more, over the backpack's */
			readFileSectors(TAMER_LOOK_FILE, first, sectors[2][0], 1);
		}
		/* the garment's objects take their places in the model's table, before its offsets become addresses */
		for (i = 0; i < LOOK_GARMENT_OBJECTS(g); i++, t += 6, n++) {
			if (g == 1 && (i & 1) && slim && *(uint16_t *)(first + LOOK_SHAFT) != 0) {
				/* a shin under a boot: the boot's leg goes into the room slim trousers keep for it */
				memcpy(to + t[0], first + LOOK_SHAFT + 4, LOOK_SHAFT_CORNERS * 8);
				memcpy(to + t[2], first + LOOK_SHAFT + 4 + LOOK_SHAFT_CORNERS * 8, LOOK_SHAFT_CORNERS * 8);
				t[4] -= LOOK_SHAFT_BYTES;
				memcpy(to + t[4], first + LOOK_SHAFT + 4 + LOOK_SHAFT_CORNERS * 16, LOOK_SHAFT_BYTES);
				t[5] += *(uint16_t *)(first + LOOK_SHAFT);
			}
			entry = object + 7 * lookShirtObjects[n];
			for (k = 0; k < 6; k += 2) {
				entry[k] = to - (uint8_t *)object + t[k];
				entry[k + 1] = t[k + 1];
			}
		}
	}
	lookTamerHands();
	TAMER_COLD_SECTOR = cold;
	return 1;
}

/* A scene animation of a look: from the cache above 2 MB, else read (the game waits) into the buffer's tail */
static uint8_t *loadTamerColdAnimation(uint32_t entry)
{
	int32_t offset = (entry & 0xFFFF) * 4;
	int32_t length = ((entry >> 16) & 0x7FFF) * 4;
	int32_t count = ((offset & 0x7FF) + length + 0x7FF) >> 11;

	if (TAMER_COLD_SECTOR == 0 || length == 0 || (count << 11) > TAMER_COLD_MAX) {
		return NULL;
	}
	if (TAMER_COLD_CACHED) {
		return TAMER_COLD_CACHE + offset;
	}
	if (entry != TAMER_COLD_READY) {
		while (COLD_READ_BUSY) { /* the partner's read in flight */
			tickFileReadQueue(0);
		}
		readFileSectors(TAMER_LOOK_FILE, TAMER_COLD_BUFFER, TAMER_COLD_SECTOR + (offset >> 11), count);
		TAMER_COLD_READY = entry;
	}
	return TAMER_COLD_BUFFER + (offset & 0x7FF);
}

/* Reads a cold animation of the tamer's look ahead of its use, where the disc is being read anyway (a gym's load) */
void modTamerColdPrefetch(int32_t animId)
{
	uint32_t *table = (uint32_t *)TAMER_ENTITY.entity.animPtr;

	if (TAMER_COLD_SECTOR != 0 && table != NULL && (table[animId] & COLD_ANIM_FLAG)) {
		loadTamerColdAnimation(table[animId]);
	}
}

uint8_t *loadColdAnimation(void *ent, uint32_t entry, int32_t animId)
{
	Entity *entity = ent;
	char *file;
	int32_t sector;
	int32_t size;
	int32_t first;
	int32_t count;
	int32_t offset;
	int32_t length;

	if (entity == &TAMER_ENTITY.entity) {
		return loadTamerColdAnimation(entry);
	}
	if (entity != (Entity *)&PARTNER_ENTITY.digimonEntity.entity) {
		return NULL;
	}
	offset = (entry & 0xFFFF) * 4;
	length = ((entry >> 16) & 0x7FFF) * 4;
	if (modShownType(entity) == MOD_COLD_CACHE_TYPE && offset + length <= COLD_CACHE_SECTORS << 11) { /* MOD (walk form) */
		return COLD_CACHE + offset;
	}
	if (entry == COLD_READY && animId == COLD_PENDING_ANIM && !COLD_READ_BUSY) {
		MOD_COLD_PENDING = 0;
		return COLD_ANIM_BUFFER + (offset & 0x7FF);
	}
	if (!getDigimonModelRef(modShownType(entity), &file, &sector, &size) || file == NULL) {
		return NULL;
	}
	count = ((offset & 0x7FF) + length + 0x7FF) >> 11;
	if (length == 0 || (count << 11) > COLD_ANIM_MAX) {
		return NULL;
	}
	first = sector + ((size + 0x7FF) >> 11) + (offset >> 11);
	while (COLD_READ_BUSY) { /* finish any write before reusing the shared buffer */
		tickFileReadQueue(0);
	}
	COLD_READY = entry; /* replaces the old key; usable only after the read finishes */
	MOD_COLD_PENDING = 0;
	COLD_PENDING_ANIM = animId;
	if (MOD_COLD_CACHE_TYPE < 0 && GAME_STATE == 0) {
		addFileReadRequestSection(file, COLD_ANIM_BUFFER, first, count, &COLD_READ_BUSY, 0, 0);
		entity->anim.animId = animId;
		entity->anim.animFrame = 1;
		entity->anim.frameCount = 0x7FFF;
		entity->anim.loopCount = 0;
		entity->anim.animFlag &= ~1;
		MOD_COLD_PENDING = entry;
		return NULL;
	}
	readFileSectors(file, COLD_ANIM_BUFFER, first, count);
	return COLD_ANIM_BUFFER + (offset & 0x7FF);
}

/* MOD (species rules as data): see mod_rules.h. Every row starts empty (species -1) and tools/balance.py writes them from content/tables/species-rules.json */
int16_t MOD_MODEL_SCALE[MOD_MODEL_SCALE_ROWS][2] = { [0 ... MOD_MODEL_SCALE_ROWS - 1] = { -1, -1 } };
int16_t MOD_ANIM_TEXTURE[MOD_ANIM_TEXTURE_ROWS][2] = { [0 ... MOD_ANIM_TEXTURE_ROWS - 1] = { -1, -1 } };

int32_t modModelScale(int32_t type)
{
	int32_t i;

	for (i = 0; i < MOD_MODEL_SCALE_ROWS; i++) {
		if (MOD_MODEL_SCALE[i][0] == type && MOD_MODEL_SCALE[i][1] > 0) {
			return MOD_MODEL_SCALE[i][1] * 0x1000 / 100;
		}
	}
	return 0x1000;
}

int32_t modAnimatedTextureWidth(int32_t type)
{
	int32_t i;

	for (i = 0; i < MOD_ANIM_TEXTURE_ROWS; i++) {
		if (MOD_ANIM_TEXTURE[i][0] == type && MOD_ANIM_TEXTURE[i][1] > 0) {
			return MOD_ANIM_TEXTURE[i][1];
		}
	}
	return 0;
}

/* MOD (departed partner, vs.h) */
extern uint8_t SAVE_FILE[];
#define DEPARTED_RECS ((RegisteredDigimon *)(SAVE_FILE + REGISTERED_SAVE_OFFSET))

static RegisteredDigimon *departedFrom(int32_t i, int32_t mark)
{
	RegisteredDigimon *r;

	for (; i < REGISTERED_COUNT; i++) {
		r = &DEPARTED_RECS[i];
		if (r->digimonId != 0 && ((uint8_t)r->name[13] & mark) == mark && isValidDigimonType(registeredSpecies(r))) return r;
	}
	return NULL;
}

RegisteredDigimon *departedWaiting(void)
{
	return departedFrom(0, REGISTERED_DEPARTED | REGISTERED_WAITING);
}

RegisteredDigimon *departedShown(void)
{
	int32_t n = SCRIPT_STATE_PTR->wregs[DEPARTED_SHOWN_WREG];

	return n >= 1 && n <= REGISTERED_COUNT ? &DEPARTED_RECS[n - 1] : NULL;
}

/* CALL_ROUTINE 4, 5 and 0x11 (mode 0, 1, 2): the next departed registration after the one shown; the one that waits, if
 * the cemetery's NPC is it; none. The text then names it and the scratch pstats and {shopvar} hold its life. */
void departedShow(int32_t mode)
{
	uint16_t *shown = &SCRIPT_STATE_PTR->wregs[DEPARTED_SHOWN_WREG];
	RegisteredDigimon *r = NULL;
	uint32_t life;

	if (mode == 0) r = departedFrom(*shown <= REGISTERED_COUNT ? *shown : REGISTERED_COUNT, REGISTERED_DEPARTED);
	else if (mode == 1 && SCRIPT_STATE_PTR->wregs[DEPARTED_HERE_WREG]) r = departedWaiting();
	*shown = r != NULL ? r - DEPARTED_RECS + 1 : 0;
	writePStat(DEPARTED_PSTAT, r != NULL);
	if (r == NULL) return;
	life = departedLife(r);
	writePStat(DEPARTED_PSTAT + 1, DEPARTED_DAYS(life));
	writePStat(DEPARTED_PSTAT + 2, DEPARTED_CUPS(life));
	writePStat(DEPARTED_PSTAT + 3, departedNamed(r));
	{
		/* what its spirit leaves: its level, and which stat was its highest (offense, defense, brains, speed, HP, MP; the
		 * order of the chips, items 23 to 28). HP and MP count a tenth */
		int32_t v[6], i, best = 0;

		v[0] = r->offense & 0x3FFF;
		v[1] = r->defense & 0x3FFF;
		v[2] = r->brains & 0x3FFF;
		v[3] = r->speed & 0x3FFF;
		v[4] = r->hp / 10;
		v[5] = r->mp / 10;
		for (i = 1; i < 6; i++) {
			if (v[i] > v[best]) best = i;
		}
		writePStat(DEPARTED_PSTAT + 4, DIGI_PARA(registeredSpecies(r)).level);
		writePStat(DEPARTED_PSTAT + 5, best);
	}
	SHOP_VARIABLE = DEPARTED_WINS(life);
}

/* a battle won (cup 0) or a cup won (cup 1) by the living partner */
void departedLifeCount(int32_t cup)
{
	uint16_t *w = &SCRIPT_STATE_PTR->wregs[DEPARTED_LIFE_WREG];

	if (cup) {
		if ((*w >> 10) < 0x3F) *w += 1 << 10;
	} else if ((*w & 0x3FF) < 0x3FF) {
		(*w)++;
	}
}

int32_t departedGhost(int32_t type)
{
	RegisteredDigimon *r;

	if (CURRENT_SCREEN != DEPARTED_SCREEN || !SCRIPT_STATE_PTR->wregs[DEPARTED_HERE_WREG]) return 0;
	r = departedWaiting();
	return r != NULL && registeredSpecies(r) == type;
}

/* Keep script/map identities stable while field NPCs use the disc originals.
 * Battle/tournament requests retain their type; partner loading bypasses it. */
int32_t npcSpeciesType(int32_t type, int32_t reverse)
{
    static const int16_t twins[][2] = {
        {119, 462}, {120, 463}, {121, 464}, {122, 465},
        {123, 466}, {124, 467}, {126, 468}
    };
    int32_t i;
    /* MOD (Chaos Generals): with NEW DIGIMON off the three rematch bosses are the original Machinedramon */
    if (!MOD_OPT_NEW_DIGIMON && type >= 478 && type <= 480) return 115;
    if (!reverse && GAME_STATE != 0) return type;
    /* MOD (departed partner): at night the cemetery's NPC is the partner that waits, as it was */
    if (!reverse && type == DEPARTED_NPC && CURRENT_SCREEN == DEPARTED_SCREEN) {
        RegisteredDigimon *r = DEPARTED_NIGHT(HOUR) && isTriggerSet(DEPARTED_TRIGGER) ? departedWaiting() : NULL;

        SCRIPT_STATE_PTR->wregs[DEPARTED_HERE_WREG] = r != NULL;
        if (r != NULL) return registeredSpecies(r);
    }
    for (i = 0; i < 7; i++) {
        if (twins[i][reverse != 0] == type) return twins[i][reverse == 0];
    }
    return type;
}

/*
 * MOD (flat sprites): a flattened Digimon is drawn as one of four 16x16 frames of its own texture
 * (renderFlatDigimon: idle, idle 2, attack, hurt). The originals keep them at u 0xE0/0xF0, v 0x60/0x70 with CLUT
 * row 15; a texture the build made (tools/flatsprite.py) ends, after the TIM, with "FLT2", the (u, v) of each frame
 * and their four CLUT rows. Kept per texture slot (its CLUT column: 0 the tamer, 1 the partner, 2..6 the NPC slots) when
 * the texture is uploaded.
 */
static uint32_t FLAT_SPRITES[7][3];
static const uint32_t FLAT_SPRITE_NATIVE[3] = { 0x60F060E0, 0x70F070E0, 0x0F0F0F0F };

uint8_t *getFlatSprite(ModelComponent *model)
{
	uint32_t i;

	i = model->clutPage & 0x3F;
	return (uint8_t *)(i < 7 ? FLAT_SPRITES[i] : FLAT_SPRITE_NATIVE);
}

void loadFlatSprite(void *textureData, ModelComponent *model)
{
	uint32_t *tim;
	uint32_t *dst;
	const uint32_t *src;
	uint8_t *p;

	tim = textureData;
	dst = (uint32_t *)getFlatSprite(model);
	if (dst == FLAT_SPRITE_NATIVE) {
		return;
	}
	p = (uint8_t *)tim + 8 + tim[2]; /* past the CLUT block (a model texture has one), then the pixel block */
	p += *(uint32_t *)p;
	src = FLAT_SPRITE_NATIVE;
	if (p + 16 <= (uint8_t *)tim + 0x4800 && *(uint32_t *)p == 0x32544C46) { /* "FLT2" */
		src = (uint32_t *)p + 1;
	}
	dst[0] = src[0];
	dst[1] = src[1];
	dst[2] = src[2];
}
