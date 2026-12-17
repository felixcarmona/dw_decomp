#include <inline_n.h>
#include <libetc.h>
#include <libgs.h>

#include <dw/anim.h>
#include <dw/btl.h>
#include <dw/combat.h>
#include <dw/entity.h>
#include <dw/garbage.h>
#include <dw/graphics.h>
#include <dw/ids.h>
#include <dw/mod_options.h> /* MOD (quick battle start) */
#include <dw/mod_hard.h> /* MOD (danger mark): the scaling a fight applies, so the mark judges the fight */
#include <dw/species.h>
#include <dw/item.h>
#include <dw/main.h>
#include <dw/math.h>
#include <dw/mod_present.h>
#include <dw/params.h>
#include <dw/screen.h>
#include <dw/script.h>
#include <dw/tamer.h>
#include <dw/sound.h>
#include <dw/sound_async.h>
#include <dw/tfs_stream.h> /* MOD (post-battle stall) */
#include <dw/types.h>
#include <dw/utils.h>
#include <dw/version.h>
#include <dw/world_object.h>
#include <dw/mod_battle.h>
#include <dw/screen.h>
#include <dw/mod_wide.h>

#define BTL_FINISHER_TIM	((char *)BATTLE_FINISHER_TIM_ADDR)
#define BTL_FINISHER_MODEL	((char *)BATTLE_FINISHER_MODEL_ADDR)
#define BTL_CONFUSION_MODEL	((char *)BATTLE_CONFUSION_MODEL_ADDR)
#define BTL_STUN_MODEL		((char *)BATTLE_STUN_MODEL_ADDR)
#define BTL_BUFF_MODEL		((TMDModel *)BATTLE_BUFF_MODEL_ADDR)

#define NUM_CONCAVE_SCREENS	18

typedef struct {
	uint8_t unk[8];
	int16_t frame;
	int16_t type;
} FleeBubbleState;

extern int32_t VIEWPORT_DISTANCE;
extern int32_t ACTIVE_FRAMEBUFFER;
extern GsOT GS_ORDERING_TABLE[];
extern PACKET GS_WORK_BASES[2][0x14000];
extern DR_OFFSET DR_OFFSETS[2];

int32_t isInvisible(Entity *entity);
void getEntityTile(Entity *entity, int8_t *outTileX, int8_t *outTileY);
int32_t isLinearPathBlocked(int32_t x1, int32_t y1, int32_t x2, int32_t y2);
int32_t worldPosToScreenPos(SVECTOR *pos, DVECTOR *out);
void tickPartnerWaypoints(void);
void partnerTickCollision(void);
int32_t entityGetTechFromAnim(Entity *entity, int32_t anim);
void initializeBuffModel(TMDModel *model);
void initializeBuffModelObject(void);
void BTL_initializeBattleItemParticles(void);
void BTL_initializeUnk2(void);
void BTL_initializeUnk3(void);
void BTL_initializeFinisherAuraModel(char *tim, char *base);
void BTL_initializePoisonBubble(void);
void BTL_initializeConfusionEffect(char *base);
void BTL_initializeStunEffect(char *base);
char *BTL_initializeEFEEngine(char *base);
void BTL_loadMoveEFE(int16_t *moves, int16_t *effectIds, int8_t *isLoaded);
int32_t isScreenConcave(void);
void loadBattleData(int32_t entityId, int32_t count);
void loadBattleDataTick();
void handleBattleIdle(DigimonEntity *entity, Stats *stats, int32_t flags);
void setFleeBubble(int16_t id, int16_t v);
void renderFleeBubble(int32_t instanceId);
void removeFleeBubble(int32_t id);
int32_t handleBattleStart(int32_t id);
void startBattleIdleAnimation(DigimonEntity *entity, Stats *stats, uint16_t flags);

static void *btl_functions[] = {
	startBattleIdleAnimation,
	handleBattleStart,
	removeFleeBubble,
	renderFleeBubble,
	setFleeBubble,
	handleBattleIdle,
	loadBattleDataTick,
	loadBattleData,
	isScreenConcave,
};

// clang-format off
uint8_t FLEE_BUBBLE_SCALE[10] = {
	0x64, 0x68, 0x6c, 0x70, 0x74, 0x78, 0x74, 0x70,
	0x6c, 0x68,
};

/* MOD (species JSON): the battle track (font 0x21) of a wild enemy, by type; was ENEMY_MUSIC_MAPPING[48]
 * (types 67..111; rows 45..47 were never read). Written from content/species/*.json "battle_music"
 * after linking (tools/balance.py build); types >= 180 read their DIGI.DAT record. */
uint8_t SPECIES_BATTLE_MUSIC[NUM_ORIGINAL_DIGIMON] = {
	0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
	0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
	0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
	0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
	0x01, 0x01, 0x01, 0x02, 0x02, 0x02, 0x02, 0x02, 0x01, 0x02, 0x02, 0x02, 0x01, 0x02, 0x02, 0x02,
	0x02, 0x02, 0x02, 0x02, 0x02, 0x01, 0x02, 0x02, 0x01, 0x01, 0x01, 0x01, 0x01, 0x02, 0x02, 0x02,
	0x02, 0x02, 0x02, 0x02, 0x01, 0x02, 0x02, 0x02, 0x01, 0x01, 0x01, 0x02, 0x01, 0x02, 0x02, 0x02,
	0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
	0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
	0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
	0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
	0x01, 0x01, 0x01, 0x01,
};

uint8_t FLEE_CHANCES[12] = {
	0x3c, 0x46, 0x64, 0x50, 0x3c, 0x64, 0x5a, 0x64,
	0x1e, 0x00, 0x00, 0x00,
};

