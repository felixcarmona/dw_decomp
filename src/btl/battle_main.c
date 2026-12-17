#include <dw/mod_wide.h>
#include <dw/mod_hard.h>

static int32_t BTL_HARD_ZERO_DAMAGE __attribute__((section(".bss.hard_zero")));
static int32_t BTL_FLOOR_PCT __attribute__((section(".bss.hard_zero")));

#include <inline_n.h>
#include <libetc.h>
#include <libgpu.h>
#include <libgte.h>

#include <dw/mod_battle.h>
#include <dw/mod_options.h>
#include <dw/caps.h> /* MOD (caps) */
#include <dw/attack_object.h>
#include <dw/btl.h>
#include <dw/map.h>
#include <dw/combat.h>
#include <dw/tech_rules.h>
#include <dw/traits.h> /* MOD (traits) */
#include <dw/ids.h>
#include <dw/pstat.h> /* MOD (timed battle) */
#include <dw/script.h>
#include <dw/item.h>
#include <dw/math.h>
#include <dw/mod_present.h>
#include <dw/mod_qol.h>
#include <dw/move.h>
#include <dw/species.h>
#include <dw/params.h>
#include <dw/script.h>
#include <dw/sound.h>
#include <dw/sound_async.h>
#include <dw/swap.h>
#include <dw/version.h>
#include <dw/mod_rules.h>
#include <dw/tournament.h> /* MOD (milestone medals) */
#include <dw/level.h> /* MOD (wild evolution) */
#include <dw/fade.h> /* MOD (wild evolution) */
#include <dw/model.h> /* MOD (wild evolution) */
#include <dw/vs.h> /* MOD (departed partner) */

#include "common.h"

typedef struct {
	int16_t flags[4];
	int16_t enemies[5];
	int16_t count;
} TargetChoice;

extern int8_t PARTNER_PREVIOUS_TILE_X;
extern int8_t PARTNER_PREVIOUS_TILE_Y;
extern uint8_t TYPE_FACTORS[][NUM_ELEMENTS];
#include <dw/type_advantage.h> /* MOD (type advantage) */
extern int32_t COMBAT_AREA_X;
extern int32_t COMBAT_AREA_Y;
extern int32_t ACTIVE_FRAMEBUFFER;
extern GsOT GS_ORDERING_TABLE[];
extern PACKET GS_WORK_BASES[2][0x14000];
extern DR_OFFSET DR_OFFSETS[2];
extern DigimonEntity *BATTLE_TARGETED_DIGIMON;
extern DigimonEntity *BATTLE_ATTACKING_DIGIMON;
extern int8_t PARTNER_WAYPOINT_COUNT;
extern int8_t PARTNER_WAYPOINT_CURRENT;
extern int8_t PARTNER_WAYPOINT_X[];
extern int8_t PARTNER_WAYPOINT_Y[];
extern uint8_t BTL_COMMAND_ICON_UVS[8][2];
extern uint8_t BTL_SPECIAL_ICON_UVS[NUM_ELEMENTS][2];

void removeObject(int32_t objectId, int32_t instanceId);
void addObject(int32_t objectId, int32_t instanceId, void *tick, void *render);
void getEntityTile(Entity *entity, int8_t *outTileX, int8_t *outTileY);
void startBattleIdleAnimation(DigimonEntity *entity, Stats *stats, int32_t flags);
void tickObjects(void);
void renderObjects(void);
void handlePause(void);
void removePauseBox(void);
void BTL_tickPartnerAI(void);
void BTL_tickEnemyAI(void);
void BTL_tickFighterStates(void);
void BTL_tickPartnerWaypointTrail(void);
void BTL_increaseSpeedBuffer(FighterData *fighter, Stats *stats);
int32_t isOffScreen(DVECTOR *xy, int16_t w, int16_t h);
void BTL_tickStatusEffects(void);
int32_t BTL_startEFE(int32_t arg0);
int32_t BTL_applyBuffMove(DigimonEntity *digimon, int32_t slot, int16_t anim);
int32_t getMapSoundId(int32_t mapId);
void handleBattleEndBox(void);
void drawLine2P(int32_t color, int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t order, uint32_t mode);
void drawLine3P(int32_t color, int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t x2, int32_t y2, int32_t otz, int32_t flag);
void damageTick(FighterData *fighter, Stats *stats);
void drawEntityText(int32_t a, int32_t b, int32_t x, int32_t y, int32_t value, int32_t order);
int32_t BTL_calculateDamage(DigimonEntity *attacker, DigimonEntity *defender, int16_t move);
void BTL_deinitializeCombat(void);
void closeInventoryBoxes(void);
void resetStatsAfterCombat(void);
void removeEntityText(int32_t id);
void BTL_selectEnemyMove(DigimonEntity *digimon, FighterData *fighter, int16_t index);
void BTL_selectPartnerMove(DigimonEntity *digimon, FighterData *fighter, int16_t index);
void BTL_tickChargeState(DigimonEntity *digimon, DigimonEntity *target, FighterData *fighter);
void BTL_tickAttackHits(void);
void BTL_tickConfusedState(DigimonEntity *digimon, DigimonEntity *target, FighterData *fighter, int32_t arg3);
void BTL_initializeFinisherChargeup(int16_t tech);
int32_t BTL_addFinisherAura(Entity *entity, int32_t arg1);
void BTL_setupMoveExecution(DigimonEntity *digimon, DigimonEntity *target, FighterData *fighter);
int16_t BTL_calculateHitChance(DigimonEntity *attacker, DigimonEntity *defender, FighterData *fighter, int16_t move);
void BTL_applyMoveStatus(DigimonEntity *digimon, FighterData *fighter, int32_t move);
/* MOD (unique finishers): the species whose technique BTL_applyMoveStatus applies (-1: the shared numbers) */
static int16_t BTL_STATUS_CASTER = -1;
/* MOD (traits): the trait mask of a fighter (only the partner has traits) and of the caster BTL_applyMoveStatus serves */
#define BTL_TRAITS(e) ((Entity *)(e) == ENTITY_TABLE[1] ? MOD_TRAITS : 0)
static uint32_t BTL_STATUS_CASTER_TRAITS = 0;
TechRules BTL_TECH_RULES = {{0, 0, 0, 0}, 0, 0}; /* MOD (new technique rows): heals used and fighters weakened in this battle */
int32_t BTL_isMoveOrdered(DigimonEntity *digimon, FighterData *fighter, int16_t slot);
int32_t BTL_battleMain(void);
void BTL_getWeakestEnemy(Entity *self, FighterData *fighter, int16_t *outScore, int16_t *outIndex);
int16_t BTL_calculateTargetScore(DigimonEntity *self, DigimonEntity *other);
void BTL_addBuffRingsEffect(int16_t kind, Entity *entity);
void BTL_healStatusEffect(int32_t arg0);
int16_t BTL_getNearestEnemy(Entity *self, int16_t *flags);
void BTL_tickAttackState(Entity *entity, DigimonEntity *target, int32_t id);
void handleBattleIdle(DigimonEntity *digimon, Stats *stats, int32_t flags);
void createParticleFX(uint8_t kind, int32_t count, SVECTOR *pos, Entity *entity, int32_t lifetime);
void BTL_resetFlatten(int16_t index);
void BTL_handleVictorySequence(void);
void BTL_wildRevert(void); /* MOD (wild evolution) */
int32_t BTL_addPoisonEffect(Entity *entity);
int32_t BTL_addConfusionEffect(Entity *entity);
int32_t BTL_addStunEffect(Entity *entity, int32_t val);
void BTL_removePoisonEffect(int32_t id, Entity *entity);
void BTL_removeConfusionEffect(int32_t id, Entity *entity);
void BTL_removeStunEffect(int32_t id, Entity *entity);
uint32_t BTL_getMoveWithHighestDistance(DigimonEntity *digimon);
void BTL_getRemainingEnemies(Entity *self, int16_t *out, int16_t *count);
void BTL_findUnblockedRotation(Entity *entity, int16_t *rot, int16_t hit, int16_t orig);
void collisionGrace(Entity *a, Entity *entity, int32_t c, int32_t d);
void BTL_moveTowardLocation(DigimonEntity *digimon, VECTOR *target, int16_t dx, int16_t dy);
void BTL_selectFighterTarget(DigimonEntity *digimon, FighterData *fighter, uint8_t target, int32_t arg3);
void BTL_clearConfusion(DigimonEntity *digimon, FighterData *fighter);
void BTL_faintDigimon(DigimonEntity *digimon, FighterData *fighter, int16_t arg2);
void BTL_addStunStatusVisual(DigimonEntity *digimon, FighterData *fighter);
int32_t BTL_handlePartnerMoveCommand(DigimonEntity *digimon, DigimonEntity *target, FighterData *fighter);
void BTL_tickRangedAttack(DigimonEntity *digimon, DigimonEntity *target, FighterData *fighter, int16_t move);
int32_t BTL_tickMeleeAttack(DigimonEntity *digimon, DigimonEntity *target, FighterData *fighter, int16_t arg3);
void BTL_startQueuedMove(DigimonEntity *digimon, DigimonEntity *target, FighterData *fighter);
void setPartnerWaypoint(int16_t index, int8_t x, int8_t y);
void initializePartnerWaypoint(void);
void BTL_removeFinisherAura(int32_t arg0);
int32_t isFiveTileWidePathBlocked(int32_t x1, int32_t y1, int32_t x2, int32_t y2);
void BTL_addAuraProjectile(Entity *entity);
void BTL_handleHitReaction(Entity *entity, FighterData *fighter, AttackObject *attack, int16_t index);
void BTL_retargetAfterHit(DigimonEntity *digimon, FighterData *fighter, AttackObject attack);
void BTL_applyFlattenScale(VECTOR *scale, int32_t t);
void BTL_tickQueuedMove(DigimonEntity *digimon, DigimonEntity *target, FighterData *fighter, int32_t arg3);
void BTL_tickFlatState(DigimonEntity *digimon, DigimonEntity *target, FighterData *fighter, int32_t arg3);
void BTL_confusedRotate(Entity *entity);
void BTL_startHitAnimation(Entity *entity, AttackObject *attack, uint8_t animId);
void BTL_removeStatusEffects(DigimonEntity *digimon, FighterData *fighter);
void BTL_applyChargeRequirement(DigimonEntity *digimon, FighterData *fighter, int16_t tech);
int32_t BTL_addBlockedAttack(FighterData *fighter, FighterData *other);
void BTL_setupQueuedMove(DigimonEntity *digimon, FighterData *fighter, int16_t arg2, uint8_t moveIndex);
void BTL_tickFighterAction(int32_t arg0);
int16_t BTL_getStrongestMove(int32_t arg0, int16_t *flags);
int16_t BTL_getMostEffectiveMove(int32_t index, int16_t *flags);
int16_t BTL_getCheapestMove(int32_t arg0, int16_t *flags);
void BTL_tickHitState(Entity *entity, FighterData *fighter, int32_t arg2);
int32_t BTL_selectMoveByPower(int32_t arg0, int16_t *flags);
int32_t BTL_selectMoveByMpCost(int32_t arg0, int16_t *flags);
void addEntityText(Entity *entity, long slot, int32_t color, int32_t value, uint8_t flag);
void addWithLimit(/* int16_t *value, int16_t amount, int16_t limit */);
void BTL_buffStats(DigimonEntity *digimon, int32_t slot, int32_t value, int16_t *stat, int32_t color, int32_t flag);
int16_t BTL_getRandomUsableMove(int16_t *flags);
int32_t entityGetTechFromAnim(Entity *entity, int32_t anim);
int32_t BTL_getContactRangeSquared(int32_t *a, int32_t *b);
void BTL_maintainTargetDistance(DigimonEntity *attacker, DigimonEntity *target, FighterData *fighter);
void BTL_maintainDistanceRange(DigimonEntity *attacker, DigimonEntity *target, FighterData *fighter, uint32_t arg3, uint32_t arg4);
int16_t BTL_calculateElementBonus(int16_t arg0, int16_t arg1);
void BTL_applySquashScale(VECTOR *scale, int32_t angle);
void BTL_healFlatten(Entity *entity, FighterData *fighter, int32_t arg2);
void BTL_addConfusionStatusVisual(DigimonEntity *digimon, FighterData *fighter);
int32_t BTL_isMoveOnCooldown(Entity *entity, FighterData *fighter);
void BTL_calculateScoreRanks(int32_t *values, int32_t *groups, int32_t count);
void BTL_stopEFESubEffect(int32_t a, int32_t b);
void startAnimation(Entity *entity, uint8_t animId);
void BTL_removeStatusEffectVisual(DigimonEntity *digimon, FighterData *fighter, uint8_t kind);
uint8_t BTL_isFighterDefeated(uint8_t index);
void BTL_tickSenileState(Entity *entity, FighterData *fighter);
void BTL_removeMoveEffect(DigimonEntity *digimon, FighterData *fighter);
void BTL_applyStretchScale(VECTOR *scale, int32_t angle);
void BTL_clearPoison(DigimonEntity *digimon, FighterData *fighter);
int16_t BTL_getNpcEntityIndex(Entity *entity);
int32_t BTL_countLivingEnemies(void);
void BTL_tickStunState(Entity *entity);
void BTL_clearBlockedAttacks(FighterData *fighter);
int16_t BTL_getFighterSlot(int16_t entityId);
int32_t BTL_getDistanceSquared(Entity *a, Entity *b);
void BTL_addStatusEffectVisual(DigimonEntity *digimon, FighterData *fighter, uint8_t kind);
void BTL_addPoisonStatusVisual(DigimonEntity *digimon, FighterData *fighter);
void BTL_removeEnemyHPBars(void);
void BTL_setWalking(Entity *entity, Stats *stats, uint16_t flags);
void BTL_startWalkingAnimation(Entity *entity, Stats *stats, uint16_t flags);
void BTL_renderEnemyHPBars(void);
void BTL_resetFighterAction(FighterData *fighter);
void BTL_setFighterCooldown(DigimonEntity *digimon, FighterData *fighter);
int32_t BTL_getUsableMoves(int16_t *out, int16_t index);
int16_t BTL_getAttackTech(AttackObject *attack);
void BTL_addFinisherProgress(FighterData *fighter, int16_t amount);
void BTL_getStatusAfflictedEnemies(Entity *self, int16_t *out, int16_t *count);
void BTL_sortScoresDescending(int32_t *values, int32_t *keys, int32_t *groups, int32_t count);
void BTL_sortScoresAscending(int32_t *values, int32_t *keys, int32_t *groups, int32_t count);
void BTL_removeCombatObjects(void);
int32_t BTL_hasAffordableMoves(int16_t *out, int16_t index);
int32_t BTL_isMoveUsable(DigimonEntity *digimon, FighterData *fighter, int16_t slot);
void BTL_tickCooldownState(DigimonEntity *digimon, DigimonEntity *target, FighterData *fighter);
void BTL_clearStun(DigimonEntity *digimon, FighterData *fighter);
void BTL_backAwayFromTarget(DigimonEntity *digimon, DigimonEntity *target, FighterData *fighter);
void removeBuffModelObject(void);
void BTL_getHighestScoredMove(int16_t *values, int16_t *marks, int16_t *out, int16_t count);
void BTL_getLowestScoredMove(int16_t *values, int16_t *marks, int16_t *out, int16_t count);
void BTL_selectConfusedMove(DigimonEntity *digimon, FighterData *fighter, long index);

static void *battle_main_functions[] = {
	BTL_setCommandIconUV,
	BTL_selectPartnerMove,
	BTL_selectEnemyMove,
	BTL_getNearestEnemy,
	BTL_isFighterDefeated,
	BTL_selectFighterTarget,
	BTL_selectMoveByMpCost,
	BTL_selectMoveByPower,
	BTL_getRemainingEnemies,
	BTL_selectConfusedMove,
	BTL_calculateScoreRanks,
	BTL_countLivingEnemies,
	BTL_calculateElementBonus,
	BTL_sortScoresAscending,
	BTL_sortScoresDescending,
	BTL_calculateTargetScore,
	BTL_getWeakestEnemy,
	BTL_getStatusAfflictedEnemies,
	BTL_getNpcEntityIndex,
	BTL_getLowestScoredMove,
	BTL_getHighestScoredMove,
	BTL_getCheapestMove,
	BTL_getMostEffectiveMove,
	BTL_getStrongestMove,
	BTL_getRandomUsableMove,
	BTL_setFighterCooldown,
	BTL_getUsableMoves,
	BTL_healStatusEffect,
	BTL_removeStatusEffects,
	BTL_addStunStatusVisual,
	BTL_addConfusionStatusVisual,
	BTL_addPoisonStatusVisual,
	BTL_resetFighterAction,
	BTL_tickStatusEffects,
	BTL_healFlatten,
	BTL_clearPoison,
	BTL_removeStatusEffectVisual,
	BTL_applySquashScale,
	BTL_applyStretchScale,
	BTL_addStatusEffectVisual,
	BTL_applyFlattenScale,
	BTL_clearStun,
	BTL_clearConfusion,
	BTL_addFinisherProgress,
	BTL_battleTickFrame,
	BTL_removeMoveEffect,
	BTL_setupMoveExecution,
	BTL_isMoveOnCooldown,
	BTL_startQueuedMove,
	BTL_applyChargeRequirement,
	BTL_setupQueuedMove,
	BTL_getDistanceSquared,
	BTL_isMoveUsable,
	BTL_renderEnemyHPBars,
	BTL_buffStats,
	BTL_tickAttackHits,
	BTL_startHitAnimation,
	BTL_addBlockedAttack,
	BTL_getFighterSlot,
	BTL_applyMoveStatus,
	BTL_handleHitReaction,
	BTL_calculateDamage,
	BTL_retargetAfterHit,
	BTL_calculateHitChance,
	BTL_applyBuffMove,
	BTL_getAttackTech,
	BTL_battleMain,
	BTL_findUnblockedRotation,
	BTL_clearBlockedAttacks,
	BTL_addEnemyHPBars,
	BTL_initializeEnemyHPBarSprites,
	BTL_initializePartnerTile,
	BTL_startWalkingAnimation,
	BTL_hasAffordableMoves,
	BTL_faintDigimon,
	BTL_increaseSpeedBuffer,
	BTL_getContactRangeSquared,
	BTL_maintainDistanceRange,
	BTL_maintainTargetDistance,
	BTL_confusedRotate,
	BTL_tickFighterAction,
	BTL_backAwayFromTarget,
	BTL_getMoveWithHighestDistance,
	BTL_moveTowardLocation,
	BTL_setWalking,
	BTL_tickRangedAttack,
	BTL_tickMeleeAttack,
	BTL_handlePartnerMoveCommand,
	BTL_tickQueuedMove,
	BTL_tickCooldownState,
	BTL_tickChargeState,
	BTL_tickSenileState,
	BTL_tickConfusedState,
	BTL_tickStunState,
	BTL_tickFlatState,
	BTL_tickHitState,
	BTL_tickAttackState,
	BTL_handleVictorySequence,
	BTL_resetFlatten,
	BTL_removeEnemyHPBars,
	BTL_removeCombatObjects,
	BTL_deinitializeCombat,
	BTL_tickPartnerWaypointTrail,
	BTL_tickFighterStates,
	BTL_tickEnemyAI,
	BTL_tickPartnerAI,
};

uint8_t TARGET_ATTACKER_CHANCE[4] = { 70, 40, 30, 0 };
/* MOD (battle as data): the three "Your call" priority rows (power, MP, wide) are MOD_BT_PRIO_POWER0.. / _MP0.. / _WIDE0.. */
int8_t BTL_COMMAND_MENU_CLOSED_FRAMES = -1;

/* MOD (online battles): a one-against-one field fight in lockstep with the server, through the mailbox in extra RAM
 * (dw/online.h). The host's TMatchStart arms the next fight; both clients then set the same fight from it, whoever's
 * card and options they run: the seed, the tick limit, and for fighter 0 (the partner slot) and fighter 1 (the other
 * Digimon) the species (checked against the loaded models), the place, the stats, the techniques and the discipline.
 * Fighter order is the match's, not "mine": every client runs fighter i from pad i of the tick (TTick), TRIANGLE,
 * CIRCLE, CROSS its techniques 1-3, SQUARE its finisher once the gauge is full; the command menu gets no input. The
 * tamer only frames the camera: he stands behind the client's own fighter and is out of the fight's collisions. Per
 * client inputs are set aside for the fight (difficulty, condition, the late-game floor) and come back after it; the
 * combat area is a box in the world around the two start places, not on the screen; rand is the session's LCG (the
 * BIOS's is never called during the fight; drawing draws from its own stream), so no camera, language, option or
 * BIOS reaches the state. The loop runs a tick only once its TTick is in; the real pad goes out as TOrder; after each
 * tick the game writes the canonical state image (docs/handoff/online-battles-plan.md) to extra RAM and sends THash
 * (its FNV-1a). A KO, the match's tick limit (the higher HP share wins), a TResult or 10 s without the host link end
 * the fight: TEnd tells the host who won, and the fight leaves as a flight would (no rewards, no death), with both
 * Digimon's stats restored. TReady follows tick 0's hash (the server closes no tick before both games are set up);
 * a TMatchStart with the last fight's seed (sent again on a reconnect) never arms another fight. The referee runs
 * this same code built to WebAssembly (BTL_onlineRef*, below). Overlay code and bss and extra RAM only: no heap. */
#include <dw/online.h>
#include "online_stamp.h" /* OL_STAMP: generated by the Makefile from every C source and header of the tree */
extern int32_t MOD_COLD_CACHE_TYPE;
int rand(void);
void FlushCache(void);
int32_t entityCheckCombatArea(Entity *entity, VECTOR *target, int32_t w, int32_t h);
void modBattleLoadFinish(void);
void setupEntityMatrix(int32_t entityId);
/* main's sparkles around a Digimon (efe.c, renderEntityParticleFX up to initializeCloudFXData): their rand only
 * picks a bone and a sprite to draw, and how many a client has follows the length of its intro */
void renderEntityParticleFX(int32_t id);
void initializeCloudFXData(void);

#define OL_END 9	      /* game -> host: tick u32, winner u8 (255 draw), reason u8 */
#define OL_MATCH_LEN 101      /* TMatchStart, version 2 */
#define OL_FIGHTER_REC 40     /* one fighter in it, from byte 21 */
#define OL_KO_TICKS 60	      /* after a KO the fight runs this many ticks more (the faint plays) */
#define OL_READY 10	      /* game -> host: set up and tick 0 hashed; the server closes no tick before every game is */
#define OL_LAST ((volatile uint32_t *)0x80708040) /* the last match taken: OQ_MAGIC, its seed (a repeat is dropped) */
#define OL_IMAGE ((uint8_t *)0x80710000) /* the canonical state of the last 64 ticks, 0x800 bytes each */
#define OL_KEEP ((Stats *)0x80708000)    /* both fighters' stats from before the fight */
#define OL_AWAY ((VECTOR *)0x80708080)   /* entities 2-9 that are not fighting: where they stood before the fight */
#define OL_AWAY_SET (*(volatile uint32_t *)0x80708100) /* which of them were put aside (bit = entity slot) */
#define OL_AWAY_AT (-30000)              /* where they wait out the fight, on both clients and the referee */

extern int16_t MOD_CAM_CFG[]; /* map.c's ModCamCfg; [6] is battle */
#define MOD_CAM_CFG_BATTLE MOD_CAM_CFG[6]

typedef char BTL_olImageFits[sizeof(CombatData) + 2 * (sizeof(Stats) + 28) + 12 <= 0x800 ? 1 : -1];

static struct {
	int32_t active, decided, hooked, restore;
	uint32_t me, tick, rng, deco, render, local, pad[2], limit, endTick, winner, reason;
	int32_t cx, cz, hx, hz;
	uint32_t saveRand[2], saveArea[2], condition;
	int32_t pos[2][3];
	int16_t discipline, lateFrom;
	int32_t difficulty;
	int16_t scroll[2], scrollWant[2], camBattle; /* BTL_olScroll: applied and wanted px; MOD_CAM_CFG.battle */
} BTL_OL;
#ifdef __wasm__
/* the referee (BTL_onlineRef*, below): set while main's sparkles run, which draw from the drawing stream */
int32_t BTL_olDeco;
#endif

static void BTL_olPut32(uint8_t *p, uint32_t v)
{
	p[0] = v >> 24;
	p[1] = v >> 16;
	p[2] = v >> 8;
	p[3] = v;
}

static uint32_t BTL_olGet32(const uint8_t *p)
{
	return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

static int32_t BTL_olGet16(const uint8_t *p)
{
	return (int16_t)((p[0] << 8) | p[1]);
}

/* tools/player/online_queue.c's oq_push on the out ring, oq_pop on the in ring */
static int32_t BTL_olSend(uint32_t type, uint32_t a, uint32_t b, uint32_t len)
{
	volatile OnlineMailbox *mb = ONLINE_MAILBOX;
	uint8_t f[12];
	uint32_t h = mb->out_head, t = mb->out_tail, i;

	f[0] = 1;
	f[1] = type;
	f[2] = 0;
	f[3] = 0;
	BTL_olPut32(f + 4, a);
	BTL_olPut32(f + 8, b);
	if (h >= OQ_RING || t >= OQ_RING || ((h - t) & (OQ_RING - 1)) + 2 + len > OQ_RING - 1) return 0;
	mb->out[h] = len;
	h = (h + 1) & (OQ_RING - 1);
	mb->out[h] = 0;
	h = (h + 1) & (OQ_RING - 1);
	for (i = 0; i < len; i++) {
		mb->out[h] = f[i];
		h = (h + 1) & (OQ_RING - 1);
	}
	mb->out_head = h; /* the host sees the frame only when the head moves */
	return 1;
}

static int32_t BTL_olPop(uint8_t *out)
{
	volatile OnlineMailbox *mb = ONLINE_MAILBOX;
	uint32_t h = mb->in_head, t = mb->in_tail, have, len, i;

	if (h == t) return -1;
	if (h >= OQ_RING || t >= OQ_RING) {
		mb->in_tail = h < OQ_RING ? h : 0;
		return -2;
	}
	have = (h - t) & (OQ_RING - 1);
	len = mb->in[t] | (mb->in[(t + 1) & (OQ_RING - 1)] << 8);
	if (have < 3 || len == 0 || len > OQ_MAX_FRAME || len + 2 > have) {
		mb->in_tail = h;
		return -2;
	}
	t = (t + 2) & (OQ_RING - 1);
	for (i = 0; i < len; i++) {
		out[i] = mb->in[t];
		t = (t + 1) & (OQ_RING - 1);
	}
	mb->in_tail = t;
	return len;
}

static DigimonEntity *BTL_olFighter(int32_t i)
{
	return (DigimonEntity *)ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[i]];
}

/* the session's rand: the BIOS's LCG on the match seed. Drawing (modPresent) takes its own stream, so how much a
 * client draws never moves the fight's */
static int BTL_olRand(void)
{
#ifdef __wasm__
	uint32_t *s = BTL_OL.render || BTL_olDeco ? &BTL_OL.deco : &BTL_OL.rng;
#else
	uint32_t from = (uint32_t)__builtin_return_address(0) - (uint32_t)renderEntityParticleFX;
	uint32_t *s = BTL_OL.render || from < (uint32_t)initializeCloudFXData - (uint32_t)renderEntityParticleFX
	                  ? &BTL_OL.deco
	                  : &BTL_OL.rng;
#endif

	*s = *s * 0x41C64E6D + 0x3039;
	return (*s >> 16) & 0x7FFF;
}

/* the combat area in the world: a move may not take a fighter further out of the box around the start places */
static int32_t BTL_olExcess(VECTOR *v, int32_t r)
{
	int32_t x = v->vx - BTL_OL.cx, z = v->vz - BTL_OL.cz;

	x = (x < 0 ? -x : x) + r - BTL_OL.hx;
	z = (z < 0 ? -z : z) + r - BTL_OL.hz;
	if (z > x) x = z;
	return x > 0 ? x : 0;
}

static int32_t BTL_olArea(Entity *entity, VECTOR *from, int32_t w, int32_t h)
{
	int32_t r = DIGI_PARA(entity->type).radius, e;

	if (GAME_STATE == 4) return 0;
	e = BTL_olExcess(&entity->posData->location, r);
	return e > 0 && e > BTL_olExcess(from, r);
}

/* main's code at 'at' jumps to 'to' (two words: j, nop) until BTL_olUnhook */
static void BTL_olHook(uint32_t *at, void *to, uint32_t *save)
{
#ifdef __wasm__
	return; /* the referee's rand and combat area ask BTL_onlineRefHooked */
#endif
	save[0] = at[0];
	save[1] = at[1];
	at[0] = 0x08000000 | (((uint32_t)to >> 2) & 0x03FFFFFF);
	at[1] = 0;
}

static void BTL_olUnhook(uint32_t *at, uint32_t *save)
{
#ifdef __wasm__
	return;
#endif
	at[0] = save[0];
	at[1] = save[1];
}

/* FNV-1a over the canonical state image (the plan's section on it; server/online/referee hashes the same bytes) */
static uint32_t BTL_olFnv(uint32_t h, const uint8_t *p, int32_t n)
{
	while (n-- > 0) h = (h ^ *p++) * 0x01000193;
	return h;
}

static uint8_t *BTL_olCopy(uint8_t *dst, const void *src, int32_t n)
{
	const uint8_t *s = src;

	while (n-- > 0) *dst++ = *s++;
	return dst;
}

static uint8_t *BTL_olWord(uint8_t *dst, uint32_t v)
{
	return BTL_olCopy(dst, &v, 4);
}

static void BTL_onlineHash(uint32_t tick)
{
	uint8_t *img = OL_IMAGE + (tick & 63) * 0x800, *p;
	int32_t i;
	DigimonEntity *d;

	p = BTL_olCopy(img, COMBAT_DATA_PTR, sizeof(CombatData));
	for (i = 0; i < 4; i++) { /* the HP bars' place on the screen */
		*(uint32_t *)(img + ((uint8_t *)&COMBAT_DATA_PTR->player.unk1[i].pos - (uint8_t *)COMBAT_DATA_PTR)) = 0;
	}
	/* the fighters' entity slots: where each game's screen put them (a game with another Digimon loaded has the wild
	 * one in slot 3, the kit in 2); the fight reaches them through the slots, never by number */
	*(uint32_t *)(img + ((uint8_t *)COMBAT_DATA_PTR->player.entityIds - (uint8_t *)COMBAT_DATA_PTR)) = 0;
	for (i = 0; i < 2; i++) {
		d = BTL_olFighter(i);
		p = BTL_olCopy(p, &d->stats, sizeof(Stats));
		p[-4] = p[-3] = 0; /* vabId: where the sounds were loaded */
		p = BTL_olCopy(p, &d->entity.posData->location, sizeof(VECTOR));
		p = BTL_olCopy(p, &d->entity.posData->rotation, 6);
		*p++ = 0;
		*p++ = 0;
		p = BTL_olCopy(p, &d->entity.anim.animFrame, 4);
	}
	p = BTL_olWord(p, BATTLE_FRAME_COUNT);
	p = BTL_olWord(p, BTL_OL.rng);
	p = BTL_olWord(p, tick);
	BTL_olSend(OL_HASH, tick, BTL_olFnv(0x811C9DC5, img, p - img), 12);
}

/* before BTL_initializeCombat (whose fighter data, commands and HARD scaling come from the stats and options set
 * here): a version 2 TMatchStart in the in ring makes this fight online when its screen is the loaded one (older
 * frames are dropped); the fight is dressed in the match's two Digimon, which take the match's stats */
static void BTL_onlineStart(void)
{
	volatile OnlineMailbox *mb = ONLINE_MAILBOX;
	uint8_t f[OQ_MAX_FRAME], *r;
	int32_t n, i;
	Stats *s;
	DigimonEntity *d;

	BTL_OL.active = BTL_OL.decided = BTL_OL.hooked = BTL_OL.restore = 0;
	if (MOD_COLD_CACHE_TYPE < 0 || mb->magic != OQ_MAGIC || mb->version != OQ_VERSION || !(mb->flags & OQ_HOST_LINK) || ENEMY_COUNT != 1) return;
	for (;;) {
		if ((n = BTL_olPop(f)) == -1) return;
		if (n >= OL_MATCH_LEN && f[0] == 1 && f[1] == OL_MATCH_START && f[5] == 2 &&
		    !(OL_LAST[0] == OQ_MAGIC && OL_LAST[1] == BTL_olGet32(f + 7)))
			break;
	}
	if (BTL_olGet16(f + 15) != CURRENT_SCREEN) return;
	/* both fighters as they were before the fight, then the fight dressed in the match's two (online_dress.c) */
	for (i = 0; i < 2; i++) OL_KEEP[i] = BTL_olFighter(i)->stats;
	if (!OL_DRESS(f, 0)) return;
	BTL_OL.me = f[4] & 1;
	BTL_OL.rng = BTL_olGet32(f + 7);
	BTL_OL.deco = BTL_OL.rng ^ 0x9E3779B9;
	BTL_OL.limit = BTL_olGet32(f + 11);
	BTL_OL.hx = BTL_olGet16(f + 17) & 0xFFFF;
	BTL_OL.hz = BTL_olGet16(f + 19) & 0xFFFF;
	BTL_OL.cx = BTL_OL.cz = 0;
	for (i = 0; i < 2; i++) {
		r = f + 21 + i * OL_FIGHTER_REC;
		d = BTL_olFighter(i);
		s = &d->stats;
		BTL_OL.pos[i][0] = BTL_olGet32(r + 2);
		BTL_OL.pos[i][1] = BTL_olGet32(r + 6);
		BTL_OL.pos[i][2] = BTL_olGet32(r + 10);
		BTL_OL.cx += BTL_OL.pos[i][0];
		BTL_OL.cz += BTL_OL.pos[i][2];
		s->base.off = BTL_olGet16(r + 14);
		s->base.def = BTL_olGet16(r + 16);
		s->base.speed = BTL_olGet16(r + 18);
		s->base.brain = BTL_olGet16(r + 20);
		s->base.hp = BTL_olGet16(r + 22);
		s->base.mp = BTL_olGet16(r + 24);
		s->current.currentHP = BTL_olGet16(r + 26);
		s->current.currentMP = BTL_olGet16(r + 28);
		for (n = 0; n < 4; n++) {
			s->base.moves[n] = r[30 + n];
			s->base.movesPrio[n] = r[34 + n];
		}
		s->current.unk1 = 0;
		s->current.efeSubEffect = 0;
		s->current.isHit = 0;
		s->current.chargeMode = 0;
		s->current.field7_0x57 = 0;
	}
	BTL_OL.cx /= 2;
	BTL_OL.cz /= 2;
	/* the per-client inputs of the fight, set aside until it ends */
	BTL_OL.condition = PARTNER_PARA.condition;
	BTL_OL.discipline = PARTNER_PARA.discipline;
	BTL_OL.difficulty = MOD_OPT_DIFFICULTY;
	BTL_OL.lateFrom = MOD_BATTLE[MOD_BT_NORMAL_FROM_HP];
#ifndef __wasm__
	BTL_OL.camBattle = MOD_CAM_CFG_BATTLE;
#endif
	PARTNER_PARA.condition = 0;
	PARTNER_PARA.discipline = f[21 + 38];
	MOD_OPT_DIFFICULTY = 0;
	MOD_BATTLE[MOD_BT_NORMAL_FROM_HP] = 0;
	BTL_OL.tick = 1;
	BTL_OL.pad[0] = BTL_OL.pad[1] = 0;
	BTL_OL.local = 0xFFFFFFFF;
	BTL_OL.active = BTL_OL.restore = 1;
	OL_LAST[0] = OQ_MAGIC;
	OL_LAST[1] = BTL_olGet32(f + 7);
	mb->flags |= OQ_GAME_ONLINE;
}

