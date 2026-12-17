#include <dw/traits.h>
#include <dw/mod_wide.h>
#include <stdlib.h>

#include <libgpu.h>
#include <libgs.h>
#include <libgte.h>

#include <dw/caps.h> /* MOD (caps) */
#include <dw/anim.h>
#include <dw/btl.h>
#include <dw/efe.h>
#include <dw/entity.h>
#include <dw/evl.h>
#include <dw/file_queue.h>
#include <dw/graphics.h>
#include <dw/ids.h>
#include <dw/input.h>
#include <dw/level.h>
#include <dw/memmap.h>
#include <dw/mod_qol.h>
#include <dw/model.h>
#include <dw/move.h>
#include <dw/params.h>
#include <dw/partner.h>
#include <dw/rng.h>
#include <dw/script.h>
#include <dw/sound.h>
#include <dw/sound_async.h>
#include <dw/species.h>
#include <dw/types.h>
#include <dw/version.h>
#include <dw/world_object.h>

#include "common.h"

#define EVL_MMD_BUFFER	EVO_MMD_ADDR

typedef struct {
	int16_t timer;
	int16_t primCount;
	int32_t centers;
	int32_t *model;
	int32_t vertices;
	int32_t primitives;
	int16_t centerCount;
	int16_t bone;
} EvlShardSet;

typedef struct {
	int16_t vx;
	int16_t vy;
	int16_t vz;
} EvlModelVertex;

extern int8_t HAS_USED_EVOITEM;
extern int8_t EVL_D_80068938[];
extern EvlParticle EVL_D_80068944[100];
extern int16_t EVL_D_80063F3C[];
extern VECTOR EVL_D_80064D40;
extern char EVL_D_80064D50[];
extern uint16_t EVL_D_80065094[];
extern u_long EVL_D_80065398[];
extern u_long EVL_D_8006569C[];
extern char EVL_D_80065FA0[];
extern char EVL_D_80066274[];
extern EfeFlashBuffer EVL_D_800677B0;
extern int16_t EVL_D_80067994[40];
extern GsRVIEW2 GS_VIEWPOINT;
extern GsRVIEW2 EVL_D_800688E8;
extern int32_t VIEWPORT_DISTANCE;
extern int32_t DRAWING_OFFSET_X;
extern int32_t DRAWING_OFFSET_Y;
extern SVECTOR MAIN_D_801349F8;
extern SVECTOR MAIN_D_80134A00;
extern GsRVIEW2 EVL_D_80068918;
extern int16_t EVL_D_800679E4[];
extern RGB8 MAIN_D_801349E8;
extern SVECTOR MAIN_D_801349EC;
extern int32_t MAIN_D_801349E4;
extern VECTOR EVL_D_80068908;
int32_t getMapSoundId(int32_t mapId);
void EFECreateFlash(void);
void forceUpdateBGM(void);
void fadeoutCLUT1(int32_t level, int16_t *src, int32_t unused);
void fadeoutCLUT2(int32_t fade, char *src, int32_t unused);
void setMapLayerEnabled(int32_t enabled);

void initializeEvolvedPartner(int32_t type, int32_t posX, int32_t posY, int32_t posZ,
                              int32_t rotationX, int32_t rotationY, int32_t rotationZ);
void downloadCLUT1(int16_t *clut);
void downloadCLUT2(char *base);
char *initializeFlashData(char *base);
void addScreenPolyFT3(void *prim, SVECTOR *v0, SVECTOR *v1, SVECTOR *v2);
int32_t addScreenPolyFT4(POLY_FT4 *poly, SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3);
void calculateBoneMatrix(Entity *entity, int32_t boneId, MATRIX *out);
void addTamerLevel(int32_t chance, int32_t amount);
void learnMove(int32_t moveId);
void EVL_brightenDigimonClut(int16_t *clut, Entity *entity, int16_t *dst, int32_t start,
                             int32_t end, int32_t t);
void setDigimonRaised(int32_t type);
int32_t lerp(int32_t start, int32_t end, int32_t tMin, int32_t tMax, int32_t t);
int32_t worldPosToScreenPos(SVECTOR *worldPos, DVECTOR *screenPos);
void EVL_setScratchTop(int32_t size);
void EVL_resetParticles(void);
void EVL_resetSparks(void);
void EVL_storeClutBank1(int32_t buffer);
void EVL_releaseAllParticles(void);
void EVL_tickParticle(int32_t id);
void EVL_storeDigimonClut(int32_t buffer, Entity *entity);
void EVL_storeClutBank0(int32_t buffer);
void EVL_setOtherEntitiesVisible(int32_t restore);
int32_t EVL_spawnParticle(VECTOR *position, RGB8 *color);
void EVL_renderParticle(int32_t id);
int32_t EVL_initShardSets(int32_t base);
void EVL_tickEvoSequence(int32_t instanceId);
void EVL_fadeClutBank0(int16_t *srcClut, void *entity, int16_t *dstClut, int32_t startFrame, int32_t endFrame, int32_t frame);
void EVL_fadeClutBank1(int16_t *srcClut, void *entity, int16_t *dstClut, int32_t startFrame, int32_t endFrame, int32_t frame);
void EVL_updateEvoCamera(Entity *entity, int32_t unused, int32_t frame);
int32_t EVL_buildShardSet(Entity *entity, int32_t objIndex, int32_t bone);
int32_t EVL_spawnSpark(Entity *entity, int32_t bone, int32_t timer);
void EVL_calculateCameraVectors(VECTOR *viewRef, VECTOR *viewPos, Entity *entity, SVECTOR *rotation, int32_t distance, int32_t height);
void EVL_tickShardSet(int32_t id);
void EVL_renderShardSet(int32_t index);
void EVL_renderTriShard(EvlModelVertex *drift, int32_t unused1, int16_t speed, int16_t timer, ModelComponent *model);
void EVL_renderQuadShard(EvlModelVertex *drift, int32_t unused1, int16_t speed, int16_t timer, ModelComponent *model);
/* MOD (fps): render-side random numbers, see dw/mod_fps.h */
int32_t modRenderRand(void);
int32_t modRenderCustomRandom(long min, long max);

void EVL_renderSparkStreak(int32_t id);
void EVL_tickSpark(int32_t id);
void EVL_applyEvolution(Entity *entity, Stats *stats, PartnerPara *para, int16_t digimonId);
void EVL_scaleBaseStats(Stats *stats, int16_t pct, int16_t unused);
void EVL_clampBaseStats(void);
void EVL_renderEvoSequence(void);

static void *evl_functions[] = {
	EVL_clampBaseStats,
	EVL_scaleBaseStats,
	EVL_applyEvolution,
	EVL_initEvoSequence,
#if !VERSION_IS(US)
	EVL_renderSparkStreak,
	EVL_tickSpark,
#else
	EVL_tickSpark,
	EVL_renderSparkStreak,
#endif
	EVL_renderParticle,
	EVL_tickParticle,
	EVL_renderQuadShard,
	EVL_renderTriShard,
	EVL_renderShardSet,
	EVL_tickShardSet,
	EVL_releaseAllParticles,
	EVL_calculateCameraVectors,
	EVL_spawnSpark,
	EVL_buildShardSet,
	EVL_brightenDigimonClut,
	EVL_spawnParticle,
	EVL_updateEvoCamera,
	EVL_setOtherEntitiesVisible,
	EVL_fadeClutBank1,
	EVL_fadeClutBank0,
	EVL_renderEvoSequence,
	EVL_tickEvoSequence,
	EVL_resetSparks,
	EVL_resetParticles,
	EVL_setScratchTop,
	EVL_initShardSets,
	EVL_storeClutBank1,
	EVL_storeClutBank0,
	EVL_storeDigimonClut,
};

int32_t MAIN_D_801349E4 = EVL_MMD_BUFFER;
RGB8 MAIN_D_801349E8 = { 0x0a, 0xff, 0x0a };
/* MOD (scene colour): the one species whose evolution scene draws its floor rings in red. Only the particles' own copy
 * of the colour changes, so nothing is left to restore for the next scene */
#define EVL_RED_SCENE_SPECIES 289
SVECTOR MAIN_D_801349EC = { 0 };
int8_t MAIN_D_801349F4 = 1;
SVECTOR MAIN_D_801349F8 = { 0 };
SVECTOR MAIN_D_80134A00 = { 0 };

int32_t MAIN_D_801351E4;
int32_t MAIN_D_801351E8;
int32_t MAIN_D_801351EC;
SVECTOR MAIN_D_801351F0;
int32_t MAIN_D_801351F8;
int32_t MAIN_D_801351FC;
int32_t MAIN_D_80135200;
int32_t MAIN_D_80135204;
EvlShardSet *MAIN_D_80135208;
int32_t MAIN_D_8013520C;
uint8_t *MAIN_D_80135210;
EvlModelVertex *MAIN_D_80135214;
int16_t MAIN_D_80135218[3];