uint8_t CONCAVE_SCREENS[NUM_CONCAVE_SCREENS] = {
	0xa6, 0xa7, 0xd2, 0xd4, 0xdb, 0xe2, 0xe3, 0xe4,
	0xf7, 0xf8, 0xf9, 0xfd, 0xfe, 0xa1, 0x84, 0x02,
	0x0d, 0x65,
};
// clang-format on

uint8_t IS_PREDEFINED_BATTLE;
int8_t LOAD_EFE_STATE;

FleeBubbleState FLEE_BUBBLE_DATA[8];

int32_t isScreenConcave(void)
{
	int32_t i;

	if (isNewScreen(CURRENT_SCREEN)) { /* MOD (screens beyond 255): the record's flag */
		return (getScreenFlags(CURRENT_SCREEN) & SCREEN_FLAG_CONCAVE) != 0;
	}
	for (i = 0; i < NUM_CONCAVE_SCREENS; ++i) {
		if (CURRENT_SCREEN == CONCAVE_SCREENS[i]) {
			return 1;
		}
	}

	return 0;
}

void loadBattleDataTick(void)
{
	/* MOD (fps): rendered by the shared tick / present helper (main.c) */
	modTickStart(MOD_PRESENT_BATTLE);
	POLLED_INPUT = PadRead(1);
	ACTIVE_FRAMEBUFFER = GsGetActiveBuff();
	ACTIVE_ORDERING_TABLE = &GS_ORDERING_TABLE[ACTIVE_FRAMEBUFFER];
	GsSetWorkBase(GS_WORK_BASES[ACTIVE_FRAMEBUFFER]);
	GsClearOt(0, 0, ACTIVE_ORDERING_TABLE);
	tickObjects();
	modPresent(MOD_PRESENT_BATTLE, NULL);
	POLLED_INPUT_PREVIOUS = POLLED_INPUT;
}

void handleBattleIdle(entity, stats, flags)
	DigimonEntity *entity;
	Stats *stats;
	uint16_t flags;
{
	if ((NO_AI_FLAG == 0) || (&entity->entity != FINISHING_ENTITY)) {
		if ((entity->entity.anim.animId != 0x21) &&
		    (entity->entity.anim.animId != 0x22)) {
			startBattleIdleAnimation(entity, &entity->stats, flags);
		}
	}
}

GARBAGE(setFleeBubble, 9);

void setFleeBubble(int16_t id, int16_t v)
{
	FLEE_BUBBLE_DATA[id - 2].frame = 0;
	FLEE_BUBBLE_DATA[id - 2].type = v;
	addObject(0x196, id, NULL, renderFleeBubble);
}

void removeFleeBubble(id)
	int16_t id;
{
	removeObject(0x196, id);
}

void startBattleIdleAnimation(DigimonEntity *entity, Stats *stats,
			      uint16_t flags)
{
	int32_t f;
	int32_t anim;

	f = 1;
	if (!(flags & 1)) {
		if (stats->current.currentHP > (stats->base.hp / 5)) {
			f = 0;
		}
	}
	if (f != 0) {
		anim = 0x22;
	} else {
		anim = 0x21;
	}
	startAnimation(&entity->entity, (uint8_t)anim);
}

/* MOD: a model's animation table has (smallest offset) / 4 slots. The talking Digimon's end before the battle ones, and
 * reading past the end hangs the game. In the main executable, not BTL_REL: handleBattleStart asks it before the battle
 * reads BTL_REL, and from there the overlay's address held whatever was read last (the menu's code after a menu was
 * opened on the screen): running that ended fights at once or froze the game */
int32_t entityHasAnimation(Entity *entity, uint32_t id)
{
	uint32_t *table = (uint32_t *)entity->animPtr;
	uint32_t i;

	for (i = 0; i <= id; i++) {
		if ((table[i] != 0) && !(table[i] & COLD_ANIM_FLAG) && (table[i] < 4 * (id + 1))) {
			return 0;
		}
	}
	return table[id] != 0;
}

// clang-format off
int32_t handleBattleStart(id)
	int16_t id;