#ifndef __wasm__
#include <libcd.h>
#include <dw/file.h>
#include <dw/screen.h>
extern MATRIX GsWSMATRIX;
extern int16_t PLAYER_OFFSET_X;
extern int16_t PLAYER_OFFSET_Y;
extern DVECTOR MOD_CAM_SHIFT;

extern int8_t PREV_TILE_X;
extern int8_t PREV_TILE_Y;
extern int8_t MAP_TILE_Y;
extern int8_t MAP_FILE_EXT_TFS[];
extern int8_t MOD_TFS_TILE_SEQ[35];
void buildMapPath(char *out, char *name, int8_t *suffix, int32_t mapId);
int32_t isFileReadQueueReading(void);
#define OL_TILES ((uint8_t *)0x80740000) /* one row of the window read from the TFS (4 tiles, 66 KB; 8 MB only) */

/* the tile window moved to (tx, ty) as the field would (modWideWindow), its tiles read from the screen's TFS into VRAM:
 * the battle's load area holds the fight, so the stream's ring cannot; synchronous, once, before tick 1 */
static void BTL_olWindow(int32_t tx, int32_t ty)
{
	char path[32];
	RECT rect;
	MapTileData *m;
	int32_t row, i, n, base, first, last, s0, data, off;

	if (tx == MAP_TILE_X && ty == MAP_TILE_Y) return;
	buildMapPath(path, getScreenEntry(CURRENT_SCREEN)->filename, MAP_FILE_EXT_TFS, CURRENT_SCREEN);
	if (isFileReadQueueReading()) while (CdReadSync(1, NULL) > 0);
	readFileSectors(path, OL_TILES, 0, 1);
	data = 8 + 512 * ((uint32_t *)OL_TILES)[1];
	n = MAP_TILE_DATA.width > 3 ? 4 : MAP_TILE_DATA.width;
	for (row = 0; row < 3 && ty + row < MAP_TILE_DATA.height; row++) {
		base = tx + (ty + row) * MAP_TILE_DATA.width;
		first = last = -1;
		for (i = 0; i < n; i++) {
			if (MOD_TFS_TILE_SEQ[base + i] < 0) continue;
			if (first < 0) first = MOD_TFS_TILE_SEQ[base + i];
			last = MOD_TFS_TILE_SEQ[base + i];
		}
		s0 = (data + first * 0x4004 + 4) >> 11;
		if (first >= 0) readFileSectors(path, OL_TILES, s0, ((data + last * 0x4004 + 0x4004 + 0x7FF) >> 11) - s0);
		for (i = 0; i < n; i++) {
			m = &MAP_TILE_DATA.tiles[base + i];
			setRECT(&rect, m->texU, m->texV, 64, 128);
			off = data + MOD_TFS_TILE_SEQ[base + i] * 0x4004 + 4 - (s0 << 11);
			if (m->tileId == -1 || MOD_TFS_TILE_SEQ[base + i] < 0) ClearImage(&rect, 0, 0, 0);
			else LoadImage(&rect, (u_long *)(OL_TILES + off));
			DrawSync(0);
		}
	}
	MAP_TILE_X = PREV_TILE_X = tx;
	MAP_TILE_Y = PREV_TILE_Y = ty;
}

/* where the middle of the arena (the two fighters' places) sits on the screen in an online fight: the middle
 * across, a little below the middle down (the fighters stand up from their feet, the HUD is at the top) */
#define OL_VIEW_Y 148

/* the scroll moves so the whole arena is in view, its middle at (MOD_SCREEN_HALF, OL_VIEW_Y), on both clients alike
 * (the match's place can be away from where the wild encounter began; the tamer, moved from 'from' to behind this
 * client's fighter, is not what frames it): the tile window moves there first (BTL_olWindow), then the scroll goes as
 * far as the window and the map go (render only, as modCamBattleStep: the fight never reads the scroll) */
static void BTL_olScroll(VECTOR *from)
{
	SVECTOR p[3];
	SVECTOR s[3];
	VECTOR *t = &ENTITY_TABLE[0]->posData->location;
	int32_t a, d, r, old, lo, hi, lim, size, w[2], want[2];
	int16_t *cam;

	p[0].vx = from->vx;
	p[0].vy = from->vy;
	p[0].vz = from->vz;
	p[1].vx = t->vx;
	p[1].vy = t->vy;
	p[1].vz = t->vz;
	p[2].vx = BTL_OL.cx;
	p[2].vy = (BTL_OL.pos[0][1] + BTL_OL.pos[1][1]) / 2;
	p[2].vz = BTL_OL.cz;
	SetRotMatrix(&GsWSMATRIX);
	SetTransMatrix(&GsWSMATRIX);
	for (a = 0; a < 3; a++) {
		gte_ldv0(&p[a]);
		gte_rtps();
		gte_stsxy(&s[a]);
	}
	/* the scroll that puts the arena's middle there (on screen: the projection plus DRAWING_OFFSET) */
	want[0] = s[2].vx + DRAWING_OFFSET_X - MOD_SCREEN_HALF;
	want[1] = s[2].vy + DRAWING_OFFSET_Y - OL_VIEW_Y;
	for (a = 0; !MOD_WIDE_W && a < 2; a++) { /* the window the wanted view needs (the wide view holds every tile) */
		lim = (a ? MAP_TILE_DATA.height * 128 - 240 : MAP_TILE_DATA.width * 128 - MOD_SCREEN_W);
		d = (a ? MAP_TILE_DATA.cameraY : MAP_TILE_DATA.cameraX) + want[a];
		d = d > lim ? lim : d;
		d = d < 0 ? 0 : d >> 7;
		lim = (a ? MAP_TILE_DATA.height - 3 : MAP_TILE_DATA.width - 4);
		w[a] = d > lim ? (lim < 0 ? 0 : lim) : d;
	}
	if (!MOD_WIDE_W) BTL_olWindow(w[0], w[1]);
	for (a = 0; a < 2; a++) {
		cam = a ? &MAP_TILE_DATA.cameraY : &MAP_TILE_DATA.cameraX;
		size = a ? 240 : MOD_SCREEN_W;
		d = want[a];
		old = *cam;
		lo = (a ? MAP_TILE_Y : MAP_TILE_X) * 128;
		hi = lo + (a ? MOD_WIN_ROWS : MOD_WIN_COLS) * 128 - size;
		lim = (a ? MAP_TILE_DATA.height : MAP_TILE_DATA.width) * 128 - size;
		if (hi > lim) hi = lim;
		if (lo < 0) lo = 0;
		if (lo > old) lo = old;
		if (hi < old) hi = old;
		r = old + d < lo ? lo - old : old + d > hi ? hi - old : d;
		*cam = old + r;
		d = a ? s[1].vy - s[0].vy : s[1].vx - s[0].vx; /* MOD_CAM_SHIFT: the scroll point minus the tamer's feet */
		if (a) {
			MOD_CAM_SHIFT.vy += r - d;
			DRAWING_OFFSET_Y -= r;
			PLAYER_OFFSET_Y -= r;
		} else {
			MOD_CAM_SHIFT.vx += r - d;
			DRAWING_OFFSET_X -= r;
			PLAYER_OFFSET_X -= r;
		}
		BTL_OL.scroll[a] = r;
		BTL_OL.scrollWant[a] = want[a];
	}
}
#endif

/* after the intro, before tick 1: what the intro left differs by client (its length, the quick start, the loads, the
 * bystanders); the fight starts from the match's places, facing, idle and frame count, then tick 0 is hashed */
static void BTL_onlineBegin(void)
{
	int32_t i;
	DigimonEntity *d;
	Entity *e;
	VECTOR *a, *b, *t, from;

	if (!BTL_OL.active) return;
	modBattleLoadFinish(); /* the sounds and effects in: melee waits for them */
	/* the screen's other Digimon leave the fight, and its reach too: a technique's hit box (findAABBHitEntity, main)
	 * looks at every entity's place whether it is on the map or not, and each client's walk-in left them somewhere
	 * else (screen 116: one client's technique hit a hidden MoriShellmon at tick 215, the other's did not). They wait
	 * at one place far off on every client and the referee, and go back where they were at the end */
	OL_AWAY_SET = 0;
	for (i = 2; i < 10; i++) {
		e = ENTITY_TABLE[i];
		if (e != NULL && e != &BTL_olFighter(1)->entity) {
			e->isOnMap = 0;
			OL_AWAY[i - 2] = e->posData->location;
			e->posData->location.vx = e->posData->location.vz = OL_AWAY_AT;
			OL_AWAY_SET |= 1 << i;
		}
	}
	for (i = 0; i < 2; i++) {
		d = BTL_olFighter(i);
		a = &d->entity.posData->location;
		a->vx = BTL_OL.pos[i][0];
		a->vy = BTL_OL.pos[i][1];
		a->vz = BTL_OL.pos[i][2];
		a->pad = 0; /* hashed with the place; the map load leaves anything there (screen 116's wild one differed) */
		d->entity.isOnMap = d->entity.isOnScreen = 1;
	}
	for (i = 0; i < 2; i++) {
		d = BTL_olFighter(i);
		d->entity.posData->rotation.vx = d->entity.posData->rotation.vz = 0;
		entityLookAtLocation(&d->entity, &BTL_olFighter(i ^ 1)->entity.posData->location);
		startBattleIdleAnimation(d, &d->stats, 0);
		setupEntityMatrix(COMBAT_DATA_PTR->player.entityIds[i]);
	}
	/* the tamer, behind this client's fighter, frames the camera */
	a = &BTL_olFighter(BTL_OL.me)->entity.posData->location;
	b = &BTL_olFighter(BTL_OL.me ^ 1)->entity.posData->location;
	t = &ENTITY_TABLE[0]->posData->location;
	from = *t;
	t->vx = a->vx + (a->vx - b->vx) / 2;
	t->vy = a->vy;
	t->vz = a->vz + (a->vz - b->vz) / 2;
	entityLookAtLocation(ENTITY_TABLE[0], a);
	setupEntityMatrix(0);
#ifndef __wasm__
	BTL_olScroll(&from);
	/* the lift (modCamBattleStep) frames the partner and the tamer, not the arena: off online (restored at the end) */
	MOD_CAM_CFG_BATTLE = 0;
#endif
	BATTLE_FRAME_COUNT = 1;
	BTL_olHook((uint32_t *)rand, BTL_olRand, BTL_OL.saveRand);
	BTL_olHook((uint32_t *)entityCheckCombatArea, BTL_olArea, BTL_OL.saveArea);
	FlushCache();
	BTL_OL.hooked = 1;
	BTL_onlineHash(0);
	BTL_olSend(OL_READY, OL_STAMP, 0, 8); /* the battle stamp: a server whose referee has another refuses the match */
}

/* the fighter this client's screen shows as its own (the HUD), 0 outside an online fight; whether one runs. The fight
 * itself is in fighter order on every client: only drawing reads these */
int32_t BTL_onlineView(void)
{
	return BTL_OL.active ? BTL_OL.me : 0;
}

int32_t BTL_onlineOn(void)
{
	return BTL_OL.active;
}

static void BTL_onlineDecide(uint32_t tick, uint32_t winner, uint32_t reason, uint32_t endTick)
{
	if (BTL_OL.decided) return;
	BTL_OL.decided = 1;
	BTL_OL.winner = winner;
	BTL_OL.reason = reason;
	BTL_OL.endTick = endTick;
	BTL_olSend(OL_END, tick, (winner << 24) | (reason << 16), 10);
}

/* after tick 'tick': a KO (TEnd reason 0) or the tick limit (reason 3, the higher share of HP left wins) */
static void BTL_onlineJudge(uint32_t tick)
{
	int32_t hp[2], i;
	DigimonEntity *d;

	for (i = 0; i < 2; i++) {
		d = BTL_olFighter(i);
		hp[i] = d->stats.current.currentHP;
	}
	if (hp[0] == 0 || hp[1] == 0) {
		BTL_onlineDecide(tick, hp[0] == hp[1] ? 255 : hp[0] == 0, 0, tick + OL_KO_TICKS);
	} else if (BTL_OL.limit != 0 && tick >= BTL_OL.limit) {
		for (i = 0; i < 2; i++) {
			d = BTL_olFighter(i);
			hp[i] = (d->stats.current.currentHP - COMBAT_DATA_PTR->fighter[i].hpDamageBuffer) * 1000 / (d->stats.base.hp > 0 ? d->stats.base.hp : 1);
		}
		BTL_onlineDecide(tick, hp[0] == hp[1] ? 255 : hp[0] < hp[1], 3, tick);
	}
}

/* lockstep: wait for this tick's TTick (stale ones are skipped); the real pad goes out as TOrder meanwhile. 0: a
 * TResult (its winner and reason) or 10 s without the host link (reason 2) ended the match */
static int32_t BTL_onlineWaitTick(void)
{
	volatile OnlineMailbox *mb = ONLINE_MAILBOX;
	uint8_t f[OQ_MAX_FRAME];
	uint32_t pad;
	int32_t n, idle = 0;

	for (;;) {
		pad = PadRead(1);
		if (pad != BTL_OL.local && BTL_olSend(OL_ORDER, pad, 0, 8)) BTL_OL.local = pad;
		n = BTL_olPop(f);
		if (n == -1) {
			if (mb->flags & OQ_HOST_LINK) {
				idle = 0;
			} else if (++idle > 600) {
				BTL_onlineDecide(BTL_OL.tick - 1, 255, 2, 0);
				return 0;
			}
			VSync(0);
			continue;
		}
		if (n < 4 || f[0] != 1) continue;
		if (f[1] == OL_RESULT) {
			BTL_onlineDecide(BTL_OL.tick - 1, n >= 6 ? f[4] : 255, n >= 6 ? f[5] : 1, 0);
			return 0;
		}
		if (f[1] == OL_TICK && n >= 17 && f[8] == 2 && BTL_olGet32(f + 4) >= BTL_OL.tick) {
			BTL_OL.tick = BTL_olGet32(f + 4);
			BTL_OL.pad[0] = BTL_olGet32(f + 9);
			BTL_OL.pad[1] = BTL_olGet32(f + 13);
			ENTITY_TABLE[0]->isOnScreen = 0; /* the tamer is out of the fight's collisions until it is drawn */
			return 1;
		}
	}
}

/* the loop's end: the hooks out, the client's options back; the fight leaves as a flight (no victory sequence) */
static void BTL_onlineEnd(void)
{
	int32_t i;

	if (!BTL_OL.active) return;
	if (BTL_OL.hooked) {
		BTL_olUnhook((uint32_t *)rand, BTL_OL.saveRand);
		BTL_olUnhook((uint32_t *)entityCheckCombatArea, BTL_OL.saveArea);
		FlushCache();
		BTL_OL.hooked = 0;
	}
	BTL_OL.active = 0;
	for (i = 2; i < 10; i++) {
		if ((OL_AWAY_SET >> i) & 1 && ENTITY_TABLE[i] != NULL) ENTITY_TABLE[i]->posData->location = OL_AWAY[i - 2];
	}
	OL_AWAY_SET = 0;
#ifndef __wasm__
	MOD_CAM_CFG_BATTLE = BTL_OL.camBattle;
#endif
	ENTITY_TABLE[0]->isOnScreen = 1;
	ONLINE_MAILBOX->flags &= ~OQ_GAME_ONLINE;
	PARTNER_PARA.condition = BTL_OL.condition;
	PARTNER_PARA.discipline = BTL_OL.discipline;
	MOD_OPT_DIFFICULTY = BTL_OL.difficulty;
	MOD_BATTLE[MOD_BT_NORMAL_FROM_HP] = BTL_OL.lateFrom;
	COMBAT_DATA_PTR->player.currentCommand[0] = 1;
}

/* after BTL_deinitializeCombat: both Digimon as they were before the fight */
static void BTL_onlineRestore(void)
{
	int32_t i;

	if (!BTL_OL.restore) return;
	BTL_OL.restore = 0;
	for (i = 0; i < 2; i++) BTL_olFighter(i)->stats = OL_KEEP[i];
	OL_DRESS(NULL, 1);
}

/* fighter i's pad in place of the AI's choice, once the fighter is free to act */
static void BTL_onlineControl(DigimonEntity *d, FighterData *fighter, int16_t i)
{
	uint32_t pad = BTL_OL.pad[i];
	int16_t tech;
	int32_t slot;

	fighter->targetId = i ^ 1;
	if ((pad & 0x80) && d->stats.base.moves[3] != 0xff && fighter->flatTimer == 0 &&
	    fighter->finisherProgress == fighter->finisherGoal) {
		tech = entityGetTechFromAnim(&d->entity, d->stats.base.moves[3]);
		if (tech >= 0x3a && tech < 0x71) {
			BTL_setupQueuedMove(d, fighter, i, 3);
			fighter->finisherProgress = 0;
			return;
		}
	}
	for (slot = 0; slot < 3; slot++) {
		if ((pad & (0x10 << slot)) && BTL_isMoveUsable(d, fighter, slot)) {
			d->stats.current.chargeMode = 0;
			BTL_setupQueuedMove(d, fighter, i, slot);
			return;
		}
	}
}

#ifdef __wasm__
/* the build's battle stamp (TReady): the referee refuses games with another */
uint32_t BTL_onlineStamp(void) { return OL_STAMP; }

/* The referee (server/online/referee) is this code built to WebAssembly (tools/online/wasm_triage), started from the
 * memory of a game at tick 0 of an online fight. One tick of BTL_battleMain's online loop is BTL_onlineRefBefore
 * (the tick's pads, as BTL_onlineWaitTick takes them), the loop's body, then BTL_onlineRefAfter (the hash and the
 * judge); the image, the hash, TEnd and the decision are this file's own code. */
int32_t BTL_onlineRefBefore(uint32_t pad0, uint32_t pad1)
{
	if (!BTL_OL.active || (BTL_OL.decided && BTL_OL.tick > BTL_OL.endTick)) return 0;
	BTL_OL.pad[0] = pad0;
	BTL_OL.pad[1] = pad1;
	ENTITY_TABLE[0]->isOnScreen = 0;
	return 1;
}

void BTL_onlineRefAfter(void)
{
	BTL_onlineHash(BTL_OL.tick);
	BTL_onlineJudge(BTL_OL.tick++);
}

/* the loop is over (BTL_battleMain's own test): -1 while it runs, else winner << 8 | reason */
int32_t BTL_onlineRefResult(void)
{
	if (!(BTL_OL.decided && BTL_OL.tick > BTL_OL.endTick)) return -1;
	return (BTL_OL.winner << 8) | BTL_OL.reason;
}

/* a match on a start state taken from another: its seed and tick limit, then tick 0 hashed again (THash 0) */
void BTL_onlineRefSeed(uint32_t seed, uint32_t limit)
{
	BTL_OL.rng = seed;
	BTL_OL.deco = seed ^ 0x9E3779B9;
	BTL_OL.limit = limit;
	BTL_onlineHash(0);
}

/* a fight set up on the start state of another on the same screen (the referee's kit): the TMatchStart in the in ring
 * is taken as the game takes it (the fight dressed in its two Digimon, their models and effects read from the disc),
 * then what the set-up takes from the stats, and the fight starts again from its places. 1: set up, tick 0 hashed;
 * 0: not this screen, or Digimon the game cannot dress */
void BTL_initializeCommands(void); /* battle_setup.c */
int32_t BTL_onlineRefSetup(void)
{
	int32_t i;
	FighterData *f;
	Stats *s;
	int16_t *dst;

	BTL_onlineStart();
	if (!BTL_OL.active) return 0;
	/* what BTL_initializeCombat takes from the stats (its sprites, objects and resets are the kit's already) */
	for (i = 0; i < 2; i++) {
		s = &BTL_olFighter(i)->stats;
		f = &COMBAT_DATA_PTR->fighter[i];
		dst = (int16_t *)&INITIAL_COMBAT_STATS[i];
		*dst++ = s->base.hp;
		*dst++ = s->base.mp;
		*dst++ = s->base.off;
		*dst++ = s->base.def;
		*dst++ = s->base.speed;
		*dst = s->base.brain;
		if (s->base.brain < BM(BUFFUSE_T1)) {
			f->buffsRemaining = BMD(s->base.brain, BUFFUSE_DIV) + 1;
		} else if (s->base.brain < BM(BUFFUSE_T2)) {
			f->buffsRemaining = BM(BUFFUSE_N1);
		} else {
			f->buffsRemaining = BM(BUFFUSE_N2);
		}
		f->buffPrioTimer = BMD(CAPS_OLD_STAT(s->base.brain), PRIO_DIV) + BM(PRIO_BASE);
		f->finisherGoal = BM(FIN_GOAL) - CAPS_OLD_STAT(s->base.speed) - (s->base.speed - CAPS_OLD_STAT(s->base.speed)) / 10;
	}
	BTL_initializeCommands();
	COMBAT_DATA_PTR->player.startingHP = PARTNER_ENTITY.digimonEntity.stats.current.currentHP;
	BTL_onlineBegin();
	return 1;
}

int32_t BTL_onlineRefHooked(void) { return BTL_OL.hooked; }
int BTL_onlineRefRand(void) { return BTL_olRand(); }
int32_t BTL_onlineRefArea(Entity *entity, VECTOR *from, int32_t w, int32_t h) { return BTL_olArea(entity, from, w, h); }

/* main's sparkles (efe.c; the PlayStation routes them by return address) */
int BTL_onlineDecoRand(void)
{
	int r;

	BTL_olDeco++;
	r = BTL_OL.hooked ? BTL_olRand() : rand();
	BTL_olDeco--;
	return r;
}
#endif

void BTL_tickPartnerAI(void)
{
	int32_t i;
	int32_t result;
	int16_t enemies[4];
	int16_t moveFlags[4];
	Stats *stats;
	int16_t targetFlags[4];
	int16_t count;
	FighterData *fighter;
	uint16_t *flagsPtr;
	Entity *partner;

	partner = ENTITY_TABLE[1];
	stats = &((DigimonEntity *)partner)->stats;
	fighter = COMBAT_DATA_PTR->fighter;
	flagsPtr = &fighter->flags;
	if (COMBAT_DATA_PTR->player.commandDelay[0] == 0) {
		COMBAT_DATA_PTR->player.currentCommand[0] = COMBAT_DATA_PTR->player.bufferedCommand[0];
	} else if (!(*flagsPtr & (FIGHTER_FLAG_CONFUSED | FIGHTER_FLAG_STUNNED | FIGHTER_FLAG_FLATTENED | FIGHTER_FLAG_DEAD)) && (fighter->flatTimer == 0)) {
		COMBAT_DATA_PTR->player.commandDelay[0]--;
	}

	if (NO_AI_FLAG == 0) {
		if (stats->current.currentHP > fighter->hpDamageBuffer) {
			if (stats->base.brain < BM(SEN_BRAIN)) {
				if ((BATTLE_FRAME_COUNT % ((BMD(stats->base.brain, SEN_INT_DIV) + 1) * BMS(SEN_INT_MULT))) == 0) {
					if ((BM(SEN_PARTNER) - PARTNER_PARA.discipline) > randomLimit(100)) {
						*flagsPtr |= FIGHTER_FLAG_SENILE;
						fighter->senileTimer = BM(SEN_FRAMES);
					}
				}
			}
		}
		if (fighter->cooldown >= 2) {
			fighter->cooldown--;
		}
		if (!(*flagsPtr & FIGHTER_FLAG_SENILE)) {
			BTL_increaseSpeedBuffer(fighter, stats);
		}
	}

	if (*flagsPtr & (FIGHTER_FLAG_KNOCKED_BACK | FIGHTER_FLAG_ATTACKING | FIGHTER_FLAG_BLOCKING | FIGHTER_FLAG_DEAD)) {
		return;
	}

	if (stats->current.currentHP == 0) {
		BTL_faintDigimon((DigimonEntity *)partner, fighter, 0);
		return;
	}

	BTL_getRemainingEnemies(partner, enemies, &count);
	if (count == 0) {
		handleBattleIdle((DigimonEntity *)partner, stats, *flagsPtr);
		fighter->moveRange = -1;
		BTL_resetFlatten(0);
		BTL_removeStatusEffects((DigimonEntity *)partner, fighter);
		*flagsPtr = 0;
		*flagsPtr |= FIGHTER_FLAG_TRANSFORMING;
		return;
	}

	if (NO_AI_FLAG != 0) {
		return;
	}

	if (!(*flagsPtr & (FIGHTER_FLAG_CONFUSED | FIGHTER_FLAG_STUNNED | FIGHTER_FLAG_FLATTENED | FIGHTER_FLAG_DEAD)) && (fighter->flatTimer == 0)) {
		switch (COMBAT_DATA_PTR->player.currentCommand[0]) {
		case 7:
			if (fighter->targetId == 0xff) {
				break;
			}
			if (COMBAT_DATA_PTR->player.changeTarget != 1) {
				break;
			}
			switch (count) {
			case 2:
				if (fighter->targetId == enemies[0]) {
					fighter->targetId = enemies[1];
				} else {
					fighter->targetId = enemies[0];
				}
				break;
			case 3:
				if ((COMBAT_DATA_PTR->player.unk5[0] == 0xff) && (COMBAT_DATA_PTR->player.unk5[1] == 0xff)) {
					for (i = 1; i < 4; i++) {
						targetFlags[i] = 1;
					}
					fighter->targetId = BTL_getNearestEnemy(partner, targetFlags);
					COMBAT_DATA_PTR->player.unk5[COMBAT_DATA_PTR->player.unk7] = fighter->targetId;
					COMBAT_DATA_PTR->player.unk7 = (COMBAT_DATA_PTR->player.unk7 + 1) & 1;
				} else {
					for (i = 1; i < 4; i++) {
						if ((fighter->targetId != i) && (COMBAT_DATA_PTR->player.unk5[(COMBAT_DATA_PTR->player.unk7 + 1) & 1] != i)) {
							break;
						}
					}
					COMBAT_DATA_PTR->player.unk5[COMBAT_DATA_PTR->player.unk7] = fighter->targetId;
					COMBAT_DATA_PTR->player.unk7 = (COMBAT_DATA_PTR->player.unk7 + 1) & 1;
					fighter->targetId = i;
				}
				break;
			}
			COMBAT_DATA_PTR->player.changeTarget = 0;
			return;
		case 8:
		case 9:
		case 10:
			if (BTL_isMoveOrdered((DigimonEntity *)partner, fighter, COMBAT_DATA_PTR->player.currentCommand[0] - 8) == 0) {
				break;
			}
			if ((fighter->targetId != 0xff) && (BTL_isFighterDefeated(fighter->targetId) != 0)) {
				BTL_selectFighterTarget((DigimonEntity *)partner, fighter, fighter->targetId, 0);
			}
			if ((((DigimonEntity *)partner)->stats.base.moves[COMBAT_DATA_PTR->player.currentCommand[0] - 8] != fighter->queuedAnim) || (fighter->moveRange <= 0)) {
				BTL_setupQueuedMove((DigimonEntity *)partner, fighter, 0, COMBAT_DATA_PTR->player.currentCommand[0] - 8);
			}
			BTL_applyChargeRequirement((DigimonEntity *)partner, fighter, DIGI_PARA(partner->type).moves[fighter->queuedAnim - 0x2e]);
			return;
		case 11:
			if ((fighter->targetId != 0) && (BTL_isFighterDefeated(fighter->targetId) != 0)) {
				BTL_selectFighterTarget((DigimonEntity *)partner, fighter, fighter->targetId, 0);
			}
			if ((((DigimonEntity *)partner)->stats.base.moves[3] != fighter->queuedAnim) || (fighter->moveRange <= 0)) {
				BTL_setupQueuedMove((DigimonEntity *)partner, fighter, 0, 3);
			}
			return;
		}
		if ((COMBAT_DATA_PTR->player.currentCommand[0] != 2) && (COMBAT_DATA_PTR->player.currentCommand[0] != 4)) {
			((DigimonEntity *)partner)->stats.current.chargeMode = BTL_SAVED_CHARGE_MODE;
		}
	}

	if ((*flagsPtr & FIGHTER_FLAG_FLATTENED) && BMEVERY(BATTLE_FRAME_COUNT, T_FLAT_RETARGET)) {
		fighter->targetId = enemies[randomLimit(count)];
	}

	if (*flagsPtr & FIGHTER_FLAG_TRANSFORMING) {
		return;
	}

	if (COMBAT_DATA_PTR->player.currentCommand[0] == 1) {
		fighter->moveRange = 1;
		*flagsPtr |= FIGHTER_FLAG_TRANSFORMING;
	}

	if (*flagsPtr & FIGHTER_FLAG_FLATTENED) {
		fighter->queuedAnim = 0;
		BTL_selectFighterTarget((DigimonEntity *)partner, fighter, fighter->targetId, 0);
		fighter->moveRange = 2;
		partner->flatSprite = 0;
		fighter->flags |= FIGHTER_FLAG_TRANSFORMING;
		return;
	}

	if (*flagsPtr & FIGHTER_FLAG_STUNNED) {
		return;
	}

	if (*flagsPtr & FIGHTER_FLAG_CONFUSED) {
		BTL_selectConfusedMove((DigimonEntity *)partner, fighter, 0);
		return;
	}

	if (*flagsPtr & FIGHTER_FLAG_ON_CHARGEUP) {
		return;
	}

	if (*flagsPtr & FIGHTER_FLAG_ON_COOLDOWN) {
		return;
	}

	if (*flagsPtr & FIGHTER_FLAG_SENILE) {
		return;
	}

	if (BTL_OL.active) { /* MOD (online battles): fighter 0's pad, not the commands or the AI */
		BTL_onlineControl((DigimonEntity *)partner, fighter, 0);
		return;
	}

	if (!(*flagsPtr & FIGHTER_FLAG_10)) {
		BTL_selectFighterTarget((DigimonEntity *)partner, fighter, fighter->targetId, 0);
	}

	result = -1;
	switch (COMBAT_DATA_PTR->player.currentCommand[0]) {
	case 2:
		if (BTL_hasAffordableMoves(moveFlags, 0) == 0) {
			fighter->cooldown = BM(CD_IDLE);
			fighter->flags |= FIGHTER_FLAG_ON_CHARGEUP;
			return;
		}
		result = BTL_selectMoveByPower(0, moveFlags);
		((DigimonEntity *)partner)->stats.current.chargeMode = 0;
		break;
	case 4:
		if (BTL_hasAffordableMoves(moveFlags, 0) == 0) {
			fighter->cooldown = BM(CD_IDLE);
			fighter->flags |= FIGHTER_FLAG_ON_CHARGEUP;
			return;
		}
		result = BTL_selectMoveByMpCost(0, moveFlags);
		((DigimonEntity *)partner)->stats.current.chargeMode = 2;
		break;
	}

	if (result == -1) {
		BTL_selectPartnerMove((DigimonEntity *)partner, fighter, 0);
	} else {
		BTL_setupQueuedMove((DigimonEntity *)partner, fighter, 0, result);
	}
}