static void *evl_sbss_order[] = {
	&MAIN_D_80135218,
	&MAIN_D_80135214,
	&MAIN_D_80135210,
	&MAIN_D_8013520C,
	&MAIN_D_80135208,
	&MAIN_D_80135204,
	&MAIN_D_80135200,
	&MAIN_D_801351FC,
	&MAIN_D_801351F8,
	&MAIN_D_801351F0,
	&MAIN_D_801351EC,
	&MAIN_D_801351E8,
	&MAIN_D_801351E4,
};

// clang-format off
int8_t EVL_D_80063EFC[44] = {
	0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
	0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
	0x01, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
	0xff, 0xff, 0x02, 0xff, 0xff, 0xff, 0xff, 0xff,
	0xff, 0xff, 0x03, 0xff, 0xff, 0xff, 0x04, 0xff,
	0x05, 0xff, 0x06, 0x00,
};

int8_t EVL_D_80063F28[18] = {
	0x01, 0x02, 0x03, 0x04, 0x05, 0x04, 0x03, 0x02,
	0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00,
};
// clang-format on

void EVL_storeDigimonClut(int32_t buffer, Entity *entity)
{
	ModelComponent *model;
	TMDModel *tmd;
	RECT rect;

	model = getEntityModelComponent(entity->type, getEntityType(entity));
	tmd = model->modelPtr;
	setRECT(&rect, (model->clutPage & 0x3f) << 4, model->clutPage >> 6, 0x10, 0x18);
	StoreImage(&rect, (u_long *)buffer);

	DrawSync(0);
}

void EVL_storeClutBank0(int32_t buffer)
{
	RECT rect;

	setRECT(&rect, 0, 488, 16, 24);
	StoreImage(&rect, (u_long *)buffer);
	DrawSync(0);
}

void EVL_storeClutBank1(int32_t buffer)
{
	RECT rect;

	setRECT(&rect, 32, 488, 48, 24);
	StoreImage(&rect, (u_long *)buffer);
	DrawSync(0);
}

int32_t EVL_initShardSets(int32_t base)
{
	int32_t i;

	if ((base & 3) != 0) {
		base += 4 - (base & 3L);
	}

	MAIN_D_80135208 = (EvlShardSet *)base;
	base += 0x2d0;
	for (i = 0; i < 30; i++) {
		MAIN_D_80135208[i].timer = -1;
	}

	return base;
}

void EVL_setScratchTop(int32_t size)
{
	if ((size & 3) != 0) {
		size += 4 - (size & 3L);
	}

	MAIN_D_8013520C = size;
}

void EVL_resetParticles(void)
{
	int32_t i;

	for (i = 0; i < 0x64; i++) {
		EVL_D_80068944[i].timer = -1;
	}
}

void EVL_resetSparks(void)
{
	int32_t i;

	for (i = 0; i < 0x10; i++) {
		EVL_D_80068F84[i].bone = -1;
	}
}

/* MOD (evolution cancel): an evolution the hours chose (MOD_EVO_CANCEL, mod_qol.c) can be stopped while the old form
 * is still all there is to see: from the scene's first tick until the silhouette starts to change size (0xcc). The
 * cancel button held fills a ring around its glyph, bottom left, in a second (EVL_CANCEL_TICKS); released, the ring
 * empties twice as fast. Full, the scene freezes and fades to black; in the black everything the scene put up is
 * taken down (shards, sparks, particles, the wireframe, the white palette, the camera, the hidden map), the old
 * form's voice bank is loaded again, and the field fades back in with nothing changed. Main then keeps the evolution
 * from being offered again until the partner has slept. */
#define EVL_CANCEL_TICKS 20
#define EVL_CANCEL_FADE 16
#define EVL_CANCEL_ROW 0xD8 /* the text area's row of the tallies' hint: never on screen together */
extern uint32_t POLLED_INPUT;
extern uint8_t PAUSE_STATE;
extern uint8_t *GENERAL_BUFFER_PTR;
void clearTextSubArea(RECT *rect);
void setTextColor(int32_t color);
int32_t drawStringMode(char *str, int32_t x, int32_t y, int32_t mode);
int32_t loadVLALL(int32_t idx, uint8_t *buffer);
void fadeToBlack(int16_t frames);
void fadeFromBlack(int16_t frames);
extern int16_t FADE_OUT_CURRENT;

static int16_t EVL_cancelW = 0;
static int8_t EVL_cancelHold = 0;
static int8_t EVL_cancelPhase = 0; /* 1 fading out */
static int8_t EVL_cancelShown = 0;

/* the line, into a row of the text area; main draws the button and its ring (modEvoCancelDraw) */
static void EVL_cancelHintDraw(void)
{
	RECT area;

	setRECT(&area, 0, EVL_CANCEL_ROW, 256, 12);
	clearTextSubArea(&area);
	setTextColor(1);
	EVL_cancelW = drawStringMode(MOD_EVO_CANCEL_TEXT, 0, EVL_CANCEL_ROW, 0);
}

/* every part of the model solid again, and the scene's pending loads done */
static void EVL_solidAndLoaded(EvoSequenceData *data)
{
	int32_t i;

	for (i = 0; i < 0x28; i++) {
		PARTNER_WIREFRAME_SUB[i] = 0x10;
	}
	while (data->hasFinishedLoading != 0) {
		tickFileReadQueue(0);
	}
}

/* 1: the scene is held (fading out) or over */
static int32_t EVL_cancelTick(EvoSequenceData *data)
{
	int32_t i;
	Entity *entity = &data->partner->digimonEntity.entity;

	if (EVL_cancelPhase == 0) {
		if (!(MOD_EVO_CANCEL & MOD_EVO_CANCEL_ALLOWED) || PAUSE_STATE != 0 || data->state == 0 || data->state > 2 ||
		    data->timer >= 0xcc) { /* from the black (state 1, the field is gone) until the new form shows */
			EVL_cancelHold = 0;
			EVL_cancelShown = 0;
			return 0;
		}
		if (EVL_cancelShown == 0 || (data->timer & 15) == 0) {
			EVL_cancelHintDraw(); /* a pause's box and the scene's own loads reach the text area: drawn again */
			EVL_cancelShown = 1;
		}
		if (POLLED_INPUT & CANCEL_BUTTON) {
			if (EVL_cancelHold < EVL_CANCEL_TICKS - 1) {
				EVL_cancelHold++;
				return 0;
			}
			EVL_cancelHold = EVL_CANCEL_TICKS;
			EVL_cancelPhase = 1;
			stopSound();
			fadeToBlack(EVL_CANCEL_FADE);
			return 1;
		}
		EVL_cancelHold -= 2;
		if (EVL_cancelHold < 0) {
			EVL_cancelHold = 0;
		}
		return 0;
	}
	if (FADE_OUT_CURRENT <= EVL_CANCEL_FADE) {
		return 1;
	}
	EVL_cancelShown = 0;
	for (i = 0; i < 30; i++) { /* the shard sets and (sixteen) the sparks: removing one that is not there does nothing */
		removeObject(0x604, i);
		MAIN_D_80135208[i].timer = -1;
		removeObject(0x605, i);
	}
	EVL_resetSparks();
	EVL_solidAndLoaded(data);
	PARTNER_WIREFRAME_TOTAL = 0x10;
	EVL_brightenDigimonClut((int16_t *)EVL_D_80065094, entity, EVL_D_800679E4, 0x70, 0x9a, 0x70);
	data->state = 3; /* state 3 gives back the camera, the palettes, the map, the music and the map's sounds */
	EVL_cancelPhase = 2;
	return 0;
}

/* after state 3 ran in the black: no cheer, the old form's voices, and the field fades in */
static void EVL_cancelEnd(EvoSequenceData *data, int32_t instanceId)
{
	Entity *entity = &data->partner->digimonEntity.entity;

	startAnimation(entity, 0);
	isSoundLoaded(0, 8);
	waitForSoundBufferLoading(3);
	loadVLALL(entity->type, GENERAL_BUFFER_PTR); /* the scene loaded the new form's voices */
	waitForSoundBufferLoading(3);
	MOD_EVO_CANCEL = MOD_EVO_CANCEL_HELD;
	fadeFromBlack(EVL_CANCEL_FADE);
	data->timer = -1;
	removeObject(0x80a, instanceId);
}

static void EVL_cancelRender(void)
{
	modEvoCancelDraw(EVL_cancelHold, EVL_CANCEL_TICKS, EVL_cancelW, EVL_CANCEL_ROW);
}