// clang-format on
{
	int32_t j;
	int32_t chance;
	int32_t hasA;
	int32_t hasB;
	int32_t concave;
	uint8_t slots[4];
	int16_t flag;
	int8_t tx0;
	int8_t ty0;
	int8_t tx1;
	int8_t ty1;
	long i;
	int32_t count;

	COMBAT_DATA_PTR->player.entityIds[0] = 1;
	COMBAT_DATA_PTR->player.unk4 = 0;
	count = 0;
	FLEE_DISABLED[0] = isTriggerSet(1);
	IS_PREDEFINED_BATTLE = readPStat(0xfa);
	if (IS_PREDEFINED_BATTLE == 1) {
		for (i = 0; i < 3; i++) {
			slots[i] = readPStat(i + 0xfb);
			if (slots[i] != 0xff) {
				setFleeBubble(slots[i], 0);
				COMBAT_DATA_PTR->player.entityIds[++count] = slots[i];
			}
		}

		for (i = 2; i < 10; i++) {
			for (j = 0; j < 3; j++) {
				if (slots[j] == i) {
					break;
				}
			}
			if (j != 3) {
				continue;
			}
			if (ENTITY_TABLE[i]->isOnScreen == 0) {
				ENTITY_TABLE[i]->isOnMap = 0;
			}
			if (isInvisible(ENTITY_TABLE[i])) {
				continue;
			}
			setFleeBubble(i, 1);
		}

		return count;
	}

	COMBAT_DATA_PTR->player.entityIds[++count] = id;
	concave = isScreenConcave();
	for (i = 2; i < 10; i++) {
		if (ENTITY_TABLE[i] == NULL) {
			continue;
		}
		if (ENTITY_TABLE[i]->isOnMap == 0) {
			continue;
		}
		if (i == id) {
			setFleeBubble(i, 0);
			continue;
		}
		if (NPC_ENTITIES[i - 2].digimonEntity.entity.isOnScreen == 0) {
			NPC_ENTITIES[i - 2].digimonEntity.entity.isOnMap = 0;
			continue;
		}
		/* Conversation NPCs fight only when their script names them. Nearby
		 * wild encounters must not pull them into an unrelated battle: the intro
		 * takes them off the map until it ends (battle_setup.c). */
		if (NPC_ENTITIES[i - 2].autotalk == 0) {
			continue;
		}
		/* MOD: autotalk 2 talks on touch like 1, but runs from a fight it did not start (a weather visitor).
		 * A model without the faint clip (Bakemon) can never be knocked out, so the battle would never end: it runs too */
		if (count == 3 || NPC_ENTITIES[i - 2].autotalk == 2 || !entityHasAnimation(ENTITY_TABLE[i], 0x2b)) {
			setFleeBubble(i, 1);
			continue;
		}
		if (concave != 0) {
			getEntityTile(ENTITY_TABLE[0], &tx0, &ty0);
#if VERSION_IS(JP)
			if (0) {
				ty1 = 0;
			}
			getEntityTile(ENTITY_TABLE[i], &tx1, (int8_t *)ty1);
#else
			getEntityTile(ENTITY_TABLE[i], &tx1, &ty1);
#endif
			if (isLinearPathBlocked(tx0, ty0, tx1, ty1)) {
				setFleeBubble(i, 1);
				continue;
			}
			getEntityTile(ENTITY_TABLE[1], &tx0, &ty0);
			if (isLinearPathBlocked(tx0, ty0, tx1, ty1)) {
				setFleeBubble(i, 1);
				continue;
			}
		}

		chance = randomLimit(100);
		hasB = 0;
		hasA = 0;
		for (j = 0; j < INVENTORY.size; j++) {
			if (INVENTORY.types.array[j] == 0x23) {
				hasA = 1;
			}
			if (INVENTORY.types.array[j] == 0x24) {
				hasB = 1;
			}
		}
		if ((hasA == 1) || (hasB == 1)) {
			if (hasB == 1) {
				chance -= 0x32;
			} else {
				chance += 0x14;
			}
		}
		if (FLEE_DISABLED[0] != 0) {
			chance = 0;
		}

		flag = 1;
		if (DIGI_PARA(PARTNER_ENTITY.digimonEntity.entity.type).type != 0xff) {
			if (chance < (&FLEE_CHANCES[(DIGI_PARA(PARTNER_ENTITY.digimonEntity.entity.type).type - 1) * 3])
			                     [DIGI_PARA(NPC_ENTITIES[i - 2].digimonEntity.entity.type).type - 1]) {
				COMBAT_DATA_PTR->player.entityIds[++count] = i;
				flag = 0;
			}
		} else {
			if (randomLimit(100) < 0x46) {
				COMBAT_DATA_PTR->player.entityIds[++count] = i;
				flag = 0;
			}
		}
		setFleeBubble(i, flag);
	}

	return count;
}

extern int8_t MOD_LOAD_PUMP; /* MOD (quick battle start), main.c */
void modPlayMusicAsync(int32_t font, int32_t track); /* MOD (quick battle start), sound_async.c */
extern char btl_START[];
extern char btl_END[];
extern int32_t IS_SCRIPT_PAUSED;
void _tickFileReadQueue(int32_t instanceId);
int32_t entityIsOffScreen(Entity *entity, int32_t width, int32_t height);
int32_t isFileReadQueueIdle(void);

/* MOD (quick battle start): BTL_REL read ahead in the world, at its own address (OVL_BTL_BASE..btl_END is world
 * scratch on every screen but those that keep an overlay there: FISH, KAR, a shop, the menus; any overlay read
 * since the screen was set up blocks the read ahead until the next screen). A battle takes it when it is complete
 * and its checksum is still the one it had (something not listed wrote there: the battle reads it as before);
 * the battle dirties it, and the world reads it again after. */
int8_t MOD_BTL_PRELOAD;		/* 0 none, 1 being read, 2 ready */
int8_t MOD_BTL_PRELOAD_BLOCKED;	/* another overlay was read since the screen was set up */
static uint8_t modBtlPreloadReading;
static uint32_t modBtlPreloadSum;

static uint32_t modBtlChecksum(void)
{
	uint32_t *p;
	uint32_t sum;

	sum = 0;
	for (p = (uint32_t *)btl_START; p < (uint32_t *)btl_END; p++) {
		sum = ((sum << 1) | (sum >> 31)) + *p;
	}
	return sum;
}

static void modBtlPreloaded(void *unused)
{
	(void)unused;
	modBtlPreloadSum = modBtlChecksum();
	MOD_BTL_PRELOAD = 2;
}

/* the world, every tick the tamer walks: start the read when nothing else is reading and no script runs */
void modBtlPreloadTick(void)
{
	if (!MOD_OPT_QUICK_BATTLE || MOD_BTL_PRELOAD != 0 || MOD_BTL_PRELOAD_BLOCKED) {
		return;
	}
	if (GAME_STATE != 0 || IS_SCRIPT_PAUSED != 1 || !isFileReadQueueIdle()) {
		return;
	}
	/*
	 * MOD (post-battle stall): nor while a background tile is being read: queueing waits for that read (tfsStreamCheckTarget),
	 * and the first one after a battle seeks from the music font, up to 0.7 s with the picture standing still
	 */
	if (tfsStreamBusy()) {
		return;
	}
	MOD_BTL_PRELOAD = 1;
	loadDynamicLibrary(BTL_REL, &modBtlPreloadReading, 1, (FileCallback)modBtlPreloaded, NULL);
}