void BTL_tickEnemyAI(void)
{
	long i;
	DVECTOR out;
	CombatData *combat;
	Entity *entity;
	Entity *partner;
	SVECTOR pos;
	MATRIX *m;
	int16_t anim;
	FighterData *fighter;
	uint16_t *flagsPtr;
	Stats *stats;

	combat = COMBAT_DATA_PTR;
	partner = ENTITY_TABLE[1];
	if (BMEVERY(BATTLE_FRAME_COUNT, T_PRIO_STEP)) {
		for (i = 0; i <= ENEMY_COUNT; i++) {
			if (combat->fighter[i].buffPrioTimer != 0) {
				combat->fighter[i].buffPrioTimer--;
			}
		}
	}

	for (i = 1; i <= ENEMY_COUNT; i++) {
		fighter = &combat->fighter[i];
		entity = ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[i]];
		stats = &((DigimonEntity *)entity)->stats;
		flagsPtr = &fighter->flags;
		if (NO_AI_FLAG == 0) {
			if (stats->current.currentHP > fighter->hpDamageBuffer) {
				if (stats->base.brain < BM(SEN_BRAIN)) {
					if ((BATTLE_FRAME_COUNT % ((BMD(stats->base.brain, SEN_INT_DIV) + 1) * BMS(SEN_INT_MULT))) == 0) {
						if (BMD(BM(SEN_ENEMY) - stats->base.brain, SEN_ENEMY_DIV) > randomLimit(100)) {
							*flagsPtr |= FIGHTER_FLAG_SENILE;
							fighter->senileTimer = BM(SEN_FRAMES);
						}
					}
				}
			}
			if (!(*flagsPtr & FIGHTER_FLAG_SENILE)) {
				BTL_increaseSpeedBuffer(fighter, stats);
			}
			if (fighter->cooldown >= 2) {
				fighter->cooldown--;
			}
		}
		if (*flagsPtr & (FIGHTER_FLAG_KNOCKED_BACK | FIGHTER_FLAG_ATTACKING | FIGHTER_FLAG_BLOCKING | FIGHTER_FLAG_DEAD)) {
			continue;
		}
		if (stats->current.currentHP == 0) {
			BTL_faintDigimon((DigimonEntity *)entity, fighter, i);
			continue;
		}
		if (stats->current.currentHP <= fighter->hpDamageBuffer) {
			handleBattleIdle((DigimonEntity *)entity, stats, *flagsPtr);
			fighter->moveRange = -1;
			BTL_resetFlatten(i);
			BTL_removeStatusEffects((DigimonEntity *)entity, fighter);
			fighter->flags &= ~(FIGHTER_FLAG_POISONED | FIGHTER_FLAG_CONFUSED | FIGHTER_FLAG_STUNNED | FIGHTER_FLAG_FLATTENED);
			continue;
		}
		if (((DigimonEntity *)partner)->stats.current.currentHP == 0) {
			handleBattleIdle((DigimonEntity *)entity, stats, *flagsPtr);
			BTL_resetFlatten(i);
			*flagsPtr &= ~(FIGHTER_FLAG_KNOCKED_BACK | FIGHTER_FLAG_ATTACKING | FIGHTER_FLAG_BLOCKING);
			*flagsPtr |= FIGHTER_FLAG_TRANSFORMING;
			fighter->moveRange = -1;
			continue;
		}
		if (NO_AI_FLAG != 0) {
			return;
		}
		if (*flagsPtr & FIGHTER_FLAG_TRANSFORMING) {
			continue;
		}
		if (*flagsPtr & FIGHTER_FLAG_FLATTENED) {
			fighter->queuedAnim = 0;
			fighter->targetId = 0;
			fighter->moveRange = 2;
			startAnimation(entity, 0x23);
			entity->flatSprite = 0;
			fighter->flags |= FIGHTER_FLAG_TRANSFORMING;
			continue;
		}
		if (*flagsPtr & FIGHTER_FLAG_STUNNED) {
			continue;
		}
		if (*flagsPtr & FIGHTER_FLAG_CONFUSED) {
			BTL_selectConfusedMove((DigimonEntity *)entity, fighter, i);
			continue;
		}
		if (*flagsPtr & FIGHTER_FLAG_SENILE) {
			continue;
		}
		if (*flagsPtr & FIGHTER_FLAG_ON_CHARGEUP) {
			continue;
		}
		if (*flagsPtr & FIGHTER_FLAG_ON_COOLDOWN) {
			continue;
		}
		if (BTL_OL.active) { /* MOD (online battles): the fighter's pad, not the AI */
			BTL_onlineControl((DigimonEntity *)entity, fighter, i);
			continue;
		}
		if (!(*flagsPtr & (FIGHTER_FLAG_CONFUSED | FIGHTER_FLAG_STUNNED | FIGHTER_FLAG_FLATTENED | FIGHTER_FLAG_ON_CHARGEUP | FIGHTER_FLAG_ON_COOLDOWN | FIGHTER_FLAG_DEAD)) && (fighter->flatTimer == 0)) {
			anim = ((DigimonEntity *)entity)->stats.base.moves[3];
			if (anim != 0xff) {
				anim = entityGetTechFromAnim(entity, anim);
				if ((anim >= 0x3a) && (anim < 0x71) && (fighter->finisherProgress == fighter->finisherGoal)) {
					fighter->targetId = 0;
					BTL_setupQueuedMove((DigimonEntity *)entity, fighter, i, 3);
					fighter->finisherProgress = 0;
					continue;
				}
			}
		}
		if (!(*flagsPtr & FIGHTER_FLAG_10)) {
			fighter->targetId = 0;
		}
		GsSetLsMatrix(&GsWSMATRIX);
		m = &entity->posData[1].posMatrix.workm;
		pos.vx = m->t[0];
		pos.vy = m->t[1];
		pos.vz = m->t[2];
		gte_ldv0(&pos);
		gte_rtps();
		gte_stsxy(&out);
		if (isOffScreen(&out, 0xc8, 0xa0) == 1) {
			stats->current.chargeMode = 2;
		} else {
			stats->current.chargeMode = randomLimit(2);
		}
		BTL_selectEnemyMove((DigimonEntity *)entity, fighter, i);
	}
}

void BTL_tickFighterStates(void)
{
	long id;
	DigimonEntity *entity;
	DigimonEntity *target;
	CombatData *combat;
	FighterData *fighter;
	uint16_t *flags;
	int32_t i;

	if (FLEE_DISABLED[1] > 0) {
		FLEE_DISABLED[1]--;
	}

	combat = COMBAT_DATA_PTR;
	for (i = 0; ENEMY_COUNT >= i; i++) {
		fighter = &combat->fighter[i];
		flags = &fighter->flags;
		entity = (DigimonEntity *)ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[i]];
		BTL_addFinisherProgress(fighter, 1);
		id = fighter->targetId;

		if (id != 0xff) {
			target = (DigimonEntity *)ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[id]];
		} else {
			target = NULL;
		}
		if (*flags & FIGHTER_FLAG_ATTACKING) {
			BTL_tickAttackState(&entity->entity, target, i);
		} else if ((*flags & FIGHTER_FLAG_KNOCKED_BACK) || (*flags & FIGHTER_FLAG_BLOCKING)) {
			BTL_tickHitState(&entity->entity, fighter, i);
		} else if (fighter->moveRange != -1) {
			if (*flags & FIGHTER_FLAG_FLATTENED) {
				BTL_tickFlatState(entity, target, fighter, i);
			} else if (*flags & FIGHTER_FLAG_STUNNED) {
				BTL_tickStunState(&entity->entity);
			} else if (*flags & FIGHTER_FLAG_CONFUSED) {
				BTL_tickConfusedState(entity, target, fighter, i);
			} else if (*flags & FIGHTER_FLAG_SENILE) {
				BTL_tickSenileState(&entity->entity, fighter);
			} else if (*flags & FIGHTER_FLAG_ON_CHARGEUP) {
				BTL_tickChargeState(entity, target, fighter);
			} else if (*flags & FIGHTER_FLAG_ON_COOLDOWN) {
				BTL_tickCooldownState(entity, target, fighter);
			} else {
				BTL_tickQueuedMove(entity, target, fighter, i);
			}
		}
	}

	BTL_tickAttackHits();
	BTL_tickStatusEffects();
}

void BTL_tickPartnerWaypointTrail(void)
{
	int8_t tamerTileX;
	int8_t tamerTileY;
	int8_t partnerTileX;
	int8_t partnerTileY;
	long n;
	int16_t src;
	int16_t dst;

	getEntityTile(ENTITY_TABLE[1], &partnerTileX, &partnerTileY);
	if ((partnerTileX != PARTNER_PREVIOUS_TILE_X) || (partnerTileY != PARTNER_PREVIOUS_TILE_Y)) {
		getEntityTile(ENTITY_TABLE[0], &tamerTileX, &tamerTileY);
		if (isFiveTileWidePathBlocked(tamerTileX, tamerTileY, partnerTileX, partnerTileY) == 1) {
			if (PARTNER_WAYPOINT_COUNT != 0) {
				if (isFiveTileWidePathBlocked(partnerTileX, partnerTileY, PARTNER_WAYPOINT_X[PARTNER_WAYPOINT_CURRENT], PARTNER_WAYPOINT_Y[PARTNER_WAYPOINT_CURRENT]) == 1) {
					for (n = PARTNER_WAYPOINT_COUNT; n > 0; n--) {
						src = (PARTNER_WAYPOINT_CURRENT + n - 1) % 30;
						dst = (PARTNER_WAYPOINT_CURRENT + n) % 30;
						PARTNER_WAYPOINT_X[dst] = PARTNER_WAYPOINT_X[src];
						PARTNER_WAYPOINT_Y[dst] = PARTNER_WAYPOINT_Y[src];
					}
					setPartnerWaypoint(PARTNER_WAYPOINT_CURRENT, PARTNER_PREVIOUS_TILE_X, PARTNER_PREVIOUS_TILE_Y);
				}
			} else {
				initializePartnerWaypoint();
				setPartnerWaypoint(PARTNER_WAYPOINT_CURRENT, PARTNER_PREVIOUS_TILE_X, PARTNER_PREVIOUS_TILE_Y);
			}
		} else {
			initializePartnerWaypoint();
		}
	}

	PARTNER_PREVIOUS_TILE_X = partnerTileX;
	PARTNER_PREVIOUS_TILE_Y = partnerTileY;
}

void BTL_restoreBystanders(void); /* MOD: battle_setup.c */

void BTL_deinitializeCombat(void)
{
	int16_t *src;
	Stats *stats;
	int32_t i;
	long j;
	int32_t found;

	PARTNER_ENTITY.digimonEntity.stats.current.chargeMode = BTL_SAVED_CHARGE_MODE;
	GAME_STATE = 2;
	BTL_removeCombatObjects();
	closeInventoryBoxes();
	for (i = 0; ENEMY_COUNT >= i; i++) {
		BTL_resetFlatten(i);
		BTL_removeStatusEffects((DigimonEntity *)ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[i]], &COMBAT_DATA_PTR->fighter[i]);
		if (i != 0) {
			stats = &((DigimonEntity *)ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[i]])->stats;
			src = (int16_t *)&INITIAL_COMBAT_STATS[i];
			if (MOD_OPT_DIFFICULTY != MOD_DIFF_EASY) stats->base.hp = src[0];
			stats->current.currentHP = *src++;
			stats->current.currentMP = *src++;
			stats->base.off = *src++;
			stats->base.def = *src++;
			stats->base.speed = *src++;
			stats->base.brain = *src;
		}
		COMBAT_DATA_PTR->fighter[i].flags = 0;
	}

	if ((PARTNER_ENTITY.digimonEntity.stats.current.currentHP != 0) && (COMBAT_DATA_PTR->player.currentCommand[0] != 1)) {
		BTL_handleVictorySequence();
	} else {
		resetStatsAfterCombat();
		BTL_removeDeathCountdown();
		for (i = 0; ENEMY_COUNT >= i; i++) {
			removeEntityText(i);
		}
	}
	BTL_wildRevert(); /* MOD (wild evolution): after the end box and the enemies' exit, before the frames below */

	BTL_COMMAND_MENU_ACTIVE = 0;
	while (BTL_isCommandMenuClosed() == 0) {
		BTL_battleTickFrame();
	}

	BTL_removePartnerStatusBars();
	if (FLEE_DISABLED[0] != 0) {
		for (i = 2; i < 10; i++) {
			if (ENTITY_TABLE[i] != NULL) {
				found = 0;
				for (j = 1; j <= ENEMY_COUNT; j++) {
					if (COMBAT_DATA_PTR->player.entityIds[j] == i) {
						found = 1;
					}
				}
				if (found == 0) {
					if (ENTITY_TABLE[i]->isOnScreen == 1) {
						ENTITY_TABLE[i]->isOnMap = 0;
					} else {
						ENTITY_TABLE[i]->isOnMap = 1;
					}
				}
			}
		}
	} else {
		for (i = 2; i < 10; i++) {
			if (ENTITY_TABLE[i] != NULL) {
				if (ENTITY_TABLE[i]->isOnScreen == 1) {
					ENTITY_TABLE[i]->anim.animFlag &= 0xfb;
					ENTITY_TABLE[i]->isOnMap = 0;
				} else {
					ENTITY_TABLE[i]->isOnMap = 1;
				}
			}
		}
	}

	stopBGM();
	stopSound();
	BTL_restoreBystanders(); /* MOD: battle_setup.c */
}

void BTL_removeCombatObjects(void)
{
	int32_t i;
	DigimonEntity *digimon;

	BTL_removeAllFinisherAuras();
	BTL_removeAllPoisonEffects();
	BTL_removeAllStunEffects();
	BTL_removeAllBuffRingsEffects();
	BTL_removeAllBuffDiskEffects();
	BTL_removeAllItemParticles();
	removeBuffModelObject();
	BTL_removeEnemyHPBars();
	BTL_removeAllAuraProjectiles();

	for (i = 0; ENEMY_COUNT >= i; i++) {
		digimon = (DigimonEntity *)ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[i]];
		BTL_removeMoveEffect(digimon, &COMBAT_DATA_PTR->fighter[i]);
	}

	BTL_unloadAllEFESlots();
	BTL_removeEFEEngine();
}

void BTL_removeEnemyHPBars(void)
{
	removeObject(0x191, 0);
}

void BTL_resetFlatten(int16_t index)
{
	Entity *entity;
	FighterData *fighter;

	entity = ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[index]];
	fighter = &COMBAT_DATA_PTR->fighter[index];
	entity->flatSprite = -1;
	fighter->flags &= ~FIGHTER_FLAG_FLATTENED;
	fighter->flatTimer = 0;
	entity->posData->scale.vx = entity->posData->scale.vy = entity->posData->scale.vz = modModelScale(entity->type); /* MOD (species rules as data) */
}

void BTL_handleVictorySequence(void)
{
	int32_t count;
	int32_t done;
	int32_t ready;
	int32_t n;
	int32_t t;
	VECTOR loc;
	SVECTOR tmp;
	int32_t sound;
	int32_t soundId;
	int32_t loaded;
	Entity *entity;
	int32_t i;

	n = 0;
	ready = 0;
	startAnimation(ENTITY_TABLE[0], 1);
	startAnimation(ENTITY_TABLE[1], 0x21);
	stopBGM();
	stopSound();
	playSound(0, 0x15);

	t = 0;
	soundId = getMapSoundId(CURRENT_SCREEN);
	sound = loadMapSounds2(soundId);
	for (;;) {
		loaded = isSoundLoaded(1, sound);
		if ((loaded == -1) || (t < 0x29)) {
			BTL_battleTickFrame();
			t++;
		} else {
			break;
		}
	}

	playSound(0, 0x18);
	startAnimation(ENTITY_TABLE[0], 0xb);
	startAnimation(ENTITY_TABLE[1], 0x2a);
	while ((ready == 0) || (n == 0)) {
		if (!(ENTITY_TABLE[1]->anim.animFlag & 1)) {
			n = 1;
			startBattleIdleAnimation(&PARTNER_ENTITY.digimonEntity, &PARTNER_ENTITY.digimonEntity.stats, COMBAT_DATA_PTR->fighter[0].flags);
		}
		if (!(ENTITY_TABLE[0]->anim.animFlag & 1)) {
			ready = 1;
			startAnimation(ENTITY_TABLE[0], 1);
		}
		BTL_battleTickFrame();
	}

	handleBattleEndBox();
	for (i = 1; ENEMY_COUNT >= i; i++) {
		entity = ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[i]];
		startAnimation(entity, 0x2c);
	}

	if (FLEE_DISABLED[0] != 0) {
		for (;;) {
			for (i = 1; ENEMY_COUNT >= i; i++) {
				if (!(ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[i]]->anim.animFlag & 1)) {
					break;
				}
			}
			if (i == (ENEMY_COUNT + 1)) {
				break;
			}
			BTL_battleTickFrame();
		}
		for (i = 0; ENEMY_COUNT >= i; i++) {
			startAnimation(ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[i]], 0x21);
		}
		return;
	}

	done = 0;
	while (done == 0) {
		count = 0;
		for (i = 1; ENEMY_COUNT >= i; i++) {
			entity = ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[i]];
			if (!(entity->anim.animFlag & 1) && (entity->anim.animId == 0x2c)) {
				startAnimation(entity, 0x24);
				entity->anim.animFlag |= 4;
				tmp = ((NPCEntity *)entity)->flee;
				copyVector(&loc, &tmp);
				entityLookAtLocation(entity, &loc);
			}
			if (entityIsOffScreen(entity, 0x140, 0xf0) != 0) {
				count++;
			}
		}
		if (count == ENEMY_COUNT) {
			done = 1;
		}
		BTL_battleTickFrame();
	}
}

void BTL_tickAttackState(Entity *entity, DigimonEntity *target, int32_t id)
{
	int32_t i;
	Entity *other;

	if ((entity->anim.animFlag & 1) == 0) {
		if (entity->anim.frameCount != entity->anim.animFrame) {
			for (i = 0; i <= ENEMY_COUNT; ++i) {
				if (i != id) {
					other = ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[i]];
					if (DIGI_PARA(other->type).moves[(uint32_t)(other->anim.animId - 0x2e)] == 0x2d) {
						if (id == COMBAT_DATA_PTR->fighter[i].targetId) {
							return;
						}
					}
				}
			}
			entity->anim.animFlag |= 1;
		}
	}

	BTL_tickFighterAction(id);
}

void BTL_tickHitState(Entity *entity, FighterData *fighter, int32_t arg2)
{
	BTL_tickFighterAction(arg2);
	if (!(entity->anim.animFlag & 1)) {
		fighter->invulnerableTimer--;
		if (fighter->invulnerableTimer == 0) {
			entity->anim.animFlag |= 1;
		}
	}
}

void BTL_tickFlatState(DigimonEntity *digimon, DigimonEntity *target, FighterData *fighter, int32_t arg3)
{
	if (NO_AI_FLAG != 0) {
		handleBattleIdle(digimon, &digimon->stats, fighter->flags);
		return;
	}

	if (BTL_handlePartnerMoveCommand(digimon, target, fighter) == 0) {
		BTL_tickRangedAttack(digimon, target, fighter, 0x79);
		if (fighter->flags & FIGHTER_FLAG_ATTACKING) {
			digimon->entity.flatSprite = 2;
		}
	}
}

void BTL_tickStunState(Entity *entity)
{
	if (entity->anim.animId != 0x22) {
		startAnimation(entity, 0x22);
	}

	entity->anim.animFlag &= 0xfe;
}

void BTL_tickConfusedState(DigimonEntity *digimon, DigimonEntity *target, FighterData *fighter, int32_t arg3)
{
	if (NO_AI_FLAG != 0) {
		handleBattleIdle(digimon, &digimon->stats, fighter->flags);
		return;
	}

	if ((fighter->flags & FIGHTER_FLAG_ON_COOLDOWN) || (fighter->flags & FIGHTER_FLAG_ON_CHARGEUP)) {
		BTL_confusedRotate(&digimon->entity);
		BTL_setWalking(&digimon->entity, &digimon->stats, fighter->flags);
		collisionGrace(NULL, &digimon->entity, 0x118, 0xc8);
		if (fighter->cooldown < 2) {
			fighter->flags &= ~FIGHTER_FLAG_ON_COOLDOWN;
			fighter->cooldown = 0;
		}
		return;
	}

	if (target == NULL) {
		BTL_confusedRotate(&digimon->entity);
		if (BTL_tickMeleeAttack(digimon, NULL, fighter, arg3) != 0) {
			collisionGrace(NULL, &digimon->entity, 0x118, 0xc8);
		}
		if (fighter->flags & FIGHTER_FLAG_ATTACKING) {
			return;
		}
		if (randomLimit(100) >= BM(IDLE_STOP_PCT)) {
			return;
		}
		handleBattleIdle(digimon, &digimon->stats, fighter->flags);
		BTL_startQueuedMove(digimon, target, fighter);
		return;
	}

	switch (fighter->moveRange) {
	case 1:
		if (BTL_tickMeleeAttack(digimon, target, fighter, arg3) != 0) {
			collisionGrace(&target->entity, &digimon->entity, 0x118, 0xc8);
		}
		break;
	case 2:
	case 3:
		BTL_tickRangedAttack(digimon, target, fighter, entityGetTechFromAnim(&digimon->entity, fighter->queuedAnim));
		break;
	case 4:
		handleBattleIdle(digimon, &digimon->stats, fighter->flags);
		BTL_startQueuedMove(digimon, target, fighter);
		break;
	}
}

void BTL_tickSenileState(Entity *entity, FighterData *fighter)
{
	fighter->senileTimer--;
	if (fighter->senileTimer == 0) {
		fighter->flags &= ~(FIGHTER_FLAG_TRANSFORMING | FIGHTER_FLAG_SENILE);
		return;
	}

	if (entity->anim.animId != 0x13) {
		startAnimation(entity, 0x13);
	}
}

void BTL_tickChargeState(DigimonEntity *digimon, DigimonEntity *target, FighterData *fighter)
{
	int32_t r;
	int16_t tech;

	if (NO_AI_FLAG != 0) {
		handleBattleIdle(digimon, &digimon->stats, fighter->flags);
		return;
	}

	r = BTL_handlePartnerMoveCommand(digimon, target, fighter);
	if (fighter->cooldown != 0) {
		if (r == 0) {
			switch (digimon->stats.current.chargeMode) {
			case 0:
				BTL_maintainTargetDistance(digimon, target, fighter);
				break;
			case 1:
				handleBattleIdle(digimon, &digimon->stats, fighter->flags);
				entityLookAtLocation(&digimon->entity, &target->entity.posData->location);
				fighter->hasCollidedWhileDistanceCmd = 0;
				break;
			case 2:
				BTL_setWalking(&digimon->entity, &digimon->stats, fighter->flags);
				BTL_backAwayFromTarget(digimon, target, fighter);
				break;
			}
		}
		if (fighter->cooldown < 2) {
			fighter->flags &= ~(FIGHTER_FLAG_TRANSFORMING | FIGHTER_FLAG_ON_CHARGEUP);
			fighter->cooldown = 0;
		}
		return;
	}

	if (r != 0) {
		return;
	}

	switch (digimon->stats.current.chargeMode) {
	case 0:
		handleBattleIdle(digimon, &digimon->stats, fighter->flags);
		entityLookAtLocation(&digimon->entity, &target->entity.posData->location);
		fighter->hasCollidedWhileDistanceCmd = 0;
		if (fighter->speedBuffer > 0) {
			fighter->flags &= ~FIGHTER_FLAG_ON_CHARGEUP;
		}
		break;
	case 1:
		BTL_maintainTargetDistance(digimon, target, fighter);
		tech = entityGetTechFromAnim(&digimon->entity, fighter->queuedAnim);
		if ((fighter->speedBuffer >= BM(SPEED_MAX)) || (fighter->speedBuffer >= modSpeciesMove(digimon->entity.type, tech)->power)) {
			fighter->flags &= ~FIGHTER_FLAG_ON_CHARGEUP;
		}
		break;
	case 2:
		BTL_setWalking(&digimon->entity, &digimon->stats, fighter->flags);
		BTL_backAwayFromTarget(digimon, target, fighter);
		if (fighter->speedBuffer >= BM(SPEED_MAX)) {
			fighter->flags &= ~FIGHTER_FLAG_ON_CHARGEUP;
		}
		break;
	}
}

void BTL_tickCooldownState(DigimonEntity *digimon, DigimonEntity *target, FighterData *fighter)
{
	if (NO_AI_FLAG != 0) {
		handleBattleIdle(digimon, &digimon->stats, fighter->flags);
		return;
	}

	switch (digimon->stats.current.chargeMode) {
	case 0:
	case 1:
		BTL_maintainTargetDistance(digimon, target, fighter);
		break;
	case 2:
		BTL_setWalking(&digimon->entity, &digimon->stats, fighter->flags);
		BTL_backAwayFromTarget(digimon, target, fighter);
		break;
	}

	if (fighter->cooldown < 2) {
		fighter->flags &= ~(FIGHTER_FLAG_TRANSFORMING | FIGHTER_FLAG_ON_COOLDOWN);
		fighter->cooldown = 0;
	}
}

void BTL_tickQueuedMove(DigimonEntity *digimon, DigimonEntity *target, FighterData *fighter, int32_t arg3)
{
	if ((NO_AI_FLAG != 0) && (FINISHING_ENTITY != &digimon->entity)) {
		handleBattleIdle(digimon, &digimon->stats, fighter->flags);
		return;
	}

	if (BTL_handlePartnerMoveCommand(digimon, target, fighter) == 0) {
		switch (fighter->moveRange) {
		case 1:
			if (BTL_tickMeleeAttack(digimon, target, fighter, arg3) != 0) {
				collisionGrace(&target->entity, &digimon->entity, 0x118, 0xc8);
			}
			break;
		case 2:
		case 3:
			BTL_tickRangedAttack(digimon, target, fighter, DIGI_PARA(digimon->entity.type).moves[fighter->queuedAnim - 0x2e]);
			break;
		case 4:
			handleBattleIdle(digimon, &digimon->stats, fighter->flags);
			BTL_startQueuedMove(digimon, target, fighter);
			break;
		}
	}
}

int32_t BTL_handlePartnerMoveCommand(DigimonEntity *digimon, DigimonEntity *target, FighterData *fighter)
{
	uint32_t reach;

	if (NO_AI_FLAG != 0) {
		return 0;
	}

	if (digimon == (DigimonEntity *)ENTITY_TABLE[1]) {
		switch (COMBAT_DATA_PTR->player.currentCommand[0]) {
		case 1:
			BTL_setWalking(&digimon->entity, &digimon->stats, fighter->flags);
			BTL_moveTowardLocation(digimon, &ENTITY_TABLE[0]->posData->location, 0, 0);
			if (entityIsOffScreen(ENTITY_TABLE[1], 0x140, 0xf0) != 0) {
				startAnimation(ENTITY_TABLE[1], 0x21);
				ENTITY_TABLE[1]->anim.animFlag |= 2;
			}
			fighter->hasCollidedWhileDistanceCmd = 0;
			return 1;
		case 6:
			handleBattleIdle(digimon, &digimon->stats, fighter->flags);
			entityLookAtLocation(&digimon->entity, &ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[fighter->targetId]]->posData->location);
			fighter->hasCollidedWhileDistanceCmd = 0;
			return 1;
		case 5:
			reach = BTL_getMoveWithHighestDistance(target) + 0x9c400;
			if ((digimon->entity.anim.animId >= 0x23) && (digimon->entity.anim.animId < 0x25)) {
				reach += 0x27100;
			}
			if (BTL_getDistanceSquared(&digimon->entity, &target->entity) < reach) {
				BTL_setWalking(&digimon->entity, &digimon->stats, fighter->flags);
				BTL_backAwayFromTarget(digimon, target, fighter);
			} else {
				fighter->hasCollidedWhileDistanceCmd = 0;
				handleBattleIdle(digimon, &digimon->stats, fighter->flags);
				entityLookAtLocation(&digimon->entity, &target->entity.posData->location);
			}
			return 1;
		}
	}

	return 0;
}

extern int8_t MOD_BATTLE_LOADING; /* MOD (quick battle start), btl.c */

int32_t BTL_tickMeleeAttack(DigimonEntity *digimon, DigimonEntity *target, FighterData *fighter, int16_t arg3)
{
	int16_t *rot;
	PositionData *pos;
	uint32_t dist;
	int32_t radius;
	int16_t orig;
	int16_t tech;

	pos = digimon->entity.posData;
	rot = &pos->rotation.vy;
	digimon->entity.anim.animFlag &= 0xfd;
	orig = *rot;
	if (target != NULL) {
		dist = BTL_getDistanceSquared(&digimon->entity, &target->entity);
		radius = DIGI_PARA(digimon->entity.type).radius + DIGI_PARA(target->entity.type).radius;
		radius = radius * radius;
		if (dist <= radius) {
			handleBattleIdle(digimon, &digimon->stats, fighter->flags);
			/* Melee starts its animation and effect here, bypassing BTL_startQueuedMove.
			 * Keep the queued move until the sounds and effects have finished loading. */
			if (MOD_BATTLE_LOADING) {
				return 0;
			}
			if (NO_AI_FLAG != 0) {
				if (FINISHING_ENTITY != &digimon->entity) {
					return 0;
				}
				if (BTL_FINISHER_TIMER > 0) {
					BTL_FINISHER_TIMER--;
					entityLookAtLocation(&digimon->entity, &target->entity.posData->location);
					return 0;
				}
			} else {
				tech = entityGetTechFromAnim(&digimon->entity, fighter->queuedAnim);
				if ((tech >= 0x3a) && (tech < 0x71)) {
					NO_AI_FLAG = 1;
				}
				if (NO_AI_FLAG != 0) {
					FINISHING_ENTITY = &digimon->entity;
					if (digimon == (DigimonEntity *)ENTITY_TABLE[1]) {
						BTL_initializeFinisherChargeup(tech);
					}
					startAnimation(&digimon->entity, fighter->queuedAnim);
					digimon->entity.anim.animFlag &= 0xfe;
					BTL_FINISHER_AURA_ID = BTL_addFinisherAura(&digimon->entity, BM(FIN_HOLD));
					BTL_FINISHER_TIMER = BM(FIN_HOLD);
					return 0;
				}
			}
			if (BTL_isMoveOnCooldown(&digimon->entity, fighter) != 0) {
				return 0;
			}
			startAnimation(&digimon->entity, fighter->queuedAnim);
			fighter->flags |= FIGHTER_FLAG_ATTACKING;
			BTL_setupMoveExecution(digimon, target, fighter);
			return 0;
		}
		if (NO_AI_FLAG == 0) {
			BTL_setWalking(&digimon->entity, &digimon->stats, fighter->flags);
			entityLookAtLocation(&digimon->entity, &target->entity.posData->location);
			goto check;
		}
		if (MOD_BATTLE_LOADING) {
			return 0;
		}
		if (FINISHING_ENTITY != &digimon->entity) {
			return 0;
		}
		if (BTL_FINISHER_TIMER > 0) {
			BTL_FINISHER_TIMER--;
			entityLookAtLocation(&digimon->entity, &target->entity.posData->location);
			return 0;
		}
		startAnimation(&digimon->entity, fighter->queuedAnim);
		fighter->flags |= FIGHTER_FLAG_ATTACKING;
		BTL_setupMoveExecution(digimon, target, fighter);
		return 0;
	}

	BTL_setWalking(&digimon->entity, &digimon->stats, fighter->flags);
check:
	if (entityCheckCollision(NULL, &digimon->entity, 0x118, 0xc8) == -1) {
		return 0;
	} else {
		*rot = orig;
		return 1;
	}
}

void BTL_tickRangedAttack(DigimonEntity *digimon, DigimonEntity *target, FighterData *fighter, int16_t move)
{
	uint32_t dist;
	uint32_t total;

	if (fighter->unk15 > BM(T_APPROACH)) {
		BTL_startQueuedMove(digimon, target, fighter);
		fighter->unk15 = 0;
		return;
	}

	if ((NO_AI_FLAG != 0) && (&digimon->entity == FINISHING_ENTITY)) {
		BTL_startQueuedMove(digimon, target, fighter);
		return;
	}

	dist = BTL_getDistanceSquared(&digimon->entity, &target->entity);
	total = DIGI_PARA(digimon->entity.type).radius + DIGI_PARA(target->entity.type).radius;
	total = *(uint32_t *)&modSpeciesMove(digimon->entity.type, move)->distance + (total * total);
	if (dist > (total + (total * 3 / 10))) {
		BTL_setWalking(&digimon->entity, &digimon->stats, fighter->flags);
		BTL_moveTowardLocation(digimon, &target->entity.posData->location, 0x118, 0xc8);
		fighter->unk15++;
		return;
	}

	if (dist < (total - (total * 3 / 10))) {
		BTL_setWalking(&digimon->entity, &digimon->stats, fighter->flags);
		BTL_backAwayFromTarget(digimon, target, fighter);
		fighter->unk15++;
		return;
	}

	fighter->unk15 = 0;
	handleBattleIdle(digimon, &digimon->stats, fighter->flags);
	if (fighter->flags & FIGHTER_FLAG_FLATTENED) {
		if (BMEVERY(BATTLE_FRAME_COUNT, T_FLAT_REPEAT)) {
			BTL_startQueuedMove(digimon, target, fighter);
		} else {
			entityLookAtLocation(&digimon->entity, &target->entity.posData->location);
		}
	} else {
		BTL_startQueuedMove(digimon, target, fighter);
	}
}

void BTL_setWalking(Entity *entity, Stats *stats, uint16_t flags)
{
	if ((entity->anim.animId != 0x24) && (entity->anim.animId != 0x23)) {
		BTL_startWalkingAnimation(entity, stats, flags);
	}
}

void BTL_moveTowardLocation(DigimonEntity *digimon, VECTOR *target, int16_t dx, int16_t dy)
{
	int16_t facing;

	facing = digimon->entity.posData->rotation.vy;
	entityLookAtLocation(&digimon->entity, target);
	if (entityCheckCollision(NULL, &digimon->entity, dx, dy) != -1) {
		digimon->entity.posData->rotation.vy = facing;
		collisionGrace(NULL, &digimon->entity, dx, dy);
	}
}

uint32_t BTL_getMoveWithHighestDistance(DigimonEntity *digimon)
{
	uint32_t best;
	int32_t i;
	uint8_t tech;
	uint8_t anim;

	best = 0;
	for (i = 0; i < 4; i++) {
		anim = digimon->stats.base.moves[i];
		if (anim != 0xff) {
			tech = entityGetTechFromAnim(&digimon->entity, anim);
			if (best < modSpeciesMove(digimon->entity.type, tech)->distance) {
				best = modSpeciesMove(digimon->entity.type, tech)->distance;
			}
		}
	}

	return best;
}