void EVL_tickEvoSequence(int32_t instanceId)
{
	int32_t i;
	int32_t tmp;
	int32_t size;
	int32_t height;
	int32_t bone;
	int32_t obj;
	MATRIX *workm;
	VECTOR colorStart;
	VECTOR colorEnd;
	VECTOR viewRef;
	VECTOR viewPos;
	int32_t alpha;
	int32_t unused[3];
	RGB8 color;
	VECTOR *scale;
	int32_t rRatio;
	int32_t hRatio;
	SVECTOR rot;
	int32_t camSize;
	EvoSequenceData *data;
	PartnerEntity *partner;
	int32_t frame;

	data = &EVO_SEQUENCE_DATA;
	partner = data->partner;
	frame = data->timer;
	if (0) {
		unused[0] = 0;
	}
	if (EVL_cancelTick(data)) { /* MOD (evolution cancel) */
		return;
	}

	if ((partner->digimonEntity.entity.anim.animId == 0xc) &&
	    (partner->digimonEntity.entity.anim.animFrame == partner->digimonEntity.entity.anim.frameCount)) {
		startAnimation(&PARTNER_ENTITY.digimonEntity.entity, 1);
	}

	switch (data->state) {
	case 0:
		if (frame < 0x20) {
			alpha = lerp(0, 0xff, 0, 0x20, frame);
		} else {
			alpha = 0xff;
		}
		fadeoutCLUT1(alpha, EVL_D_80063F3C, 0);
		fadeoutCLUT2(alpha, EVL_D_80064D50, 0);
		if ((frame & 1) == 0) {
			EVL_fadeClutBank0((int16_t *)EVL_D_80065398, partner, EVL_D_800679E4, 0, 0x20, data->timer);
		} else {
			EVL_fadeClutBank1((int16_t *)EVL_D_8006569C, partner, EVL_D_800679E4, 0, 0x20, data->timer);
		}
		if (data->timer < 0x20) {
			break;
		}
		data->state = 1;
		EVL_setOtherEntitiesVisible(0);
		setMapLayerEnabled(0);
		EVL_D_800688E8 = GS_VIEWPOINT;
		MAIN_D_801351E4 = DRAWING_OFFSET_X;
		MAIN_D_801351E8 = DRAWING_OFFSET_Y;
		MAIN_D_801351EC = VIEWPORT_DISTANCE;
		EVL_D_80068908 = ENTITY_TABLE[1]->posData->location;
		MAIN_D_801351F0 = ENTITY_TABLE[1]->posData->rotation;
		loadMMDAsync(data->digimonId, 3, MAIN_D_801349E4, &data->modelData, (uint8_t *)&data->hasFinishedLoading);
		break;
	case 1:
		EVL_updateEvoCamera(&partner->digimonEntity.entity, 0, data->timer);
		if (data->timer != 0x6a) {
			break;
		}
		data->state = 2;
		playSound2(8, 1);
		playSound2(8, 0);
		startAnimation(&PARTNER_ENTITY.digimonEntity.entity, 0xc);
		goto shards;
	case 2:
		if (EVL_D_80063F28[frame % 18] != 0) {
			color = MAIN_D_801349E8;
			color.g = lerp(0x32, 0xe6, 1, 5, EVL_D_80063F28[frame % 18]);
			if (data->digimonId == EVL_RED_SCENE_SPECIES) { /* MOD (scene colour): the floor's rings red, not green */
				color.r = color.g;
				color.g = 0x0a;
			}
			EVL_spawnParticle(&EVL_D_80064D40, &color);
		}
		if ((data->timer >= 0x70) && (data->timer < 0xcdL)) {
			EVL_brightenDigimonClut((int16_t *)EVL_D_80065094, &partner->digimonEntity.entity, EVL_D_800679E4, 0x70, 0x9a, data->timer);
		}
		if ((data->timer >= 0x70) && (data->timer < 0x9bL)) {
			tmp = EVL_D_80063EFC[data->timer - 0x70L];
			if (tmp >= 0) {
shards:
				if (data->unk_0x8 < DIGI_PARA(partner->digimonEntity.entity.type).boneCount - 1) {
					bone = EVL_D_80067994[data->unk_0x8++];
					obj = getDigimonSkeleton(partner->digimonEntity.entity.type)[bone].objIndex; /* MOD (species) */
					if (obj == -1) {
						goto shards;
					}
					playSound2(8, (rand() % 3) + 2);
					EVL_buildShardSet(&partner->digimonEntity.entity, obj, bone);
					PARTNER_WIREFRAME_SUB[bone] = 0;
					EVL_spawnSpark(&partner->digimonEntity.entity, (int16_t)bone, (int16_t)(0x11c - data->timer));
					workm = &partner->digimonEntity.entity.posData[bone].posMatrix.workm;
					*EFE_DATA_STACK++ = 1;
					*EFE_DATA_STACK++ = (int32_t)workm->t;
					*EFE_DATA_STACK++ = -1;
					*EFE_DATA_STACK++ = 0xa;
					*EFE_DATA_STACK++ = 0;
					*EFE_DATA_STACK++ = 0x333;
					colorStart.vx = colorStart.vy = colorStart.vz = 0x96;
					colorEnd.vx = colorEnd.vy = colorEnd.vz = 0x14;
					*EFE_DATA_STACK++ = (int32_t)&colorStart;
					*EFE_DATA_STACK++ = (int32_t)&colorEnd;
					EFECreateFlash();
				}
			}
		} else if ((int32_t)*(uint8_t **)&data->timer >= 0x9b) {
			if ((int32_t)*(uint8_t **)&data->timer < 0x11c) {
				goto shards;
			}
		}
		if ((int32_t)*(uint8_t **)&data->timer < 0xcc) {
			tmp = DIGI_PARA(partner->digimonEntity.entity.type).radius;
			size = DIGI_PARA(partner->digimonEntity.entity.type).height;
			height = DIGI_PARA(partner->digimonEntity.entity.type).height;
		} else if (((int32_t)*(uint8_t **)&data->timer >= 0xcc) && ((int32_t)*(uint8_t **)&data->timer < 0x108)) {
			scale = &partner->digimonEntity.entity.posData->scale;
			rRatio = (DIGI_PARA(data->digimonId).radius << 12) / DIGI_PARA(partner->digimonEntity.entity.type).radius;
			hRatio = (DIGI_PARA(data->digimonId).height << 12) / DIGI_PARA(partner->digimonEntity.entity.type).height;
			scale->vx = lerp(0x1000, rRatio, 0xcc, 0x108, data->timer);
			scale->vy = lerp(0x1000, hRatio, 0xcc, 0x108, data->timer);
			scale->vz = scale->vx;
			tmp = lerp(DIGI_PARA(partner->digimonEntity.entity.type).radius, DIGI_PARA(data->digimonId).radius, 0xcc, 0x108, data->timer);
			size = lerp(DIGI_PARA(partner->digimonEntity.entity.type).height, DIGI_PARA(data->digimonId).height, 0xcc, 0x108, data->timer);
			height = lerp(DIGI_PARA(partner->digimonEntity.entity.type).height, DIGI_PARA(data->digimonId).height, 0xcc, 0x108, data->timer);
		} else if ((int32_t)*(uint8_t **)&data->timer >= 0x108) {
			tmp = DIGI_PARA(data->digimonId).radius;
			size = DIGI_PARA(data->digimonId).height;
			height = DIGI_PARA(data->digimonId).height;
		}
		if (data->timer >= 0xa5) {
			if (data->timer >= 0xc3) {
				MAIN_D_801351F8 += 0x16;
			} else {
				MAIN_D_801351F8 += lerp(0, 0x16, 0xa4, 0xc2, (int32_t)*(uint8_t **)&data->timer);
			}
			rot = MAIN_D_801349EC;
			rot.vy = MAIN_D_801351F8 + partner->digimonEntity.entity.posData->rotation.vy;
			if (tmp < size) {
				camSize = size;
			} else {
				camSize = tmp;
			}
			camSize = (camSize * 5) + 0x4b0;
			EVL_calculateCameraVectors(&viewRef, &viewPos, &partner->digimonEntity.entity, &rot, camSize, height);
			GS_VIEWPOINT.vrx = viewRef.vx;
			GS_VIEWPOINT.vry = viewRef.vy;
			GS_VIEWPOINT.vrz = viewRef.vz;
			GS_VIEWPOINT.vpx = viewPos.vx;
			GS_VIEWPOINT.vpy = viewPos.vy;
			GS_VIEWPOINT.vpz = viewPos.vz;
		}
		if (frame == 0xd6) {
			stopSound();
			playSound(8, 5);
		}
		if ((frame >= 0xd7) && (frame < 0x11c) && ((frame & 1) == 0)) {
			workm = &partner->digimonEntity.entity.posData[1].posMatrix.workm;
			*EFE_DATA_STACK++ = 0;
			*EFE_DATA_STACK++ = (int32_t)workm->t;
			tmp = lerp(5, 1, 0xd6, 0x11c, frame);
			if ((frame & tmp) == 0) {
				*EFE_DATA_STACK++ = 0x21;
			} else {
				*EFE_DATA_STACK++ = 0xfa0;
			}
			*EFE_DATA_STACK++ = 0xa;
			*EFE_DATA_STACK++ = 0;
			tmp = lerp(0x333, 0x4800, 0xd6, 0x11c, frame);
			*EFE_DATA_STACK++ = tmp;
			tmp = lerp(0x32, 0x78, 0xd6, 0x11c, frame);
			colorStart.vx = tmp + (rand() % 100);
			colorStart.vy = tmp + (rand() % 100);
			colorStart.vz = tmp + (rand() % 100);
			colorEnd.vx = colorEnd.vy = colorEnd.vz = 0x14;
			*EFE_DATA_STACK++ = (int32_t)&colorStart;
			*EFE_DATA_STACK++ = (int32_t)&colorEnd;
			EFECreateFlash();
		}
		if (frame == 0x11c) {
			EVL_solidAndLoaded(data); /* MOD (evolution cancel): shared with the cancel */
			MOD_EVO_CANCEL = 0; /* MOD (evolution cancel): evolved, nothing to cancel or to hold (was in main) */
			PARTNER_WIREFRAME_TOTAL = 0;
			EVL_applyEvolution(ENTITY_TABLE[1], &PARTNER_ENTITY.digimonEntity.stats, data->para, data->evoTarget);
			waitForSoundBufferLoading(3);
			partner = (PartnerEntity *)((uint32_t)&PARTNER_ENTITY);
			data->partner = partner;
			startAnimation(&PARTNER_ENTITY.digimonEntity.entity, 0);
		}
		if ((frame >= 0x126) && (frame < 0x14f)) {
			PARTNER_WIREFRAME_TOTAL = lerp(0, 0x10, 0x126, 0x14e, frame);
		}
		if (frame < 0x162) {
			break;
		}
		data->state = 3;
		PARTNER_WIREFRAME_TOTAL = 0x10;
		EVL_D_80068918 = GS_VIEWPOINT;
		MAIN_D_801351FC = DRAWING_OFFSET_X;
		MAIN_D_80135200 = DRAWING_OFFSET_Y;
		MAIN_D_80135204 = VIEWPORT_DISTANCE;
		GS_VIEWPOINT = EVL_D_800688E8;
		DRAWING_OFFSET_X = MAIN_D_801351E4;
		DRAWING_OFFSET_Y = MAIN_D_801351E8;
		VIEWPORT_DISTANCE = MAIN_D_801351EC;
		break;
	case 3:
		data->state = 4;
		GS_VIEWPOINT = EVL_D_800688E8;
		DRAWING_OFFSET_X = MAIN_D_801351E4;
		DRAWING_OFFSET_Y = MAIN_D_801351E8;
		VIEWPORT_DISTANCE = MAIN_D_801351EC;
		fadeoutCLUT1(0, EVL_D_80063F3C, 0);
		fadeoutCLUT2(0, EVL_D_80064D50, 0);
		/* MOD: restored in place from each snapshot (frame 0 writes back the same values), not through EVL_D_800679E4:
		 * LoadImage only queues its address while the GPU still draws the last frame, so bank 1's values overwrote the
		 * shared buffer before bank 0's upload read it (the tamer took bank 1's first rows, zeros where no NPC is loaded:
		 * invisible until a reset), and after a cancel bank 0's overwrote the partner's brightened palette */
		EVL_fadeClutBank0((int16_t *)EVL_D_80065398, partner, (int16_t *)EVL_D_80065398, 0, 1, 0);
		EVL_fadeClutBank1((int16_t *)EVL_D_8006569C, partner, (int16_t *)EVL_D_8006569C, 0, 1, 0);
		EVL_setOtherEntitiesVisible(1);
		setMapLayerEnabled(1);
		forceUpdateBGM();
		startAnimation(&PARTNER_ENTITY.digimonEntity.entity, 0xb);
		EVL_releaseAllParticles();
		loadMapSounds2(getMapSoundId(CURRENT_SCREEN));
		break;
	case 4:
		if (partner->digimonEntity.entity.anim.animFrame == partner->digimonEntity.entity.anim.frameCount) {
			isSoundLoaded(0, 8);
			data->timer = -1;
			removeObject(0x80a, instanceId);
			return;
		}
		break;
	}

	if (EVL_cancelPhase == 2) { /* MOD (evolution cancel) */
		EVL_cancelEnd(data, instanceId);
		return;
	}
	data->timer += 1;
}