/* another overlay is about to be read into the slot: the read ahead must land first, then it is gone */
void modBtlPreloadDrop(void)
{
	while (MOD_BTL_PRELOAD == 1 && !isFileReadQueueIdle()) {
		_tickFileReadQueue(0);
	}
	MOD_BTL_PRELOAD = 0;
	MOD_BTL_PRELOAD_BLOCKED = 1;
}

/* the battle: 1 when the overlay is in place, intact */
static int32_t modBtlPreloadTake(void)
{
	int32_t ok;

	while (MOD_BTL_PRELOAD == 1 && !isFileReadQueueIdle()) {
		_tickFileReadQueue(0);
	}
	ok = MOD_BTL_PRELOAD == 2 && modBtlChecksum() == modBtlPreloadSum;
	MOD_BTL_PRELOAD = 0;
	return ok;
}

/* MOD (quick battle start): the battle's track, as loadBattleData chooses it */
static int32_t modBattleTrack(int32_t entityId)
{
	/* MOD (battle as data): the species that makes the battle play the last-battle track, and the track, were 0x73 and 3 */
	if (BMV(MUSIC_LAST_SPECIES) >= 0 && ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[1]]->type == BMV(MUSIC_LAST_SPECIES)) {
		return BM(MUSIC_LAST_TRACK);
	} else if ((entityId >= 2) && (entityId < 10)) {
		if (IS_PREDEFINED_BATTLE == 1) {
			return 0;
		} else {
			/* MOD (species JSON): was ENEMY_MUSIC_MAPPING for types 0x43..0x6F, else 1 */
			return getSpeciesBattleMusic(ENTITY_TABLE[entityId]->type);
		}
	} else if (IS_PREDEFINED_BATTLE == 1) {
		return 0;
	} else {
		return 1;
	}
}

/* MOD (quick battle start): the fight starts as soon as BTL_REL is in place (read ahead in the world, or read now), and
 * the rest loads while it runs, in the original's order, because it is staged at GENERAL_BUFFER one file after another
 * and the EFE engine then lives there: the music font, the battle's sound bank, the enemies' voices (queued here),
 * then the EFE engine and the techniques' effects (modBattleLoadStep, every tick). No technique starts before its
 * effect is in (BTL_startQueuedMove waits) and the tamer opens no item menu; the fighters move as usual meanwhile. */
int8_t MOD_BATTLE_LOADING;	/* 1 the sounds, 2 the effects, 0 done */
static int16_t modMoveList[18];
static int16_t modEfeList[18];

static void modLoadBattleDataQuick(int32_t entityId, int32_t count)
{
	int8_t loadState;
	int32_t i;
	int32_t j;
	DigimonEntity *e;

	ENEMY_COUNT = count;
	LOAD_EFE_STATE = -1;
	MOD_LOAD_PUMP = 1;
	if (modBtlPreloadTake()) {
		loadState = 0;
	} else {
		loadDynamicLibrary(BTL_REL, (uint8_t *)&loadState, 1, NULL, NULL);
	}
	tickPartnerWaypoints();
	PARTNER_ENTITY.digimonEntity.entity.isOnScreen = 1;
	COMBAT_DATA_PTR->player.currentCommand[0] = 3;
	startAnimation(&TAMER_ENTITY.entity, 1);
	for (i = 2; i < 10; i++) {
		e = (DigimonEntity *)ENTITY_TABLE[i];
		if (isInvisible(&e->entity) == 0) {
			startAnimation(&e->entity, 0x21);
		}
	}
	GAME_STATE = 3;
	if (IS_PREDEFINED_BATTLE != 1) {
		startAnimation(ENTITY_TABLE[1], 0x24);
	}
	while (loadState > 0) {
		if (IS_PREDEFINED_BATTLE != 1) {
			for (i = 1; i <= ENEMY_COUNT; i++) {
				entityLookAtLocation(ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[i]],
						     &ENTITY_TABLE[1]->posData->location);
			}
			partnerTickCollision();
		}
		loadBattleDataTick();
	}
	modPlayMusicAsync(0x21, modBattleTrack(entityId));
	loadSB();
	for (i = 1; i <= ENEMY_COUNT; i++) {
		e = (DigimonEntity *)ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[i]];
		e->stats.current.vabId = i + 4;
		readVBALLSection(i + 4, e->entity.type);
	}
	BTL_initializeBattleItemParticles();
	BTL_initializeUnk3();
	BTL_initializeUnk2();
	BTL_initializeFinisherAuraModel(BTL_FINISHER_TIM, BTL_FINISHER_MODEL);
	BTL_initializePoisonBubble();
	BTL_initializeConfusionEffect(BTL_CONFUSION_MODEL);
	BTL_initializeStunEffect(BTL_STUN_MODEL);
	initializeBuffModel(BTL_BUFF_MODEL);
	initializeBuffModelObject();
	if (IS_PREDEFINED_BATTLE != 1) {
		partnerTickCollision();
	}
	for (i = 0; i <= ENEMY_COUNT; i++) {
		e = (DigimonEntity *)ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[i]];
		e->stats.current.unk1 = -1;
		e->stats.current.efeSubEffect = -1;
		for (j = 0; j < 4; j++) {
			if ((e->stats.base.moves[j] != 0xff) && (entityGetTechFromAnim(&e->entity, e->stats.base.moves[j]) == 0xff)) {
				e->stats.base.moves[j] = 0xff;
			}
			COMBAT_DATA_PTR->fighter[i].effectSlot[j] = -1;
		}
	}
	MOD_BATTLE_LOADING = 1;
	handleBattleIdle(&PARTNER_ENTITY.digimonEntity, &PARTNER_ENTITY.digimonEntity.stats, 0);
	GAME_STATE = 2;
}