void BTL_backAwayFromTarget(DigimonEntity *digimon, DigimonEntity *target, FighterData *fighter)
{
	int16_t *targetRot;
	int16_t *rot;
	int16_t orig;
	int16_t away;
	int16_t ccw;
	int16_t cw;
	int16_t hit;
	int16_t diff;

	rot = &digimon->entity.posData->rotation.vy;
	orig = *rot;
	entityLookAtLocation(&digimon->entity, &target->entity.posData->location);
	away = (*rot + 0x800) & 0xfff;

	if (fighter->hasCollidedWhileDistanceCmd == 0) {
		*rot = away;

		hit = entityCheckCollision(NULL, &digimon->entity, 0x118, 0xc8);
		if (hit != -1) {
			fighter->hasCollidedWhileDistanceCmd = 1;
			BTL_findUnblockedRotation(&digimon->entity, rot, hit, orig);
		}

		return;
	}

	*rot = orig;
	targetRot = &target->entity.posData->rotation.vy;
	if (orig == *targetRot) {
		*rot = (*rot + 0x400) & 0xfff;

		if (entityCheckCollision(NULL, &digimon->entity, 0x118, 0xc8) == -1) {
			return;
		}

		*rot = orig;
		*rot = (*rot + 0xc00) & 0xfff;

		if (entityCheckCollision(NULL, &digimon->entity, 0x118, 0xc8) == -1) {
			return;
		}

		*rot = orig;

		hit = entityCheckCollision(NULL, &digimon->entity, 0x118, 0xc8);
		if (hit != -1) {
			BTL_findUnblockedRotation(&digimon->entity, rot, hit, orig);
		}

		return;
	}

	ccw = orig - away;
	if (ccw < 0) {
		ccw = (ccw + 0x1000) & 0xfff;
	}

	cw = away - orig;
	if (cw < 0) {
		cw = (cw + 0x1000) & 0xfff;
	}

	diff = ccw - cw;
	if (diff < 0) {
		if (ccw > 20) {
			*rot = (*rot + 0xfec) & 0xfff;
		} else {
			*rot = (*rot + 0x1000 - ccw) & 0xfff;
		}
	} else {
		if (cw > 20) {
			*rot = (*rot + 20) & 0xfff;
		} else {
			*rot = (*rot + cw) & 0xfff;
		}
	}

	if (entityCheckCollision(NULL, &digimon->entity, 0x118, 0xc8) == -1) {
		return;
	}

	*rot = orig;

	hit = entityCheckCollision(NULL, &digimon->entity, 0x118, 0xc8);
	if (hit != -1) {
		BTL_findUnblockedRotation(&digimon->entity, rot, hit, orig);
	}
}

void BTL_tickFighterAction(int32_t index)
{
	DigimonEntity *digimon;
	FighterData *fighter;

	digimon = (DigimonEntity *)ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[index]];
	fighter = &COMBAT_DATA_PTR->fighter[index];
	if (entityCheckCollision(NULL, &digimon->entity, 0x118, 0xc8) != -1) {
		digimon->entity.anim.animFlag |= 2;
	} else {
		digimon->entity.anim.animFlag &= 5;
	}

	if ((NO_AI_FLAG != 0) && (FINISHING_ENTITY == &digimon->entity) && (BTL_FINISHER_TIMER > 0)) {
		return;
	}

	if ((fighter->flags & (FIGHTER_FLAG_FLATTENED | FIGHTER_FLAG_ATTACKING)) == 0x28) {
		fighter->flatAttackTimer--;
		switch (fighter->flatAttackTimer) {
		case 0x1c:
			BTL_addAuraProjectile(&digimon->entity);
			break;
		case 0xa:
			digimon->entity.flatSprite = 0;
			break;
		case 0:
			digimon->entity.anim.animFlag &= 0xfe;
			break;
		}
	}

	if (digimon->entity.anim.animFlag & 1) {
		return;
	}

	if (FINISHING_ENTITY == &digimon->entity) {
		NO_AI_FLAG = 0;
		FINISHING_ENTITY = NULL;
	}

	fighter->hasCollidedWhileDistanceCmd = 0;
	if (fighter->flags & FIGHTER_FLAG_ATTACKING) {
		if (index == 0) {
			COMBAT_DATA_PTR->player.hitCount++;
		}
		fighter->flags &= ~FIGHTER_FLAG_10;
		fighter->flags |= FIGHTER_FLAG_ON_COOLDOWN;
		fighter->cooldown = BM(CD_ATTACK);
		BTL_addFinisherProgress(fighter, fighter->finisherGoal * BM(FIN_ATTACK_PCT) / 100);
	}

	if (fighter->invulnerableTimer <= 0) {
		if (fighter->flags & FIGHTER_FLAG_FLATTENED) {
			digimon->entity.flatSprite = 0;
		}
		if (!(fighter->flags & FIGHTER_FLAG_ATTACKING)) {
			digimon->stats.current.isHit = 0;
		}
		if (fighter->flags & FIGHTER_FLAG_BLOCKING) {
			fighter->flags &= ~FIGHTER_FLAG_BLOCKING;
			BTL_clearBlockedAttacks(fighter);
		} else {
			fighter->flags &= ~(FIGHTER_FLAG_KNOCKED_BACK | FIGHTER_FLAG_ATTACKING | FIGHTER_FLAG_TRANSFORMING | FIGHTER_FLAG_BLOCKING);
		}
	}

	if (!(fighter->flags & FIGHTER_FLAG_KNOCKED_BACK)) {
		if (fighter->flatTimer == -1) {
			fighter->flatTimer = 0x41;
		}
	} else {
		fighter->senileTimer = 0;
		fighter->flags &= ~FIGHTER_FLAG_SENILE;
	}
}

void BTL_confusedRotate(Entity *entity)
{
	int16_t *rot;

	if (randomLimit(0xa) >= 8) {
		rot = &entity->posData->rotation.vy;
		*rot += randomLimit(0x400) - 0x200;
		if (*rot < 0) {
			*rot += 0x1000;
		} else {
			*rot %= 4096;
		}
	}
}

void BTL_maintainTargetDistance(DigimonEntity *attacker, DigimonEntity *target, FighterData *fighter)
{
	if ((attacker->entity.anim.animId >= 0x23) && (attacker->entity.anim.animId < 0x25)) {
		BTL_maintainDistanceRange(attacker, target, fighter, 0x27100, 0x4e200);
	} else {
		BTL_maintainDistanceRange(attacker, target, fighter, 0, 0x75300);
	}
}

void BTL_maintainDistanceRange(DigimonEntity *attacker, DigimonEntity *target, FighterData *fighter, uint32_t nearLimit, uint32_t farLimit)
{
	uint32_t dist;
	uint32_t reach;

	dist = BTL_getDistanceSquared(&attacker->entity, &target->entity);
	reach = BTL_getContactRangeSquared(&attacker->entity.type, &target->entity.type);
	if (dist < (reach + nearLimit)) {
		BTL_setWalking(&attacker->entity, &attacker->stats, fighter->flags);
		BTL_backAwayFromTarget(attacker, target, fighter);
	} else if (dist > (reach + farLimit)) {
		BTL_setWalking(&attacker->entity, &attacker->stats, fighter->flags);
		BTL_moveTowardLocation(attacker, &target->entity.posData->location, 0x118, 0xc8);
	} else {
		fighter->hasCollidedWhileDistanceCmd = 0;
		handleBattleIdle(attacker, &attacker->stats, fighter->flags);
		entityLookAtLocation(&attacker->entity, &target->entity.posData->location);
	}
}

int32_t BTL_getContactRangeSquared(int32_t *a, int32_t *b)
{
	int32_t reach;

	reach = DIGI_PARA(*a).radius + DIGI_PARA(*b).radius + 0xc8;

	return reach * reach;
}

void BTL_increaseSpeedBuffer(FighterData *fighter, Stats *stats)
{
	if (fighter->speedBuffer < BM(SPEED_MAX)) { /* MOD (battle as data) */
		if (BMEVERY(BATTLE_FRAME_COUNT, T_SPEED_STEP)) {
			fighter->speedBuffer += BMD(stats->base.speed, SPEED_DIV) + BM(SPEED_PLUS);
		}
		if (fighter->speedBuffer > BM(SPEED_MAX)) {
			fighter->speedBuffer = BM(SPEED_MAX);
		}
	}
}

void BTL_faintDigimon(DigimonEntity *digimon, FighterData *fighter, int16_t arg2)
{
	digimon->stats.current.isHit = 1;
	fighter->flags |= FIGHTER_FLAG_DEAD;
	startAnimation(&digimon->entity, 0x2b);
	BTL_resetFlatten(arg2);
	BTL_removeStatusEffects(digimon, fighter);
	fighter->flags &= ~(FIGHTER_FLAG_POISONED | FIGHTER_FLAG_CONFUSED | FIGHTER_FLAG_STUNNED | FIGHTER_FLAG_FLATTENED | FIGHTER_FLAG_KNOCKED_BACK | FIGHTER_FLAG_ATTACKING | FIGHTER_FLAG_BLOCKING);
	fighter->flags |= FIGHTER_FLAG_TRANSFORMING;
	fighter->moveRange = -1;
	BTL_resetFighterAction(fighter);
}

int32_t BTL_hasAffordableMoves(int16_t *out, int16_t index)
{
	DigimonEntity *digimon;
	FighterData *fighter;
	int32_t found;
	int32_t i;

	digimon = (DigimonEntity *)ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[index]];
	fighter = &COMBAT_DATA_PTR->fighter[index];
	found = 0;

	for (i = 0; i < 4; ++i) {
		if (BTL_isMoveUsable(digimon, fighter, i) != 0) {
			out[i] = 1;
			found = 1;
		} else {
			out[i] = 0;
		}
	}

	return found;
}

void BTL_startWalkingAnimation(Entity *entity, Stats *stats, uint16_t flags)
{
	int32_t walking;
	int32_t animId;

	walking = 1;

	if (!(flags & 1)) {
		if (stats->current.currentHP > BMD(stats->base.hp, LOWHP_DIV)) {
			walking = 0;
		}
	}

	if (walking != 0) {
		animId = 0x23;
	} else {
		animId = 0x24;
	}

	startAnimation(entity, (uint8_t)animId);
}

void BTL_initializePartnerTile(void)
{
	getEntityTile(ENTITY_TABLE[1], &PARTNER_PREVIOUS_TILE_X, &PARTNER_PREVIOUS_TILE_Y);
}

void BTL_initializeEnemyHPBarSprites(void)
{
	PlayerDataSub *sub;
	int32_t i;
	PlayerDataSub *slot;

	sub = COMBAT_DATA_PTR->player.unk1;
	for (i = 0; i < 4; i++) {
		slot = sub;
		slot->unk1 = 0;
		slot->unk2 = 0x32;
		slot->unk3 = 3;
		slot->unk5 = 0x58;
		slot->unk6 = 0xec;
		slot->unk7 = 0x110;
		slot->unk8 = 0x1f3;
		slot->unk4 = 0x1f;
		slot->unk9 = 0x80;
		slot->unk10 = 0xff;
		slot->unk11 = 0x80;
		sub++;
	}
}

void BTL_addEnemyHPBars(void)
{
	addObject(0x191, 0, NULL, BTL_renderEnemyHPBars);
}

void BTL_clearBlockedAttacks(FighterData *fighter)
{
	int32_t i;

	for (i = 0; i < 0x96; i++) {
		if (fighter->table1[i] == -1) {
			break;
		}
		fighter->table1[i] = -1;
		fighter->table2[i] = -1;
	}
}

void BTL_findUnblockedRotation(Entity *entity, int16_t *rot, int16_t hit, int16_t orig)
{
	int16_t cand[4];
	int32_t i;
	int16_t base;

	if ((GAME_STATE == 4) && (hit == 0xa)) {
		hit = 0xb;
	}

	if (hit != 0xb) {
		goto grace;
	}

	base = *rot / 1024;
	cand[0] = BTL_CARDINAL_ROTATIONS[base];
	cand[1] = (BTL_CARDINAL_ROTATIONS[base] + 0x400) & 0xfff;
	for (i = 0; i < 2; i++) {
		*rot = cand[i];
		if (entityCheckCollision(NULL, entity, 0x118, 0xc8) == -1) {
			break;
		}
	}

	switch (i) {
	case 0:
		for (i = 0; i < 3; i++) {
			*rot = cand[i] = (BTL_CARDINAL_ROTATIONS[base] + 0xc00 + (i * 0x200)) & 0xfff;
			if (entityCheckCollision(NULL, entity, 0x118, 0xc8) != -1) {
				goto common;
			}
		}
		break;
	case 1:
		for (i = 0; i < 3; i++) {
			*rot = cand[i] = (BTL_CARDINAL_ROTATIONS[base] + 0x400 + (i * 0x200)) & 0xfff;
			if (entityCheckCollision(NULL, entity, 0x118, 0xc8) != -1) {
				goto common;
			}
		}
		break;
	default:
		for (i = 0; i < 3; i++) {
			*rot = cand[i] = (BTL_CARDINAL_ROTATIONS[base] + 0x800 + (i * 0x200)) & 0xfff;
			if (entityCheckCollision(NULL, entity, 0x118, 0xc8) != -1) {
				break;
			}
		}
		if (i == 3) {
			*rot = (orig + 0x800) & 0xfff;
			if (entityCheckCollision(NULL, entity, 0x118, 0xc8) == -1) {
				return;
			}
		}
		break;
	}

common:
	if (i != 3) {
		*rot = orig;
		collisionGrace(NULL, entity, 0x118, 0xc8);
		return;
	}

	*rot = cand[0] + randomLimit(0x400);
	if (entityCheckCollision(NULL, entity, 0x118, 0xc8) != -1) {
		*rot = orig;
		collisionGrace(NULL, entity, 0x118, 0xc8);
	}

	return;
grace:
	*rot = orig;
	collisionGrace(NULL, entity, 0x118, 0xc8);
}

void modBattleLoadFinish(void); /* MOD (quick battle start), btl.c */
void BTL_tickQuickStartText(void); /* MOD (quick battle start), battle_setup.c */
void BTL_endQuickStartText(void);

/* MOD (resident challenges): the fight's rules (mod_rules.h), in the battle overlay so the resident heap pays nothing;
 * the section keeps this small array out of .sdata, which the linker places in the main executable */
int16_t BTL_CHALLENGE_FIGHT[BTL_CHALLENGE_SIZE] __attribute__((section(".data.BTL_CHALLENGE_FIGHT"))) = { -1, -1, -1, -1 };

extern int32_t IS_TAMERLESS_BATTLE; /* battle_setup.c */
extern uint8_t IS_PREDEFINED_BATTLE; /* btl.c */

/* MOD (wild evolution, mod_rules.h BTL_WE_*): a wild enemy weaker than the partner can evolve in the fight. Its rules
 * and its state are in the battle overlay (the sections keep both out of .sdata/.sbss, which the linker places in the
 * main executable): the resident heap pays nothing.
 *
 * The first time an eligible enemy's HP falls to roll.hpPercent, one roll: chance (chanceFar for an enemy farStages or
 * more stages below the partner) is an evolution, the rest nothing; at most one evolution a battle. An evolution
 * waits for a calm tick (weCalm) and for room (weReady: the target's row, its techniques, the model, its texture and
 * its effects fit), and they load (weLoad: the new model beside the old one, which stays loaded); then everyone stands
 * still as for a finisher for WE_TICKS: the enemy glows (aura and rings), its mesh comes apart, and in pieces (WE_PEAK) it
 * changes species one stage up (BTL_WILD_EVOLVE, never past the partner's stage), with
 * nothing left to read; BTL_deinitializeCombat puts the old species, model and
 * stats back however the battle ends (BTL_wildRevert), leaving the heap as it was. With no row or no room, nothing. */
int16_t BTL_WILD_EVOLUTION[BTL_WE_SIZE] __attribute__((section(".data.BTL_WILD_EVOLUTION"))) = { [0 ... BTL_WE_SIZE - 1] = -1 };

/* {from, to, to with NEW DIGIMON off}: tools/wild_evolve.py from content/tables/wild-evolutions.json, -1 ends it */
int16_t BTL_WILD_EVOLVE[BTL_WE_ROWS][3] __attribute__((section(".data.BTL_WILD_EVOLVE"))) = { [0 ... BTL_WE_ROWS - 1] = { -1, -1, -1 } };

/* a target's techniques (animations 0x2e + i) and their weights, content/battle/enemy-movesets.json; -1 ends it */
typedef struct {
	int16_t type;
	uint8_t moves[4];
	uint8_t weights[4];
} WeMoveSet;
WeMoveSet BTL_WILD_EVOLVE_MOVES[BTL_WE_MOVE_ROWS] __attribute__((section(".data.BTL_WILD_EVOLVE_MOVES"))) =
	{ [0 ... BTL_WE_MOVE_ROWS - 1] = { -1, { 0xff, 0xff, 0xff, 0xff }, { 0, 0, 0, 0 } } };

#define WE_ROLLED	1 /* BTL_WE.enemy[i]: its roll is done */
#define WE_EVOLVED	2 /* it evolved: bits and the end box */
#define WE_PENDING	4 /* its evolution waits for a calm tick */
#define WE_LOW		8 /* that evolution is the low-HP battle's (lowHpBattleChance): one stage past the partner's at most */
#define WE_DESTINED	16 /* its roll was won at the start of the fight: its target loads then (weAhead), the roll at half HP only checks */
#define WE_WAIT		100 /* the ticks a held enemy (1 HP after a lethal hit) waits for its evolution before it dies after all */
#define WE_TICKS	35 /* the freeze, in battle ticks (20 a second) */
#define WE_BREAK	(WE_TICKS - 12) /* the tick left when the mesh comes apart: the aura and the rings glow before it */
#define WE_PEAK		(WE_BREAK - 9) /* the tick left when the pieces are farthest: the change */
#define WE_WHOLE	(WE_PEAK - 9) /* the tick left when the new form's pieces have closed: it is drawn again */

struct {
	int8_t on; /* this battle is one where wild Digimon can evolve */
	int8_t challenge; /* set by modChallengeBattle: 1 a resident challenge, 2 the departed partner's spirit */
	int8_t evolved; /* an evolution started in this battle */
	int8_t active; /* the enemy (1..3) evolving now, 0 none */
	int8_t timer; /* the freeze's ticks left */
	int8_t aura; /* the finisher aura's slot, -1 none */
	int8_t apart; /* the enemy (1..3) drawn in pieces, 0 none */
	int8_t onMap; /* its isOnMap before */
	int16_t target; /* the species it evolves into */
	uint8_t enemy[4]; /* WE_* by fighter index */
	int8_t mark; /* the enemy (1..3) the low-HP battle roll chose, 0 none */
	int8_t lowRolled; /* that roll is done */
	int16_t wait; /* ticks a held enemy has waited */
	int16_t held[4]; /* the damage held back from an enemy left at 1 HP for its evolution, by fighter index */
	/* the evolution, for BTL_wildRevert: */
	int8_t who; /* the evolved fighter (1..3), 0 none */
	int16_t from; /* its species before */
	int16_t to; /* and after */
	void *freep; /* malloc3's free pointer before */
	PositionData *posData; /* its own bones and animation, kept */
	MomentumData *momentum;
	long *animPtr;
	BaseStats base; /* its stats in the fight before */
	StatsGains init; /* and its field stats (INITIAL_COMBAT_STATS) */
	int8_t loaded; /* the target's model is loaded (weLoad), for BTL_wildRevert to give back */
	int8_t pre; /* the enemy (1..3) whose target loads ahead (weAhead), 0 none */
	int8_t stage; /* that load: 1 to start, 2 its effects read, 3 done */
	int8_t state; /* the effects' read state (BTL_loadMoveEFE) */
	int8_t gate; /* MOD_BATTLE_LOADING is 3 for our read: no technique starts and no effect runs while the loader owns the interpreter */
	int8_t vwho; int16_t vto; /* the voices waiting for the queue (vstate 3): enemy and species */
	int8_t lateVoice; /* its voices read during the freeze and enter the sound RAM at the change: the fight goes on with the old ones */
	uint8_t vrun; /* their read (the file queue's) is running */
	int8_t vstate; /* 0 none, 1 reading, 2 read, 3 waiting for the queue */
	uint8_t *vbuf;
	char vpath[12];
	uint8_t moves[4]; /* the target's techniques, */
	uint8_t weights[4]; /* their weights */
	int16_t effects[5]; /* and their effect slots, loaded with the model */
	int16_t list[5]; /* the effects to load (BTL_loadMoveEFE reads it while they load, over many ticks: not a local) */
	int8_t voice; /* the sound bank (5..7) that took the target's voices, 0 none */
	RegisteredDigimon *departed; /* MOD (departed partner): the registration enemy 1 fights as, NULL none */
	int8_t formed; /* it came to the battle in its form already */
	int16_t nameW; /* its name's width in the text area, 0 not drawn */
	uint8_t nameTick;
} BTL_WE __attribute__((section(".data.BTL_WE"))) = { 0 };

static DigimonEntity *weEnemy(int32_t i)
{
	return (DigimonEntity *)ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[i]];
}

/* DANGER ALERT's strength (btl.c strengthScore): HP x (Offense + Defense) >> 10 (at most 30000 x 19998 >> 10 = 585878,
 * so x eligible.strengthPercent up to 1000 stays in 32 bits), the field stats before the difficulty */
static int32_t weStrength(int32_t i)
{
	StatsGains *s = &INITIAL_COMBAT_STATS[i];
	return (s->hp * (s->offense + s->defense)) >> 10;
}

/* the HP the fight counts: what the bar shows less the damage still to come off it */
static int32_t weHP(int32_t i)
{
	return weEnemy(i)->stats.current.currentHP - COMBAT_DATA_PTR->fighter[i].hpDamageBuffer;
}

/* the species enemy i can become, -1 none: its row's (the second column with NEW DIGIMON off) one stage up, never
 * more than up stages past the partner's stage (0; 1 for the low-HP battle's) nor past Mega, with the stage's
 * statPercent on */
static int32_t weTarget(int32_t i, int32_t up)
{
	int32_t from = weEnemy(i)->entity.type, k, t, level;

	if (BTL_WE.challenge == 2) { /* MOD (departed partner): the species it was, whatever its stage */
		return i == 1 && BTL_WE.departed != NULL ? registeredSpecies(BTL_WE.departed) : -1;
	}
	for (k = 0; k < BTL_WE_ROWS && BTL_WILD_EVOLVE[k][0] >= 0; k++) {
		if (BTL_WILD_EVOLVE[k][0] != from) continue;
		t = BTL_WILD_EVOLVE[k][MOD_OPT_NEW_DIGIMON ? 1 : 2];
		if (t < 0 || !isValidDigimonType(t)) return -1;
		level = DIGI_PARA(t).level;
		if (level != DIGI_PARA(from).level + 1 || level < LEVEL_CHAMPION || level > LEVEL_MEGA ||
		    level > DIGI_PARA(PARTNER_ENTITY.digimonEntity.entity.type).level + up) {
			return -1;
		}
		if (BTL_WILD_EVOLUTION[BTL_WE_STAT_CHAMPION + level - LEVEL_CHAMPION] <= 0) return -1;
		return t;
	}
	return -1;
}

/* the roll's eligibility, when the roll comes: below the partner's stage, strength at least eligible.strengthPercent
 * of the enemy's, and the partner's HP at least eligible.partnerHpPercent of its maximum */
static int32_t wePartnerHp(void)
{
	Stats *p = &PARTNER_ENTITY.digimonEntity.stats;

	return (p->current.currentHP - COMBAT_DATA_PTR->fighter[0].hpDamageBuffer) * 100 >= p->base.hp * BTL_WILD_EVOLUTION[BTL_WE_PARTNER_HP];
}

static int32_t weEligible(int32_t i)
{
	if (DIGI_PARA(weEnemy(i)->entity.type).level >= DIGI_PARA(PARTNER_ENTITY.digimonEntity.entity.type).level) return 0;
	if (weStrength(0) * 100 < weStrength(i) * BTL_WILD_EVOLUTION[BTL_WE_STRENGTH]) return 0;
	return wePartnerHp();
}

static int32_t weRoom(int32_t i, int32_t up);

/* the roll, the first time enemy i's HP is at or below roll.hpPercent of its maximum */
static void weRoll(int32_t i)
{
	int32_t hp = weHP(i);

	if (hp * 100 > weEnemy(i)->stats.base.hp * BTL_WILD_EVOLUTION[BTL_WE_HP]) return;
	if ((BTL_WE.enemy[i] & WE_DESTINED) && BTL_WE.stage < 3) return; /* its target is still loading: the roll waits */
	BTL_WE.enemy[i] |= WE_ROLLED;
	if (!(BTL_WE.enemy[i] & WE_DESTINED) || !weEligible(i) || weTarget(i, 0) < 0) return;
	if (weRoom(i, 0)) BTL_WE.enemy[i] |= WE_PENDING;
}

/* enemy i's checks, when its HP changes: the roll (weRoll), else the low-HP battle's evolution the first time the
 * marked enemy's HP is at or below lowHpThreshold of its maximum (the partner's HP at least partnerHpPercent). Not
 * while the techniques' effects still load (quick battle start): the roll then comes after */
static void weCheck(int32_t i)
{
	if (BTL_WE.evolved || MOD_BATTLE_LOADING || (BTL_WE.enemy[i] & WE_PENDING)) return;
	if (BTL_WE.pre == i && BTL_WE.stage < 3) return; /* its target is still loading ahead */
	if (!(BTL_WE.enemy[i] & WE_ROLLED)) weRoll(i);
	if ((BTL_WE.enemy[i] & WE_PENDING) || BTL_WE.mark != i ||
	    weHP(i) * 100 > weEnemy(i)->stats.base.hp * BTL_WILD_EVOLUTION[BTL_WE_LOW_HP]) {
		return;
	}
	BTL_WE.mark = 0;
	if (wePartnerHp() && weRoom(i, 1)) BTL_WE.enemy[i] |= WE_PENDING | WE_LOW;
}

/* MOD (wild evolution): right after damage is added to enemy i (a hit, a blocked hit, poison). Its checks come at once,
 * so a hit that would kill it rolls too; an enemy whose evolution is coming (pending, or glowing before the change)
 * keeps 1 HP: the rest of the damage is held, given back if the evolution does not happen (weDrop), dropped if it
 * does (the evolved form's HP is set) */
static void weGuard(int32_t i)
{
	int32_t hp;

	if (!BTL_WE.on || i <= 0) return;
	weCheck(i);
	if (!(BTL_WE.enemy[i] & WE_PENDING) && (BTL_WE.active != i || (BTL_WE.enemy[i] & WE_EVOLVED))) return;
	if ((hp = weHP(i)) >= 1) return;
	COMBAT_DATA_PTR->fighter[i].hpDamageBuffer -= 1 - hp;
	BTL_WE.held[i] = CAPS_ADD_DAMAGE(BTL_WE.held[i], 1 - hp);
}

/* enemy i's evolution will not happen: the damage held back comes off now, so a lethal hit kills it after all */
static void weDrop(int32_t i)
{
	FighterData *f = &COMBAT_DATA_PTR->fighter[i];

	BTL_WE.enemy[i] &= ~(WE_PENDING | WE_LOW);
	if (BTL_WE.held[i] > 0) f->hpDamageBuffer = CAPS_ADD_DAMAGE(f->hpDamageBuffer, BTL_WE.held[i]);
	BTL_WE.held[i] = 0;
}

/* nothing in motion: no finisher, nobody attacking, blocking, knocked back or with damage still to take, the enemy
 * not flattened, no screen fade (the timed battle's wait for active techniques, BTL_battleMain) */
static int32_t weCalm(int32_t i)
{
	int32_t k;
	FighterData *fighter;

	if (NO_AI_FLAG != 0 || FINISHING_ENTITY != NULL || FADE_OUT_CURRENT || FADE_IN_CURRENT) return 0;
	if (PARTNER_ENTITY.digimonEntity.stats.current.currentHP - COMBAT_DATA_PTR->fighter[0].hpDamageBuffer <= 0) return 0;
	for (k = 0; k <= ENEMY_COUNT; k++) {
		fighter = &COMBAT_DATA_PTR->fighter[k];
		if ((fighter->flags & (FIGHTER_FLAG_ATTACKING | FIGHTER_FLAG_KNOCKED_BACK | FIGHTER_FLAG_BLOCKING)) || fighter->hpDamageBuffer != 0) return 0;
	}
	fighter = &COMBAT_DATA_PTR->fighter[i];
	return !(fighter->flags & (FIGHTER_FLAG_FLATTENED | FIGHTER_FLAG_DEAD)) && fighter->flatTimer == 0;
}

void BTL_tintFinisherAura(int32_t green);

void BTL_greenBuffRings(void);

/* everyone stands still as for a finisher (FINISHING_ENTITY is the tamer, who is no fighter, so nobody's move goes on)
 * and the enemy glows with the finisher's aura and the buff techniques' rings and sound; then its mesh comes apart and the new one closes (weTick) */
static void weStart(int32_t i)
{
	Entity *e = &weEnemy(i)->entity;
	int32_t k;

	for (k = 1; k <= ENEMY_COUNT; k++) {
		/* one evolution a battle: the others' are off; their held damage comes back after the freeze (weRelease) */
		if (k != i) BTL_WE.enemy[k] &= ~(WE_PENDING | WE_LOW);
	}
	BTL_WE.enemy[i] &= ~WE_PENDING;
	BTL_WE.held[i] = 0; /* it stays at 1 HP until the change sets the new form's */
	BTL_WE.evolved = 1;
	BTL_WE.active = i;
	BTL_WE.timer = WE_TICKS;
	NO_AI_FLAG = 1;
	FINISHING_ENTITY = ENTITY_TABLE[0];
	BTL_tintFinisherAura(1);
	BTL_WE.aura = BTL_addFinisherAura(e, WE_TICKS - WE_WHOLE + 2);
	BTL_addBuffRingsEffect(0, e);
	BTL_greenBuffRings();
	playSound(8, 11);
}

void BTL_tintFinisherAura(int32_t green);
void BTL_greenBuffRings(void);
void renderWireframed(GsDOBJ2 *obj, int32_t wireFrameShare);

/* the evolving enemy's own triangles and quads, each pushed out along its normals, straight from the model (no copy:
 * EVL's shards need a scratch buffer a battle has no room for); the textured gouraud ones, as EVL_buildShardSet */
static void weShards(int32_t instanceId)
{
	int32_t t = BTL_WE.timer, k = t >= WE_PEAK ? WE_BREAK - t : t - WE_WHOLE;
	Entity *e = &weEnemy(BTL_WE.apart)->entity;
	ModelComponent *model = getEntityModelComponent(e->type, getEntityType(e));
	int32_t bone, i, c, n, code, colour = 128 - k * 6;
	struct TMD_STRUCT *obj;
	uint8_t *p;
	uint16_t *idx;
	SVECTOR v[4], off, tmp;
	MATRIX m;

	/* the body stays as its wireframe, as in a partner's evolution */
	for (bone = 0; bone < DIGI_PARA(e->type).boneCount; bone++) {
		GsDOBJ2 *part = &e->posData[bone].obj;
		MATRIX lw, ls;

		if (part->tmd == NULL) continue;
		GsGetLws(part->coord2, &lw, &ls);
		if (modPacketFits(((struct TMD_STRUCT *)part->tmd)->primn * sizeof(POLY_GT4))) renderWireframed(part, 0);
	}
	for (bone = 0; bone < DIGI_PARA(e->type).boneCount; bone++) {
		obj = (struct TMD_STRUCT *)e->posData[bone].obj.tmd;
		if (obj == NULL) continue;
		calculateBoneMatrix(e, bone, &m);
		p = (uint8_t *)obj->primtop;
		for (i = 0; i < (int32_t)obj->primn; i++) {
			code = p[3] & ~2;
			if (code != 0x34 && code != 0x3c) break; /* another kind: its size is not known here */
			n = code == 0x3c ? 4 : 3;
			/* after the uv words: (normal, vertex) pairs of 16-bit indices */
			idx = (uint16_t *)(p + 4 + n * 4);
			off.vx = off.vy = off.vz = 0;
			for (c = 0; c < 3; c++) {
				ApplyMatrixSV(&m, &((SVECTOR *)obj->nortop)[idx[c * 2]], &tmp);
				off.vx += tmp.vx / 3;
				off.vy += tmp.vy / 3;
				off.vz += tmp.vz / 3;
			}
			off.vx = off.vx * k / 20;
			off.vy = off.vy * k / 20;
			off.vz = off.vz * k / 20;
			for (c = 0; c < n; c++) {
				ApplyMatrixSV(&m, &((SVECTOR *)obj->vertop)[idx[c * 2 + 1]], &v[c]);
				v[c].vx += m.t[0] + off.vx;
				v[c].vy += m.t[1] + off.vy;
				v[c].vz += m.t[2] + off.vz;
			}
			if (!modPacketFits(sizeof(POLY_FT4))) return;
			if (n == 3) {
				POLY_FT3 *q = (POLY_FT3 *)GsGetWorkBase();

				SetPolyFT3(q);
				setRGB0(q, colour, colour, colour);
				q->tpage = model->pixelPage;
				q->clut = *(uint16_t *)(p + 6);
				setUV3(q, p[4], p[5], p[8], p[9], p[12], p[13]);
				SetSemiTrans(q, k > 0);
				addScreenPolyFT3(q, &v[0], &v[1], &v[2]);
			} else {
				POLY_FT4 *q = (POLY_FT4 *)GsGetWorkBase();

				SetPolyFT4(q);
				setRGB0(q, colour, colour, colour);
				q->tpage = model->pixelPage;
				q->clut = *(uint16_t *)(p + 6);
				setUV4(q, p[4], p[5], p[8], p[9], p[12], p[13], p[16], p[17]);
				SetSemiTrans(q, k > 0);
				addScreenPolyFT4(q, &v[0], &v[1], &v[2], &v[3]);
			}
			p += n == 4 ? sizeof(TMD_P_TG4) : sizeof(TMD_P_TG3);
		}
	}
}