void EVL_renderEvoSequence(void)
{
	if (EVL_cancelShown) { /* MOD (evolution cancel) */
		EVL_cancelRender();
	}
}

void EVL_fadeClutBank0(int16_t *srcClut, void *entity, int16_t *dstClut, int32_t startFrame, int32_t endFrame, int32_t frame)
{
	RECT rect;
	int32_t i;
	int16_t r;
	int16_t g;
	int16_t b;
	int16_t stp;
	int16_t noiseR;
	int16_t noiseG;
	int16_t noiseB;
	int16_t *src;
	int16_t *dst;

	src = srcClut;
	dst = dstClut;
	noiseR = rand() % 100;
	noiseG = rand() % 100;
	noiseB = rand() % 100;
	for (i = 0; i < 384; i++) {
		r = *src & 0x1f;
		g = (*src >> 5) & 0x1f;
		b = (*src >> 10) & 0x1f;
		stp = (*src++ >> 15) & 0x1;

		if (frame != startFrame) {
			stp = 1;
		}
		r = (int16_t)r * (endFrame - frame) / (endFrame - startFrame);
		g = (int16_t)g * (endFrame - frame) / (endFrame - startFrame);
		b = (int16_t)b * (endFrame - frame) / (endFrame - startFrame);

		*dst = r;
		*dst += g << 5;
		*dst += b << 10;
		*dst++ += stp << 15;
	}

	setRECT(&rect, 0, 488, 16, 24);
	LoadImage(&rect, (u_long *)dstClut);
}

void EVL_fadeClutBank1(int16_t *srcClut, void *entity, int16_t *dstClut, int32_t startFrame, int32_t endFrame, int32_t frame)
{
	RECT rect;
	int32_t i;
	int16_t r;
	int16_t g;
	int16_t b;
	int16_t stp;
	int16_t noiseR;
	int16_t noiseG;
	int16_t noiseB;
	int16_t *src;
	int16_t *dst;

	src = srcClut;
	dst = dstClut;
	noiseR = rand() % 100;
	noiseG = rand() % 100;
	noiseB = rand() % 100;
	for (i = 0; i < 1152; i++) {
		r = *src & 0x1f;
		g = (*src >> 5) & 0x1f;
		b = (*src >> 10) & 0x1f;
		stp = (*src++ >> 15) & 0x1;

		if (frame != startFrame) {
			stp = 1;
		}
		r = (int16_t)r * (endFrame - frame) / (endFrame - startFrame);
		g = (int16_t)g * (endFrame - frame) / (endFrame - startFrame);
		b = (int16_t)b * (endFrame - frame) / (endFrame - startFrame);

		*dst = r;
		*dst += g << 5;
		*dst += b << 10;
		*dst++ += stp << 15;
	}

	setRECT(&rect, 32, 488, 48, 24);
	LoadImage(&rect, (u_long *)dstClut);
}

void EVL_setOtherEntitiesVisible(int32_t restore)
{
	int32_t i;

	MAIN_D_801349F4 = restore;
	if (restore == 0) {
		for (i = 0; i < ENTITY_MAX; i++) {
			if ((ENTITY_TABLE[i] != (Entity *)&PARTNER_ENTITY) && (ENTITY_TABLE[i]->isOnMap != 0)) {
				ENTITY_TABLE[i]->isOnMap = 0;
				EVL_D_80068938[i] = 1;
			} else {
				EVL_D_80068938[i] = 0;
			}
		}
	} else {
		for (i = 0; i < ENTITY_MAX; i++) {
			if (ENTITY_TABLE[i] != (Entity *)&PARTNER_ENTITY) {
				ENTITY_TABLE[i]->isOnMap = EVL_D_80068938[i];
			}
		}
	}
}

void EVL_updateEvoCamera(Entity *entity, int32_t unused, int32_t frame)
{
	VECTOR viewRef;
	VECTOR viewPos;

	if (frame >= 0x11c) {
		return;
	}

	if ((frame >= 0x20) && (frame < 0x61)) {
		int32_t t;
		int32_t start;
		int32_t mid;
		int32_t end;
		SVECTOR pos;
		DVECTOR screen;
		SVECTOR rot;
		int32_t size;

		start = 0x20;
		mid = 0x40;
		end = 0x60;
		pos.vx = entity->posData->location.vx;
		pos.vy = entity->posData->location.vy;
		pos.vz = entity->posData->location.vz;
		worldPosToScreenPos(&pos, &screen);
		MAIN_D_801351F8 = 0x638;
		rot = MAIN_D_801349F8;
		rot.vy = MAIN_D_801351F8 + entity->posData->rotation.vy;
		if (DIGI_PARA(entity->type).height < DIGI_PARA(entity->type).radius) {
			size = DIGI_PARA(entity->type).radius;
		} else {
			size = DIGI_PARA(entity->type).height;
		}
		size = (size * 5) + 0x4b0;
		EVL_calculateCameraVectors(&viewRef, &viewPos, entity, &rot, size, DIGI_PARA(entity->type).height);
		if (frame <= mid) {
			GS_VIEWPOINT.vrx = lerp(EVL_D_800688E8.vrx, viewRef.vx, start, mid, frame);
			GS_VIEWPOINT.vry = lerp(EVL_D_800688E8.vry, viewRef.vy, start, mid, frame);
			GS_VIEWPOINT.vrz = lerp(EVL_D_800688E8.vrz, viewRef.vz, start, mid, frame);
			GS_VIEWPOINT.rz = 0;
			DRAWING_OFFSET_X = lerp(MAIN_D_801351E4, MOD_SCREEN_HALF, start, mid, frame);
			DRAWING_OFFSET_Y = lerp(MAIN_D_801351E8, 0x78, start, mid, frame);
		} else if (frame <= end) {
			GS_VIEWPOINT.vpx = lerp(EVL_D_800688E8.vpx, viewPos.vx, mid, end, frame);
			GS_VIEWPOINT.vpy = lerp(EVL_D_800688E8.vpy, viewPos.vy, mid, end, frame);
			GS_VIEWPOINT.vpz = lerp(EVL_D_800688E8.vpz, viewPos.vz, mid, end, frame);
			t = lerp(0, 0x14, 0, 0xc8, DIGI_PARA(entity->type).height);
			DRAWING_OFFSET_Y = lerp(0x78, t + 0x78, mid, end, frame);
			VIEWPORT_DISTANCE = lerp(MAIN_D_801351EC, 0x3e8, mid, end, frame);
		}
	}

	if (frame >= 0x61) {
		SVECTOR rot;
		int32_t size;

		MAIN_D_801351F8 += 0x16;
		rot = MAIN_D_80134A00;
		rot.vy = MAIN_D_801351F8 + entity->posData->rotation.vy;
		if (DIGI_PARA(entity->type).height < DIGI_PARA(entity->type).radius) {
			size = DIGI_PARA(entity->type).radius;
		} else {
			size = DIGI_PARA(entity->type).height;
		}
		size = (size * 5) + 0x4b0;
		EVL_calculateCameraVectors(&viewRef, &viewPos, entity, &rot, size, DIGI_PARA(entity->type).height);
		GS_VIEWPOINT.vrx = viewRef.vx;
		GS_VIEWPOINT.vry = viewRef.vy;
		GS_VIEWPOINT.vrz = viewRef.vz;
		GS_VIEWPOINT.vpx = viewPos.vx;
		GS_VIEWPOINT.vpy = viewPos.vy;
		GS_VIEWPOINT.vpz = viewPos.vz;
	}
}

