/*
 * MOD (online battles): each player's own partner in an online fight. The match (TMatchStart, battle_main.c's
 * BTL_onlineStart) names both fighters' species and techniques; this dresses the loaded fight in them before the set-up:
 * fighter 0 (the partner entity) takes the first record's species as a partner model, fighter 1 (the wild Digimon the
 * encounter brought) the second's as a field model, and the techniques' effects are loaded again for both. Every game
 * and the referee dress alike, whatever they had loaded, so the fight starts from the same models and effects. After
 * the fight both are what they were before (op 1).
 *
 * Online fights run only in the 8 MB player: on the PlayStation this file is linked inside DGET_REL (the lobby's
 * overlay), which copies it to OL_DRESS_ADDR in the RAM above 2 MB on every lobby call with a host (dget.c,
 * olDressInstall); the battle overlay calls it there. No byte of the main executable or of the battle overlay's room
 * is spent on it. It holds no data of its own (the copy moves only its own J/JAL; built with -fno-jump-tables), and
 * every other call goes to main. The referee (tools/online/wasm_triage) links it into the module as it is.
 */
#include <dw/combat.h>
#include <dw/entity.h>
#include <dw/main.h>
#include <dw/params.h>
#include <dw/species.h>
#include <dw/ids.h>
#include <dw/online.h>
#ifndef __wasm__
#include <dw/sound.h>
#include <dw/sound_async.h>
#endif

#include <dw/model.h>
void partnerTick(int32_t instanceId);
void NPCEntityTick(int32_t instanceId);
int32_t isValidDigimonType(int32_t type);
void modBattleLoadFinish(void);
int32_t isFileReadQueueIdle(void);
void _tickFileReadQueue(int32_t instanceId);
void BTL_loadMoveEFE(int16_t *moves, int16_t *effectIds, int8_t *isLoaded);
void BTL_unloadAllEFESlots(void);
extern int8_t LOAD_EFE_STATE;
extern int32_t LOADED_DIGIMON_MODELS[];
#ifndef __wasm__
char *BTL_initializeEFEEngine(char *base);
void BTL_removeEFEEngine(void);
char *modMoveName(int32_t type, int32_t move);
void readMapTFS(int32_t mapId);
#endif

#define OL_REC(f, i) ((f) + 21 + (i) * 40)

static inline __attribute__((always_inline)) int32_t olGet16(const uint8_t *p)
{
	return (p[0] << 8) | p[1];
}

/* a species that can be a partner with a model that fits: any original (the evolutions reach some past the first 65
 * that have no record) or a record with the partner block */
static inline __attribute__((always_inline)) int32_t olPartnerSpecies(int32_t type)
{
	SpeciesRecord *rec;

	if (type < 1 || !isValidDigimonType(type) || !isPartnerModelFit(type)) return 0;
	if (type < NUM_ORIGINAL_DIGIMON) return 1;
	rec = getSpeciesRecord(type);
	return rec != NULL && (rec->flags & SPECIES_FLAG_PARTNER);
}

/* a technique animation the species has (0x2e + an index into its moves) */
static inline __attribute__((always_inline)) int32_t olMoveOk(int32_t type, int32_t anim)
{
	return anim >= 0x2e && anim < 0x3e && DIGI_PARA(type).moves[anim - 0x2e] != 0xff;
}

/* the entity in slot e becomes `type`, a partner model (slot 1) or a field one, where it stood, its stats kept */
static inline __attribute__((always_inline)) void olSwap(int32_t e, int32_t type)
{
	DigimonEntity *d = (DigimonEntity *)ENTITY_TABLE[e];
	Entity *entity = &d->entity;
	int32_t old = entity->type, i;
	VECTOR at = entity->posData->location;
	SVECTOR rot = entity->posData->rotation;
	Stats keep = d->stats;

	if (old == type) return;
	removeEntity(old, e);
	ENTITY_TABLE[e] = NULL;
	if (e == 1) {
		thunkLoadMMD(type, 3);
	} else {
		/* the screen's model list keeps its loads and unloads even (clearMapDigimon) */
		thunkUnloadModel(old, 0);
		thunkLoadMMD(type, 0);
		for (i = 0; i < 8; i++) {
			if (LOADED_DIGIMON_MODELS[i] == old) {
				LOADED_DIGIMON_MODELS[i] = type;
				break;
			}
		}
	}
	ENTITY_TABLE[e] = entity;
	initializeDigimonObject(type, e, e == 1 ? partnerTick : NPCEntityTick);
	entity->posData->location = at;
	entity->posData->rotation = rot;
	d->stats = keep;
	setupEntityMatrix(e);
}