/* the model is not drawn solid while its pieces are */
static void weApart(int32_t i)
{
	Entity *e = &weEnemy(i)->entity;

	BTL_WE.apart = i;
	BTL_WE.onMap = e->isOnMap;
	e->isOnMap = 0;
	addObject(0x604, 0, NULL, weShards);
}

static void weWhole(void)
{
	if (!BTL_WE.apart) return;
	weEnemy(BTL_WE.apart)->entity.isOnMap = BTL_WE.onMap;
	BTL_WE.apart = 0;
	removeObject(0x604, 0);
}

/* the aura goes once the new form stands: it is drawn at the size of the species it is on */
static void weAuraOff(void)
{
	if (BTL_WE.aura >= 0) {
		BTL_removeFinisherAura(BTL_WE.aura);
		BTL_tintFinisherAura(0); /* the finisher's own colours back */
	}
	BTL_WE.aura = -1;
}

/* malloc3's heap (libapi): a circular list of free blocks by address, each {next, units of 8 bytes with the header} */
typedef struct WeBlock {
	struct WeBlock *next;
	uint32_t units;
} WeBlock;
extern WeBlock *_freep __attribute__((section(".data"))); /* main's libapi, far from $gp */
void free3(void *p);
long SpuIsTransferCompleted(long flag);
uint32_t lookupFileSize(char *path);
extern char MAIN_D_8011D484[]; /* "CHDAT\\MMD0\\" */
extern char MAIN_D_801340E4[]; /* ".MMD" */
void concatStrings(char *dst, char *src1, char *src2);
extern ModelComponent NPC_MODELS[5];
extern int32_t NPC_MODEL_TAKEN[5];
extern int32_t UNKNOWN_MODEL_TAKEN[16];
extern int16_t EFE_LOADED_MOVE_DATA[];
extern char *EFE_HEAP_POINTER;
extern char *EFE_HEAP_BASE;
void BTL_loadMoveEFE(int16_t *moves, int16_t *effectIds, int8_t *isLoaded);
ModelComponent *loadMMD(int32_t digiType, int32_t modelType);
int32_t isFileReadQueueBusy(void);
void tickFileReadQueue(int32_t instanceId);
void modSmoothForget(int32_t instance);

#define WE_UNITS(bytes)	(((uint32_t)(bytes) + 7) / 8 + 1)
#define WE_EFE_ROOM	0x41000 /* the effects' heap (BTL_initializeEFEEngine) */
#define WE_EFE_FILE	0x5000 /* an effect file is read whole at the heap pointer */
#define WE_HEAP_MARGIN	64 /* units kept free besides the evolution's blocks */

/* the techniques species t fights with: its enemy-movesets.json row, else its first damaging ones, equal weights */
static int32_t weMoves(int32_t t, uint8_t *moves, uint8_t *weights)
{
	Entity probe;
	WeMoveSet *m;
	int32_t k, n = 0, tech;

	probe.type = t;
	probe.flatSprite = -1;
	for (k = 0; k < 4; k++) {
		moves[k] = 0xff;
		weights[k] = 0;
	}
	if (BTL_WE.challenge == 2 && BTL_WE.departed != NULL) { /* MOD (departed partner): the techniques it had, when one deals damage */
		for (tech = k = 0; k < 3; k++) {
			int32_t a = BTL_WE.departed->moves[k], id;

			if (a < 0x2e || a >= 0x3e || (id = entityGetTechFromAnim(&probe, a)) == 0xff) continue;
			if (modSpeciesMove(t, id)->power > 0) tech = 1;
			moves[n] = a;
			weights[n++] = 25;
		}
		if (tech) return n;
		for (n = k = 0; k < 4; k++) {
			moves[k] = 0xff;
			weights[k] = 0;
		}
	}
	for (m = BTL_WILD_EVOLVE_MOVES; m < BTL_WILD_EVOLVE_MOVES + BTL_WE_MOVE_ROWS && m->type >= 0; m++) {
		if (m->type != t) continue;
		for (k = 0; k < 4; k++) {
			weights[k] = m->weights[k]; /* an empty slot's weight is the chance to stand still */
			if (m->moves[k] >= 0x2e && m->moves[k] < 0x3e && entityGetTechFromAnim(&probe, m->moves[k]) != 0xff) {
				moves[k] = m->moves[k];
				n++;
			}
		}
		return n;
	}
	for (k = 0; k < 16 && n < 4; k++) {
		tech = entityGetTechFromAnim(&probe, 0x2e + k);
		if (tech == 0xff || modSpeciesMove(t, tech)->power <= 0 || modSpeciesMove(t, tech)->range == 4) continue;
		moves[n] = 0x2e + k;
		weights[n++] = 25;
	}
	return n;
}

/* species t's model file size, as loadMMD finds it */
static int32_t weModelSize(int32_t t)
{
	char path[32], *file;
	int32_t sector, size;

	getDigimonModelRef(t, &file, &sector, &size);
	if (file != NULL) return size;
	concatStrings(path, MAIN_D_8011D484, getDigimonModelName(t));
	concatStrings(path, path, MAIN_D_801340E4);
	path[9] = t / 30 + '0';
	return lookupFileSize(path);
}

/* whether t can come in now with n effect files: a model slot, a texture page, effect slots and their heap, and one
 * free heap block that holds the model, the bones and the momentum together (whatever first-fit then picks, each
 * request fits); the texture's buffer is given back before the model's */
static int32_t weProbe(int32_t t, int32_t n)
{
	ModelComponent *m;
	WeBlock *b;
	int32_t k, free = 0, taken = 0, efe = 0, tim = 0, loaded = 0, size;

	uint32_t need, largest = 0;

	for (m = NPC_MODELS, k = 0; k < 5; m++, k++) {
		if (m->useCount == 0) free++;
		else if (m->digiType == t) loaded = 1;
		if (NPC_MODEL_TAKEN[k] == 0) taken++;
	}
	need = WE_UNITS(DIGI_PARA(t).boneCount * sizeof(PositionData)) + WE_UNITS(DIGI_PARA(t).boneCount * sizeof(MomentumData));
	if (!loaded) {
		if (free == 0 || taken == 0) return 0;
		size = weModelSize(t);
		if (size <= 0) return 0;
		need += WE_UNITS((size + 0x7ff) & ~0x7ff);
	}
	for (b = _freep->next, k = 0; k < 256; b = b->next, k++) {
		if (b->units > largest) largest = b->units;
		if (b == _freep) break;
	}
	if (k == 256 || largest < need + WE_HEAP_MARGIN || (!loaded && largest < WE_UNITS(0x4800))) return 0;
	for (free = k = 0; k < 16; k++) {
		if (UNKNOWN_MODEL[k].useCount == 0) free++;
		if (UNKNOWN_MODEL_TAKEN[k] == 0) tim++;
		if (EFE_LOADED_MOVE_DATA[k] == -1) efe++;
	}
	if (free < n || tim < n || efe < n) return 0;
	return (uint32_t)EFE_HEAP_POINTER + (n + 1) * WE_EFE_FILE <= (uint32_t)EFE_HEAP_BASE + WE_EFE_ROOM &&
	       (uint32_t)EFE_HEAP_POINTER + (n + 1) * WE_EFE_FILE <= 0x80052ae0u;
}

/* whether species t can come in now: the effect ids of its techniques in list (-1 ends it) and their count, -1 when
 * it has none or there is no room; never beside an asynchronous read */
static int32_t weReady(int32_t t, uint8_t *moves, uint8_t *weights, int16_t *list)
{
	int32_t k, n;

	if (GAME_STATE == 0) return -1; /* loadMMD's battle path (no field staging) */
	if (weMoves(t, moves, weights) == 0) return -1;
	for (n = k = 0; k < 4; k++) {
		if (moves[k] != 0xff) list[n++] = getSpeciesTechEffect(t, moves[k]);
	}
	list[n] = -1;
	while (isFileReadQueueBusy()) tickFileReadQueue(0);
	SpuIsTransferCompleted(1);
	return weProbe(t, n) ? n : -1;
}

/* whether enemy i has a target (weTarget(i, up)) that can come in now (weReady): checked when its evolution is rolled, so
 * an enemy that could not evolve dies of a killing hit at once */
static int32_t weRoom(int32_t i, int32_t up)
{
	uint8_t moves[4], weights[4];
	int16_t list[5];
	int32_t t = weTarget(i, up);

	if (BTL_WE.pre) return BTL_WE.pre == i && BTL_WE.stage == 3 && t == BTL_WE.to; /* loaded ahead (weAhead) */
	return t >= 0 && weReady(t, moves, weights, list) >= 0;
}

extern uint32_t ARRAY_SECTION_OFFSET;
int32_t readVHBFileSectors(int32_t vabId, char *filename, uint8_t *buffer, int32_t offset, int32_t sectors);
static char WE_VBALL[] = "VBALL"; /* an array: a literal can land in an uncounted .rodata.*.str1.4 */

/* species t's voices (VBALL, as readVBALLSection) into enemy sound bank slot, read whole and at once through the end of
 * TEXTURE_BUFFER above the script arrays (a fight's GENERAL_BUFFER holds the effects' engine): 1 in, 0 the bank is
 * empty now (no room in the sound RAM), -1 nothing read (no chunk, no room to read it) */
static int32_t weVoice(int32_t slot, int32_t t)
{
	int32_t sector, sectors;

	if (slot < 5 || slot > 7 || !getSoundChunk(SOUND_FILE_VBALL, getDigimonVballId(t), &sector, &sectors)) return -1;
	if (sectors * 0x800 > (int32_t)TEXTURE_BUFFER_SIZE - (int32_t)ARRAY_SECTION_OFFSET) return -1;
	while (isFileReadQueueBusy()) tickFileReadQueue(0);
	return readVHBFileSectors(slot, WE_VBALL, (uint8_t *)TEXTURE_BUFFER_ADDR + TEXTURE_BUFFER_SIZE - sectors * 0x800,
				  sector, sectors) >= 0;
}

/* species t's model and texture load beside the old ones and the techniques' effects start to read (weLoadEnd waits for
 * them), for enemy i: 1, or 0 when there is no room and nothing loaded */
static int32_t weLoadBegin(int32_t i, int32_t t)
{
	int32_t k, n;

	if ((n = weReady(t, BTL_WE.moves, BTL_WE.weights, BTL_WE.list)) < 0) return 0;
	BTL_WE.freep = _freep;
	if (loadMMD(t, 0) == NULL) {
		unloadModel(t, 0); /* a failed load leaves its slot counted */
		return 0;
	}
	BTL_WE.loaded = 1; /* loadMMD counted a use of t's model (a new one or shared): BTL_wildRevert gives it back */
	BTL_WE.to = t;
	BTL_WE.from = weEnemy(i)->entity.type;
	/* the techniques' effects, loaded after the ones the fight has (BTL_deinitializeCombat unloads them all) */
	for (k = 0; k < 5; k++) BTL_WE.effects[k] = -1;
	BTL_WE.state = 0;
	if (n > 0) {
		/* the loader resumes its script through the interpreter's globals, tick after tick: a live effect running in
		 * between would replace them (the quick battle start's gate, btl.c, holds techniques and effects the same way) */
		if (MOD_BATTLE_LOADING == 0) {
			MOD_BATTLE_LOADING = 3;
			BTL_WE.gate = 1;
		}
		BTL_loadMoveEFE(BTL_WE.list, BTL_WE.effects, &BTL_WE.state);
	}
	return 1;
}

static void weGateOff(void)
{
	if (BTL_WE.gate) MOD_BATTLE_LOADING = 0;
	BTL_WE.gate = 0;
}

static void weLoadEnd(void)
{
	while (BTL_WE.state > 0) tickFileReadQueue(0);
	weGateOff();
}

/* species t's voices take enemy i's bank (its cries from then on are the new ones); a bank the sound RAM cannot hold
 * takes the old voices back */
static void weLoadVoice(int32_t i, int32_t t)
{
	int32_t k, slot = weEnemy(i)->stats.current.vabId;

	k = weVoice(slot, t);
	if (k > 0) BTL_WE.voice = slot;
	else if (k == 0) weVoice(slot, BTL_WE.from);
}

extern char VHB_EXT[];
short SsVabTransCompleted(short mode);
#ifndef SS_WAIT_COMPLETED
#define SS_WAIT_COMPLETED 1
#endif
int32_t openSoundBank(int32_t vabId, uint8_t *buffer);
int32_t addFileReadRequestSection(char *path, uint8_t *buffer, int32_t offset, int32_t sectors, uint8_t *isRunning,
				  int32_t (*callback)(void *), void *callbackParam);

/* the freeze starts: species t's voices are read into the end of TEXTURE_BUFFER by the file queue, a piece a tick, while
 * the enemy glows; weVoiceEnter puts them in the sound RAM at the change. Nothing read: the old voices stay */
static void weVoiceBegin(int32_t i, int32_t t)
{
	int32_t sector, sectors, slot = weEnemy(i)->stats.current.vabId;

	BTL_WE.vstate = 0;
	if (slot < 5 || slot > 7 || !getSoundChunk(SOUND_FILE_VBALL, getDigimonVballId(t), &sector, &sectors)) return;
	if (sectors * 0x800 > (int32_t)TEXTURE_BUFFER_SIZE - (int32_t)ARRAY_SECTION_OFFSET) return;
	if (isFileReadQueueBusy()) { /* the queue is serving the fight's own reads: try again next tick (weVoiceTick) */
		BTL_WE.vstate = 3;
		BTL_WE.vwho = i;
		BTL_WE.vto = t;
		return;
	}
	BTL_WE.vbuf = (uint8_t *)TEXTURE_BUFFER_ADDR + TEXTURE_BUFFER_SIZE - sectors * 0x800;
	concatStrings(BTL_WE.vpath, WE_VBALL, VHB_EXT);
	BTL_WE.vrun = 1;
	if (addFileReadRequestSection(BTL_WE.vpath, BTL_WE.vbuf, sector, sectors, &BTL_WE.vrun, NULL, NULL) < 0) {
		BTL_WE.vrun = 0;
		return;
	}
	BTL_WE.vstate = 1;
}

/* each tick of the freeze, and at the end of the fight: the read goes on (all = wait for it) */
static void weVoiceTick(int32_t all)
{
	if (BTL_WE.vstate == 3) { /* waiting for the queue */
		if (all) while (isFileReadQueueBusy()) tickFileReadQueue(0);
		if (!isFileReadQueueBusy()) weVoiceBegin(BTL_WE.vwho, BTL_WE.vto);
	}
	if (BTL_WE.vstate != 1) return;
	do {
		tickFileReadQueue(0);
	} while (all && BTL_WE.vrun);
	if (!BTL_WE.vrun) BTL_WE.vstate = 2;
}

/* the change: the voices read enter the enemy's bank (a quick transfer, no disc); a bank the sound RAM cannot hold
 * takes the old voices back */
static void weVoiceEnter(int32_t i)
{
	int32_t slot = weEnemy(i)->stats.current.vabId;

	if (BTL_WE.vstate != 2) return; /* not read yet: the next tick asks again, nothing waits for the disc */
	BTL_WE.vstate = 0;
	BTL_WE.lateVoice = 0;
	if (openSoundBank(slot, BTL_WE.vbuf) >= 0) {
		SsVabTransCompleted(SS_WAIT_COMPLETED);
		BTL_WE.voice = slot;
	} else {
		weVoice(slot, BTL_WE.from);
	}
}

/* species t's model, texture, effects and voices load for enemy i (1), when the freeze starts, so that under the white
 * only the change is left; no room: nothing loads and nothing happens (0). Only the departed partner's spirit comes
 * this way: a wild enemy's target loads ahead, a piece a tick (weAhead), so the fight never stalls on the disc */
static int32_t weLoad(int32_t i, int32_t t)
{
	if (!weLoadBegin(i, t)) return 0;
	weLoadEnd();
	weLoadVoice(i, t);
	return 1;
}

/* the enemy that will evolve (BTL_WE.pre) has its target load ahead, in pieces, in the first ticks of the fight, where the
 * quick start's own loading is: the model and texture in one tick, the effects over the next ones. No room: it does not
 * evolve. Its voices wait for the change (weTick). */
static void weAhead(void)
{
	int32_t i = BTL_WE.pre;

	if (BTL_WE.stage == 1) {
		if (isFileReadQueueBusy()) return;
		if (weHP(i) <= 0 || !weLoadBegin(i, BTL_WE.target)) {
			BTL_WE.enemy[i] &= ~WE_DESTINED;
			if (BTL_WE.mark == i) BTL_WE.mark = 0;
			BTL_WE.pre = BTL_WE.stage = 0;
			return;
		}
		BTL_WE.stage = 2;
	} else if (BTL_WE.stage == 2) {
		if (BTL_WE.state > 0) tickFileReadQueue(0);
		if (BTL_WE.state <= 0) {
			BTL_WE.stage = 3;
			weGateOff();
		}
	}
}

/* under the white: enemy i becomes species t, loaded by weLoad */
static void weEvolve(int32_t i, int32_t t)
{
	DigimonEntity *d = weEnemy(i);
	Entity *e = &d->entity;
	FighterData *f = &COMBAT_DATA_PTR->fighter[i];
	StatsGains *init = &INITIAL_COMBAT_STATS[i];
	int32_t id = COMBAT_DATA_PTR->player.entityIds[i], k, n, pct, v, lim;
	int16_t *field, *to;
	PositionData *pos = e->posData;
	Stats s;

	BTL_WE.who = i;
	BTL_WE.to = t;
	BTL_WE.posData = pos;
	BTL_WE.momentum = e->anim.momentum;
	BTL_WE.animPtr = e->animPtr;
	BTL_WE.base = d->stats.base;
	BTL_WE.init = *init;

	/* new bones and animation for t; the entity's object stays the one the screen registered (under its old type) */
	initializeDigimonObject(t, id, NULL);
	removeObject(t, id);
	e->posData->location = pos->location;
	e->posData->rotation = pos->rotation;
	setupEntityMatrix(id);
	modSmoothForget(id);

	/* the stats: the field stats times the stage's percent, then the difficulty (modHardEnemy, as BTL_initializeCombat);
	 * INITIAL_COMBAT_STATS takes the evolved field stats, so the rewards' stat gains follow them. Offense, Defense,
	 * Speed and Brains stop at the enemy buff ceiling (BTL_buffStats: 1200 with NEW DIGIMON on, 999 off; a stat
	 * already above it is kept) */
	/* MOD (departed partner): its stats are the registration's already (modChallengeBattle), and it comes whole */
	pct = BTL_WE.challenge == 2 ? 100 : BTL_WILD_EVOLUTION[BTL_WE_STAT_CHAMPION + DIGI_PARA(t).level - LEVEL_CHAMPION];
	field = &init->hp;
	for (k = 0; k < 6; k++) { /* hp, mp, offense, defense, speed, brains */
		lim = k < 2 ? HPMP_CAP : MOD_OPT_NEW_DIGIMON ? MEGA_STAT_CAP : OLD_STAT_CAP;
		if (lim < field[k]) lim = field[k];
		if (lim > (k < 2 ? HPMP_CAP : STAT_CAP)) lim = k < 2 ? HPMP_CAP : STAT_CAP;
		v = field[k] * pct / 100;
		if (v < field[k]) v = field[k];
		field[k] = v > lim ? lim : v;
	}
	s = d->stats;
	s.base.hp = s.current.currentHP = init->hp;
	s.base.off = init->offense;
	s.base.def = init->defense;
	s.base.speed = init->speed;
	s.base.brain = init->brains;
	modHardEnemy(&s);
	to = &d->stats.base.off;
	for (k = 0; k < 4; k++) {
		lim = MOD_OPT_NEW_DIGIMON ? MEGA_STAT_CAP : OLD_STAT_CAP;
		if (lim < to[k]) lim = to[k];
		if (lim > STAT_CAP) lim = STAT_CAP;
		to[k] = (&s.base.off)[k] > lim ? lim : (&s.base.off)[k];
	}
	d->stats.base.hp = s.base.hp;
	d->stats.base.mp = d->stats.current.currentMP = init->mp;
	v = BTL_WE.challenge == 2 ? s.base.hp : s.base.hp * BTL_WILD_EVOLUTION[BTL_WE_NEW_HP] / 100;
	d->stats.current.currentHP = v < 1 ? 1 : v;
	if (f->flags & FIGHTER_FLAG_POISONED) BTL_clearPoison(d, f);
	if (f->flags & FIGHTER_FLAG_CONFUSED) BTL_clearConfusion(d, f);
	if (f->flags & FIGHTER_FLAG_STUNNED) BTL_clearStun(d, f);
	/* a shot that landed during the glow: its knock-back ends only with its clip, which went with the old model (the
	 * idle loops: the enemy would stand hit for good), so it ends here, and its damage with it */
	if (f->flags & FIGHTER_FLAG_BLOCKING) BTL_clearBlockedAttacks(f);
	f->flags &= ~(FIGHTER_FLAG_KNOCKED_BACK | FIGHTER_FLAG_ATTACKING | FIGHTER_FLAG_BLOCKING);
	f->hpDamageBuffer = 0;
	f->finisherProgress = 0;
	f->finisherGoal = BM(FIN_GOAL) - CAPS_OLD_STAT(d->stats.base.speed) -
			  (d->stats.base.speed - CAPS_OLD_STAT(d->stats.base.speed)) / 10;
	f->activeEffectSlot = -1;
	d->stats.current.unk1 = -1;
	d->stats.current.efeSubEffect = -1;

	/* the techniques, with the effects weLoad loaded */
	for (n = k = 0; k < 4; k++) {
		d->stats.base.movesPrio[k] = BTL_WE.weights[k];
		d->stats.base.moves[k] = BTL_WE.moves[k];
		f->effectSlot[k] = -1;
		if (BTL_WE.moves[k] == 0xff) continue;
		f->effectSlot[k] = BTL_WE.effects[n++];
		if (f->effectSlot[k] < 0) d->stats.base.moves[k] = 0xff; /* not loaded: never used */
	}
	startBattleIdleAnimation(d, &d->stats, f->flags);
}

/* BTL_deinitializeCombat, however the battle ended: the evolved enemy is its own species again, where it stands now,
 * with its own model, stats and techniques; the evolution's blocks go back and malloc3's free pointer with them (a
 * battle that ended in the glow, before the change, only gives the loaded model back) */
void BTL_wildRevert(void)
{
	int32_t i = BTL_WE.who, id, k, a;
	DigimonEntity *d;
	Entity *e;
	PositionData *pos;
	MomentumData *mom;
	uint8_t keep;
	WeBlock *b;

	if (!BTL_WE.loaded) return;
	BTL_WE.loaded = 0;
	BTL_WE.who = 0;
	if (BTL_WE.voice) weVoice(BTL_WE.voice, BTL_WE.from); /* the old voices back in their bank */
	BTL_WE.voice = 0;
	if (i > 0) {
		id = COMBAT_DATA_PTR->player.entityIds[i];
		d = (DigimonEntity *)ENTITY_TABLE[id];
		e = &d->entity;
		pos = e->posData;
		mom = e->anim.momentum;
		BTL_WE.posData->location = pos->location;
		BTL_WE.posData->rotation = pos->rotation;
		e->type = BTL_WE.from;
		e->posData = BTL_WE.posData;
		e->anim.momentum = BTL_WE.momentum;
		e->animPtr = BTL_WE.animPtr;
		free3(mom);
		free3(pos);
	}
	unloadModel(BTL_WE.to, 0);
	for (b = _freep->next, k = 0; k < 256; b = b->next, k++) { /* the free pointer, if its block is still one */
		if (b == BTL_WE.freep) {
			_freep = b;
			break;
		}
		if (b == _freep) break;
	}
	if (i <= 0) return;
	setupEntityMatrix(id);
	modSmoothForget(id);
	a = e->anim.animId;
	keep = e->anim.animFlag & 4;
	startAnimation(e, a >= 0x2e ? 0 : a);
	e->anim.animFlag |= keep;
	d->stats.base = BTL_WE.base;
	INITIAL_COMBAT_STATS[i] = BTL_WE.init;
	if (MOD_OPT_DIFFICULTY != MOD_DIFF_EASY) d->stats.base.hp = BTL_WE.init.hp;
	d->stats.current.currentHP = BTL_WE.init.hp;
	d->stats.current.currentMP = BTL_WE.init.mp;
	d->stats.base.off = BTL_WE.init.offense;
	d->stats.base.def = BTL_WE.init.defense;
	d->stats.base.speed = BTL_WE.init.speed;
	d->stats.base.brain = BTL_WE.init.brains;
	BTL_resetFlatten(i);
}

/* the freeze ends; BTL_battleMain also calls it when the battle ends */
static void weRelease(int32_t end)
{
	int32_t k;

	weLoadEnd(); /* a read ahead that the fight outlived lands first */
	if (end) { /* the voices still being read land first (the buffer is the next screen's), nothing waiting is started */
		if (BTL_WE.vstate == 3) BTL_WE.vstate = 0;
		weVoiceTick(1);
		BTL_WE.vstate = BTL_WE.lateVoice = 0;
	}
	if (BTL_WE.active == 0) return;
	for (k = 1; k <= ENEMY_COUNT; k++) {
		if (k != BTL_WE.active) weDrop(k); /* an enemy held when another started evolving: its damage now */
	}
	weWhole(); /* a battle that ended with the pieces apart */
	BTL_WE.active = 0;
	weAuraOff();
	if (FINISHING_ENTITY == ENTITY_TABLE[0]) { /* a revive (BTL_isBattleFinished) can have ended it already */
		NO_AI_FLAG = 0;
		FINISHING_ENTITY = NULL;
	}
}

/* after BTL_initializeCombat: only touch fights with a wild Digimon, never a boss, scripted, tamerless, timed, online or
 * challenge battle (tournaments and VS run other overlays) */
static void weInit(int32_t timeLimit)
{
	int32_t i;

	BTL_WE.active = BTL_WE.apart = BTL_WE.evolved = BTL_WE.who = BTL_WE.loaded = BTL_WE.voice = 0;
	BTL_WE.pre = BTL_WE.stage = BTL_WE.state = BTL_WE.gate = BTL_WE.lateVoice = BTL_WE.vstate = BTL_WE.vrun = 0;
	BTL_WE.aura = -1;
	BTL_WE.target = -1;
	BTL_WE.mark = BTL_WE.lowRolled = BTL_WE.wait = 0;
	for (i = 0; i < 4; i++) BTL_WE.enemy[i] = BTL_WE.held[i] = 0;
	if (BTL_WE.challenge == 2) { /* MOD (departed partner): the spirit takes its form at the first calm tick, no roll */
		BTL_WE.on = BTL_WE.departed != NULL && !BTL_WE.formed;
		BTL_WE.lowRolled = 1;
		if (BTL_WE.on) BTL_WE.enemy[1] = WE_ROLLED | WE_PENDING;
		return;
	}
	/* the WILD EVOLVE option (save byte 6, mod_options.c) switches both off */
	BTL_WE.on = MOD_OPT_WILD_EVO &&
		    (((BTL_WILD_EVOLUTION[BTL_WE_CHANCE] > 0 || BTL_WILD_EVOLUTION[BTL_WE_CHANCE_FAR] > 0) && BTL_WILD_EVOLUTION[BTL_WE_HP] > 0) ||
		     (BTL_WILD_EVOLUTION[BTL_WE_LOW_CHANCE] > 0 && BTL_WILD_EVOLUTION[BTL_WE_LOW_HP] > 0)) &&
		    timeLimit <= 0 && !BTL_OL.active && !BTL_WE.challenge && !FLEE_DISABLED[0] &&
		    IS_PREDEFINED_BATTLE != 1 && !IS_TAMERLESS_BATTLE &&
		    NPC_ENTITIES[COMBAT_DATA_PTR->player.entityIds[1] - 2].autotalk != 0; /* MOD: 2 too (btl.c) */
}

static void weTick(void)
{
	int32_t i, t, n;
	int8_t list[4];

	if (!BTL_WE.on) return;
	if (BTL_WE.lateVoice && BTL_WE.evolved) { /* the voices not in at the change come in when read (the freeze or later) */
		weVoiceTick(0);
		if (!BTL_WE.active) weVoiceEnter(BTL_WE.who);
		else if (BTL_WE.timer < WE_PEAK) weVoiceEnter(BTL_WE.active);
	}
	if (BTL_WE.active) {
		i = BTL_WE.active;
		t = --BTL_WE.timer;
		weVoiceTick(0);
		if (t == WE_PEAK) {
			if (BTL_WE.lateVoice) weVoiceEnter(i);
			weEvolve(i, BTL_WE.target);
			BTL_WE.enemy[i] |= WE_EVOLVED;
			playSound(8, 11);
		}
		if (t == WE_BREAK) weApart(i);
		if (t == WE_WHOLE) {
			weWhole();
			weAuraOff();
		}
		if (BTL_WE.timer <= 0) weRelease(0);
		return;
	}
	if (BTL_WE.evolved || (MOD_BATTLE_LOADING && !BTL_WE.gate)) return; /* quick battle start: the techniques' effects are still loading */
	/* the low-HP battle roll, once a battle: lowHpBattleChance marks one random enemy with a row, not above the
	 * partner's stage, to evolve the first time its HP is at or below lowHpThreshold (weCheck) */
	if (!BTL_WE.lowRolled) {
		BTL_WE.lowRolled = 1;
		if (BTL_WILD_EVOLUTION[BTL_WE_LOW_HP] > 0 && randomLimit(100) < BTL_WILD_EVOLUTION[BTL_WE_LOW_CHANCE]) {
			for (i = 1, n = 0; i <= ENEMY_COUNT; i++) {
				if (weHP(i) > 0 && DIGI_PARA(weEnemy(i)->entity.type).level <= DIGI_PARA(PARTNER_ENTITY.digimonEntity.entity.type).level &&
				    weTarget(i, 1) >= 0) {
					list[n++] = i;
				}
			}
			if (n > 0) BTL_WE.mark = list[randomLimit(n)];
		}
		/* the roll at half HP is won now, at the start: the enemy that wins it, or the marked one, has its target load ahead
		 * (weAhead); the roll at half HP then only checks it (weRoll). One evolution a battle: one enemy is loaded */
		for (i = 1; i <= ENEMY_COUNT; i++) {
			if (weHP(i) <= 0 || !weEligible(i) || weTarget(i, 0) < 0) continue;
			n = BTL_WILD_EVOLUTION[BTL_WE_CHANCE];
			if (BTL_WILD_EVOLUTION[BTL_WE_FAR_STAGES] > 0 &&
			    DIGI_PARA(PARTNER_ENTITY.digimonEntity.entity.type).level - DIGI_PARA(weEnemy(i)->entity.type).level >= BTL_WILD_EVOLUTION[BTL_WE_FAR_STAGES]) {
				n = BTL_WILD_EVOLUTION[BTL_WE_CHANCE_FAR];
			}
			if (randomLimit(100) < n) BTL_WE.enemy[i] |= WE_DESTINED;
		}
		i = BTL_WE.mark;
		if (i <= 0) {
			for (i = 1; i <= ENEMY_COUNT && !(BTL_WE.enemy[i] & WE_DESTINED); i++) {}
			if (i > ENEMY_COUNT) i = 0;
		}
		for (n = 1; n <= ENEMY_COUNT; n++) {
			if (n != i) BTL_WE.enemy[n] &= ~WE_DESTINED;
		}
		if (i > 0) {
			BTL_WE.enemy[i] |= WE_DESTINED;
			BTL_WE.pre = i;
			BTL_WE.stage = 1;
			BTL_WE.target = weTarget(i, BTL_WE.mark == i ? 1 : 0);
		}
	}
	if (BTL_WE.pre && BTL_WE.stage < 3) {
		weAhead();
		if (BTL_WE.stage < 3) return;
	}
	for (i = 1, n = 0; i <= ENEMY_COUNT; i++) {
		if (BTL_WE.held[i] > 0) n = 1;
		if (weHP(i) <= 0) {
			BTL_WE.enemy[i] &= ~WE_PENDING;
			continue;
		}
		weCheck(i);
	}
	/* a held enemy that finds no calm tick in WE_WAIT dies after all */
	if (!n) BTL_WE.wait = 0;
	else if (++BTL_WE.wait >= WE_WAIT) {
		for (i = 1; i <= ENEMY_COUNT; i++) {
			if (BTL_WE.held[i] > 0) weDrop(i);
		}
		BTL_WE.wait = 0;
	}
	for (i = 1; i <= ENEMY_COUNT; i++) {
		if (!(BTL_WE.enemy[i] & WE_PENDING) || !weCalm(i)) continue;
		t = weTarget(i, (BTL_WE.enemy[i] & WE_LOW) != 0);
		/* no row or no room for it in this fight, or (the low-HP battle's) the partner's HP fell short: nothing */
		if (BTL_WE.pre) { /* loaded ahead (weAhead) */
			if (BTL_WE.pre != i || BTL_WE.stage != 3 || t != BTL_WE.to) {
				weDrop(i);
				continue;
			}
			BTL_WE.lateVoice = 1;
			weVoiceBegin(i, t);
		} else if (t < 0 || ((BTL_WE.enemy[i] & WE_LOW) && !wePartnerHp()) || !weLoad(i, t)) {
			weDrop(i);
			continue;
		}
		if ((BTL_WE.enemy[i] & WE_LOW) && !wePartnerHp()) {
			weDrop(i);
			continue;
		}
		BTL_WE.target = t;
		weStart(i);
		return;
	}
}