int32_t EVL_spawnParticle(VECTOR *position, RGB8 *color)
{
	EvlParticle *e;
	int32_t i;

	e = EVL_D_80068944;
	for (i = 0; i < 100; i++) {
		if (e->timer < 0) {
			break;
		}
		e++;
	}

	if (i == 100) {
		return -1;
	}

	e->timer = 0;
	copyVector(&e->pos, position);
	e->r = color->r;
	e->g = color->g;
	e->b = color->b;
	addObject(0x607, i, EVL_tickParticle, EVL_renderParticle);

	return i;
}

// clang-format off
int32_t EVL_spawnSpark(entity, bone, timer)
	Entity *entity;
	int16_t bone;
	int16_t timer;
// clang-format on
{
	int32_t i;
	EvlSpark *spark;

	for (i = 0; i < 16; i++) {
		if (EVL_D_80068F84[i].bone == -1) {
			break;
		}
	}

	if (i == 16) {
		return -1;
	}

	spark = &EVL_D_80068F84[i];
	spark->bone = bone;
	spark->entity = entity;
	spark->timer = timer;
	addObject(0x605, i, EVL_tickSpark, EVL_renderSparkStreak);

	return i;
}

void EVL_calculateCameraVectors(VECTOR *viewRef, VECTOR *viewPos, Entity *entity, SVECTOR *rotation, int32_t distance, int32_t height)
{
	MATRIX m1;
	MATRIX m2;
	VECTOR v;

	calculateBoneMatrix(entity, 0, &m1);
	viewRef->vx = m1.t[0];
	viewRef->vy = m1.t[1] - (height / 2);
	viewRef->vz = m1.t[2];
	RotMatrixZYX(rotation, &m2);
	v.vx = 0;
	v.vy = 0;
	v.vz = distance;
	ApplyMatrixLV(&m2, &v, viewPos);
	viewPos->vx += viewRef->vx;
	viewPos->vy += viewRef->vy - 0x190 - (height * 2);
	viewPos->vz += viewRef->vz;
}

void EVL_releaseAllParticles(void)
{
	int32_t i;
	EvlParticle *p;

	p = EVL_D_80068944;
	for (i = 0; i < 100; i++) {
		if (p->timer >= 0) {
			removeObject(0x607, i);
			p->timer = -1;
		}
		p++;
	}
}

void EVL_tickShardSet(int32_t id)
{
	int16_t *p;

	p = &MAIN_D_80135208[id].timer;
	if (*p >= 0x1f) {
		removeObject(0x604, id);
		*p = -1;
	} else {
		*p += 1;
	}
}

void EVL_renderShardSet(int32_t index)
{
	ModelComponent *model;
	EvlShardSet *entry;
	int32_t shards;
	int32_t count;

	entry = &MAIN_D_80135208[index];
	shards = entry->centers;
	model = getEntityModelComponent(entry->model[0], 3);
	count = entry->centerCount;
	MAIN_D_80135210 = (uint8_t *)entry->primitives;
	MAIN_D_80135214 = (EvlModelVertex *)entry->vertices;
	MAIN_D_80135218[0] = ((((31 - entry->timer) * 74) / 30) + 54);
	MAIN_D_80135218[1] = MAIN_D_80135218[0];
	MAIN_D_80135218[2] = MAIN_D_80135218[0];

	while (count-- > 0) {
		if ((((int8_t *)MAIN_D_80135210)[3] == 0x34) || (((int8_t *)MAIN_D_80135210)[3] == 0x36)) {
			EVL_renderTriShard((EvlModelVertex *)shards, 0, 60, entry->timer, model);
			shards += 6;
			MAIN_D_80135210 += 0x1c;
		} else if ((((int8_t *)MAIN_D_80135210)[3] == 0x3c) || (((int8_t *)MAIN_D_80135210)[3] == 0x3e)) {
			EVL_renderQuadShard((EvlModelVertex *)shards, 0, 60, entry->timer, model);
			shards += 6;
			MAIN_D_80135210 += 0x24;
		}
	}
}

void EVL_renderTriShard(EvlModelVertex *drift, int32_t unused1, int16_t speed, int16_t timer, ModelComponent *model)
{
	SVECTOR a;
	SVECTOR b;
	SVECTOR c;
	POLY_FT3 *prim;
	EvlModelVertex *v;
	TMD_P_TG3 *tri;
	SVECTOR offset;

	tri = (TMD_P_TG3 *)MAIN_D_80135210;
	prim = (POLY_FT3 *)GsGetWorkBase();
	SetPolyFT3(prim);
	SetSemiTrans(prim, 1);
	setRGB0(prim, MAIN_D_80135218[0], MAIN_D_80135218[1], MAIN_D_80135218[2]);
	prim->tpage = model->pixelPage;
	prim->clut = tri->clut;
	setUV3(prim, tri->tu0, tri->tv0, tri->tu1, tri->tv1, tri->tu2, tri->tv2);

	offset.vx = drift->vx * timer / speed;
	offset.vy = drift->vy * timer / speed;
	offset.vz = drift->vz * timer / speed;

	v = &MAIN_D_80135214[tri->v0];
	a.vx = v->vx + offset.vx;
	a.vy = v->vy + offset.vy;
	a.vz = v->vz + offset.vz;
	v = &MAIN_D_80135214[tri->v1];
	b.vx = v->vx + offset.vx;
	b.vy = v->vy + offset.vy;
	b.vz = v->vz + offset.vz;
	v = &MAIN_D_80135214[tri->v2];
	c.vx = v->vx + offset.vx;
	c.vy = v->vy + offset.vy;
	c.vz = v->vz + offset.vz;
	prim->code |= 2;
	addScreenPolyFT3(prim, &a, &b, &c);
}

void EVL_brightenDigimonClut(int16_t *clut, Entity *entity, int16_t *dst, int32_t start, int32_t end, int32_t t)
{
	ModelComponent *model;
	TMDModel *tmd;
	RECT rect;
	int16_t red;
	int16_t green;
	int16_t blue;
	int16_t stp;
	int16_t redFactor;
	int16_t greenFactor;
	int16_t blueFactor;
	int16_t *src;
	int32_t i;

	model = getEntityModelComponent(entity->type, getEntityType(entity));
	tmd = model->modelPtr;
	src = clut;
	if (t > end) {
		t = end;
	}

	redFactor = rand() % 100;
	greenFactor = rand() % 100;
	blueFactor = rand() % 100;
	for (i = 0; i < 0x180; i++) {
		red = *src & 0x1f;
		green = (*src >> 5) & 0x1f;
		blue = (*src >> 10) & 0x1f;
		stp = (*src++ >> 15) & 1;
		if (red || green || blue) {
			if (t != start) {
				stp = 1;
			}

			red += redFactor * (((0x1f - red) * (t - start)) / (end - start)) / 100;
			green += greenFactor * (((0x1f - green) * (t - start)) / (end - start)) / 100;
			blue += blueFactor * (((0x1f - blue) * (t - start)) / (end - start)) / 100;
		}

		dst[i] = red;
		dst[i] += green << 5;
		dst[i] += blue << 10;
		dst[i] += stp << 15;
	}

	setRECT(&rect, (model->clutPage & 0x3f) << 4, model->clutPage >> 6, 0x10, 0x18);
	LoadImage(&rect, (u_long *)dst);
}

