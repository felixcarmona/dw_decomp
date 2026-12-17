#ifndef DW_VS_H
#define DW_VS_H

#include <libgs.h>
#include <libgte.h>

#include <dw/combat.h>
#include <dw/efe.h>
#include <dw/entity.h>
#include <dw/graphics.h>
#include <dw/ids.h>
#include <dw/memmap.h>
#include <dw/types.h>
#include <dw/version.h>

#define VS_FINISHER_TIM	((char *)BATTLE_FINISHER_TIM_ADDR)
#define VS_FINISHER_MODEL	((char *)BATTLE_FINISHER_MODEL_ADDR)
#define VS_CONFUSION_MODEL	((char *)BATTLE_CONFUSION_MODEL_ADDR)
#define VS_STUN_MODEL		((char *)BATTLE_STUN_MODEL_ADDR)
#define VS_BUFF_MODEL		((TMDModel *)BATTLE_BUFF_MODEL_ADDR)

typedef struct {
	int16_t hp;
	int16_t mp;
	int16_t offense;
	int16_t defense;
	int16_t speed;
	int16_t brains;
	int16_t discipline;
	char name[14];
	uint8_t digimonId;	/* MOD (wide registered species): a species past 255 keeps here the original it is based on */
	uint8_t moves[3];
	/* MOD (wide registered species): the species itself, which the byte above cannot hold past 255. The original game
	 * never writes these bytes (zero on its cards); wideCheck repeats digimonId, so a slot that a build without this
	 * field registers over again (it writes digimonId only) is read by its new byte */
	uint16_t wideId;
	uint8_t wideCheck;
	uint8_t wideTag;	/* REGISTERED_WIDE_TAG when wideId is set */
	uint8_t unk24[28];
} RegisteredDigimon;

#define REGISTERED_WIDE_TAG 0xD7

/* MOD (departed partner): a partner that dies is kept as a registration (DOOA_keepDeparted,
 * dooa.c), marked in the last byte of its name (the name ends at name[12] at the latest; a registration made by the
 * player writes 0 there). The newest one also waits: the trigger is set, and the story's spirit in Overdell Cemetery
 * fights as it (battle_main.c, BTL_CHALLENGE_ARMED = DEPARTED_ARMED) until it is beaten. */
#define REGISTERED_SAVE_OFFSET	0x700 /* SAVE_FILE.saves[0].battleRegistrationData (main_menu.c checks it) */
#define REGISTERED_COUNT	40
#define REGISTERED_DEPARTED	0x80 /* name[13]: kept by the game when the partner died */
#define REGISTERED_WAITING	0x40 /* name[13]: the one whose spirit waits */
#define DEPARTED_TRIGGER	634 /* story/core/engine.dws departed_waits (0x200 + 122, a species with no raised flag) */
#define DEPARTED_OUT_TRIGGER	635 /* departed_out: on a map load, set at night while one waits (the cemetery's setup tests it) */
#define DEPARTED_ARMED		3
/* Its life, for the memorial: days lived (7 bits), cups won (6) and battles won (10), kept in bits the registration
 * does not use: the low 6 of name[13], discipline above its 7 bits and the two top bits of Offense, Defense, Speed and
 * Brains (at most 9999). Every reader of a registration takes these fields through REGISTERED_STAT and
 * REGISTERED_DISCIPLINE. The living partner's battles and cups count in a saved wide register (departedLifeCount). */
#define REGISTERED_STAT(v)		((v) & 0x3FFF)
#define REGISTERED_DISCIPLINE(v)	((v) & 0x7F)
#define DEPARTED_LIFE_WREG	9  /* saved: battles won (low 10 bits) and cups won (high 6) of the partner's life */
#define DEPARTED_SHOWN_WREG	60 /* not saved: 1 + the registration the text names ({partner}, {digimon 111}), 0 none */
#define DEPARTED_HERE_WREG	59 /* not saved: the cemetery's NPC was loaded as the one that waits (npcSpeciesType) */
#define DEPARTED_PSTAT		111 /* scratch, written by the routines: 1 a registration is shown; 112 its days, 113 its cups, 114 1 it has a name of its own, 115 its level, 116 its highest stat (0 offense, 1 defense, 2 brains, 3 speed, 4 HP, 5 MP) */
#define DEPARTED_SCREEN		35 /* Overdell Cemetery */
#define DEPARTED_NPC		37 /* the species of the story's NPC there (arcs/challenges/bakemon.py) */
#define DEPARTED_NIGHT(h)	((h) >= 20 || (h) < 5)