/* handleBattleEndBox (battle_ui.c): the bits of enemy i, bitsPercent of them if it evolved (its own bits, the
 * pre-evolution's). An evolved enemy's type is its old one until the end box's line (BTL_wildEvolved): the drop roll
 * and its line, which come between with no frame drawn, are the pre-evolution's */
int32_t BTL_wildEvolveBits(int32_t i, int32_t bits)
{
	if (!(BTL_WE.enemy[i] & WE_EVOLVED)) return bits;
	if (BTL_WE.who == i) weEnemy(i)->entity.type = BTL_WE.from;
	return BTL_WILD_EVOLUTION[BTL_WE_BITS] > 0 ? bits * BTL_WILD_EVOLUTION[BTL_WE_BITS] / 100 : bits;
}

/* the end box's line (battle_hud.c): the species enemy i evolved from (*from) and into (the answer), -1 none; its type
 * is the evolved one again */
int32_t BTL_wildEvolved(int32_t i, int32_t *from)
{
	if (!(BTL_WE.enemy[i] & WE_EVOLVED) || BTL_WE.who != i) return -1;
	*from = BTL_WE.from;
	weEnemy(i)->entity.type = BTL_WE.to;
	if (BTL_WE.challenge == 2) return -1; /* MOD (departed partner): no line */
	return BTL_WE.to;
}

extern uint8_t SAVE_FILE[];

/* MOD (departed partner, vs.h): a battle the script armed with DEPARTED_ARMED. Enemy 1 takes the stats of the
 * registration that waits, as they were (with no bag, as in a challenge; NORMAL's late-game step is off as in a challenge), and wild
 * evolution's machinery turns it into that species with its techniques at the first calm tick (weInit); the battle's
 * end puts the spirit back (BTL_wildRevert). With no such registration it is a plain fight. */
static int32_t modDepartedBattle(void)
{
	RegisteredDigimon *r;
	DigimonEntity *e = (DigimonEntity *)ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[1]];
	int32_t late, k;
	uint8_t moves[4], weights[4];

	writePStat(BTL_CHALLENGE_FIGHT[BTL_CHALLENGE_ARMED], 0);
	BTL_WE.challenge = 2;
	r = departedWaiting();
	if (r == NULL) return 0x10000;
	BTL_WE.departed = r;
	MOD_CHALLENGE_NO_BAG = 1;
	late = MOD_BATTLE[MOD_BT_NORMAL_FROM_HP];
	MOD_BATTLE[MOD_BT_NORMAL_FROM_HP] = 0;
	e->stats.base.hp = e->stats.current.currentHP = r->hp;
	e->stats.base.mp = e->stats.current.currentMP = r->mp;
	e->stats.base.off = REGISTERED_STAT(r->offense);
	e->stats.base.def = REGISTERED_STAT(r->defense);
	e->stats.base.speed = REGISTERED_STAT(r->speed);
	e->stats.base.brain = REGISTERED_STAT(r->brains);
	/* the field already shows it as it was (npcSpeciesType): its techniques now, before the battle loads their effects,
	 * and no change of form later (weInit) */
	if (e->entity.type == registeredSpecies(r) && weMoves(e->entity.type, moves, weights) > 0) {
		for (k = 0; k < 4; k++) {
			e->stats.base.moves[k] = moves[k];
			e->stats.base.movesPrio[k] = weights[k];
		}
		BTL_WE.formed = 1;
	}
	return late;
}

/* MOD (departed partner): its name over its bar (ENEMY_BAR_NAME below). Written to a row of the text area no battle
 * text uses, in a tick (the render pass cannot write VRAM), and again now and then: other code may clear the area. */
#define DEPARTED_NAME_ROW 0x30
static void departedNameTick(void)
{
	RECT area;
	char name[20];
	int32_t w;

	if (BTL_WE.challenge != 2 || BTL_WE.departed == NULL || (BTL_WE.nameW != 0 && (++BTL_WE.nameTick & 31) != 0)) return;
	if (departedNamed(BTL_WE.departed)) {
		memcpy(name, BTL_WE.departed->name, 12);
		name[12] = name[13] = '\0';
	} else { /* never named: its species' whole name */
		strncpy(name, DIGIMON_NAME(registeredSpecies(BTL_WE.departed)), sizeof(name) - 1);
		name[sizeof(name) - 1] = '\0';
	}
	setRECT(&area, 0, DEPARTED_NAME_ROW, 0x90, 12);
	clearTextSubArea(&area);
	drawString(name, 0, DEPARTED_NAME_ROW);
	w = measureStringMode(name, FIT_VANILLA);
	BTL_WE.nameW = w < 1 ? 1 : w > 0x90 ? 0x90 : w;
}

static void departedNameRender(DigimonEntity *d, int32_t x, int32_t y)
{
	if (BTL_WE.nameW <= 0 || d != weEnemy(1)) return;
	x += 25 - BTL_WE.nameW / 2;
	if (x < -156 - MOD_EDGE) x = -156 - MOD_EDGE;
	if (x + BTL_WE.nameW > 156 + MOD_EDGE) x = 156 + MOD_EDGE - BTL_WE.nameW;
	renderString(0, x, y < -96 ? y + 9 : y - 22, BTL_WE.nameW, 12, 0, DEPARTED_NAME_ROW, 7, 1);
}
#define ENEMY_BAR_NAME(d, x, y) departedNameRender(d, x, y)

/* MOD (resident challenges, mod_rules.h): a battle the script armed as a challenge. Every foe of the row's species
 * takes, for each stat, the larger of its own (the story gives the challenger its species sheet's) and the partner's
 * times (100 + percent) / 100, at most 9999; the bag empties if the rule says so; with the no-late-step rule NORMAL's
 * fromHp is 0 for this battle (no late-game HP and attack step, no late-game damage floor, on every difficulty; HARD
 * keeps its own factors and floor). Its value is returned, for BTL_battleMain to put back, else 0x10000. Before
 * BTL_initializeCombat, so the battle's initial stats, rewards and stat gains see them. */
static int32_t modChallengeBattle(void)
{
	int32_t i, k, type, late;
	int16_t *own, *partner;

	MOD_CHALLENGE_NO_BAG = 0;
	BTL_WE.challenge = 0;
	BTL_WE.departed = NULL;
	BTL_WE.formed = 0;
	BTL_WE.nameW = 0;
	if (BTL_CHALLENGE_FIGHT[BTL_CHALLENGE_ARMED] < 0) return 0x10000;
	k = readPStat(BTL_CHALLENGE_FIGHT[BTL_CHALLENGE_ARMED]); /* 1 or 2: the first or the second pool's challenger */
	if (k == DEPARTED_ARMED) return modDepartedBattle();
	if (k != 1 && k != 2) return 0x10000;
	BTL_WE.challenge = 1; /* MOD (wild evolution): never in a challenge */
	writePStat(BTL_CHALLENGE_FIGHT[BTL_CHALLENGE_ARMED], 0);
	if (MOD_CHALLENGE[MOD_CHALLENGE_VAR + 2 * (k - 1)] < 0) return 0x10000;
	k = readPStat(MOD_CHALLENGE[MOD_CHALLENGE_VAR + 2 * (k - 1)]);
	if (k < 1 || k > MOD_CHALLENGE_MAX) return 0x10000;
	type = MOD_CHALLENGE[MOD_CHALLENGE_ROWS + k - 1] & MOD_CHALLENGE_SPECIES;
	MOD_CHALLENGE_NO_BAG = BTL_CHALLENGE_FIGHT[BTL_CHALLENGE_NO_ITEMS] > 0;
	late = 0x10000;
	if (BTL_CHALLENGE_FIGHT[BTL_CHALLENGE_NO_LATE] > 0) {
		late = MOD_BATTLE[MOD_BT_NORMAL_FROM_HP];
		MOD_BATTLE[MOD_BT_NORMAL_FROM_HP] = 0;
	}
	partner = (int16_t *)&PARTNER_ENTITY.digimonEntity.stats.base;
	for (i = 1; i <= ENEMY_COUNT; i++) {
		DigimonEntity *e = (DigimonEntity *)ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[i]];

		if (e->entity.type != type) continue;
		own = (int16_t *)&e->stats.base;
		/* off, def, speed, brain, then (after the 8 bytes of moves) hp and mp: the int16 slots 0-3 and 8-9 of BaseStats */
		for (k = 0; k < 10; k++) {
			if (k == 4) k = 8;
			int32_t v = partner[k] * (100 + BTL_CHALLENGE_FIGHT[BTL_CHALLENGE_PERCENT]) / 100;
			if (v < own[k]) v = own[k];
			own[k] = v > 9999 ? 9999 : v;
		}
		e->stats.current.currentHP = e->stats.base.hp;
		e->stats.current.currentMP = e->stats.base.mp;
	}
	return late;
}

int32_t BTL_battleMain(void)
{
	COMBAT_AREA_X = MOD_SCREEN_HALF - DRAWING_OFFSET_X;
	COMBAT_AREA_Y = 0x78 - DRAWING_OFFSET_Y;
	int32_t timeLimit; /* MOD (timed battle) */
	int32_t timedOut;
	int32_t fighterIndex;
	int16_t enemies[4];
	int16_t remaining;
	int32_t lateHP;
	uint32_t traits; /* MOD (traits) */

	timeLimit = readPStat(PSTAT_BATTLE_TIME_LIMIT) * 20;
	timedOut = 0;
	writePStat(PSTAT_BATTLE_TIME_LIMIT, 0);
	writePStat(PSTAT_BATTLE_TIMED_OUT, 0);
	lateHP = modChallengeBattle(); /* MOD (resident challenges) */
	BTL_onlineStart(); /* MOD (online battles): before the set-up, which reads the stats and options it replaces */
	traits = MOD_TRAITS; /* MOD (traits): the online referee does not know the lines */
	if (BTL_OL.active) MOD_TRAITS = 0;
	if (BTL_OL.active) { /* a fight before this one left its fighters in the combat data, a game with none fewer: both start
		 * clean, but for the fighters and both fighters' effect slots (words 1-4 of each FighterData, 90 words): the field
		 * set them, and its loader (modBattleLoadStep) can have filled them before this or fill them after it */
		enemies[0] = COMBAT_DATA_PTR->player.entityIds[0];
		enemies[1] = COMBAT_DATA_PTR->player.entityIds[1];
		for (fighterIndex = 0; fighterIndex < (int32_t)(sizeof(CombatData) / 4); fighterIndex++) {
			if (fighterIndex >= 2 * (int32_t)(sizeof(FighterData) / 4) || (uint32_t)(fighterIndex % (sizeof(FighterData) / 4) - 1) >= 4) ((uint32_t *)COMBAT_DATA_PTR)[fighterIndex] = 0;
		}
		COMBAT_DATA_PTR->player.entityIds[0] = enemies[0];
		COMBAT_DATA_PTR->player.entityIds[1] = enemies[1];
	}
	BTL_initializeCombat();
	weInit(timeLimit); /* MOD (wild evolution) */
	BTL_handleBattleIntro();
	BTL_onlineBegin();
	for (;;) {
		if (BTL_OL.active) { /* MOD (online battles): the match ends the fight (BTL_onlineJudge) */
			if (BTL_OL.decided && BTL_OL.tick > BTL_OL.endTick) break;
		} else if (BTL_isBattleFinished() != 0) {
			break;
		}
		if ((timeLimit > 0) && !BTL_OL.active && (BATTLE_FRAME_COUNT >= timeLimit) &&
		    (NO_AI_FLAG == 0) && (FINISHING_ENTITY == NULL) &&
		    (PARTNER_ENTITY.digimonEntity.stats.current.currentHP - COMBAT_DATA_PTR->fighter[0].hpDamageBuffer > 0)) {
			/* Let techniques and hit reactions close before removing their EFE engine.
			 * With no surviving enemy, let the normal victory/death animations finish. */
			BTL_getRemainingEnemies(ENTITY_TABLE[1], enemies, &remaining);
			if (remaining > 0) {
				for (fighterIndex = 0; fighterIndex <= ENEMY_COUNT; fighterIndex++) {
					FighterData *fighter = &COMBAT_DATA_PTR->fighter[fighterIndex];
					if ((fighter->flags & (FIGHTER_FLAG_ATTACKING | FIGHTER_FLAG_KNOCKED_BACK | FIGHTER_FLAG_BLOCKING)) ||
					    (fighter->hpDamageBuffer != 0)) {
						break;
					}
				}
				if (fighterIndex > ENEMY_COUNT) {
					timedOut = 1;
					writePStat(PSTAT_BATTLE_TIMED_OUT, 1);
					break;
				}
			}
		}
		if (BTL_OL.active && !BTL_onlineWaitTick()) break; /* MOD (online battles): this tick's pads */
		weTick(); /* MOD (wild evolution): before the fighters, so a freeze holds them on this tick */
		departedNameTick(); /* MOD (departed partner) */
		BTL_tickPartnerAI();
		BTL_tickEnemyAI();
		BTL_tickFighterStates();
		BTL_tickPartnerWaypointTrail();
		BTL_battleTickFrame();
		BTL_tickQuickStartText(); /* MOD (quick battle start), battle_setup.c */
		if (BTL_OL.active) { /* no pause online: the server's clock runs */
			BTL_onlineHash(BTL_OL.tick);
			BTL_onlineJudge(BTL_OL.tick++);
		} else {
			handlePause();
		}
		BATTLE_FRAME_COUNT++;
	}
	BTL_onlineEnd();
	MOD_TRAITS = traits; /* MOD (traits) */
	weRelease(1); /* MOD (wild evolution) */

	BTL_endQuickStartText();
	modBattleLoadFinish(); /* MOD (quick battle start), btl.c: what is still loading lands before the clean-up */
	removePauseBox();
	BTL_deinitializeCombat();
	BTL_onlineRestore(); /* MOD (online battles) */
	MOD_CHALLENGE_NO_BAG = 0; /* MOD (resident challenges): won, lost or fled, every other battle has its bag and step */
	if (lateHP != 0x10000) MOD_BATTLE[MOD_BT_NORMAL_FROM_HP] = lateHP;
	if (timedOut) { /* the time ran out: a battle survived, neither lost nor fled */
		COMBAT_DATA_PTR->player.currentCommand[0] = 0;
		return 1;
	}
	if (PARTNER_ENTITY.digimonEntity.stats.current.currentHP == 0) {
		COMBAT_DATA_PTR->player.currentCommand[0] = 0;
		return -1;
	}

	if (COMBAT_DATA_PTR->player.currentCommand[0] == 1) {
		COMBAT_DATA_PTR->player.currentCommand[0] = 0;
		return 0;
	}

	return 1;
}

int16_t BTL_getAttackTech(AttackObject *attack)
{
	int16_t slot;
	int32_t i;
	int16_t tech;

	if (attack->effectId != 0x179) {
		slot = BTL_getFighterSlot(attack->casterId);
		for (i = 0; i < 4; i++) {
			if (attack->effectId == COMBAT_DATA_PTR->fighter[slot].effectSlot[i]) {
				break;
			}
		}
		tech = entityGetTechFromAnim(ENTITY_TABLE[attack->casterId], ((DigimonEntity *)ENTITY_TABLE[attack->casterId])->stats.base.moves[i]);
	} else {
		tech = 0x79;
	}

	return tech;
}

int32_t BTL_applyBuffMove(DigimonEntity *digimon, int32_t slot, int16_t anim)
{
	Stats *stats;
	int32_t row;

	stats = &digimon->stats;
	/* MOD (healing techniques): a technique of status 5 gives back statusChance percent of the full HP; the amount
	   that came back rises over the fighter in green */
	if (modSpeciesMove(digimon->entity.type, anim)->status == 5) {
		row = stats->base.hp * modSpeciesMove(digimon->entity.type, anim)->statusChance / 100;
		if (row > stats->base.hp - stats->current.currentHP) {
			row = stats->base.hp - stats->current.currentHP;
		}
		stats->current.currentHP += row;
		addEntityText(&digimon->entity, slot, 7, row, ENTITY_TEXT_RISE);
		BTL_TECH_RULES.heals[slot & 3]++;
		return 1;
	}
	/* MOD (new technique rows): Defense or Speed up by statusChance percent */
	if (modSpeciesMove(digimon->entity.type, anim)->status == TECH_DEF_UP) {
		BTL_buffStats(digimon, slot, (int16_t)(stats->base.def * modSpeciesMove(digimon->entity.type, anim)->statusChance / 100), &stats->base.def, 0xb, 4);
		return 1;
	}
	if (modSpeciesMove(digimon->entity.type, anim)->status == TECH_OFF_UP) {
		BTL_buffStats(digimon, slot, (int16_t)(stats->base.off * modSpeciesMove(digimon->entity.type, anim)->statusChance / 100), &stats->base.off, 0xb, 3);
		return 1;
	}
	if (modSpeciesMove(digimon->entity.type, anim)->status == TECH_SPEED_UP) {
		BTL_buffStats(digimon, slot, (int16_t)(stats->base.speed * modSpeciesMove(digimon->entity.type, anim)->statusChance / 100), &stats->base.speed, 0xb, 5);
		return 1;
	}
	/* MOD (battle as data): the buff moves and what they add, in percent of the stat (the rows of MOD_BATTLE) */
	for (row = 0; row < 5; row++) {
		if (BMV(BUFF_MOVE0 + row) == anim) {
			break;
		}
	}
	if (row == 5) {
		return 0;
	}
	if (BM(BUFF_OFF0 + row) > 0) {
		BTL_buffStats(digimon, slot, (int16_t)(stats->base.off * BM(BUFF_OFF0 + row) / 100), &stats->base.off, 0xb, 3);
	}
	if (BM(BUFF_DEF0 + row) > 0) {
		BTL_buffStats(digimon, slot, (int16_t)(stats->base.def * BM(BUFF_DEF0 + row) / 100), &stats->base.def, 0xb, 4);
	}
	if (BM(BUFF_SPD0 + row) > 0) {
		BTL_buffStats(digimon, slot, (int16_t)(stats->base.speed * BM(BUFF_SPD0 + row) / 100), &stats->base.speed, 0xb, 5);
	}

	return 1;
}

int16_t BTL_calculateHitChance(DigimonEntity *attacker, DigimonEntity *defender, FighterData *fighter, int16_t move)
{
	int32_t x;
	int32_t speedDiff;
	int16_t result;

	if (DIGI_PARA(defender->entity.type).level < BM(HIT_AUTO_LEVEL)) { /* MOD (battle as data) */
		return 100;
	}

	if (fighter->flags & (FIGHTER_FLAG_STUNNED | FIGHTER_FLAG_FLATTENED | FIGHTER_FLAG_SENILE)) {
		return 100;
	}

	if (PARTNER_PARA.condition & 0x40) {
		return 100;
	}

	if (fighter->speedBuffer <= 0) {
		return 100;
	}

	if (defender->entity.anim.animId >= 0x2eU) {
		return 100;
	}

	if ((move >= 0x3a) && (move < 0x71)) {
		if (fighter->flags & FIGHTER_FLAG_BLOCKING) {
			fighter->flags &= ~FIGHTER_FLAG_BLOCKING;
			fighter->invulnerableTimer = 0;
		}
		return 100;
	}

	if (fighter->flags & FIGHTER_FLAG_BLOCKING) {
		return 0;
	}

	/* MOD (caps): the speed difference is limited to +-999, the disc's stat range: identical for the originals' stats, and
	   a stat past 999 (caps up to 9999) cannot push x past half the accuracy, so the hit chance never reaches 0 or 100 on speed alone */
	speedDiff = defender->stats.base.speed - BMD(attacker->stats.base.speed, HIT_SPEED_DIV);
	if (speedDiff > BM(HIT_SPEED_CLAMP)) {
		speedDiff = BM(HIT_SPEED_CLAMP);
	}
	if (speedDiff < -BM(HIT_SPEED_CLAMP)) {
		speedDiff = -BM(HIT_SPEED_CLAMP);
	}
	x = BMD(BMD(modSpeciesMove(attacker->entity.type, move)->accuracy, HIT_ACC_DIV) * speedDiff, HIT_SPEED_NORM);
	if ((defender->entity.anim.animId == 0x21) || (defender->entity.anim.animId == 0x22)) {
		x = x * BM(HIT_MOVING_PCT) / 100;
	}

	result = modSpeciesMove(attacker->entity.type, move)->accuracy - x;
	if (result < 0) {
		result = 0;
	}

	if (result > 100) {
		result = 100;
	}

	result = modTraitAccuracy(BTL_TRAITS(defender), result); /* MOD (traits) */
	return result;
}

void BTL_retargetAfterHit(DigimonEntity *digimon, FighterData *fighter, AttackObject attack)
{
	if (digimon == (DigimonEntity *)ENTITY_TABLE[1]) {
		if (((TARGET_ATTACKER_CHANCE[digimon->stats.current.chargeMode] - PARTNER_PARA.discipline) <= randomLimit(100)) && (BTL_isFighterDefeated(fighter->targetId) == 0)) {
			return;
		}
		BTL_selectFighterTarget(digimon, fighter, BTL_getFighterSlot(attack.casterId), 1);
	} else {
		BTL_selectFighterTarget(digimon, fighter, BTL_getFighterSlot(attack.casterId), 1);
	}
}

/* MOD (weather): the elements each weather favours (up to two) and the one it hinders (rain, storm, blizzard, mist, sandstorm;
 * the elements as content.py ELEMENTS), and by how much. Not in an online fight: both sides must compute the same. */
#define BTL_WEATHER_PERCENT 20
static const uint8_t BTL_WEATHER_ELEMENTS[5][3] = {
	{9, 0xFF, 0},    /* rain: water, fire */
	{2, 0xFF, 5},    /* storm: air, mech */
	{4, 0xFF, 3},    /* blizzard: ice, nature */
	{7, 8, 0xFF},    /* mist: dark and light, nothing hindered */
	{11, 0xFF, 2},   /* sandstorm: earth, air */
};

/* the damage of a technique of that element in the weather the screen has */
static int32_t BTL_weatherDamage(int32_t dmg, uint8_t element)
{
	if (MOD_WEATHER == 0 || MOD_WEATHER > 5 || BTL_OL.active) return dmg;
	if (element == BTL_WEATHER_ELEMENTS[MOD_WEATHER - 1][0] || element == BTL_WEATHER_ELEMENTS[MOD_WEATHER - 1][1]) return dmg + dmg * BTL_WEATHER_PERCENT / 100;
	if (element == BTL_WEATHER_ELEMENTS[MOD_WEATHER - 1][2]) return dmg - dmg * BTL_WEATHER_PERCENT / 100;
	return dmg;
}

int32_t BTL_calculateDamage(DigimonEntity *attacker, DigimonEntity *defender, int16_t move)
{
	int32_t diff;
	uint8_t mult[3];
	long i;
	int32_t dmg;
	int32_t power;
	int32_t roll, floorDamage = 0, floorPercent;
	int16_t off;
	int16_t def;

	BTL_HARD_ZERO_DAMAGE = 0;
	BTL_FLOOR_PCT = 0;
	for (i = 0; i < 3; i++) {
		if (DIGI_PARA(defender->entity.type).special[i] != 0xff) {
			mult[i] = TYPE_FACTORS[modSpeciesMove(attacker->entity.type, move)->special][DIGI_PARA(defender->entity.type).special[i]];
		} else {
			mult[i] = BM(NEUTRAL_MULT);
		}
	}
	off = attacker->stats.base.off;
	def = defender->stats.base.def;
	if (move == 0x2d) {
		def = def * BM(GUARD_PCT) / 100; /* MOD (battle as data) */
	}
	if ((move >= 0x3a) && (move < 0x71)) {
		power = modSpeciesMove(attacker->entity.type, move)->power;
		if ((Entity *)attacker != ENTITY_TABLE[1]) power = modHardScale(power, MOD_BT_HARD_FIN, 32767);
		dmg = BMD((off + power) * (mult[0] + mult[1] + mult[2]), DMG_DIV);
	} else {
		diff = off - def;
		roll = randomLimit(BMS(RAND_SPAN)) + BM(RAND_MIN);
        dmg = BMD((mult[0] + mult[1] + mult[2]) * modBtDefensePower(MOD_BOOST_POWER(attacker, move), off, defender->stats.base.def, move == 0x2d), DMG_DIV) * roll / 100;
		/* MOD (traits): only the partner has traits; Counter (0x2d) is never changed */
		if (move != 0x2d && (MOD_TRAITS != 0)) {
			uint32_t atkMask = BTL_TRAITS(attacker);

			if (atkMask) {
				dmg = modTraitDamage(atkMask, dmg, modSpeciesMove(attacker->entity.type, move)->range, attacker->stats.current.currentHP * 4 < attacker->stats.base.hp, !(BTL_TECH_RULES.struck & 1));
			}
		}
        if ((Entity *)defender == ENTITY_TABLE[1] && (Entity *)attacker != ENTITY_TABLE[1] && (floorPercent = modFloorPercent(attacker->stats.base.hp)) > 0) {
            floorDamage = BMD((mult[0] + mult[1] + mult[2]) * modBtStatPower(modSpeciesMove(attacker->entity.type, move)->power, off), DMG_DIV) * roll / 100;
            if (floorDamage > DAMAGE_CAP) floorDamage = DAMAGE_CAP;
            BTL_HARD_ZERO_DAMAGE = floorDamage;
            BTL_FLOOR_PCT = floorPercent;
            floorDamage = modHardMinimum(floorDamage, floorPercent);
            if (dmg < floorDamage) dmg = floorDamage;
        }
		if (move != 0x2d) dmg = modTraitHide(BTL_TRAITS(defender), dmg); /* MOD (traits) */
	}
	if ((move >= 0x3a) && (move < 0x71)) {
		if ((Entity *)attacker == ENTITY_TABLE[1]) {
			if (COMBAT_DATA_PTR->player.finisherChargeup[0] >= BM(CHARGE_FROM)) {
				dmg = BMD(dmg * COMBAT_DATA_PTR->player.finisherChargeup[0], CHARGE_DIV);
			}
		} else {
			dmg = dmg * (randomLimit(BMS(ENEMY_FIN_SPAN)) + BM(ENEMY_FIN_MIN)) / 100;
		}
		dmg = dmg * (randomLimit(BMS(RAND_SPAN)) + BM(RAND_MIN)) / 100;
	}
	dmg = BTL_weatherDamage(dmg, modSpeciesMove(attacker->entity.type, move)->special); /* MOD (weather) */
	dmg = MOD_DIFF_DAMAGE(attacker, defender, ENTITY_TABLE[1], dmg); /* MOD (difficulty): EASY, x2 dealt, /2 taken */
	if ((Entity *)attacker == ENTITY_TABLE[1]) dmg = modHardScale(dmg, MOD_BT_HARD_DEALT, DAMAGE_CAP);
	if (dmg <= BM(DMG_MIN) - 1) {
		dmg = BM(DMG_MIN);
	}
	if (dmg > DAMAGE_CAP) { /* MOD (caps): was 9999 */
		dmg = DAMAGE_CAP;
	}
	return dmg;
}

int16_t BTL_getFighterSlot(int16_t entityId)
{
	int32_t i;

	for (i = 0; ENEMY_COUNT >= i; i++) {
		if (COMBAT_DATA_PTR->player.entityIds[i] == entityId) {
			return i;
		}
	}

	return -1;
}

int32_t BTL_addBlockedAttack(FighterData *fighter, FighterData *other)
{
	int32_t i;

	if (0) {
		i = 0;
	}
	for (i = 0; i < 0x95; i++) {
		if (fighter->table1[i] == -1) {
			break;
		}
		if ((fighter->table1[i] == other->effectSlot[3]) && (fighter->table2[i] == other->activeEffectSlot)) {
			return 0;
		}
	}

	fighter->table1[i] = other->effectSlot[3];
	fighter->table2[i] = other->activeEffectSlot;

	return 1;
}

void BTL_startHitAnimation(Entity *entity, AttackObject *attack, uint8_t animId)
{
	int16_t tech;

	tech = BTL_getAttackTech(attack);
	startAnimation(entity, animId);
	createParticleFX(modSpeciesMove(ENTITY_TABLE[attack->casterId]->type, tech)->special, 1, &attack->position, entity, modSpeciesMove(ENTITY_TABLE[attack->casterId]->type, tech)->iframes + 0x10);
}

int16_t BTL_calculateAttackHitPosition(SVECTOR *out, Entity *self, Entity *other, int32_t y);

/* MOD (unique finishers): a species' own area finisher (range 3) over a technique whose effect hits one fighter
 * (SPECIES_FINISHER_SPREADS): the first hit reaches every other living fighter on the victim's side too, as DW1's own area
 * effects do */
static void BTL_spreadAreaHit(int32_t victim, AttackObject *attack, int32_t tech)
{
	int32_t k;
	SVECTOR pos;
	Entity *e;

	if (modFinisherRecord(ENTITY_TABLE[attack->casterId]->type, tech, SPECIES_FINISHER_SPREADS) == NULL) {
		return;
	}
	for (k = 0; k <= ENEMY_COUNT; k++) {
		e = ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[k]];
		if (k == victim || (k == 0) != (victim == 0) || (COMBAT_DATA_PTR->fighter[k].flags & FIGHTER_FLAG_DEAD) ||
		    ((DigimonEntity *)e)->stats.current.isHit != 0) {
			continue;
		}
		BTL_calculateAttackHitPosition(&pos, e, ENTITY_TABLE[attack->casterId], DIGI_PARA(e->type).radius);
		pos.vy = -DIGI_PARA(e->type).height / 2;
		/* active 2: a spread hit spreads no further */
		if (addAttackObject(COMBAT_DATA_PTR->player.entityIds[k], 2, &pos, attack->effectId, attack->subEffectIndex,
		                    attack->casterId)) {
			((DigimonEntity *)e)->stats.current.isHit = 1;
		}
	}
}