int32_t EVL_buildShardSet(Entity *entity, int32_t objIndex, int32_t bone)
{
	ModelComponent *model;
	TMDModel *tmd;
	TMDModel *header;
	struct TMD_STRUCT *objects;
	int32_t outStart;
	SVECTOR tmp;
	MATRIX m1;
	int32_t slot;
	SVECTOR *src;
	int32_t i;
	MATRIX m2;
	int32_t prim;
	int32_t j;
	SVECTOR *va;
	SVECTOR *vb;
	SVECTOR *vc;
	SVECTOR *vd;
	SVECTOR p0;
	SVECTOR p1;
	SVECTOR p2;
	SVECTOR p3;
	SVECTOR center;
	int32_t tri;
	int32_t quad;
	struct TMD_STRUCT *obj;
	int32_t out;
	EvlShardSet *entry;

	out = MAIN_D_8013520C;
	model = getEntityModelComponent(entity->type, 3);
	tmd = model->modelPtr;
	header = tmd;
	objects = (struct TMD_STRUCT *)((uint32_t)header + 12);
	obj = &objects[objIndex];

	for (slot = 0; slot < 30; slot++) {
		if (MAIN_D_80135208[slot].timer < 0) {
			break;
		}
	}
	if (slot == 30) {
		return -1;
	}
	/*
	 * MOD (integration): the shard sets of every bone are written one after
	 * the other into one scratch array (EVL_D_80066274, 5436 bytes) that the
	 * original partners never fill. A partner with a big mesh evolving away
	 * (Machinedramon's boss model, the imported species) ran past it into
	 * the bone order, particles and sparks, and a shard world object was
	 * left with its tick in the unloaded overlay (crash at the next battle).
	 * A bone whose shards do not fit gets none (its wireframe still fades).
	 * MOD: the array is now EVL_SHARD_SCRATCH_SIZE (dw/evl.h); the check
	 * stays as a safety net (tools/species.py checks every species).
	 */
	if (out + (int32_t)(obj->vern + obj->primn) * (int32_t)sizeof(EvlModelVertex) >
	    (int32_t)EVL_D_80066274 + EVL_SHARD_SCRATCH_SIZE) {
		return -1;
	}

	calculateBoneMatrix(entity, bone, &m1);
	outStart = out;
	src = (SVECTOR *)obj->vertop;
	calculateBoneMatrix(entity, bone, &m2);
	for (i = 0; (uint32_t)i < obj->vern; i++) {
		ApplyMatrixSV(&m2, src++, &tmp);
		((EvlModelVertex *)out)->vx = tmp.vx + m2.t[0];
		((EvlModelVertex *)out)->vy = tmp.vy + m2.t[1];
		((EvlModelVertex *)out)->vz = tmp.vz + m2.t[2];
		out += sizeof(EvlModelVertex);
	}

	entry = &MAIN_D_80135208[slot];
	entry->timer = 0;
	entry->primCount = obj->primn;
	entry->centers = out;
	entry->model = (int32_t *)entity;
	entry->bone = bone;
	entry->vertices = outStart;
	entry->primitives = (int32_t)obj->primtop;
	entry->centerCount = obj->primn;
	addObject(0x604, slot, EVL_tickShardSet, EVL_renderShardSet);

	prim = (int32_t)obj->primtop;
	for (j = 0; (uint32_t)j < obj->primn; j++) {
		switch (((int8_t *)prim)[3]) {
		case 0x34:
		case 0x36:
			tri = prim;
			va = &((SVECTOR *)obj->nortop)[((TMD_P_TG3 *)tri)->n0];
			vb = &((SVECTOR *)obj->nortop)[((TMD_P_TG3 *)tri)->n1];
			vc = &((SVECTOR *)obj->nortop)[((TMD_P_TG3 *)tri)->n2];
			ApplyMatrixSV(&m1, va, &p0);
			ApplyMatrixSV(&m1, vb, &p1);
			ApplyMatrixSV(&m1, vc, &p2);
			center.vx = (p0.vx + p1.vx + p2.vx) / 3;
			center.vy = (p0.vy + p1.vy + p2.vy) / 3;
			center.vz = (p0.vz + p1.vz + p2.vz) / 3;
			((EvlModelVertex *)out)->vx = center.vx;
			((EvlModelVertex *)out)->vy = center.vy;
			((EvlModelVertex *)out)->vz = center.vz;
			out += sizeof(EvlModelVertex);
			prim += sizeof(TMD_P_TG3);
			break;
		case 0x3c:
		case 0x3e:
			quad = prim;
			va = &((SVECTOR *)obj->nortop)[((TMD_P_TG4 *)quad)->n0];
			vb = &((SVECTOR *)obj->nortop)[((TMD_P_TG4 *)quad)->n1];
			vc = &((SVECTOR *)obj->nortop)[((TMD_P_TG4 *)quad)->n2];
			vd = &((SVECTOR *)obj->nortop)[((TMD_P_TG4 *)quad)->n3];
			ApplyMatrixSV(&m1, va, &p0);
			ApplyMatrixSV(&m1, vb, &p1);
			ApplyMatrixSV(&m1, vc, &p2);
			ApplyMatrixSV(&m1, vd, &p3);
			center.vx = (p0.vx + p1.vx + p2.vx) / 3;
			center.vy = (p0.vy + p1.vy + p2.vy) / 3;
			center.vz = (p0.vz + p1.vz + p2.vz) / 3;
			((EvlModelVertex *)out)->vx = center.vx;
			((EvlModelVertex *)out)->vy = center.vy;
			((EvlModelVertex *)out)->vz = center.vz;
			out += sizeof(EvlModelVertex);
			prim += sizeof(TMD_P_TG4);
			break;
		}
	}

	MAIN_D_8013520C = out;
	return slot;
}

void EVL_renderQuadShard(EvlModelVertex *drift, int32_t unused1, int16_t speed, int16_t timer, ModelComponent *model)
{
	SVECTOR a;
	SVECTOR b;
	SVECTOR c;
	SVECTOR d;
	POLY_FT4 *prim;
	TMD_P_TG4 *tri;
	EvlModelVertex *v;
	SVECTOR offset;

	tri = (TMD_P_TG4 *)MAIN_D_80135210;
	prim = (POLY_FT4 *)GsGetWorkBase();
	SetPolyFT4(prim);
	SetSemiTrans(prim, 1);
	setRGB0(prim, MAIN_D_80135218[0], MAIN_D_80135218[1], MAIN_D_80135218[2]);
	prim->tpage = model->pixelPage;
	prim->clut = tri->clut;
	setUV4(prim, tri->tu0, tri->tv0, tri->tu1, tri->tv1, tri->tu2, tri->tv2, tri->tu3,
	       tri->tv3);

	offset.vx = drift->vx * timer / speed;
	offset.vy = drift->vy * timer / speed;
	offset.vz = drift->vz * timer / speed;

	v = &MAIN_D_80135214[tri->v0];
	a.vx = v->vx + offset.vx;
	a.vy = v->vy + offset.vy;
	a.vz = v->vz + offset.vz;
	v = &MAIN_D_80135214[tri->v1];
	b.vx = v->vx + offset.vx;
	b.vy = v->vy + offset.vy;
	b.vz = v->vz + offset.vz;
	v = &MAIN_D_80135214[tri->v2];
	c.vx = v->vx + offset.vx;
	c.vy = v->vy + offset.vy;
	c.vz = v->vz + offset.vz;
	v = &MAIN_D_80135214[tri->v3];
	d.vx = v->vx + offset.vx;
	d.vy = v->vy + offset.vy;
	d.vz = v->vz + offset.vz;
	prim->code |= 2;
	addScreenPolyFT4(prim, &a, &b, &c, &d);
}

void EVL_tickParticle(int32_t id)
{
	int32_t *p;

	p = &EVL_D_80068944[id].timer;
	if (*p >= 0x56) {
		removeObject(0x607, id);
		*p = -1;
	} else {
		*p += 1;
	}
}

void EVL_renderParticle(int32_t id)
{
	int32_t size;
	SVECTOR corners[4];
	DVECTOR screen[4];
	int32_t depth[4];
	EvlParticle *e;
	LINE_F2 *prim;
	int32_t i;

	e = &EVL_D_80068944[id];
	size = lerp(8, 0x9c4, 0, 0x56, e->timer);
	corners[0].vx = e->pos.vx + size;
	corners[0].vz = e->pos.vz + size;
	corners[1].vx = e->pos.vx + size;
	corners[1].vz = e->pos.vz - size;
	corners[2].vx = e->pos.vx - size;
	corners[2].vz = e->pos.vz - size;
	corners[3].vx = e->pos.vx - size;
	corners[3].vz = e->pos.vz + size;
	corners[0].vy = corners[1].vy = corners[2].vy = corners[3].vy = e->pos.vy;

	for (i = 0; i < 4; i++) {
		depth[i] = worldPosToScreenPos(&corners[i], &screen[i]) >> 4;
	}

	prim = (LINE_F2 *)GsGetWorkBase();
	for (i = 0; i < 4; i++) {
		if ((depth[i] > 0x20) && (depth[i] < 0x1000L)) {
			if ((depth[(i + 1) % 4] > 0x20) && (depth[(i + 1) % 4] < 0x1000L)) {
				SetLineF2(prim);
				prim->r0 = lerp(e->r, 0, 0, 0x56, e->timer);
				prim->g0 = lerp(e->g, 0, 0, 0x56, e->timer);
				prim->b0 = lerp(e->b, 0, 0, 0x56, e->timer);
				prim->x0 = screen[i].vx;
				prim->y0 = screen[i].vy;
				prim->x1 = screen[(i + 1) % 4].vx;
				prim->y1 = screen[(i + 1) % 4].vy;
				AddPrim(ACTIVE_ORDERING_TABLE->org + 0xfa1, prim++);
			}
		}
	}

	GsSetWorkBase((PACKET *)prim);
}