/* MOD (wide registered species): the species a registered Digimon fights as; 0 for an empty slot */
static inline int32_t registeredSpecies(const RegisteredDigimon *r)
{
	if (r->digimonId != 0 && r->wideTag == REGISTERED_WIDE_TAG && r->wideCheck == r->digimonId && r->wideId != 0 &&
	    r->wideId < NUM_DIGIMON) {
		return r->wideId;
	}
	return r->digimonId;
}

static inline uint32_t departedLife(const RegisteredDigimon *r)
{
	return ((uint8_t)r->name[13] & 0x3F) | (((uint16_t)r->discipline >> 7) << 6) | (((uint16_t)r->offense >> 14) << 15) |
	       (((uint16_t)r->defense >> 14) << 17) | (((uint16_t)r->speed >> 14) << 19) | (((uint16_t)r->brains >> 14) << 21);
}
#define DEPARTED_DAYS(life)	((life) & 0x7F)
#define DEPARTED_CUPS(life)	(((life) >> 7) & 0x3F)
#define DEPARTED_WINS(life)	(((life) >> 13) & 0x3FF)

RegisteredDigimon *departedWaiting(void); /* the registration whose spirit waits, NULL none (mod_species.c) */
RegisteredDigimon *departedShown(void);
/* A typed name is two bytes a letter and a species' name ASCII: a partner the player did not name was kept with its
 * species' name, cut to the record's 12 bytes. It is shown with the species' whole name instead. */
static inline int32_t departedNamed(const RegisteredDigimon *r)
{
	return ((uint8_t)r->name[0] & 0x80) != 0;
}
void departedShow(int32_t mode);
int32_t departedGhost(int32_t type); /* this species, on this screen, is the spirit that waits: drawn half-transparent */
#define DEPARTED_GHOST_ATTR	0x40000000 /* GsDOBJ2.attribute: semi-transparent, half the model and half what is behind */
void departedLifeCount(int32_t cup);

typedef struct {
	uint8_t fighters[2][5];
	uint8_t stage;
	uint8_t battleCount;
} VsBattleSetup;

/* Hack to match overlay .bss */
typedef union {
	uint8_t raw[12];
	int8_t flags[2][5];
} VsRoundFlagsRaw;

typedef struct {
	uint8_t slotIds[40];
	uint8_t selectionState;
	uint8_t listPage;
	uint8_t listPageCount;
	uint8_t slotCount;
	uint8_t detailPage;
	uint8_t unk1;
	uint8_t unk2;
	uint8_t detailScrollDir;
	uint8_t unk4;
	uint8_t unk5;
	uint8_t unk6;
	uint8_t unk7;
	uint8_t selectedSlot;
	uint8_t selectedMask;
	uint8_t unk9;
	uint8_t unk10[24];
	uint8_t lastSlot;
} VsSelectDigimonData;

typedef struct {
	int32_t opcode;
	void (*handler)(void);
} VsEfeSubOpcode;

typedef struct {
	int16_t timer;
	int8_t phase;
	int8_t side;
} CameraChase;