void BTL_tickAttackHits(void)
{
	long j;
	long i;
	int32_t dmg, blockPercent;
	uint8_t critIcon; /* MOD (critical hits) */
	int32_t hit;
	int32_t tech;
	uint8_t *moves;
	VECTOR loc;
	FighterData *first;
	PlayerDataSub *sub;
	AttackObject attack;
	Entity *attacker;
	int32_t handled;
	FighterData *fighter;
	Entity *entity;

	BTL_TECH_RULES.struck |= BTL_TECH_RULES.struck >> 4; /* MOD (traits): the hits of the last tick spend First Strike */

	fighter = COMBAT_DATA_PTR->fighter;
	first = fighter;
	sub = &COMBAT_DATA_PTR->player.unk1[0];
	for (i = 0; i <= ENEMY_COUNT; i++, fighter++, sub++) {
		if (fighter->flags & FIGHTER_FLAG_DEAD) {
			continue;
		}
		if (popAttackObject(COMBAT_DATA_PTR->player.entityIds[i], &attack) == 0) {
			continue;
		}
		if (FLEE_TIMER >= BM(FLEE_IGNORE)) {
			continue;
		}
		entity = ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[i]];
		tech = BTL_getAttackTech(&attack);
		if (attack.active == 1) {
			BTL_spreadAreaHit(i, &attack, tech);
		}
		if (DIGI_PARA(entity->type).moves[(uint32_t)(entity->anim.animId - 0x2e)] == 0x2d) {
			if (COMBAT_DATA_PTR->player.entityIds[fighter->targetId] == attack.casterId) {
				((DigimonEntity *)entity)->stats.current.isHit = 0;
				continue;
			}
		}
		if (BTL_applyBuffMove((DigimonEntity *)entity, (int16_t)i, tech) != 0) {
			((DigimonEntity *)entity)->stats.current.isHit = 0;
			continue;
		}
		/* MOD (new technique rows): a weakening technique takes statusChance percent of the Defense of the fighter
		   it reaches, once per fighter and battle, and does no damage */
		if (modSpeciesMove(ENTITY_TABLE[attack.casterId]->type, tech)->status == TECH_DEF_DOWN) {
			((DigimonEntity *)entity)->stats.current.isHit = 0;
			if (!((BTL_TECH_RULES.weakened >> (i & 3)) & 1)) {
				int16_t less = ((DigimonEntity *)entity)->stats.base.def * modSpeciesMove(ENTITY_TABLE[attack.casterId]->type, tech)->statusChance / 100;
				BTL_TECH_RULES.weakened |= 1 << (i & 3);
				((DigimonEntity *)entity)->stats.base.def -= less;
				addEntityText(entity, i, 0, less, 4);
			}
			continue;
		}
		BTL_removeMoveEffect((DigimonEntity *)entity, fighter);
		fighter->flags &= ~(FIGHTER_FLAG_KNOCKED_BACK | FIGHTER_FLAG_ATTACKING | FIGHTER_FLAG_TRANSFORMING);
		attacker = ENTITY_TABLE[attack.casterId];
		hit = BTL_calculateHitChance((DigimonEntity *)attacker, (DigimonEntity *)entity, fighter, tech);
		if (entity == FINISHING_ENTITY) {
			if (i == 0) {
				BTL_removeFinisherChargeup();
			}
			if (BTL_FINISHER_AURA_ID != -1) {
				BTL_removeFinisherAura(BTL_FINISHER_AURA_ID);
			}
			NO_AI_FLAG = 0;
			FINISHING_ENTITY = NULL;
		}
		if (randomLimit(100) < hit) {
			BTL_retargetAfterHit((DigimonEntity *)entity, fighter, attack);
			dmg = BTL_calculateDamage((DigimonEntity *)attacker, (DigimonEntity *)entity, tech);
			critIcon = modRollCrit(tech, &dmg, modTraitCritPercent(BTL_TRAITS(attacker), MOD_CRIT_PERCENT)); /* MOD (critical hits), MOD (traits) */
			if ((Entity *)attacker == ENTITY_TABLE[1] && tech != 0x2d && !(tech >= 0x3a && tech < 0x71)) BTL_TECH_RULES.struck |= 0x10; /* MOD (traits): First Strike is spent once this tick's hits (an area technique's) are through; Counter and finishers do not spend it */
			HAS_TAKEN_DAMAGE = 1;
			if (i == 0) {
				if ((dmg * 100 / PARTNER_ENTITY.digimonEntity.stats.base.hp) >= BM(BIGHIT_PCT)) {
					COMBAT_DATA_PTR->player.unk2++;
				}
			}
			/* MOD (caps): summed in 32 bits, up to DAMAGE_CAP (was 9999) */
			fighter->hpDamageBuffer = CAPS_ADD_DAMAGE(fighter->hpDamageBuffer, dmg);
			weGuard(i); /* MOD (wild evolution): its roll, and 1 HP kept for an evolution */
			fighter->flags |= FIGHTER_FLAG_KNOCKED_BACK;
			BTL_handleHitReaction(entity, fighter, &attack, i);
			addEntityText(entity, i, 0, dmg, critIcon | modTypeIcon(attacker->type, entity->type, tech)); /* MOD (type advantage) */
			fighter->invulnerableTimer = modSpeciesMove(attacker->type, tech)->iframes;
			entity->anim.animFlag &= 0xfe;
			BTL_STATUS_CASTER = attacker->type; /* MOD (unique finishers): whose numbers the status uses */
			BTL_STATUS_CASTER_TRAITS = BTL_TRAITS(attacker); /* MOD (traits) */
			BTL_applyMoveStatus((DigimonEntity *)entity, fighter, tech);
			BTL_STATUS_CASTER = -1;
			BTL_STATUS_CASTER_TRAITS = 0;
			continue;
		}
		handled = 0;
		if (!(fighter->flags & FIGHTER_FLAG_BLOCKING) && (modSpeciesMove(attacker->type, tech)->range == 1) && (DIGI_PARA(entity->type).moves[(uint32_t)(entity->anim.animId - 0x2e)] != 0x2d)) {
			moves = ((DigimonEntity *)entity)->stats.base.moves;
			for (j = 0; j < 4; j++) {
				if (((DigimonEntity *)entity)->stats.current.currentMP < BM(BLOCK_MIN_MP)) {
					break;
				}
				if ((moves[j] != 0xff) && (DIGI_PARA(entity->type).moves[moves[j] - 0x2e] == 0x2d)) {
					if (randomLimit(100) < (((DigimonEntity *)entity)->stats.base.speed / DIGI_PARA(entity->type).level)) {
						fighter->queuedAnim = moves[j];
						fighter->targetId = BTL_getFighterSlot(attack.casterId);
						fighter->moveRange = 1;
						BTL_startQueuedMove((DigimonEntity *)entity, (DigimonEntity *)attacker, fighter);
						attacker->anim.animFlag &= 0xfe;
						handled = 1;
						((DigimonEntity *)entity)->stats.current.isHit = 0;
						break;
					}
				}
			}
		}
		if (handled != 0) {
			continue;
		}
		if (BTL_addBlockedAttack(fighter, (FighterData *)&attack) != 0) {
			createParticleFX(0, 2, &attack.position, entity, 0x11);
		}
		if ((fighter->flags & FIGHTER_FLAG_BLOCKING) && (fighter->invulnerableTimer > 0)) {
			goto blocked;
		}
		if (modSpeciesMove(attacker->type, tech)->range == 1) {
			{ /* MOD (traits): a block's chip is not a hit that lands: it neither gets First Strike nor spends it */
				uint8_t keepStruck = BTL_TECH_RULES.struck;

				BTL_TECH_RULES.struck |= 1;
				dmg = BTL_calculateDamage((DigimonEntity *)attacker, (DigimonEntity *)entity, tech);
				BTL_TECH_RULES.struck = keepStruck;
			}
			blockPercent = randomLimit(BMS(BLOCK_DMG_SPAN)) + BM(BLOCK_DMG_MIN);
			dmg = dmg * blockPercent / 100;
			/* MOD (traits): a floor that lifts the blocked hit is made from the damage before Thick Hide */
			if (modHardBlockedFloor(dmg, BTL_HARD_ZERO_DAMAGE, blockPercent, BTL_FLOOR_PCT) > dmg) {
				dmg = modTraitHide(BTL_TRAITS((DigimonEntity *)entity), modHardBlockedFloor(dmg, BTL_HARD_ZERO_DAMAGE, blockPercent, BTL_FLOOR_PCT));
			}
			if (dmg <= 0) {
				dmg = 1;
			}
			/* MOD (caps): summed in 32 bits, up to DAMAGE_CAP (was 9999) */
			fighter->hpDamageBuffer = CAPS_ADD_DAMAGE(fighter->hpDamageBuffer, dmg);
			weGuard(i); /* MOD (wild evolution): its roll, and 1 HP kept for an evolution */
			addEntityText(entity, i, 0, dmg, modTypeIcon(attacker->type, entity->type, tech)); /* MOD (type advantage) */
		}
		BTL_addFinisherProgress(fighter, fighter->finisherGoal * BM(BLOCK_GAIN_DEF) / 100);
		for (j = 0; ENEMY_COUNT >= j; j++) {
			if (attacker == ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[j]]) {
				BTL_addFinisherProgress(&COMBAT_DATA_PTR->fighter[j], COMBAT_DATA_PTR->fighter[j].finisherGoal * BM(BLOCK_GAIN_ATK) / 100);
				break;
			}
		}
		if (i == 0) {
			COMBAT_DATA_PTR->player.blockedCount++;
		}
		loc.vx = attack.position.vx;
		loc.vy = 0;
		loc.vz = attack.position.vz;
		entityLookAtLocation(entity, &loc);
		fighter->flags |= FIGHTER_FLAG_BLOCKING;
		startAnimation(entity, 0x25);
		entity->anim.animFlag &= 0xfe;
blocked:
		fighter->invulnerableTimer = BM(BLOCK_INVULN);
		((DigimonEntity *)entity)->stats.current.isHit = 0;
	}
}

// clang-format off
void BTL_buffStats(digimon, slot, value, stat, color, flag)
	DigimonEntity *digimon;
	int16_t slot;
	int16_t value;
	int16_t *stat;
	int16_t color;
	uint8_t flag;
// clang-format on
{
	int16_t limit = STAT_CAP; /* MOD (caps): was 999 */

	/* MOD (enemy buff ceiling): an enemy's buffs stop at what a raised partner can reach: 1200 with NEW DIGIMON on,
	   the original's 999 off. A stat already above it is never lowered. The partner keeps the field limit. */
	if (digimon != &PARTNER_ENTITY.digimonEntity) {
		limit = MOD_OPT_NEW_DIGIMON ? MEGA_STAT_CAP : OLD_STAT_CAP;
		if (limit < *stat) {
			limit = *stat;
		}
	}
	addWithLimit(stat, value, limit);
	addEntityText(&digimon->entity, slot, color, value, flag);
}

#include <dw/enemy_bars.h>
#include <dw/tech_row_icons.h>

void BTL_renderEnemyHPBars(void)
{
	int32_t i;
	for (i = 1; i <= ENEMY_COUNT; i++) {
		FighterData *fighter = &COMBAT_DATA_PTR->fighter[i];
		DigimonEntity *d = (DigimonEntity *)ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[i]];
		/* HP animation remains gameplay state, even while the HUD is hidden. */
		if (d->stats.current.currentHP <= 0) fighter->hpDamageBuffer = 0;
		if (fighter->hpDamageBuffer) damageTick(fighter, &d->stats);
		if (!BTL_OL.active) renderEnemyHeadHP(d, fighter);
	}
	if (BTL_OL.active) { /* MOD (online battles): the bar over the other player's Digimon, whichever index is this client's */
		i = BTL_OL.me ^ 1;
		renderEnemyHeadHP(BTL_olFighter(i), &COMBAT_DATA_PTR->fighter[i]);
	}
}

/* MOD (new technique rows): the same check for an order of the player, who may heal above the automatic threshold */
int32_t BTL_isMoveOrdered(DigimonEntity *digimon, FighterData *fighter, int16_t slot)
{
	int32_t usable;

	BTL_TECH_RULES.ordered = 1;
	usable = BTL_isMoveUsable(digimon, fighter, slot);
	BTL_TECH_RULES.ordered = 0;
	return usable;
}

int32_t BTL_isMoveUsable(DigimonEntity *digimon, FighterData *fighter, int16_t slot)
{
	uint8_t move;
	int16_t tech;
	int16_t mp;

	move = digimon->stats.base.moves[slot];
	if (move == 0xff) {
		return 0;
	}

	tech = entityGetTechFromAnim(&digimon->entity, move);
	if (tech == 0x2d) {
		return 0;
	}

	if ((tech >= 0x3a) && (tech < 0x71)) {
		return 0;
	}

	if ((modSpeciesMove(digimon->entity.type, tech)->range == 4) && (fighter->buffsRemaining == 0)) {
		return 0;
	}
	/* MOD (new technique rows): no heal at full HP or past its uses, no second weakening of the same fighter */
	if (techRulesAllow(&BTL_TECH_RULES, modSpeciesMove(digimon->entity.type, tech), &digimon->stats, fighter - COMBAT_DATA_PTR->fighter, digimon == (DigimonEntity *)ENTITY_TABLE[1], fighter->targetId) == 0) {
		return 0;
	}

	if ((fighter->targetId == 0xff) && ((modSpeciesMove(digimon->entity.type, tech)->unk3 & 1) == 1)) {
		return 0;
	}

	mp = MOD_BOOST_COST(digimon, tech) * BM(MP_MULT); /* MOD (battle as data, boosted techniques) */
	if (digimon == (DigimonEntity *)ENTITY_TABLE[1]) {
		mp -= mp * BMBRAIN(PARTNER_ENTITY.digimonEntity.stats.base.brain) / 100;
		if (PARTNER_PARA.condition & 0x60) {
			mp += mp * BM(MP_COND_PCT) / 100;
		}
	}

	if (digimon->stats.current.currentMP >= mp) {
		return 1;
	}

	return 0;
}

int32_t BTL_getDistanceSquared(Entity *a, Entity *b)
{
	VECTOR d;
	VECTOR *pa;
	VECTOR *pb;

	pa = &a->posData->location;
	pb = &b->posData->location;
	d.vx = pa->vx - pb->vx;
	d.vy = 0;
	d.vz = pa->vz - pb->vz;

	return (d.vx * d.vx) + (d.vz * d.vz);
}

void BTL_setupQueuedMove(DigimonEntity *digimon, FighterData *fighter, int16_t arg2, uint8_t moveIndex)
{
	int16_t tech;
	Stats *stats;

	fighter->unk15 = 0;
	stats = &digimon->stats;
	fighter->queuedAnim = stats->base.moves[moveIndex];
	tech = entityGetTechFromAnim(&digimon->entity, fighter->queuedAnim);
	fighter->moveRange = modSpeciesMove(digimon->entity.type, tech)->range;
	BTL_applyChargeRequirement(digimon, fighter, tech);
	fighter->flags |= FIGHTER_FLAG_TRANSFORMING;
}

void BTL_applyChargeRequirement(DigimonEntity *digimon, FighterData *fighter, int16_t tech)
{
	switch (digimon->stats.current.chargeMode) {
	case 0:
		if (fighter->speedBuffer <= 0) {
			fighter->flags |= FIGHTER_FLAG_ON_CHARGEUP;
		}
		break;
	case 1:
		if ((fighter->speedBuffer < BM(SPEED_MAX)) && (fighter->speedBuffer < modSpeciesMove(digimon->entity.type, tech)->power)) {
			fighter->flags |= FIGHTER_FLAG_ON_CHARGEUP;
		}
		break;
	case 2:
		if (fighter->speedBuffer < BM(SPEED_MAX)) {
			fighter->flags |= FIGHTER_FLAG_ON_CHARGEUP;
		}
		break;
	}
}

void BTL_startQueuedMove(DigimonEntity *digimon, DigimonEntity *target, FighterData *fighter)
{
	int16_t tech;

	if (MOD_BATTLE_LOADING) {
		return; /* MOD (quick battle start): the techniques' effects are still loading; asked again next tick */
	}

	if (NO_AI_FLAG != 0) {
		if (FINISHING_ENTITY != &digimon->entity) {
			return;
		}
		if (BTL_FINISHER_TIMER > 0) {
			BTL_FINISHER_TIMER--;
			entityLookAtLocation(&digimon->entity, &target->entity.posData->location);
			return;
		}
	} else {
		tech = entityGetTechFromAnim(&digimon->entity, fighter->queuedAnim);
		if ((tech >= 0x3a) && (tech < 0x71)) {
			NO_AI_FLAG = 1;
		}
		if (NO_AI_FLAG != 0) {
			FINISHING_ENTITY = &digimon->entity;
			if (digimon == (DigimonEntity *)ENTITY_TABLE[1]) {
				BTL_initializeFinisherChargeup(tech);
			}
			entityLookAtLocation(&digimon->entity, &target->entity.posData->location);
			startAnimation(&digimon->entity, fighter->queuedAnim);
			digimon->entity.anim.animFlag &= 0xfe;
			BTL_FINISHER_AURA_ID = BTL_addFinisherAura(&digimon->entity, BM(FIN_HOLD));
			BTL_FINISHER_TIMER = BM(FIN_HOLD);
			return;
		}
	}

	if (BTL_isMoveOnCooldown(&digimon->entity, fighter) != 0) {
		return;
	}

	if (target != NULL) {
		if (target->entity.anim.animId == 0x28) {
			return;
		}
		if (target->entity.anim.animId == 0x29) {
			return;
		}
		if (digimon != target) {
			entityLookAtLocation(&digimon->entity, &target->entity.posData->location);
		}
	}

	if (modSpeciesMove(digimon->entity.type, tech)->unk3 & 2) {
		FLEE_DISABLED[1] = BM(FLEE_LOCK);
	}

	startAnimation(&digimon->entity, fighter->queuedAnim);
	fighter->flags |= FIGHTER_FLAG_ATTACKING;
	if (!(fighter->flags & FIGHTER_FLAG_FLATTENED)) {
		BTL_setupMoveExecution(digimon, target, fighter);
	} else {
		fighter->flatAttackTimer = BM(T_FLAT_ATTACK);
	}
}

int32_t BTL_isMoveOnCooldown(Entity *entity, FighterData *fighter)
{
	int16_t tech;

	tech = entityGetTechFromAnim(entity, fighter->queuedAnim);
	if ((modSpeciesMove(entity->type, tech)->unk3 & 2) && (FLEE_DISABLED[1] > 0)) {
		return 1;
	}

	return 0;
}

void BTL_setupMoveExecution(DigimonEntity *digimon, DigimonEntity *target, FighterData *fighter)
{
	int32_t tech;
	int16_t cost;
	int16_t brain;
	int32_t i;

	BATTLE_ATTACKING_DIGIMON = digimon;
	tech = entityGetTechFromAnim(&digimon->entity, fighter->queuedAnim);
	if (fighter->moveRange != 4) {
		BATTLE_TARGETED_DIGIMON = target;
		if (target == NULL) {
			if (modSpeciesMove(digimon->entity.type, tech)->unk3 & 1) {
				if (digimon != (DigimonEntity *)ENTITY_TABLE[1]) {
					BATTLE_TARGETED_DIGIMON = (DigimonEntity *)ENTITY_TABLE[1];
					fighter->targetId = 0;
				} else {
					for (i = 1; ENEMY_COUNT >= i; i++) {
						if (BTL_isFighterDefeated(i) != 1) {
							fighter->targetId = i;
							BATTLE_TARGETED_DIGIMON = (DigimonEntity *)ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[i]];
						}
					}
				}
			}
		}
	} else {
		BATTLE_TARGETED_DIGIMON = digimon;
	}

	BTL_removeMoveEffect(digimon, fighter);
	if (digimon == (DigimonEntity *)ENTITY_TABLE[1]) {
		if (!((tech >= 0x3a) && (tech < 0x71))) {
			cost = modBoostCost(digimon->entity.type, tech) * BM(MP_MULT); /* MOD (boosted techniques) */
			if (PARTNER_PARA.condition & 0x60) {
				cost += cost * BM(MP_COND_PCT) / 100;
			}
			brain = digimon->stats.base.brain;
			cost = cost * (100 - BMBRAIN(brain)) / 100;
			fighter->mpDamageBuffer += cost;
		}
	} else {
		if (!((tech >= 0x3a) && (tech < 0x71))) {
			if (FLEE_DISABLED[0] == 0) {
				digimon->stats.current.currentMP -= modSpeciesMove(digimon->entity.type, tech)->mpCost * BM(MP_MULT);
			}
		}
		if (IS_GRID_MOVE(tech)) {
			for (i = 0; i < 0xc; i++) {
				if (COMBAT_DATA_PTR->player.usedMoves[i] == tech) {
					break;
				}
				if (COMBAT_DATA_PTR->player.usedMoves[i] == 0xff) {
					COMBAT_DATA_PTR->player.usedMoves[i] = tech;
					break;
				}
			}
		}
	}

	digimon->stats.current.unk1 = tech + 0x100;
	for (i = 0; i < 3; i++) {
		if (fighter->queuedAnim == digimon->stats.base.moves[i]) {
			break;
		}
	}

	if (i != 4) {
		digimon->stats.current.efeSubEffect = BTL_startEFE(fighter->effectSlot[i]);
		fighter->activeEffectSlot = fighter->effectSlot[i];
	}

	if ((modSpeciesMove(digimon->entity.type, tech)->range == 4) && (fighter->buffsRemaining != 0)) {
		fighter->buffsRemaining--;
	}

	fighter->speedBuffer -= modSpeciesMove(digimon->entity.type, tech)->power;
	if (fighter->speedBuffer < -BM(SPEED_FLOOR)) {
		fighter->speedBuffer = -BM(SPEED_FLOOR);
	}
}

void BTL_removeMoveEffect(DigimonEntity *digimon, FighterData *fighter)
{
	if (fighter->activeEffectSlot != -1L) {
		BTL_stopEFESubEffect(fighter->activeEffectSlot, digimon->stats.current.efeSubEffect);
	}
	digimon->stats.current.efeSubEffect = -1;
	fighter->activeEffectSlot = -1;
}

/* MOD (fps): battle state that render callbacks advance, rolled back around
 * the extra render passes of a tick (dw/mod_present.h): every pass starts from
 * the values the first pass started from, and the first pass's results are
 * put back afterwards, so the battle sees exactly what one render per tick
 * would have left and every pass draws the same picture.
 * - COMBAT_DATA and the fighters' stats: the HP bars drain hpDamageBuffer
 *   into currentHP (damageTick) and apply mpDamageBuffer; the enemy bars move
 *   their sprites and count their display timer (player.unk1);
 * - the "BATTLE" start text pieces, its colour timer and BTL_BATTLE_TEXT_FINISHED
 *   (the intro waits on it);
 * - the finisher gauge pulse/full counters and BTL_FINISHER_READY;
 * - the command shout's frame. */
extern uint8_t BTL_BATTLE_START_TEXT_TIMER[4];
extern int32_t BTL_BATTLE_TEXT_FINISHED;
extern uint8_t BTL_FINISHER_FULL_FRAMES;
extern uint8_t BTL_FINISHER_PULSE_FRAME;
extern uint8_t BTL_FINISHER_BRIGHTNESS;
extern uint8_t BTL_FINISHER_SEGMENTS;
extern uint8_t BTL_FINISHER_READY;
extern int8_t BTL_START_TEXT_ACTIVE;
extern BtlCommandShout BTL_COMMAND_SHOUT;

#define BTL_MOD_ROLLBACK_MAX 16
#define BTL_MOD_ROLLBACK_WORDS 1400
static ModRollbackVar BTL_MOD_ROLLBACK_VARS[BTL_MOD_ROLLBACK_MAX];
static uint32_t BTL_MOD_ROLLBACK_PRE[BTL_MOD_ROLLBACK_WORDS];
static uint32_t BTL_MOD_ROLLBACK_POST[BTL_MOD_ROLLBACK_WORDS];
static ModRollbackSet BTL_MOD_ROLLBACK = {
	BTL_MOD_ROLLBACK_VARS, 0, BTL_MOD_ROLLBACK_PRE, BTL_MOD_ROLLBACK_POST
};

static void BTL_modRollbackAdd(void *ptr, int32_t size)
{
	ModRollbackVar *v = &BTL_MOD_ROLLBACK_VARS[BTL_MOD_ROLLBACK.count++];

	v->ptr = ptr;
	v->size = size;
}

static ModRollbackSet *BTL_modRollbackSet(void)
{
	int32_t i;
	Entity *e;

	BTL_MOD_ROLLBACK.count = 0;
	BTL_modRollbackAdd(COMBAT_DATA_PTR, sizeof(CombatData));
	BTL_modRollbackAdd(&PARTNER_ENTITY.digimonEntity.stats, sizeof(Stats));
	for (i = 1; i <= ENEMY_COUNT && i < 4; i++) {
		e = ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[i]];
		if (e != NULL && e != &PARTNER_ENTITY.digimonEntity.entity) {
			BTL_modRollbackAdd(&((DigimonEntity *)e)->stats, sizeof(Stats));
		}
	}
	if (BTL_START_TEXT_ACTIVE) {
		BTL_modRollbackAdd(BTL_BATTLE_START_TEXT_PIECES, sizeof(BTL_BATTLE_START_TEXT_PIECES));
	}
	BTL_modRollbackAdd(BTL_BATTLE_START_TEXT_TIMER, sizeof(BTL_BATTLE_START_TEXT_TIMER));
	BTL_modRollbackAdd(&BTL_BATTLE_TEXT_FINISHED, sizeof(BTL_BATTLE_TEXT_FINISHED));
	BTL_modRollbackAdd(&BTL_FINISHER_FULL_FRAMES, 1);
	BTL_modRollbackAdd(&BTL_FINISHER_PULSE_FRAME, 1);
	BTL_modRollbackAdd(&BTL_FINISHER_BRIGHTNESS, 1);
	BTL_modRollbackAdd(&BTL_FINISHER_SEGMENTS, 1);
	BTL_modRollbackAdd(&BTL_FINISHER_READY, 1);
	BTL_modRollbackAdd(&BTL_COMMAND_SHOUT, sizeof(BTL_COMMAND_SHOUT));
	return &BTL_MOD_ROLLBACK;
}

void BTL_battleTickFrame(void)
{
	/* MOD (fps): rendered by the shared tick / present helper (main.c);
	 * the tick started with the AI in BTL_battleMain */
	/* MOD (battle speed): an online fight is held at x1, as with the item menu open (x2 renders ticks in pairs and
	 * counts a finisher press twice: the fight would differ from the other client's); the server sets its pace */
	if (BTL_OL.active) {
		modSpeedBeforeTick(1);
	} else {
		BTL_modSpeedBeforeTick();
	}
	modTickStart(MOD_PRESENT_BATTLE);
	/* MOD (online battles): no pad reaches the fight's menus (the fighters take theirs in BTL_onlineControl) */
	POLLED_INPUT = BTL_OL.active ? 0 : PadRead(1);
	modSpeedInput(); /* MOD (battle speed, mod_qol.c) */
	ACTIVE_FRAMEBUFFER = GsGetActiveBuff();
	ACTIVE_ORDERING_TABLE = &GS_ORDERING_TABLE[ACTIVE_FRAMEBUFFER];
	GsSetWorkBase(GS_WORK_BASES[ACTIVE_FRAMEBUFFER]);
	GsClearOt(0, 0, ACTIVE_ORDERING_TABLE);
	tickObjects();
	if (BTL_OL.active) { /* MOD (online battles): the tamer drawn, drawing on its own rand stream */
		ENTITY_TABLE[0]->isOnScreen = 1;
		BTL_OL.render = 1;
	}
	modPresent(MOD_PRESENT_BATTLE, BTL_modRollbackSet());
	BTL_OL.render = 0;
	POLLED_INPUT_PREVIOUS = POLLED_INPUT;
}

void BTL_addFinisherProgress(FighterData *fighter, int16_t amount)
{
	int16_t tech;
	int32_t i;

	for (i = 0; ENEMY_COUNT >= i; i++) {
		if (&COMBAT_DATA_PTR->fighter[i] == fighter) {
			tech = entityGetTechFromAnim(ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[i]], ((DigimonEntity *)ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[i]])->stats.base.moves[3]);
			if ((tech < 0x3a) || (tech >= 0x71)) {
				return;
			}
		}
	}

	fighter->finisherProgress += amount;
	if (fighter->finisherProgress > fighter->finisherGoal) {
		fighter->finisherProgress = fighter->finisherGoal;
	}
}

void BTL_clearConfusion(DigimonEntity *digimon, FighterData *fighter)
{
	BTL_resetFighterAction(fighter);
	BTL_selectFighterTarget(digimon, fighter, fighter->targetId, 0);
	fighter->flags &= ~FIGHTER_FLAG_CONFUSED;
	fighter->confusionTimer = 0;
	if (!(fighter->flags & (FIGHTER_FLAG_STUNNED | FIGHTER_FLAG_FLATTENED)) && (fighter->flatTimer == 0)) {
		fighter->flags &= ~FIGHTER_FLAG_TRANSFORMING;
		BTL_removeStatusEffectVisual(digimon, fighter, 2);
		if (fighter->flags & FIGHTER_FLAG_POISONED) {
			BTL_addStatusEffectVisual(digimon, fighter, 1);
		}
	}
}

void BTL_clearStun(DigimonEntity *digimon, FighterData *fighter)
{
	BTL_resetFighterAction(fighter);
	digimon->entity.anim.animFlag |= 1;
	fighter->flags &= ~FIGHTER_FLAG_STUNNED;
	fighter->stunTimer = 0;
	if (fighter->flags & FIGHTER_FLAG_FLATTENED) {
		return;
	}

	if (fighter->flatTimer != 0) {
		return;
	}

	BTL_removeStatusEffectVisual(digimon, fighter, 3);
	if (fighter->flags & FIGHTER_FLAG_CONFUSED) {
		BTL_addStatusEffectVisual(digimon, fighter, 2);
	}

	if (fighter->flags & FIGHTER_FLAG_POISONED) {
		BTL_addStatusEffectVisual(digimon, fighter, 1);
	}
}

void BTL_applyFlattenScale(VECTOR *scale, int32_t t)
{
	if (t < 0x40) {
		if (t >= 0x30) {
			BTL_applyStretchScale(scale, (0x40 - t) << 4);
		} else if (t >= 0x20) {
			BTL_applySquashScale(scale, (0x30 - t) << 4);
		} else if (t >= 0x18) {
			BTL_applyStretchScale(scale, (0x20 - t) << 5);
		} else if (t >= 0x10) {
			BTL_applySquashScale(scale, (0x18 - t) << 5);
		} else if (t >= 0xc) {
			BTL_applyStretchScale(scale, (0x10 - t) << 6);
		} else if (t >= 8) {
			BTL_applySquashScale(scale, (0xc - t) << 6);
		} else if (t >= 6) {
			BTL_applyStretchScale(scale, (8 - t) << 7);
		} else if (t >= 4) {
			scale->vz = scale->vy = scale->vx = 0x1000 - ((6 - t) << 11);
		} else if (0 <= t) {
			scale->vz = scale->vy = scale->vx = (4 - t) << 10;
		}
	}
}

void BTL_addStatusEffectVisual(DigimonEntity *digimon, FighterData *fighter, uint8_t kind)
{
	if (fighter->statusFxId == -1) {
		switch (kind) {
		case 1:
			fighter->statusFxId = BTL_addPoisonEffect(&digimon->entity);
			break;
		case 2:
			fighter->statusFxId = BTL_addConfusionEffect(&digimon->entity);
			break;
		case 3:
			fighter->statusFxId = BTL_addStunEffect(&digimon->entity, fighter->stunTimer);
			break;
		}
	}
}

void BTL_applyStretchScale(VECTOR *scale, int32_t angle)
{
	scale->vy = _sin(angle) + 0x1000;
	scale->vz = scale->vx = 0x1000 - (_sin(angle) / 2);
}

void BTL_applySquashScale(VECTOR *scale, int32_t angle)
{
	scale->vy = 0x1000 - (_sin(angle) / 2);
	scale->vz = scale->vx = (_sin(angle) / 2) + 0x1000;
}

void BTL_removeStatusEffectVisual(DigimonEntity *digimon, FighterData *fighter, uint8_t kind)
{
	if (fighter->statusFxId != -1L) {
		switch (kind) {
		case 1:
			BTL_removePoisonEffect(fighter->statusFxId, &digimon->entity);
			break;
		case 2:
			BTL_removeConfusionEffect(fighter->statusFxId, &digimon->entity);
			break;
		case 3:
			BTL_removeStunEffect(fighter->statusFxId, &digimon->entity);
			break;
		}
		fighter->statusFxId = -1;
	}
}

void BTL_clearPoison(DigimonEntity *digimon, FighterData *fighter)
{
	fighter->flags &= ~FIGHTER_FLAG_POISONED;
	fighter->poisonTimer = 0;
	if (!(fighter->flags & (FIGHTER_FLAG_CONFUSED | FIGHTER_FLAG_STUNNED | FIGHTER_FLAG_FLATTENED)) && (fighter->flatTimer == 0)) {
		BTL_removeStatusEffectVisual(digimon, fighter, 1);
	}
}

void BTL_healFlatten(Entity *entity, FighterData *fighter, int32_t arg2)
{
	if (fighter->flatTimer >= 0x42) {
		fighter->flatTimer = 0x41;
	}

	if (fighter->flatTimer != 0) {
		if (!(fighter->flags & FIGHTER_FLAG_FLATTENED)) {
			fighter->flags |= FIGHTER_FLAG_FLATTENED;
			if (fighter->flatTimer >= 4) {
				entity->flatSprite = 0;
			}
			fighter->flatTimer = 0x41;
		}
	}
}

void BTL_tickStatusEffects(void)
{
	long i;
	int32_t dmg;
	CombatData *combat;
	PlayerDataSub *sub;
	Entity *entity;
	Stats *stats;
	FighterData *fighter;

	combat = COMBAT_DATA_PTR;
	sub = COMBAT_DATA_PTR->player.unk1;
	i = 0;

	for (; i <= ENEMY_COUNT; i++, sub++) {
		fighter = &combat->fighter[i];
		if (fighter->flags & FIGHTER_FLAG_DEAD) {
			continue;
		}
		entity = ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[i]];
		stats = &((DigimonEntity *)entity)->stats;
		if (fighter->flags & FIGHTER_FLAG_POISONED) {
			if (NO_AI_FLAG == 0) {
				fighter->poisonTimer--;
			}
			if (fighter->poisonTimer == 0) {
				fighter->poisonTimer = BM(POISON_FRAMES);
				dmg = stats->base.hp * (randomLimit(BMS(POISON_SPAN)) + BM(POISON_MIN)) / 100;
				dmg = MOD_DIFF_DAMAGE(NULL, entity, ENTITY_TABLE[1], dmg); /* MOD (difficulty) */
				/* MOD (caps): summed in 32 bits, up to DAMAGE_CAP (was 9999) */
				fighter->hpDamageBuffer = CAPS_ADD_DAMAGE(fighter->hpDamageBuffer, dmg);
				weGuard(i); /* MOD (wild evolution): its roll, and 1 HP kept for an evolution */
				addEntityText(entity, i, 0xc, dmg, 0);
			}
		}
		if (fighter->flags & FIGHTER_FLAG_CONFUSED) {
			if ((NO_AI_FLAG == 0) && (fighter->confusionTimer != 0)) {
				fighter->confusionTimer--;
			}
			if ((fighter->confusionTimer == 0) && !(combat->fighter[0].flags & FIGHTER_FLAG_ATTACKING)) {
				BTL_clearConfusion((DigimonEntity *)entity, fighter);
			}
		}
		if (fighter->flags & FIGHTER_FLAG_STUNNED) {
			if (NO_AI_FLAG == 0) {
				fighter->stunTimer--;
			}
			if (fighter->stunTimer == 0) {
				BTL_clearStun((DigimonEntity *)entity, fighter);
			}
		}
		if (fighter->flatTimer <= 0) {
			continue;
		}
		if ((NO_AI_FLAG == 0) || (fighter->flatTimer < 0x42)) {
			fighter->flatTimer--;
		}
		BTL_applyFlattenScale(&entity->posData->scale, fighter->flatTimer);
		if (fighter->flags & FIGHTER_FLAG_FLATTENED) {
			switch (fighter->flatTimer) {
			case 0x40:
				if ((fighter->flags & FIGHTER_FLAG_KNOCKED_BACK) || (fighter->flags & FIGHTER_FLAG_ATTACKING)) {
					fighter->flatTimer++;
				} else {
					startAnimation(entity, 0x22);
					fighter->moveRange = -1;
					fighter->flags |= FIGHTER_FLAG_TRANSFORMING;
					stats->current.isHit = 1;
				}
				break;
			case 3:
				entity->flatSprite = -1;
				break;
			case 0:
				fighter->flags &= ~(FIGHTER_FLAG_FLATTENED | FIGHTER_FLAG_TRANSFORMING);
				stats->current.isHit = 0;
				if (fighter->flags & FIGHTER_FLAG_STUNNED) {
					BTL_addStatusEffectVisual((DigimonEntity *)entity, fighter, 3);
					fighter->moveRange = 0;
				}
				if (fighter->flags & FIGHTER_FLAG_CONFUSED) {
					BTL_addStatusEffectVisual((DigimonEntity *)entity, fighter, 2);
				}
				if (fighter->flags & FIGHTER_FLAG_POISONED) {
					BTL_addStatusEffectVisual((DigimonEntity *)entity, fighter, 1);
				}
				fighter->moveRange = 0;
				BTL_resetFighterAction(fighter);
				if (modModelScale(entity->type) != 0x1000) { /* MOD (species rules as data): a species with its own scale (Meteormon) */
					entity->posData->scale.vx = entity->posData->scale.vy = entity->posData->scale.vz = modModelScale(entity->type);
				}
				/* The squash uses the tired idle even at full HP. Once
				 * restored, choose the fighter's own healthy/tired stance. */
				if ((entity->anim.animId == 0x22) &&
				    !(fighter->flags & (FIGHTER_FLAG_ATTACKING | FIGHTER_FLAG_KNOCKED_BACK |
				                        FIGHTER_FLAG_STUNNED | FIGHTER_FLAG_CONFUSED))) {
					startBattleIdleAnimation((DigimonEntity *)entity, stats, fighter->flags);
				}
				break;
			}
		} else {
			switch (fighter->flatTimer) {
			case 0x40:
				startAnimation(entity, 0x22);
				fighter->moveRange = -1;
				fighter->flags |= FIGHTER_FLAG_TRANSFORMING;
				stats->current.isHit = 1;
				break;
			case 3:
				entity->flatSprite = 0;
				break;
			case 0:
				fighter->flags |= FIGHTER_FLAG_FLATTENED;
				fighter->flatTimer = modTraitStatusTime(BTL_TRAITS(entity), randomLimit(BMS(FLAT_SPAN)) + BM(FLAT_BASE)); /* MOD (traits) */
				stats->current.isHit = 0;
				fighter->flags &= ~FIGHTER_FLAG_TRANSFORMING;
				break;
			}
		}
	}
}