void EVL_renderSparkStreak(int32_t id)
{
	MATRIX m;
	SVECTOR a;
	SVECTOR b;
	SVECTOR c;
	POLY_FT3 *prim;
	EvlSpark *e;
	int32_t lenSq;
	int32_t scale;

	e = &EVL_D_80068F84[id];
	calculateBoneMatrix(e->entity, e->bone, &m);
	a.vx = m.t[0];
	a.vy = m.t[1];
	a.vz = m.t[2];
	calculateBoneMatrix(e->entity, 1, &m);
	b.vx = a.vx - m.t[0];
	b.vy = a.vy - m.t[1];
	b.vz = a.vz - m.t[2];
	a.vx = m.t[0];
	a.vy = m.t[1];
	a.vz = m.t[2];
	lenSq = ((b.vx * b.vx) + (b.vy * b.vy)) + (b.vz * b.vz);
	scale = modRenderCustomRandom(0x190, 0x1f4);
	scale = scale * scale;
	b.vx = a.vx + ((b.vx * scale) / lenSq);
	b.vy = a.vy + ((b.vy * scale) / lenSq);
	b.vz = a.vz + ((b.vz * scale) / lenSq);
	c.vx = b.vx + modRenderCustomRandom(-0x50, 0x50);
	c.vy = b.vy + modRenderCustomRandom(-0x50, 0x50);
	c.vz = b.vz + modRenderCustomRandom(-0x50, 0x50);
	prim = (POLY_FT3 *)GsGetWorkBase();
	SetPolyFT3(prim);
	SetSemiTrans(prim, 1);
	prim->tpage = getTPage(0, 1, 768, 256);
	prim->clut = getClut(192, 489);
	setUV3(prim, 0x5f, 0xa0, 0x5f, 0xa7, 0x30, 0xa0);
	setRGB0(prim, (modRenderRand() % 128) + 10, prim->r0, prim->r0);
	addScreenPolyFT3(prim, &c, &a, &b);
}

void EVL_tickSpark(int32_t id)
{
	int16_t *p;

	p = (int16_t *)&EVL_D_80068F84[id];
	if (p[1] < 0) {
		removeObject(0x605, id);
		p[0] = -1;
	} else {
		p[1] -= 1;
	}
}

void EVL_initEvoSequence(void)
{
	int32_t instance;
	int32_t j;
	int16_t order[80];
	int32_t bestVal;
	int32_t best;
	EvoSequenceData *data;
	PartnerEntity *partner;
	int32_t i;

	data = &EVO_SEQUENCE_DATA;
	instance = 0;
	partner = data->partner;
	/* MOD (evolution cancel): the cancel's statics are in main's small data, not in the overlay, so a scene loaded
	 * again finds what the last one left: a cancelled scene's phase would hold the next scene forever (the hold and
	 * the ring are cleared by the scene's first tick) */
	EVL_cancelPhase = 0;
	data->timer = 0;
	data->unk_0x8 = 0;
	data->state = 0;
	copyVector(&EVL_D_80064D40, &partner->digimonEntity.entity.posData->location);
	downloadCLUT1(EVL_D_80063F3C);
	downloadCLUT2(EVL_D_80064D50);
	EVL_storeDigimonClut((int32_t)EVL_D_80065094, &partner->digimonEntity.entity);
	EVL_storeClutBank0((int32_t)EVL_D_80065398);
	EVL_storeClutBank1((int32_t)EVL_D_8006569C);
	EVL_initShardSets((int32_t)EVL_D_80065FA0);
	EVL_setScratchTop((int32_t)EVL_D_80066274);
	initializeFlashData((char *)EVL_D_800677B0.data);
	EVL_resetParticles();
	EVL_resetSparks();

	for (i = 0; i < 40; i++) {
		EVL_D_80067994[i] = -1;
	}

	EVL_D_80067994[DIGI_PARA(partner->digimonEntity.entity.type).boneCount - 1L] = -2;

	for (i = 1; i < DIGI_PARA(partner->digimonEntity.entity.type).boneCount; i++) {
		order[i] = rand() & 0xfff;
	}

	for (i = 1; i < DIGI_PARA(partner->digimonEntity.entity.type).boneCount; i++) {
		best = 1;
		bestVal = order[1];
		for (j = 2; j < DIGI_PARA(partner->digimonEntity.entity.type).boneCount; j++) {
			if (bestVal > order[j]) {
				best = j;
				bestVal = order[j];
			}
		}
		EVL_D_80067994[i - 1L] = best;
		order[best] = 0x1000;
	}

	addObject(0x80a, instance, EVL_tickEvoSequence, (RenderFunction)EVL_renderEvoSequence);
}

/* MOD (partner rewind): once the new form stands, a rewind gets the state the form arrived with back; any other form
 * is written on top of the line (mod_qol.c). While pending is set EVL_applyEvolution gives no tamer-level roll */
static __attribute__((noinline)) void lineArrived(Stats *s, PartnerPara *para, int32_t oldType, int32_t oldLevel)
{
	ModPartnerLine *l = &MOD_PARTNER_LINE;
	ModLineEntry *e = &l->entry[0];
	int32_t rewind = l->pending && e->species == PARTNER_ENTITY.digimonEntity.entity.type;

	l->pending = 0;
	if (rewind) { /* modPartnerLineQuery took the current form off and started this evolution into the one before (entry 0) */
		l->rewound |= 1 << oldLevel;
		l->used++; /* never past pstat 20 (modPartnerLineQuery) */
		s->base.hp = s->current.currentHP = e->hp; /* HP and MP full: a clamp does not fit in the overlay */
		s->base.mp = s->current.currentMP = e->mp;
		s->base.off = e->off;
		s->base.def = e->def;
		s->base.speed = e->speed;
		s->base.brain = e->brain;
		para->remainingLifetime = e->lifetime;
		para->age = e->age;
		para->weight = e->weight;
		para->careMistakes = 0;
		para->battles = 0;
		para->evoTimer = 0;
		modTraitsRefresh(); /* MOD (traits): the form it left takes its trait with it */
		return;
	}
	modPartnerLinePush(oldType);
}

static int32_t EVL_scalesStats(int32_t id)
{
	return id == MOD_EVO_FORMULA[MOD_EVF_SCALE_SPECIES0] || id == MOD_EVO_FORMULA[MOD_EVF_SCALE_SPECIES1] ||
	       id == MOD_EVO_FORMULA[MOD_EVF_SCALE_SPECIES2] || id == MOD_EVO_FORMULA[MOD_EVF_SCALE_SPECIES3];
}