/* MOD (portraits): 1 and the tile and CLUT row of the icon of a fighter type outside the VS sheet */
int32_t VS_portraitFor(int32_t type, int32_t *tile, int32_t *row);
extern RegisteredDigimon *VS_DIGIMON_P1_PTR;
extern RegisteredDigimon *VS_DIGIMON_P2_PTR;
extern Entity *VS_FOCUSED_ENTITY;
extern char VS_STR_WIN[];
extern char VS_STR_LOSE[];
extern uint8_t VS_ARENA_MODEL_COUNTS[4];
extern uint8_t VS_ARENA_TIM_COUNTS[4];
extern SVECTOR VS_INTRO_CAMERA_STAGE1_POS;
extern SVECTOR VS_INTRO_CAMERA_STAGE1_ROT;
extern SVECTOR VS_CAMERA_CHASE_OFFSET;
extern SVECTOR VS_CAMERA_CHASE_ROTATION;
extern SVECTOR MAIN_D_80134A84;
extern SVECTOR MAIN_D_80134A8C;
extern SVECTOR VS_CAMERA_INTRO_OFFSET;
extern SVECTOR VS_CAMERA_INTRO_ROTATION;
extern SVECTOR VS_INTRO_CAMERA_STAGE2_POS;
extern SVECTOR VS_INTRO_CAMERA_STAGE2_ROT;
extern SVECTOR MAIN_D_80134AB4;
extern uint8_t VS_YOUR_CALL_POWER_PRIO[4];
extern uint8_t VS_YOUR_CALL_MP_PRIO[4];
extern uint8_t VS_YOUR_CALL_WIDE_PRIO[4];
extern int8_t MAIN_D_80134AC8[2];
extern uint8_t VS_COMMAND_LABEL_U[5];
extern uint8_t VS_COMMAND_LABEL_W[5];
extern uint8_t VS_FINISHER_SEGMENT_U[8];
extern uint8_t VS_FINISHER_SEGMENT_W[8];
extern uint8_t VS_FINISHER_SEGMENT_X[8];
extern char *VS_VERSUS_MODEL_PATH;
extern int16_t VS_VERSUS_MODEL_TARGET_X[4];
extern char VS_FMT_D[4];
extern int8_t VS_LINE_OFFSET_X[4];
extern int8_t VS_LINE_OFFSET_Y[4];
extern int8_t VS_WIREFRAME_BOX_SIGN_X[8];
extern int8_t VS_WIREFRAME_BOX_SIGN_Y[8];
extern int8_t VS_WIREFRAME_BOX_SIGN_Z[8];
extern int32_t VS_RADIAL_WAVE_COLOR;
extern uint8_t VS_RIBBON_UVS[8];
extern int8_t VS_POISON_BUBBLE_FRAME_U[6];
extern SVECTOR VS_STUN_FX_ROTATION;
extern int16_t VS_FINISHER_AURA_OBJECTS[3];
extern SVECTOR VS_FINISHER_AURA_ROTATION;
extern RGB8 VS_FINISHER_AURA_COLOR;
extern SVECTOR VS_AURA_PROJECTILE_VERTEX_0;
extern SVECTOR VS_AURA_PROJECTILE_VERTEX_1;
extern SVECTOR VS_AURA_PROJECTILE_VERTEX_2;
extern SVECTOR VS_AURA_PROJECTILE_VERTEX_3;
extern uint16_t VS_FONT_CHARS[];
extern int16_t VS_FONT_GLYPHS[];
extern uint8_t VS__INTRO_DIGIMON_NAMES[][14];
/* MOD (scale): the VS name table covers types 0..115; any other type reads row 0 (a blank name) */
#define VS_NAME_ROW(t) ((uint32_t)(t) < 116 ? (uint32_t)(t) : 0)

extern VsRoundFlagsRaw VS_ROUND_WON;
extern VsRoundFlagsRaw VS_ROUND_LOST;
extern VsBattleSetup VS_BATTLE_SETUP;
extern GsOT_TAG VS_D_800716B4[];
extern GsOT_TAG VS_D_800716C4[];
extern GsOT VS_D_800716D4[];
extern GsOT VS_D_800716FC[];
extern GsOT_TAG VS_D_80071724[];
extern GsOT_TAG VS_D_80071734[];
extern VECTOR VS_INTRO_TARGET_POS;
extern VECTOR VS_CAMERA_CHASE_LAST_POS;
extern GsOT VS_MODEL_SCENE_ORDERING_TABLE[];
extern GsOT_TAG VS_MODEL_SCENE_OT_TAGS_0[];
extern GsOT_TAG VS_MODEL_SCENE_OT_TAGS_1[];
extern GsCOORDINATE2Raw VS_ARENA_COORDS[];
extern GsDOBJ2 VS_ARENA_OBJECTS[];
extern int16_t VS_D_80071A0C[];
extern Entity *VS_D_80071A18[];
extern int32_t VS_D_80071A30[]; /* MOD: 22 entries with VS_D_80071A40 (GCC build) */
extern int32_t VS_D_80071A40[];
extern int32_t VS_D_80071A88[22];
extern int32_t VS_D_80071AE0[]; /* MOD: 22 entries with VS_D_80071AF0 (GCC build) */
extern int32_t VS_D_80071AF0[];
extern uint8_t VS_BATTLE_START_TEXT_PIECES[155][20];
extern PositionDataRaw VS_VERSUS_MODEL_OBJECTS[4];
extern int16_t VS_RESULT_ROTATION_X[];
extern int16_t VS_RESULT_ROTATION_Y[];
extern int16_t VS_D_800729CC[];
extern int16_t VS_D_800729F8[];
extern int16_t VS_RESULT_LAST_X[];
extern PositionDataRaw VS_RESULT_MODEL_OBJECTS[7];
extern int16_t VS_RESULT_MODEL_STEPS[10];
extern void (*VS_EFE_SUB_OPCODE_HANDLERS[])(void);
extern MATRIXRaw VS_SAVED_WS_MATRIX;
extern EfePoisonBubble VS_POISON_BUBBLES[12];
extern EfePoison VS_POISON_EFFECTS[4];
extern EfeConfusion VS_CONFUSION_EFFECTS[4];
extern EfeStun VS_STUN_EFFECTS[5];
extern EfeStunSpark VS_STUN_SUB_EFFECTS[25];
extern EfeFinisherAura VS_FINISHER_AURAS[2];
extern SVECTOR VS_FINISHER_AURA_SPARKS[];