/* every tick of the fight (tamerTickBattle) while MOD_BATTLE_LOADING */
void modBattleLoadStep(void)
{
	int32_t i;
	int32_t j;
	int32_t n;
	DigimonEntity *e;

	if (MOD_BATTLE_LOADING == 1) {
		if (!isFileReadQueueIdle()) {
			return; /* music, sound bank, voices: still staged at GENERAL_BUFFER */
		}
		BTL_initializeEFEEngine((char *)GENERAL_BUFFER_PTR);
		n = 0;
		modMoveName(PARTNER_ENTITY.digimonEntity.entity.type, 0); /* MOD (unique finishers): the name read before the battle ticks */
		for (i = 0; i <= ENEMY_COUNT; i++) {
			e = (DigimonEntity *)ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[i]];
			for (j = 0; j < 4; j++) {
				if (e->stats.base.moves[j] != 0xff) {
					modMoveList[n++] = getSpeciesTechEffect(e->entity.type, e->stats.base.moves[j]);
				}
			}
		}
		modMoveList[n] = -1;
		BTL_loadMoveEFE(modMoveList, modEfeList, &LOAD_EFE_STATE);
		MOD_BATTLE_LOADING = 2;
	} else if (MOD_BATTLE_LOADING == 2) {
		if (LOAD_EFE_STATE > 0) {
			return;
		}
		n = 0;
		for (i = 0; i <= ENEMY_COUNT; i++) {
			e = (DigimonEntity *)ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[i]];
			for (j = 0; j < 4; j++) {
				if (e->stats.base.moves[j] != 0xff) {
					COMBAT_DATA_PTR->fighter[i].effectSlot[j] = modEfeList[n++];
				}
			}
		}
		MOD_BATTLE_LOADING = 0;
		MOD_LOAD_PUMP = 0;
	}
}

/* MOD (quick battle start): the Digimon that do not join run off while the fight goes on (the original intro waited
 * for them): each leaves the map when it is off the screen, or after 0xC8 ticks wherever it is, as the intro's end did */
static int8_t modFleeing[8];
static int8_t modFleeingCount;
static int16_t modFleeingTicks;

void modBattleFleeStart(int16_t *ids, int32_t count)
{
	int32_t i;

	for (i = 0; i < count; i++) {
		modFleeing[i] = ids[i];
	}
	modFleeingCount = count;
	modFleeingTicks = 0;
}

static void modBattleFleeLeave(int32_t i)
{
	Entity *e;

	e = ENTITY_TABLE[modFleeing[i]];
	e->isOnMap = 0;
	e->anim.animFlag &= 0xfb;
	removeFleeBubble(modFleeing[i]);
	modFleeing[i] = -1;
}

/* every tick of the fight (tamerTickBattle) */
void modBattleFleeTick(void)
{
	int32_t i;

	for (i = 0; i < modFleeingCount; i++) {
		if ((modFleeing[i] >= 0) &&
		    ((modFleeingTicks >= 0xc8) || entityIsOffScreen(ENTITY_TABLE[modFleeing[i]], 0x140, 0xf0))) {
			modBattleFleeLeave(i);
		}
	}
	modFleeingTicks++;
}

/* the fight ends (BTL_battleMain, before its clean-up): whatever is still loading lands first, as before the fight;
 * the runaways leave and no bubble outlives the fight */
void modBattleLoadFinish(void)
{
	int32_t i;

	while (MOD_BATTLE_LOADING) {
		_tickFileReadQueue(0);
		modBattleLoadStep();
	}
	for (i = 0; i < modFleeingCount; i++) {
		if (modFleeing[i] >= 0) {
			modBattleFleeLeave(i);
		}
	}
	modFleeingCount = 0;
	for (i = 2; i < 10; i++) {
		removeFleeBubble(i);
	}
}