void EVL_applyEvolution(Entity *entity, Stats *stats, PartnerPara *para, int16_t digimonId)
{
	int32_t oldType;
	int32_t newId;
	uint8_t candidates[16];
	uint8_t *movePtr;
	int32_t i;
	int32_t count;
	int16_t x;
	int16_t y;
	int16_t z;
	int16_t rx;
	int16_t ry;
	int16_t rz;
	int16_t level;
	int16_t oldLevel;
	int32_t moveBase;
	uint8_t best;
	uint8_t special;
	EvoStatsGains *gains;

	gains = &EVO_GAINS_ROW(digimonId);
	newId = gains->targetDigimon;
	oldLevel = DIGI_PARA(PARTNER_ENTITY.digimonEntity.entity.type).level;
	level = DIGI_PARA(digimonId).level;
	if (EVL_scalesStats(digimonId) || PARTNER_ENTITY.digimonEntity.entity.type == MOD_EVO_FORMULA[MOD_EVF_SCALE_RESTORE] ||
	    level < MOD_EVO_FORMULA[MOD_EVF_SCALE_BELOW_LEVEL]) {
		EVL_scaleBaseStats(stats, (int8_t)gains->brains, digimonId);
		newId = gains->targetDigimon;
	} else {
		if (HAS_USED_EVOITEM == 0) {
			/* MOD (mega ceiling): the formula (a stat at or above the new species' value grows by a part of it, one
			 * below meets it halfway) and the ceiling of the new level are resident, modEvolveStats in item.c; what
			 * it leaves is inside the field limits */
			modEvolveStats(&gains->hp, level);
			if (IS_SCRIPT_PAUSED == 1 && !MOD_PARTNER_LINE.pending && !(MOD_PARTNER_LINE.rewound & (1 << DIGI_PARA(newId).level))) {
				/* MOD (tamer level as data): the chances are MOD_TAMER_LEVEL's; MOD (partner rewind): once an egg; MOD (no tamer
				 * level from items): pending is also set by an evolution item (handleEvoItems) */
				if (DIGI_PARA(newId).level == 4) {
					modTamerLevelEvent(MOD_TL_EVOLVE_CHAMPION_CHANCE, 1);
				}
				if (DIGI_PARA(newId).level == 5) {
					modTamerLevelEvent(MOD_TL_EVOLVE_ULTIMATE_CHANCE, 1);
				}
				if (DIGI_PARA(newId).level == LEVEL_MEGA) { /* MOD (mega) */
					modTamerLevelEvent(MOD_TL_EVOLVE_MEGA_CHANCE, 1);
				}
			}
		}
		newId = gains->targetDigimon;
	}
	if (evoFlag(MOD_EVF_RESET_WEIGHT)) {
		para->weight = RAISE_ROW(newId).defaultWeight;
	}
	if (evoFlag(MOD_EVF_RESET_MISTAKES)) {
		para->careMistakes = 0;
	}
	if (evoFlag(MOD_EVF_RESET_BATTLES)) {
		para->battles = 0;
	}
	level = DIGI_PARA(newId).level;
	/* MOD (partners-npc-a): only on reaching Ultimate, not Etemon -> MetalEtemon */
	if (level == 5 && oldLevel != 5 && HAS_USED_EVOITEM == 0) { /* MOD (partner rewind): lineArrived puts the lifetime back */
		para->remainingLifetime += evoAmt(MOD_EVF_LIFE_ULTIMATE);
	}
	if (level == LEVEL_MEGA && HAS_USED_EVOITEM == 0) { /* MOD (mega) */
		para->remainingLifetime += evoAmt(MOD_EVF_LIFE_MEGA);
	}
	/* MOD (evolution formulas as data): the first technique slot an element teaches, and the window of slots it picks from */
	special = DIGI_PARA(newId).special[0];
	moveBase = special <= 6 ? MOD_EVO_FORMULA[MOD_EVF_LEARN_BASE0 + special]
		: special < NUM_ELEMENTS ? NEW_MOVE_FIRST + (special - NEW_ELEMENT_FIRST) * 8 : -1; /* MOD (new technique rows) */
	movePtr = DIGI_PARA(newId).moves;
	count = 0;
	for (i = 0; i < 16; movePtr++, i++) {
		if (moveBase >= 0 && moveBase <= *movePtr && *movePtr <= moveBase + (special <= 6 ? evoAmt(MOD_EVF_LEARN_WINDOW) : 7)) { /* MOD (new technique rows): a new row is its own eight */
			candidates[count] = *movePtr;
			count++;
		}
	}
	candidates[count] = 0xff;
	best = candidates[0];
	for (count = 0; candidates[count] != 0xff; count++) {
		if ((uint16_t)(MOVE_DATA[best].power - 1) > (uint16_t)(MOVE_DATA[candidates[count]].power - 1)) { /* MOD (damaging gift): a power of 0 counts as the strongest, so Rain Dance never wins */
			best = candidates[count];
		}
	}
	learnMove(best);
	for (movePtr = DIGI_PARA(newId).moves, i = 0; i < 16; i++) {
		if (*movePtr++ == best) {
			break;
		}
	}
	PARTNER_ENTITY.digimonEntity.stats.base.moves[0] = i + 0x2e;
	PARTNER_ENTITY.digimonEntity.stats.base.moves[1] = 0xff;
	PARTNER_ENTITY.digimonEntity.stats.base.moves[2] = 0xff;
	if (DIGI_PARA(newId).level < 3) {
		PARTNER_ENTITY.digimonEntity.stats.base.moves[0] = 0x2e;
	}
	for (i = 15; i >= 0; i--) {
		if (DIGI_PARA(newId).moves[i] == 0xff) {
			continue;
		}
		if (DIGI_PARA(newId).moves[i] < 0x3a) {
			continue;
		}
		if (DIGI_PARA(newId).moves[i] >= 0x71) {
			continue;
		}
		PARTNER_ENTITY.digimonEntity.stats.base.moves[3] = i + 0x2e;
		break;
	}
	if (i < 0) {
		PARTNER_ENTITY.digimonEntity.stats.base.moves[3] = 0xff;
	}
	level = DIGI_PARA(PARTNER_ENTITY.digimonEntity.entity.type).level;
	x = entity->posData->location.vx;
	y = entity->posData->location.vy;
	z = entity->posData->location.vz;
	rx = entity->posData->rotation.vx;
	ry = entity->posData->rotation.vy;
	rz = entity->posData->rotation.vz;
	oldType = PARTNER_ENTITY.digimonEntity.entity.type;
	removeEntity(PARTNER_ENTITY.digimonEntity.entity.type, 1);
	ENTITY_TABLE[1] = NULL;
	thunkUnloadModel(oldType, 3);
	modPartnerNameFollow(oldType, newId); /* MOD (optional name) */
	initializeEvolvedPartner(newId, x, y, z, rx, ry, rz);
	setDigimonRaised((uint16_t)newId);
	if (oldLevel != DIGI_PARA(newId).level) {
		para->evoTimer = 0;
	}
	lineArrived(stats, para, oldType, oldLevel); /* MOD (partner rewind) */
}

/* MOD (caps) */
static int16_t EVL_capValue(int32_t value, int32_t cap)
{
	if (value > cap) {
		return cap;
	}
	return value;
}

/* what a partner that was turned into a Sukamon gets back: its backed-up stat plus half of what it gained meanwhile */
static int32_t EVL_restoreStat(int32_t backup, int32_t stat)
{
	int32_t div = evoAmt(MOD_EVF_SCALE_RESTORE_DIV);

	return div > 0 ? backup + ((stat - (backup / div)) / div) : stat;
}

void EVL_scaleBaseStats(Stats *stats, int16_t pct, int16_t unused)
{
	int32_t div;

	/* MOD (caps): every product is clamped in 32 bits before it is stored
	 * (×2.5 of 30000 does not fit an int16_t); EVL_clampBaseStats below
	 * clamped the stored values, so nothing changes below the old limits */
	if (HAS_USED_EVOITEM != 0) {
		return;
	}

	if (PARTNER_ENTITY.digimonEntity.entity.type != MOD_EVO_FORMULA[MOD_EVF_SCALE_RESTORE]) {
		div = evoAmt(MOD_EVF_SCALE_PCT_DIV) > 0 ? evoAmt(MOD_EVF_SCALE_PCT_DIV) : 0;
		stats->base.hp = div ? EVL_capValue(stats->base.hp * pct / div, HPMP_CAP) : stats->base.hp;
		stats->base.mp = div ? EVL_capValue(stats->base.mp * pct / div, HPMP_CAP) : stats->base.mp;
		stats->base.off = div ? EVL_capValue(stats->base.off * pct / div, STAT_CAP) : stats->base.off;
		stats->base.def = div ? EVL_capValue(stats->base.def * pct / div, STAT_CAP) : stats->base.def;
		stats->base.speed = div ? EVL_capValue(stats->base.speed * pct / div, STAT_CAP) : stats->base.speed;
		stats->base.brain = div ? EVL_capValue(stats->base.brain * pct / div, STAT_CAP) : stats->base.brain;
	} else {
		stats->base.hp = EVL_capValue(EVL_restoreStat(PARTNER_PARA.sukaBackupHP, stats->base.hp), HPMP_CAP);
		stats->base.mp = EVL_capValue(EVL_restoreStat(PARTNER_PARA.sukaBackupMP, stats->base.mp), HPMP_CAP);
		stats->base.off = EVL_capValue(EVL_restoreStat(PARTNER_PARA.sukaBackupOff, stats->base.off), STAT_CAP);
		stats->base.def = EVL_capValue(EVL_restoreStat(PARTNER_PARA.sukaBackupDef, stats->base.def), STAT_CAP);
		stats->base.speed = EVL_capValue(EVL_restoreStat(PARTNER_PARA.sukaBackupSpeed, stats->base.speed), STAT_CAP);
		stats->base.brain = EVL_capValue(EVL_restoreStat(PARTNER_PARA.sukaBackupBrain, stats->base.brain), STAT_CAP);
		PARTNER_PARA.virusBar = 0;
	}

	EVL_clampBaseStats();
	if (stats->current.currentHP > stats->base.hp) {
		stats->current.currentHP = stats->base.hp;
	}

	if (stats->current.currentMP > stats->base.mp) {
		stats->current.currentMP = stats->base.mp;
	}
}

void EVL_clampBaseStats(void)
{
	BaseStats *stats;

	/* MOD (caps): the new limits (were 9999 / 999) */
	stats = &PARTNER_ENTITY.digimonEntity.stats.base;
	if (stats->hp > HPMP_CAP) {
		stats->hp = HPMP_CAP;
	}

	if (stats->mp > HPMP_CAP) {
		stats->mp = HPMP_CAP;
	}

	if (stats->off > STAT_CAP) {
		stats->off = STAT_CAP;
	}

	if (stats->def > STAT_CAP) {
		stats->def = STAT_CAP;
	}

	if (stats->speed > STAT_CAP) {
		stats->speed = STAT_CAP;
	}

	if (stats->brain > STAT_CAP) {
		stats->brain = STAT_CAP;
	}
}