void BTL_resetFighterAction(FighterData *fighter)
{
	fighter->cooldown = 0;
	fighter->senileTimer = 0;
	fighter->flags &= ~(FIGHTER_FLAG_ON_CHARGEUP | FIGHTER_FLAG_ON_COOLDOWN | FIGHTER_FLAG_SENILE);
}

void BTL_addPoisonStatusVisual(DigimonEntity *digimon, FighterData *fighter)
{
	if (!(fighter->flags & (FIGHTER_FLAG_CONFUSED | FIGHTER_FLAG_STUNNED | FIGHTER_FLAG_FLATTENED)) && (fighter->flatTimer == 0)) {
		BTL_addStatusEffectVisual(digimon, fighter, 1);
	}
}

void BTL_addConfusionStatusVisual(DigimonEntity *digimon, FighterData *fighter)
{
	if (!(fighter->flags & (FIGHTER_FLAG_STUNNED | FIGHTER_FLAG_FLATTENED)) && (fighter->flatTimer == 0)) {
		if (fighter->flags & FIGHTER_FLAG_POISONED) {
			BTL_removeStatusEffectVisual(digimon, fighter, 1);
		}
		BTL_addStatusEffectVisual(digimon, fighter, 2);
	}
}

void BTL_addStunStatusVisual(DigimonEntity *digimon, FighterData *fighter)
{
	if (!(fighter->flags & FIGHTER_FLAG_FLATTENED) && (fighter->flatTimer == 0)) {
		if (fighter->flags & FIGHTER_FLAG_CONFUSED) {
			BTL_removeStatusEffectVisual(digimon, fighter, 2);
		}
		if (fighter->flags & FIGHTER_FLAG_POISONED) {
			BTL_removeStatusEffectVisual(digimon, fighter, 1);
		}
		BTL_addStatusEffectVisual(digimon, fighter, 3);
	}
}

void BTL_removeStatusEffects(DigimonEntity *digimon, FighterData *fighter)
{
	if (fighter->flags & FIGHTER_FLAG_STUNNED) {
		BTL_removeStatusEffectVisual(digimon, fighter, 3);
	}

	if (fighter->flags & FIGHTER_FLAG_CONFUSED) {
		BTL_removeStatusEffectVisual(digimon, fighter, 2);
	}

	if (fighter->flags & FIGHTER_FLAG_POISONED) {
		BTL_removeStatusEffectVisual(digimon, fighter, 1);
	}
}

void BTL_healStatusEffect(int32_t arg0)
{
	FighterData *fighter;
	uint16_t *flags;
	int16_t kind;

	fighter = COMBAT_DATA_PTR->fighter;
	flags = &fighter->flags;
	if (*flags & FIGHTER_FLAG_POISONED) {
		kind = 0;
	}

	if (*flags & FIGHTER_FLAG_CONFUSED) {
		kind = 2;
	}

	if (*flags & FIGHTER_FLAG_STUNNED) {
		kind = 1;
	}

	if (*flags & FIGHTER_FLAG_FLATTENED) {
		kind = 3;
	}

	if ((*flags & (FIGHTER_FLAG_POISONED | FIGHTER_FLAG_CONFUSED | FIGHTER_FLAG_STUNNED | FIGHTER_FLAG_FLATTENED)) && (arg0 == 1)) {
		BTL_addBuffRingsEffect(kind, ENTITY_TABLE[1]);
	}

	if (*flags & FIGHTER_FLAG_POISONED) {
		BTL_clearPoison((DigimonEntity *)ENTITY_TABLE[1], fighter);
	}

	if (*flags & FIGHTER_FLAG_CONFUSED) {
		BTL_clearConfusion((DigimonEntity *)ENTITY_TABLE[1], fighter);
	}

	if (*flags & FIGHTER_FLAG_STUNNED) {
		BTL_clearStun((DigimonEntity *)ENTITY_TABLE[1], fighter);
	}

	if (*flags & FIGHTER_FLAG_FLATTENED) {
		BTL_healFlatten(ENTITY_TABLE[1], fighter, 0);
	}
}

int32_t BTL_getUsableMoves(int16_t *out, int16_t index)
{
	DigimonEntity *digimon;
	FighterData *fighter;
	int32_t found;
	int32_t i;

	digimon = (DigimonEntity *)ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[index]];
	fighter = &COMBAT_DATA_PTR->fighter[index];
	found = 0;

	for (i = 0; i < 4; ++i) {
		if (BTL_isMoveUsable(digimon, fighter, i) != 0) {
			out[i] = 1;
			found = 1;
		} else {
			out[i] = 0;
		}
	}

	return found;
}

void BTL_setFighterCooldown(DigimonEntity *digimon, FighterData *fighter)
{
	fighter->cooldown = BM(CD_IDLE);
	fighter->flags |= FIGHTER_FLAG_ON_CHARGEUP;
}

int16_t BTL_getRandomUsableMove(int16_t *flags)
{
	int16_t picked[4];
	int32_t i;
	int32_t count;

	count = 0;
	for (i = 0; i < 4; i++) {
		if (flags[i] == 1) {
			picked[count++] = i;
		}
	}

	return picked[randomLimit(count)];
}

// clang-format off
int16_t BTL_getStrongestMove(index, flags)
	int16_t index;
	int16_t *flags;
// clang-format on
{
	int16_t score[3];
	int16_t best;
	int16_t tech;
	uint8_t *moves;
	DigimonEntity *digimon;
	int32_t i;

	digimon = (DigimonEntity *)ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[index]];
	moves = digimon->stats.base.moves;
	for (i = 0; i < 3; i++) {
		if (flags[i] == 1) {
			tech = entityGetTechFromAnim(&digimon->entity, moves[i]);
			score[i] = MOD_BOOST_POWER(digimon, tech);
		} else {
			score[i] = -1;
		}
	}

	BTL_getHighestScoredMove(score, flags, &best, 3);

	return best;
}

// clang-format off
int16_t BTL_getMostEffectiveMove(index, flags)
	int16_t index;
	int16_t *flags;
// clang-format on
{
	uint8_t *moves;
	DigimonEntity *digimon;
	int16_t score[3];
	Entity *target;
	int16_t best;
	int16_t tech;
	int32_t i;

	digimon = (DigimonEntity *)ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[index]];
	moves = digimon->stats.base.moves;
	target = ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[COMBAT_DATA_PTR->fighter[index].targetId]];
	for (i = 0; i < 3; i++) {
		if (flags[i] == 1) {
			tech = entityGetTechFromAnim(&digimon->entity, moves[i]);
			score[i] = TYPE_FACTORS[modSpeciesMove(digimon->entity.type, tech)->special][DIGI_PARA(target->type).special[0]];
		} else {
			score[i] = -1;
		}
	}

	BTL_getHighestScoredMove(score, flags, &best, 3);

	return best;
}

void BTL_handleHitReaction(Entity *entity, FighterData *fighter, AttackObject *attack, int16_t index)
{
	VECTOR d;
	VECTOR n;
	VECTOR *loc;
	VECTOR a;
	PositionData *posData;
	int16_t *rotY;
	int16_t ang;

	posData = entity->posData;
	loc = &entity->posData->location;
	rotY = &posData->rotation.vy;
	a.vx = attack->position.vx;
	a.vy = 0;
	a.vz = attack->position.vz;
	d.vx = loc->vx - a.vx;
	d.vy = 0;
	d.vz = loc->vz - a.vz;
	n.vx = -d.vx;
	n.vy = 0;
	n.vz = -d.vz;
	ang = _atan(n.vz, n.vx);
	if (fighter->flags & FIGHTER_FLAG_FLATTENED) {
		*rotY = ang;
		entity->flatSprite = 3;
		startAnimation(entity, 0x28);
		return;
	}
	if (*rotY >= 0x400 && *rotY < 0xc00) {
		if (*rotY - 0x400 <= ang && *rotY + 0x400 >= ang) {
			*rotY = ang;
			BTL_startHitAnimation(entity, attack, 0x28);
		} else {
			*rotY = _atan(d.vz, d.vx);
			BTL_startHitAnimation(entity, attack, 0x29);
		}
	} else if (!(0 > *rotY) && *rotY < 0x400) {
		if ((!(0 > ang) && ang <= *rotY + 0x400) || (ang >= *rotY + 0xc00 && ang < 0x1000)) {
			*rotY = ang;
			BTL_startHitAnimation(entity, attack, 0x28);
		} else {
			*rotY = _atan(d.vz, d.vx);
			BTL_startHitAnimation(entity, attack, 0x29);
		}
	} else {
		if ((*rotY - 0x400 <= ang && ang < 0x1000) || (!(0 > ang) && *rotY - 0xc00 >= ang)) {
			*rotY = ang;
			BTL_startHitAnimation(entity, attack, 0x28);
		} else {
			*rotY = _atan(d.vz, d.vx);
			BTL_startHitAnimation(entity, attack, 0x29);
		}
	}
}

void BTL_applyMoveStatus(DigimonEntity *digimon, FighterData *fighter, int32_t move)
{
	int32_t chance;

	if (fighter->flags & FIGHTER_FLAG_PROTECTED) {
		return;
	}

	if (modSpeciesMove(BTL_STATUS_CASTER, move)->statusChance == 0) {
		return;
	}

	chance = modSpeciesMove(BTL_STATUS_CASTER, move)->statusChance;
	chance = modTraitStatusChance(BTL_STATUS_CASTER_TRAITS, BTL_TRAITS(digimon), modSpeciesMove(BTL_STATUS_CASTER, move)->status, chance); /* MOD (traits) */
	if (randomLimit(100) < chance) {
		switch (modSpeciesMove(BTL_STATUS_CASTER, move)->status) {
		case 1:
			if (!(fighter->flags & FIGHTER_FLAG_POISONED)) {
				fighter->flags |= FIGHTER_FLAG_POISONED;
				fighter->poisonTimer = BM(POISON_FRAMES);
				BTL_addPoisonStatusVisual(digimon, fighter);
			}
			break;
		case 2:
			if (!(fighter->flags & FIGHTER_FLAG_CONFUSED)) {
				fighter->flags |= FIGHTER_FLAG_CONFUSED;
				fighter->confusionTimer = randomLimit(BMS(CONF_SPAN)) + BM(CONF_BASE);
				BTL_addConfusionStatusVisual(digimon, fighter);
				BTL_resetFighterAction(fighter);
			}
			break;
		case 3:
			if (!(fighter->flags & FIGHTER_FLAG_STUNNED)) {
				fighter->flags |= FIGHTER_FLAG_STUNNED;
				fighter->stunTimer = modTraitStatusTime(BTL_TRAITS(digimon), randomLimit(BMS(STUN_SPAN)) + BM(STUN_BASE)); /* MOD (traits) */
				BTL_addStunStatusVisual(digimon, fighter);
				BTL_resetFighterAction(fighter);
			}
			break;
		case 4:
			if (!(fighter->flags & FIGHTER_FLAG_FLATTENED)) {
				fighter->flatTimer = -1;
				BTL_removeStatusEffects(digimon, fighter);
				BTL_resetFighterAction(fighter);
			}
			break;
		}
		if (fighter == COMBAT_DATA_PTR->fighter) {
			COMBAT_DATA_PTR->player.statusedCount++;
		}
	}
}

// clang-format off
int16_t BTL_getCheapestMove(index, flags)
	int16_t index;
	int16_t *flags;
// clang-format on
{
	int16_t score[3];
	int16_t best;
	int16_t tech;
	uint8_t *moves;
	DigimonEntity *digimon;
	int32_t i;

	digimon = (DigimonEntity *)ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[index]];
	moves = digimon->stats.base.moves;
	for (i = 0; i < 3; i++) {
		if (flags[i] == 1) {
			tech = entityGetTechFromAnim(&digimon->entity, moves[i]);
			score[i] = MOD_BOOST_COST(digimon, tech) * BM(MP_MULT);
		} else {
			score[i] = 1000;
		}
	}

	BTL_getLowestScoredMove(score, flags, &best, 3);

	return best;
}

void BTL_getHighestScoredMove(int16_t *values, int16_t *marks, int16_t *out, int16_t count)
{
	int32_t i;
	int32_t hits;
	int16_t best;

	best = values[0];
	for (i = 1; i < count; i++) {
		if (best < values[i]) {
			best = values[i];
		}
	}

	hits = 0;
	for (i = 0; i < count; i++) {
		if (best == values[i]) {
			hits++;
			*out = i;
			marks[i] = 1;
		} else {
			marks[i] = -1;
		}
	}

	if (hits >= 2) {
		*out = -1;
	}
}

void BTL_getLowestScoredMove(int16_t *values, int16_t *marks, int16_t *out, int16_t count)
{
	int32_t i;
	int32_t hits;
	int16_t best;

	best = values[0];
	for (i = 1; i < count; i++) {
		if (best > values[i]) {
			best = values[i];
		}
	}

	hits = 0;
	for (i = 0; i < count; i++) {
		if (best == values[i]) {
			hits++;
			*out = i;
			marks[i] = 1;
		} else {
			marks[i] = -1;
		}
	}

	if (hits >= 2) {
		*out = -1;
	}
}

int16_t BTL_getNpcEntityIndex(Entity *entity)
{
	int32_t i;

	for (i = 2; i < 0xa; i++) {
		if (entity == ENTITY_TABLE[i]) {
			return i - 2;
		}
	}

	return -1;
}

void BTL_getStatusAfflictedEnemies(Entity *self, int16_t *out, int16_t *count)
{
	CombatData *combat;
	int32_t i;
	Entity *entity;

	*count = 0;
	combat = COMBAT_DATA_PTR;
	for (i = 0; ENEMY_COUNT >= i; i++) {
		entity = ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[i]];
		if ((self != entity) && (BTL_isFighterDefeated(i) == 0) && ((combat->fighter[i].flags & (FIGHTER_FLAG_POISONED | FIGHTER_FLAG_CONFUSED | FIGHTER_FLAG_STUNNED | FIGHTER_FLAG_FLATTENED)) != 0)) {
			out[*count] = i;
			(*count)++;
		}
	}
}

void BTL_getWeakestEnemy(Entity *self, FighterData *fighter, int16_t *outScore, int16_t *outIndex)
{
	FighterData *enemy;
	Entity *other;
	int16_t best;
	int32_t i;

	best = 1000;
	*outIndex = 0xff;
	for (i = 0; ENEMY_COUNT >= i; i++) {
		enemy = &COMBAT_DATA_PTR->fighter[i];
		other = ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[i]];
		if ((other != self) && (BTL_isFighterDefeated(i) == 0)) {
			if ((fighter->targetId == 0xff) || (other != ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[fighter->targetId]])) {
				*outScore = BTL_calculateTargetScore((DigimonEntity *)self, (DigimonEntity *)other);
				if (*outScore < best) {
					best = *outScore;
					*outIndex = i;
				}
			}
		}
	}
}

int16_t BTL_calculateTargetScore(DigimonEntity *self, DigimonEntity *other)
{
	Stats *st;
	int16_t mult;

	st = &self->stats;
	mult = TYPE_FACTORS[DIGI_PARA(self->entity.type).special[0]]
			      [DIGI_PARA(other->entity.type).special[0]];
	switch (mult) {
	case 20:
		mult = BM(TSCORE_INV0);
		break;
	case 15:
		mult = BM(TSCORE_INV1);
		break;
	case 5:
		mult = BM(TSCORE_INV2);
		break;
	case 2:
		mult = BM(TSCORE_INV3);
		break;
	}

	/* MOD (caps): keep the score below the selector's 1000 sentinel even past STAT_CAP.
	 * Defense through the original cap keeps exactly the same integer divisions. */
	mult = st->current.currentHP * 100 / st->base.hp + BMD(mult * BMD(CAPS_OLD_STAT(st->base.def) * 100, TSCORE_DEF), TSCORE_DIV);
	return mult;
}

void BTL_sortScoresDescending(int32_t *values, int32_t *keys, int32_t *groups, int32_t count)
{
	int32_t i;
	int32_t j;
	int32_t bestValue;
	int32_t best;

	for (i = 0; i < count; i++) {
		bestValue = values[i];
		best = i;
		for (j = i; j < count; j++) {
			if (bestValue < values[j]) {
				best = j;
				bestValue = values[j];
			}
		}
		swapInt(&values[i], &values[best]);
		swapInt(&keys[i], &keys[best]);
	}

	BTL_calculateScoreRanks(values, groups, count);
}

void BTL_sortScoresAscending(int32_t *values, int32_t *keys, int32_t *groups, int32_t count)
{
	int32_t i;
	int32_t j;
	int32_t best;
	int32_t bestValue;

	for (i = 0; i < count; i++) {
		bestValue = values[i];
		best = i;
		for (j = i; j < count; j++) {
			if (bestValue > values[j]) {
				best = j;
				bestValue = values[j];
			}
		}
		swapInt(&values[i], &values[best]);
		swapInt(&keys[i], &keys[best]);
	}

	BTL_calculateScoreRanks(values, groups, count);
}

void BTL_selectPartnerMove(DigimonEntity *digimon, FighterData *fighter, int16_t index)
{
	int32_t j;
	int32_t pick;
	int32_t total;
	int32_t values[3];
	int32_t keys[3];
	int32_t groups[3];
	int16_t flags[4];
	int16_t weights[4];
	int32_t count;
	int16_t tech;
	Stats *stats;
	int32_t i;

	if (BTL_getUsableMoves(flags, index) == 0) {
		BTL_setFighterCooldown(digimon, fighter);
		return;
	}

	for (i = 0; i < 3; i++) {
		weights[i] = 0;
		keys[i] = i;
	}

	stats = &digimon->stats;
	switch (stats->current.chargeMode) {
	case 0:
		for (i = 0; i < 3; i++) {
			if (flags[i] == 0) {
				values[i] = -1;
			} else {
				tech = entityGetTechFromAnim(&digimon->entity, stats->base.moves[i]);
				values[i] = MOD_BOOST_POWER(digimon, tech);
			}
		}
		BTL_sortScoresDescending(values, keys, groups, 3);
		for (i = 0; i < 3; i++) {
			if (stats->base.moves[keys[i]] == 0xff) {
				weights[keys[i]] += BM(AI_EMPTY_WEIGHT);
			} else if (flags[keys[i]] != 0) {
				weights[keys[i]] = BM(PRIO_POWER0 + groups[i]);
			}
		}
		break;
	case 1:
		for (i = 0; i < 3; i++) {
			if (stats->base.moves[i] == 0xff) {
				weights[i] += BM(AI_EMPTY_WEIGHT);
			}
			if (flags[i] != 0) {
				weights[i] += BM(AI_MODE1_WEIGHT);
			}
		}
		break;
	case 2:
		for (i = 0; i < 3; i++) {
			if (flags[i] == 0) {
				values[i] = 10000;
			} else {
				tech = entityGetTechFromAnim(&digimon->entity, stats->base.moves[i]);
				values[i] = MOD_BOOST_COST(digimon, tech) * BM(MP_MULT);
			}
		}
		BTL_sortScoresAscending(values, keys, groups, 3);
		for (i = 0; i < 3; i++) {
			if (stats->base.moves[keys[i]] == 0xff) {
				weights[keys[i]] += BM(AI_EMPTY_WEIGHT);
			} else if (flags[keys[i]] != 0) {
				weights[keys[i]] = BM(PRIO_MP0 + groups[i]);
			}
		}
		break;
	}

	for (i = 0; i < 3; i++) {
		if (stats->base.moves[i] == 0xff) {
			continue;
		}
		if (flags[i] == 0) {
			weights[i] = 0;
			continue;
		}
		tech = entityGetTechFromAnim(&digimon->entity, stats->base.moves[i]);
		weights[i] += techRulesWeight(modSpeciesMove(digimon->entity.type, tech), fighter->buffPrioTimer); /* MOD (new technique rows) */
		if (modSpeciesMove(digimon->entity.type, tech)->range == 4) {
			weights[i] += fighter->buffPrioTimer + BTL_calculateElementBonus(modSpeciesMove(digimon->entity.type, tech)->special, DIGI_PARA(digimon->entity.type).special[0]);
			continue;
		}
		weights[i] += BTL_calculateElementBonus(modSpeciesMove(digimon->entity.type, tech)->special, DIGI_PARA(ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[fighter->targetId]]->type).special[0]);
		if (modSpeciesMove(digimon->entity.type, tech)->range != 3) {
			continue;
		}
		count = BTL_countLivingEnemies();
		switch (digimon->stats.current.chargeMode) {
		case 0:
			if ((stats->base.brain >= BM(AI_GROUP_BRAIN)) && (count >= 2)) {
				weights[i] += count * BM(AI_GROUP_BONUS0);
			}
			break;
		case 1:
			if ((stats->base.brain >= BM(AI_GROUP_BRAIN)) && (count >= 2)) {
				weights[i] += count * BM(AI_GROUP_BONUS1);
			}
			break;
		case 2:
			if ((stats->base.brain >= BM(AI_GROUP_BRAIN)) && (count >= 2)) {
				weights[i] += count * BM(AI_GROUP_BONUS2);
			} else if ((stats->current.currentHP * 100 / stats->base.hp) < BM(AI_LOWHP_PCT)) {
				for (j = 0; j < 3; j++) {
					if (flags[i] == 0) {
						values[i] = -1;
					} else {
						tech = entityGetTechFromAnim(&digimon->entity, stats->base.moves[i]);
						values[i] = modSpeciesMove(digimon->entity.type, tech)->distance;
					}
				}
				BTL_sortScoresDescending(values, keys, groups, 3);
				for (i = 0; i < 3; i++) {
					if (stats->base.moves[i] == 0xff) {
						continue;
					}
					if (flags[i] == 0) {
						continue;
					}
					weights[keys[i]] = BM(PRIO_WIDE0 + groups[i]);
				}
			}
			break;
		}
	}

	total = 0;
	for (i = 0; i < 3; i++) {
		total += weights[i];
	}

	pick = randomLimit(total);
	total = 0;
	for (i = 0; i < 3; i++) {
		if (weights[i] != 0) {
			total += weights[i];
			if (pick < total) {
				break;
			}
		}
	}

	if (digimon->stats.base.moves[i] != 0xff) {
		BTL_setupQueuedMove(digimon, fighter, index, i);
	} else {
		fighter->cooldown = BM(CD_IDLE);
		fighter->flags |= FIGHTER_FLAG_ON_CHARGEUP;
	}
}

int16_t BTL_calculateElementBonus(int16_t arg0, int16_t arg1)
{
	switch (TYPE_FACTORS[arg0][arg1]) {
	case 20:
		return BM(ELEM0);
	case 15:
		return BM(ELEM1);
	case 10:
		return BM(ELEM2);
	case 5:
		return BM(ELEM3);
	case 2:
		return BM(ELEM4);
	}
	return 0;
}

int32_t BTL_countLivingEnemies(void)
{
	int32_t count;
	int32_t i;

	count = 0;
	for (i = 1; ENEMY_COUNT >= i; i++) {
		if (BTL_isFighterDefeated(i) == 0) {
			count++;
		}
	}

	return count;
}

void BTL_calculateScoreRanks(int32_t *values, int32_t *groups, int32_t count)
{
	int32_t i;
	int32_t group;

	group = 0;
	groups[0] = group;
	for (i = 1; i < count; i++) {
		if (values[i] == (values + i)[-1]) {
			groups[i] = group;
		} else {
			groups[i] = ++group;
		}
	}
}

void BTL_selectConfusedMove(DigimonEntity *digimon, FighterData *fighter, long index)
{
	TargetChoice choice;

	if (randomLimit(10) < BM(CONF_NOTARGET)) {
		fighter->targetId = 0xff;
	} else {
		BTL_getRemainingEnemies(&digimon->entity, choice.enemies, &choice.count);
		fighter->targetId = choice.enemies[randomLimit(choice.count)];
	}

	if (BTL_getUsableMoves(choice.flags, index) == 0) {
		BTL_setFighterCooldown(digimon, fighter);
	} else {
		BTL_setupQueuedMove(digimon, fighter, index, BTL_getRandomUsableMove(choice.flags));
	}
}

void BTL_getRemainingEnemies(Entity *self, int16_t *out, int16_t *count)
{
	CombatData *combat;
	int32_t i;
	Entity *entity;

	*count = 0;
	combat = COMBAT_DATA_PTR;
	for (i = 0; i <= ENEMY_COUNT; i++) {
		entity = ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[i]];
		if ((self != entity) && (BTL_isFighterDefeated(i) == 0)) {
			out[*count] = i;
			(*count)++;
		}
	}
}

int32_t BTL_selectMoveByPower(int32_t arg0, int16_t *flags)
{
	int16_t result;

	result = BTL_getStrongestMove(arg0, flags);
	if (result != -1) {
		return result;
	}

	result = BTL_getMostEffectiveMove(arg0, flags);
	if (result != -1) {
		return result;
	}

	return BTL_getRandomUsableMove(flags);
}

int32_t BTL_selectMoveByMpCost(int32_t arg0, int16_t *flags)
{
	int16_t result;

	result = BTL_getCheapestMove(arg0, flags);
	if (result != -1) {
		return result;
	}

	result = BTL_getMostEffectiveMove(arg0, flags);
	if (result != -1) {
		return result;
	}

	return BTL_getRandomUsableMove(flags);
}

void BTL_selectFighterTarget(DigimonEntity *digimon, FighterData *fighter, uint8_t target, int32_t arg3)
{
	int16_t enemies[4];
	int16_t flags[4];
	int16_t eff;
	int16_t score;
	int16_t choice;
	int16_t brain;
	int16_t count;
	int32_t i;

	if (((arg3 != 0) && (digimon == (DigimonEntity *)ENTITY_TABLE[1])) || (digimon != (DigimonEntity *)ENTITY_TABLE[1])) {
		if (target != 0xff) {
			if (digimon != (DigimonEntity *)ENTITY_TABLE[1]) {
				if ((NPC_ENTITIES[BTL_getNpcEntityIndex(&digimon->entity)].unk1 == 1) || (randomLimit(100) >= BM(ENEMY_AIM))) {
					fighter->targetId = 0;
					return;
				}
			}
			if (BTL_isFighterDefeated(target) != 0) {
				return;
			}
			fighter->flags |= FIGHTER_FLAG_10;
			fighter->targetId = target;
		} else {
			fighter->targetId = 0;
		}
		return;
	}

	if (COMBAT_DATA_PTR->player.currentCommand[0] == 7) {
		if ((fighter->targetId != 0xff) && (BTL_isFighterDefeated(fighter->targetId) == 0)) {
			return;
		}
	}

	for (i = 0; ENEMY_COUNT >= i; i++) {
		enemies[i] = -1;
	}

	brain = digimon->stats.base.brain;
	if (brain >= BM(SMART_BRAIN)) {
		BTL_getStatusAfflictedEnemies(&digimon->entity, enemies, &count);
		if (count >= 2) {
			fighter->targetId = enemies[randomLimit(count)];
			return;
		}
		if (count == 1) {
			fighter->targetId = enemies[0];
			return;
		}
		BTL_getWeakestEnemy(&digimon->entity, fighter, &score, &choice);
		if ((fighter->targetId == 0xff) || (BTL_isFighterDefeated(fighter->targetId) != 0)) {
			fighter->targetId = choice;
			return;
		}
		eff = BTL_calculateTargetScore(digimon, (DigimonEntity *)ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[fighter->targetId]]);
		if (choice == 0xff) {
			return;
		}
		if ((eff - score) < BM(SWITCH_GAP)) {
			return;
		}
		fighter->targetId = choice;
		return;
	}

	if (brain >= BM(WEAKEST_BRAIN)) {
		if ((fighter->targetId != 0xff) && (BTL_isFighterDefeated(fighter->targetId) == 0)) {
			return;
		}
		BTL_getWeakestEnemy(&digimon->entity, fighter, &score, &choice);
		fighter->targetId = choice;
		return;
	}

	for (i = 0; ENEMY_COUNT >= i; i++) {
		flags[i] = 1;
	}

	fighter->targetId = BTL_getNearestEnemy(&digimon->entity, flags);
}

int16_t BTL_getNearestEnemy(Entity *self, int16_t *flags)
{
	int32_t i;
	uint32_t dist;
	uint32_t bestDist;
	Entity *other;
	int16_t best;

	best = 0xff;
	bestDist = -1;
	for (i = 0; ENEMY_COUNT >= i; i++) {
		if (flags[i] == 1) {
			other = ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[i]];
			if ((self != other) && (BTL_isFighterDefeated(i) == 0)) {
				dist = BTL_getDistanceSquared(self, other);
				if (dist < bestDist) {
					bestDist = dist;
					best = i;
				}
			}
		}
	}

	return best;
}

uint8_t BTL_isFighterDefeated(uint8_t index)
{
	if ((((DigimonEntity *)ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[index]])->stats.current.currentHP - COMBAT_DATA_PTR->fighter[index].hpDamageBuffer) <= 0) {
		return 1;
	}

	return 0;
}

void BTL_selectEnemyMove(DigimonEntity *digimon, FighterData *fighter, int16_t index)
{
	int32_t j;
	int32_t pick;
	int32_t total;
	int16_t flags[4];
	int16_t weights[4];
	int16_t tech;
	int32_t i;

	if (BTL_getUsableMoves(flags, index) == 0) {
		digimon->stats.current.chargeMode = 2;
		BTL_setFighterCooldown(digimon, fighter);
		return;
	}

	for (i = 0; i < 4; i++) {
		weights[i] = digimon->stats.base.movesPrio[i];
		if (index != 0 && digimon->stats.base.moves[i] == 0xff && weights[i] > 0) {
			weights[i] = modHardScale(weights[i], MOD_BT_HARD_IDLE, 255);
			if (weights[i] == 0) weights[i] = 1;
		}
	}

	for (i = 0; i < 4; i++) {
		if (digimon->stats.base.moves[i] == 0xff) {
			continue;
		}
		if (flags[i] == 0) {
			weights[i] = 0;
			continue;
		}
		tech = entityGetTechFromAnim(&digimon->entity, digimon->stats.base.moves[i]);
		for (j = 1; ENEMY_COUNT >= j; j++) {
			if (j != index) {
				if ((((DigimonEntity *)ENTITY_TABLE[COMBAT_DATA_PTR->player.entityIds[j]])->stats.current.currentHP - COMBAT_DATA_PTR->fighter[j].hpDamageBuffer) > 0) {
					break;
				}
			}
		}
		if (j != (ENEMY_COUNT + 1)) {
			if (NPC_ENTITIES[BTL_getNpcEntityIndex(&digimon->entity)].unk1 == 0) {
				if (modSpeciesMove(digimon->entity.type, tech)->range == 3) {
					weights[i] += BM(AI_ENEMY_GROUP_WEIGHT);
				}
			}
		}
		weights[i] += techRulesWeight(modSpeciesMove(digimon->entity.type, tech), fighter->buffPrioTimer); /* MOD (new technique rows) */
		if (modSpeciesMove(digimon->entity.type, tech)->range == 4) {
			weights[i] += fighter->buffPrioTimer;
		}
	}

	total = 0;
	for (i = 0; i < 4; i++) {
		total += weights[i];
	}

	pick = randomLimit(total);
	total = 0;
	for (i = 0; i < 4; i++) {
		if (weights[i] != 0) {
			total += weights[i];
			if (pick < total) {
				break;
			}
		}
	}

	if (digimon->stats.base.moves[i] != 0xff) {
		BTL_setupQueuedMove(digimon, fighter, index, (uint8_t)i);
	} else {
		fighter->cooldown = BM(CD_IDLE);
		fighter->flags |= FIGHTER_FLAG_ON_CHARGEUP;
	}
}

void BTL_setCommandIconUV(DigimonEntity *digimon, POLY_FT4 *prim, uint8_t index)
{
	int16_t c;
	int16_t eff;
	int16_t n;

	if ((index >= 8U) && (index < 0xcU)) {
		eff = modSpeciesMove(digimon->entity.type, entityGetTechFromAnim(&digimon->entity, digimon->stats.base.moves[index - 8]))->special;
		TECH_ROW_SET_ICON(prim, BTL_SPECIAL_ICON_UVS, eff);
	} else {
		setUVWH(prim, BTL_COMMAND_ICON_UVS[index - 1][0], BTL_COMMAND_ICON_UVS[index - 1][1], 0x10, 0xf);
	}
}