void loadBattleData(int32_t entityId, int32_t count)
{
	int32_t unused;
	int32_t move;
	int32_t slot;
	int32_t n;
	int16_t moveList[18];
	int16_t efeList[18];
	int8_t loadState;
	int32_t i;
	int32_t j;
	DigimonEntity *e;

	modWalkBattle(); /* MOD (walk form): the battle has the partner's own model */
	if (MOD_OPT_QUICK_BATTLE) {
		modLoadBattleDataQuick(entityId, count); /* MOD (quick battle start) */
		return;
	}
	ENEMY_COUNT = count;
	/* MOD (battle as data): the species that makes the battle play the last-battle track, and the track, were 0x73 and 3 */
	if (BMV(MUSIC_LAST_SPECIES) >= 0 && ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[1]]->type == BMV(MUSIC_LAST_SPECIES)) {
		playMusic(0x21, BM(MUSIC_LAST_TRACK));
	} else if ((entityId >= 2) && (entityId < 10)) {
		if (IS_PREDEFINED_BATTLE == 1) {
			playMusic(0x21, 0);
		} else {
			/* MOD (species JSON): was ENEMY_MUSIC_MAPPING for types 0x43..0x6F, else 1 */
			playMusic(0x21, getSpeciesBattleMusic(ENTITY_TABLE[entityId]->type));
		}
	} else if (IS_PREDEFINED_BATTLE == 1) {
		playMusic(0x21, 0);
	} else {
		playMusic(0x21, 1);
	}
	LOAD_EFE_STATE = -1;
	loadDynamicLibrary(BTL_REL, (uint8_t *)&loadState, 1, NULL, NULL);
	tickPartnerWaypoints();
	PARTNER_ENTITY.digimonEntity.entity.isOnScreen = 1;
	ENEMY_COUNT = count;
	COMBAT_DATA_PTR->player.currentCommand[0] = 3;
	startAnimation(&TAMER_ENTITY.entity, 1);
	for (i = 2; i < 10; i++) {
		e = (DigimonEntity *)ENTITY_TABLE[i];
		if (isInvisible(&e->entity) == 0) {
			startAnimation(&e->entity, 0x21);
		}
	}
	GAME_STATE = 3;
	unused = 0;
	if (IS_PREDEFINED_BATTLE != 1) {
		startAnimation(ENTITY_TABLE[1], 0x24);
	}
	while (loadState > 0) {
		if (IS_PREDEFINED_BATTLE != 1) {
			for (i = 1; i <= ENEMY_COUNT; i++) {
				entityLookAtLocation(
						     ENTITY_TABLE[COMBAT_DATA_PTR->player
						     .entityIds[i]],
						     &ENTITY_TABLE[1]->posData->location);
			}
			partnerTickCollision();
		}
		loadBattleDataTick();
	}
	loadSB();
	for (i = 0; i <= ENEMY_COUNT; i++) {
		e = (DigimonEntity *)ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[i]];
		if (i != 0) {
			e->stats.current.vabId = i + 4;
			slot = readVBALLSection(i + 4, e->entity.type);
		}
	}
	while (isSoundBufferLoading(slot) != 0) {
		if (IS_PREDEFINED_BATTLE != 1) {
			for (i = 1; i <= ENEMY_COUNT; i++) {
				entityLookAtLocation(
						     ENTITY_TABLE[COMBAT_DATA_PTR->player
						     .entityIds[i]],
						     &ENTITY_TABLE[1]->posData->location);
			}
			partnerTickCollision();
		}
		loadBattleDataTick();
	}
	BTL_initializeBattleItemParticles();
	BTL_initializeUnk3();
	BTL_initializeUnk2();
	BTL_initializeFinisherAuraModel(BTL_FINISHER_TIM,
					BTL_FINISHER_MODEL);
	if (IS_PREDEFINED_BATTLE != 1) {
		partnerTickCollision();
	}
	loadBattleDataTick();
	BTL_initializePoisonBubble();
	BTL_initializeConfusionEffect(BTL_CONFUSION_MODEL);
	if (IS_PREDEFINED_BATTLE != 1) {
		partnerTickCollision();
	}
	loadBattleDataTick();
	BTL_initializeStunEffect(BTL_STUN_MODEL);
	if (IS_PREDEFINED_BATTLE != 1) {
		partnerTickCollision();
	}
	loadBattleDataTick();
	initializeBuffModel(BTL_BUFF_MODEL);
	if (IS_PREDEFINED_BATTLE != 1) {
		partnerTickCollision();
	}
	loadBattleDataTick();
	initializeBuffModelObject();
	n = 0;
	BTL_initializeEFEEngine((char *)GENERAL_BUFFER_PTR);
	if (IS_PREDEFINED_BATTLE != 1) {
		partnerTickCollision();
	}
	loadBattleDataTick();
	modMoveName(PARTNER_ENTITY.digimonEntity.entity.type, 0); /* MOD (unique finishers): the name read before the battle ticks */
	for (i = 0; i <= ENEMY_COUNT; i++) {
		e = (DigimonEntity *)ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[i]];
		e->stats.current.unk1 = -1;
		e->stats.current.efeSubEffect = -1;
		for (j = 0; j < 4; j++) {
			if (e->stats.base.moves[j] != 0xff) {
				if (entityGetTechFromAnim(&e->entity, e->stats.base.moves[j]) == 0xff) {
					e->stats.base.moves[j] = 0xff;
				} else {
					move = getSpeciesTechEffect(e->entity.type, e->stats.base.moves[j]);
					moveList[n++] = move;
				}
			}
		}
	}
	moveList[n] = -1;
	BTL_loadMoveEFE(moveList, efeList, &LOAD_EFE_STATE);
	while (LOAD_EFE_STATE > 0) {
		for (i = 2; i < 10; i++) {
			isInvisible(ENTITY_TABLE[i]);
		}
		if (IS_PREDEFINED_BATTLE != 1) {
			for (i = 1; i <= ENEMY_COUNT; i++) {
				entityLookAtLocation(ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[i]],
						     &ENTITY_TABLE[1]->posData->location);
			}
			partnerTickCollision();
		}
		loadBattleDataTick();
	}
	n = 0;
	for (i = 0; i <= ENEMY_COUNT; i++) {
		e = (DigimonEntity *)ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[i]];
		for (j = 0; j < 4; j++) {
			if (e->stats.base.moves[j] == 0xff) {
				COMBAT_DATA_PTR->fighter[i].effectSlot[j] = -1;
			} else {
				COMBAT_DATA_PTR->fighter[i].effectSlot[j] = efeList[n++];
			}
		}
	}
	handleBattleIdle(&PARTNER_ENTITY.digimonEntity,
			 &PARTNER_ENTITY.digimonEntity.stats, 0);
	GAME_STATE = 2;
}

GARBAGE(renderFleeBubble, 23);