void VS__initialize(RegisteredDigimon *fightersP1, RegisteredDigimon *fightersP2);
#if VERSION_IS(JP_TRIAL) || VERSION_IS(JP_BOMBOM)
void VS_playDemo(void);
void VS_initializeTrialBattle(RegisteredDigimon *fightersP1, RegisteredDigimon *fightersP2);
#endif
int32_t VS_addAuraProjectile(Entity *e);
void VS_addCommandMenu(uint8_t index);
void VS_addFighterCounter(int32_t arg);
void VS_addFighterStatusBars(int32_t id);
int32_t VS_addFinisherAura(Entity *entity, int32_t duration);
void VS_addFinisherProgress(FighterData *fighter, int16_t amount);
void VS_addTargetCursor(/* int16_t id, int32_t tech */);
void VS_addVersusModelScene(void);
void VS_applyChargeRequirement(DigimonEntity *digimon, FighterData *fighter, int16_t tech);
void VS_applyMoveResult(void);
int32_t VS_getDistanceSquared(Entity *a, Entity *b);
void VS_initializeBattleStartText(void);
void VS_initializeBattleStartTextBurst(void);
char *VS_initializeEFEEngine(char *base);
void VS_initializeVS(void);
int32_t VS_isBattleStartTextFinished(void);
int32_t VS_isMoveUsable(DigimonEntity *digimon, FighterData *fighter, int16_t slot);
int32_t VS_isVersusModelSceneFinished(void);
void VS_loadMoveEFE(int16_t *moves, int16_t *effectIds, int8_t *isLoaded);
void VS_loadVersusSceneModel(void);
void VS_playMoveEffect(DigimonEntity *digimon, DigimonEntity *target, FighterData *fighter);
void VS_queueRandomMove(DigimonEntity *digimon, FighterData *fighter, int32_t tech);
void VS_removeAllAuraProjectiles(void);
void VS_removeAllFinisherAuras(void);
void VS_removeAllPoisonEffects(void);
void VS_removeAllStunEffects(void);
void VS_removeBattleStartText(void);
void VS_removeBattleStartTextBurst(void);
void VS_removeCommandMenu(int32_t i);
void VS_removeEFEEngine(void);
void VS_removeFighterCounter(void);
void VS_removeFighterStatusBars(int32_t i);
void VS_removeMoveEffect(DigimonEntity *digimon, FighterData *fighter);
void VS_removeResultModelScene(void);
void VS_removeStatusEffects(DigimonEntity *digimon, FighterData *fighter);
void VS_removeVersusModelScene(void);
void VS_resetFighterAction(FighterData *fighter);
void VS_resolveAttack(void);
int32_t VS_selectMoveByMpCost(/* int32_t arg0, int16_t *flags */);
int32_t VS_selectMoveByPower(/* int32_t arg0, int16_t *flags */);
int32_t VS_selectMoveTarget(Entity *entity, FighterData *fighter);
void VS_selectPartnerMove(DigimonEntity *digimon, FighterData *fighter, int16_t index);
void VS_selectRandomCamera(DigimonEntity *entity, int32_t mode, int32_t sub);
void VS_setRandomViewpoint(Entity *entity, int32_t idx);
void VS_setupQueuedMove(DigimonEntity *digimon, FighterData *fighter, int16_t arg2, uint8_t moveIndex);
void VS_startCameraChase(Entity *entity, int32_t dx, int32_t side);
void VS_startFighterMove(DigimonEntity *digimon, DigimonEntity *target, FighterData *fighter);
void VS_tickFrame(void);
void VS_unloadAllEFESlots(void);

#endif