#ifndef __wasm__
/* the voices, staged at GENERAL_BUFFER, where the effects' engine lives: the engine starts again after them */
static inline __attribute__((always_inline)) void olVoices(int32_t partner, int32_t wild)
{
	loadPartnerSounds(partner);
	readVBALLSection(5, wild);
	waitForSoundBufferLoading(5);
	while (!isFileReadQueueIdle()) _tickFileReadQueue(0);
}
#endif

/*
 * op 0: dress the fight in TMatchStart `f`'s fighters (1: done; 0: the match is not one this game can show, nothing
 * changed). op 1, after the fight (BTL_deinitializeCombat): both are their own species again.
 */
int32_t olDress(const uint8_t *f, int32_t op)
{
	DigimonEntity *d;
	const uint8_t *r;
	int16_t moves[10], effects[10];
	int32_t i, j, n, type, home = OL_DRESS_HOME, wild = OL_DRESS_WILD;

	if (op != 0) {
		if (home <= 0) return 0;
		OL_DRESS_HOME = -1;
		olSwap(1, home);
		if (wild > 0 && ENTITY_TABLE[OL_DRESS_SLOT] != NULL) olSwap(OL_DRESS_SLOT, wild);
#ifndef __wasm__
		olVoices(home, wild > 0 ? wild : home);
		readMapTFS(CURRENT_SCREEN); /* the sounds were staged over the background's palettes (modRosterSwitch) */
#endif
		return 1;
	}
	if (COMBAT_DATA_PTR->player.entityIds[0] != 1) return 0;
	for (i = 0; i < 2; i++) { /* a partner species with a model that fits, techniques it has */
		r = OL_REC(f, i);
		type = olGet16(r);
		if (!olPartnerSpecies(type)) return 0;
		for (j = 0; j < 4; j++) {
			if (r[30 + j] != 0xff && !olMoveOk(type, r[30 + j])) return 0;
		}
	}
	modBattleLoadFinish(); /* the encounter's own sounds and effects in first: they load into the same places */
	while (!isFileReadQueueIdle()) _tickFileReadQueue(0);
	BTL_unloadAllEFESlots();
	/* from here on the fight is dressed whatever happens (op 1 undoes it): a half-dressed partner must not stay */
	OL_DRESS_HOME = PARTNER_ENTITY.digimonEntity.entity.type;
	OL_DRESS_SLOT = COMBAT_DATA_PTR->player.entityIds[1];
	OL_DRESS_WILD = ENTITY_TABLE[OL_DRESS_SLOT]->type;
	olSwap(1, olGet16(OL_REC(f, 0)));
	olSwap(OL_DRESS_SLOT, olGet16(OL_REC(f, 1)));
#ifndef __wasm__
	olVoices(olGet16(OL_REC(f, 0)), olGet16(OL_REC(f, 1)));
	BTL_removeEFEEngine();
	BTL_initializeEFEEngine((char *)GENERAL_BUFFER_PTR);
	modMoveName(PARTNER_ENTITY.digimonEntity.entity.type, 0);
#endif
	for (n = i = 0; i < 2; i++) {
		r = OL_REC(f, i);
		for (j = 0; j < 4; j++) {
			if (r[30 + j] != 0xff) moves[n++] = getSpeciesTechEffect(olGet16(r), r[30 + j]);
		}
	}
	moves[n] = -1;
	BTL_loadMoveEFE(moves, effects, &LOAD_EFE_STATE);
	while (LOAD_EFE_STATE > 0) _tickFileReadQueue(0);
	for (n = i = 0; i < 2; i++) {
		r = OL_REC(f, i);
		d = (DigimonEntity *)ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[i]];
		for (j = 0; j < 4; j++) {
			d->stats.base.moves[j] = r[30 + j];
			COMBAT_DATA_PTR->fighter[i].effectSlot[j] = r[30 + j] == 0xff ? -1 : effects[n++];
		}
	}
	return 1;
}

#ifdef __wasm__
/* the referee's list of online partners (make_kits.py, referee.Fight.Partner): -1 when `type` cannot fight online,
 * else the techniques it can bring (bit i: animation 0x2e + i), by the test olDress makes */
int32_t olDressPartner(int32_t type)
{
	int32_t i, mask = 0;

	if (!olPartnerSpecies(type)) return -1;
	for (i = 0; i < 16; i++) {
		if (olMoveOk(type, 0x2e + i)) mask |= 1 << i;
	}
	return mask;
}
#endif