/*
 * MOD (danger mark): a purple devil above each wild Digimon in the field that is stronger than the partner.
 * Strength is HP x (Offense + Defense) as the Digimon stand in the field, before the difficulty's scaling (the limit is 2.5 times, far coarser than it); the limit is
 * battleFormulas.strength (tools/battle_audit.py calibrates it against simulated fights). Only Digimon whose touch script
 * starts a fight (strengthFights) get one.
 */
extern int32_t IS_IN_MENU;

#define SKULL_W 11
#define SKULL_H 9
/* the smiling devil, one bit per pixel (bit c = column c), a row per entry: the whole body, then the eyes and grin */
static const uint16_t SKULL_BODY[SKULL_H] = { 0x401, 0x6fb, 0x3fe, 0x3fe, 0x3fe, 0x3fe, 0x3fe, 0x3fe, 0x1fc };
static const uint16_t SKULL_DARK[SKULL_H] = { 0, 0, 0, 0, 0x18c, 0xd8, 0x104, 0xf8, 0 };

/* one colour of the skull as horizontal runs; grow 1 draws it a pixel fatter all round, which is the outline */
static __attribute__((noinline)) void strengthMask(const uint16_t *m, int32_t x, int32_t y, int32_t grow, uint32_t rgb, int32_t z)
{
	int32_t r, c, start, k;
	uint32_t v;

	for (r = -grow; r < SKULL_H + grow; r++) {
		v = 0;
		for (k = r - grow; k <= r + grow; k++) {
			if (k >= 0 && k < SKULL_H) v |= m[k];
		}
		v <<= 1; /* bit 0 is the column left of the sprite, so growing never loses a pixel */
		if (grow) v |= (v << 1) | (v >> 1);
		for (c = 0, start = -1; c <= SKULL_W + 2; c++) {
			if ((v >> c) & 1) {
				if (start < 0) start = c;
			} else if (start >= 0) {
				modPlateRect(x + start - 1, y + r, c - start, 1, rgb >> 16, (rgb >> 8) & 0xff, rgb & 0xff, z);
				start = -1;
			}
		}
	}
}

static void strengthSkull(int32_t x, int32_t y)
{
	strengthMask(SKULL_BODY, x, y, 1, 0x2a0a50, 9);
	strengthMask(SKULL_BODY, x, y, 0, 0xb050ff, 8);
	strengthMask(SKULL_DARK, x, y, 0, 0x2a0a50, 7);
}

/*
 * Whether touching this Digimon starts a fight: its script section holds the battle opcodes the game and the story tools
 * always write together, FADEOUT_HUD 0, DELAY 1, START_BATTLE 0. Digimon that only talk on touch (story characters,
 * shopkeepers) never do. The section is read where callScriptSection(CURRENT_SCRIPT_ID, scriptId) would run it, without
 * loading anything: the bytes stop at the next section of the script (at most 0x180 further for the last one).
 */
extern uint8_t *MAP_SCRIPT_PTR;

static __attribute__((noinline)) int32_t strengthFights(NPCEntity *npc)
{
	uint8_t *script;
	uint16_t *entry;
	uint32_t start, end, i;

	if (CURRENT_SCRIPT_ID == 0) {
		if (isNewScreen(npc->scriptId)) return 0;
		script = MAPHEAD_SCRIPT_PTR;
	} else if (CURRENT_SCRIPT_ID != 0xffff && ACTIVE_MAP_SCRIPT == CURRENT_SCRIPT_ID) {
		script = MAP_SCRIPT_PTR;
	} else {
		return 0;
	}
	if (script == NULL) return 0;
	start = 0xffffffff;
	for (entry = (uint16_t *)&script[2]; entry[0] != 0xffff; entry += 2) {
		if (entry[0] == npc->scriptId) start = entry[1];
	}
	if (start == 0xffffffff) return 0;
	end = start + 0x180;
	for (entry = (uint16_t *)&script[2]; entry[0] != 0xffff; entry += 2) {
		if (entry[1] > start && entry[1] < end) end = entry[1];
	}
	for (i = start; i + 8 <= end; i++) {
		if (script[i] == 0x27 && script[i + 1] == 0x00 && script[i + 2] == 0x67 && script[i + 3] == 0x00 &&
		    script[i + 4] == 0x01 && script[i + 5] == 0x00 && script[i + 6] == 0x66 && script[i + 7] == 0x00) {
			return 1;
		}
	}
	return 0;
}

static int32_t strengthScore(Stats *s)
{
	return (s->base.hp * (s->base.off + s->base.def)) >> 6;
}

void modStrengthMarks(void)
{
	int32_t i, x, y, partner, wild;
	DigimonEntity *d;
	NPCEntity *npc;
	SVECTOR world;
	DVECTOR head;

	/* only while a touch could start a fight now: the tamer is free and the partner can stand */
	if (!MOD_OPT_STRENGTH || GAME_STATE != 0 || IS_SCRIPT_PAUSED != 1 || IS_IN_MENU != 0 || ENTITY_TABLE[1] == NULL ||
	    tamerGetState() != 0 || PARTNER_ENTITY.digimonEntity.stats.current.currentHP <= 0) return;
	partner = strengthScore(&PARTNER_ENTITY.digimonEntity.stats);
	for (i = 2; i < 10; i++) {
		if (ENTITY_TABLE[i] == NULL || ENTITY_TABLE[i]->isOnMap == 0 || ENTITY_TABLE[i]->isOnScreen == 0) continue;
		npc = &NPC_ENTITIES[i - 2];
		d = &npc->digimonEntity;
		if (npc->autotalk == 0 || d->stats.base.hp <= 0 || d->stats.base.moves[0] == 0xff || isInvisible(&d->entity) || !strengthFights(npc)) continue;
		wild = strengthScore(&d->stats);
		if (partner > wild / 100 * BM(STRENGTH_STRONGER)) continue;
		world.vx = d->entity.posData->location.vx;
		world.vy = -DIGI_PARA(d->entity.type).height;
		world.vz = d->entity.posData->location.vz;
		if (worldPosToScreenPos(&world, &head) <= 0) continue;
		x = head.vx - (MOD_SCREEN_HALF - DRAWING_OFFSET_X) - 5;
		y = head.vy - (120 - DRAWING_OFFSET_Y) - 14;
		if (x < -MOD_SCREEN_HALF || x > MOD_SCREEN_HALF - 12 || y < -120 || y > 108) continue; /* the head is off the screen */
		strengthSkull(x, y);
	}
}

void renderFleeBubble(int32_t instanceId)
{
	Entity *e;
	SVECTOR pos;
	int32_t dx;
	int32_t dy;
	int32_t depth;
	DVECTOR screen;
	GsSPRITE sprite;
	int16_t sx;
	int16_t sy;
	int16_t scale;
	int16_t sc;
	VECTOR *loc;
	POLY_FT4 *prim;

	e = ENTITY_TABLE[instanceId];
	loc = &e->posData->location;
	if (FLEE_BUBBLE_DATA[instanceId - 2].frame < 5) {
		pos.vx = loc->vx;
		pos.vy = -DIGI_PARA(e->type).height - 0xc8 - ((FLEE_BUBBLE_DATA[instanceId - 2].frame + 1) * 50 / 5);
		pos.vz = loc->vz;
	} else {
		pos.vx = loc->vx;
		pos.vy = -DIGI_PARA(e->type).height - 0xfa;
		pos.vz = loc->vz;
	}

	depth = worldPosToScreenPos(&pos, &screen);
	sc = (uint32_t)(VIEWPORT_DISTANCE * 144) / (uint32_t)depth;
	if (FLEE_BUBBLE_DATA[instanceId - 2].frame < 5) {
		sc = sc * (FLEE_BUBBLE_DATA[instanceId - 2].frame + 1) / 5;
	} else {
		sc = sc * FLEE_BUBBLE_SCALE[(FLEE_BUBBLE_DATA[instanceId - 2].frame - 5) % 10] / 100;
	}

	sx = (int16_t)screen.vx - (MOD_SCREEN_HALF - DRAWING_OFFSET_X);
	sy = screen.vy - (0x78 - DRAWING_OFFSET_Y);
	if (sx < -0x8c) {
		sx = -0x8c;
	}
	if (sx >= 0x8d) {
		sx = 0x8c;
	}
	if (sy < -0x64) {
		sy = -0x64;
	}
	if (sy >= 0x65) {
		sy = 0x64;
	}

	sprite.attribute = 0;
	setWH(&sprite, (sc < 0x30) ? 0x18 : 0x17, (sc < 0x30) ? 0x18 : 0x17);
	sprite.mx = 0xb;
	sprite.my = 0xc;
	sprite.r = 0x80;
	sprite.g = 0x80;
	sprite.b = 0x80;
	sprite.cx = 0x100;
	sprite.cy = 0x1e7;
	sprite.u = FLEE_BUBBLE_DATA[instanceId - 2].type * 24 + 0xb8;
	sprite.v = 0x80;
	sprite.tpage = getTPage(0, 0, 896, 256);
	sprite.scaley = sprite.scalex = (sc << 12) / sprite.w;
	sprite.x = sx;
	sprite.y = sy;

	copyVector(&pos, loc);
	gte_ldv0(&pos);
	gte_rtps();
	gte_stsxy(&screen);
	screen.vx = (int16_t)screen.vx - (MOD_SCREEN_HALF - DRAWING_OFFSET_X);
	screen.vy = screen.vy - (0x78 - DRAWING_OFFSET_Y);
	dx = screen.vx - sprite.x;
	dy = screen.vy - sprite.y;
	sprite.rotate = _atan(-dy, dx) * 360;
	scale = sc * 2 / 3;

	prim = (POLY_FT4 *)GsGetWorkBase();
	SetPolyFT4(prim);
	setRGB0(prim, 0x80, 0x80, 0x80);
	prim->tpage = getTPage(0, 0, 896, 256);
	prim->clut = GetClut(0x100, 0x1e7);
	SetSemiTrans(prim, 1);
	setUVWH(prim,
	        FLEE_BUBBLE_DATA[instanceId - 2].type * 16 + 0xc8, 0x98,
	        (sprite.w == 0x18) ? 0x10 : 0xf,
	        (sprite.w == 0x18) ? 0x10 : 0xf);

	setXYWH(prim, sx - scale / 2, sy - scale / 2, scale, scale);

	AddPrim(&ACTIVE_ORDERING_TABLE->org[8], prim);
	prim++;
	GsSetWorkBase((PACKET *)prim);
	GsSortSprite(&sprite, ACTIVE_ORDERING_TABLE, 8);
	FLEE_BUBBLE_DATA[instanceId - 2].frame++;
	/* MOD (quick battle start): the fight has started and the loads go on, so a bubble lasts 2 s (40 ticks) */
	if ((MOD_OPT_QUICK_BATTLE ? (FLEE_BUBBLE_DATA[instanceId - 2].frame >= 40) : (LOAD_EFE_STATE == 0)) ||
	    (FLEE_BUBBLE_DATA[instanceId - 2].frame == 0xc8)) {
		/* MOD (fps): the other render passes of this tick still draw it
		 * (frame is rolled back for them, main.c) */
		if (MOD_RENDER_MULTIPASS) {
			removeObjectAfterRender(0x196, instanceId);
		} else {
			removeFleeBubble(instanceId);
		}
	}
}
