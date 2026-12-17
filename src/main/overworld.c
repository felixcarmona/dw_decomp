#include <dw/mod_options.h>
#include <dw/mod_wide.h>
#include <dw/species.h>
#include <inline_n.h>

#include <dw/anim.h>
#include <dw/clock.h>
#include <dw/ids.h>
#include <dw/map.h>
#include <dw/mod_fps.h>
#include <dw/model.h>
#include <dw/partner.h>
#include <dw/std.h>
#include <dw/tamer.h>
#include <dw/ui.h>
#include <dw/version.h>
#include <dw/screen.h>
#include <dw/sound_async.h>
#include <libsnd.h>
#include <libspu.h>

typedef struct {
	VECTOR waypoints[8];
	int16_t aiSections[8];
	int16_t activeSection;
	int16_t padding;
} MapDigimonPath;

typedef struct {
	int16_t typeId;
	int16_t padding0;
	MapDigimonPath path;
	VECTOR targetLocation;
	int16_t posX;
	int16_t posY;
	int16_t posZ;
	int16_t rotX;
	int16_t rotY;
	int16_t rotZ;
	int16_t trackingRange;
	int16_t targetAngle;
	int16_t ccDiff;
	int16_t cwDiff;
	int8_t followMode;
	int8_t waypointWaitTimer;
	int8_t animation;
	int8_t hasWaypointTarget;
	int8_t lookAtTamerState;
	int8_t stopAnim;
	uint8_t pad[2];
} MapDigimonEntity;

typedef struct {
	int16_t texX;
	int16_t texY;
	int16_t someX;
	int16_t someY;
	int16_t someZ;
	uint8_t width;
	uint8_t height;
	int8_t clut;
	int8_t transparency;
} LocalMapObject;

extern int32_t IS_IN_MENU;
extern int32_t IS_SCRIPT_PAUSED;
extern uint16_t CURRENT_SCRIPT_ID;
extern long LOADED_DIGIMON_MODELS[8];
extern int8_t GAME_STATE;
extern int8_t TALKED_TO_ENTITY;
extern int32_t DRAWING_OFFSET_X;
extern int32_t DRAWING_OFFSET_Y;
extern uint8_t MAP_LAYER_ENABLED;
extern GsOT *ACTIVE_ORDERING_TABLE;
extern int16_t CAMERA_X_PREVIOUS;
extern int16_t CAMERA_Y_PREVIOUS;

#if !VERSION_IS(US)
extern char STR_MOVE_NAME_PARTY_TIME[];
extern char STR_MOVE_NAME_PUMMEL_WHACK[];
extern char STR_MOVE_NAME_FIST_OF_THE_BEAST_KING[];
extern char STR_ITEM_DESC_MYSTERY_ITEM[];
#else
extern char STR_MOVE_NAME_TREMAR[];
extern char STR_MOVE_NAME_WAR_CRY[];
extern char STR_MOVE_NAME_COUNTER[];
#endif

int32_t isTriggerSet(int32_t triggerId);
void callScriptSection(uint16_t scriptId, uint32_t scriptSection,
                       uint32_t param);
void scriptNPCStartAnimation(uint8_t scriptId, int8_t animId);

void renderPlayerMenu(void);
void renderMist(void);
void tickMist(void);
int32_t isMistActive(void);
int8_t tickSnowflake(LocalMapObjectInstance *inst);
void lateTickNinjamonEffect(int32_t instanceId);
void setPosDataPolyFT4(POLY_FT4 *prim, int32_t posX, int32_t posY,
                       int32_t width, int32_t height);
void setUVDataPolyFT4(POLY_FT4 *prim, int32_t uPos, int32_t vPos,
                      int32_t width, int32_t height);
void buildMapOverlayPrim(POLY_FT4 *prim, LocalMapObjectInstance *inst,
                         LocalMapObject *obj, int16_t arg3, int16_t arg4,
                         int8_t mode);
void buildSnowflakePrim(POLY_FT4 *prim, LocalMapObjectInstance *inst,
                        LocalMapObject *obj);
void NPCEntityTickBattle(int32_t instanceId);
#if VERSION_IS(JP)
void NPCEntityTickWaypointAI(MapDigimonEntity *mapDigimon, Entity *entity);
#else
void NPCEntityTickWaypointAI(MapDigimonEntity *mapDigimon, Entity *entity,
                             int32_t instanceId);
#endif
void tickWaypointWait(MapDigimonEntity *mapDigimon, Entity *entity);
#if VERSION_IS(JP)
void NPCEntityTickWaypointWalk(MapDigimonEntity *mapDigimon, Entity *entity,
                               int32_t animation);
#else
void NPCEntityTickWaypointWalk(MapDigimonEntity *mapDigimon, Entity *entity,
                               int32_t animation, int32_t instanceId);
#endif
int32_t NPCEntityIsInTrackingRect(MapDigimonEntity *mapDigimon, VECTOR *location);
void NPCEntityTickLookingAtTamer(MapDigimonEntity *mapDigimon, Entity *entity,
                                 TamerEntity *tamer);
void loadMapObjects(LocalMapObjectInstance *mapObjects, int16_t *data,
                    int16_t mapId);
void getRotationDifference(PositionData *posData, VECTOR *targetLoc,
                           int16_t *outAngle, int16_t *outCcDiff,
                           int16_t *outCwDiff);
int32_t rotateEntity(SVECTOR *rotation, int16_t *targetAngle, int16_t *ccDiff,
                     int16_t *cwDiff, int16_t speed);
void getModelTile(VECTOR *position, int16_t *outTileX, int16_t *outTileY);
void NPCEntityTickTrackingTamer(MapDigimonEntity *mapDigimon, Entity *entity,
                                TamerEntity *tamer, int32_t instanceId);
void NPCEntityTickTrackingTamer3(MapDigimonEntity *mapDigimon, Entity *entity,
                                 int16_t instanceId);
int32_t NPCEntityIsInTrackingRadius(Entity *entity, Entity *otherEntity,
                                    MapDigimonEntity *mapDigimon);
void NPCEntityTickTrackingTamer2(MapDigimonEntity *mapDigimon, Entity *entity,
                                 TamerEntity *tamer, int32_t instanceId, int32_t animId);
void NPCEntityTickTrackingTamer4(MapDigimonEntity *mapDigimon, Entity *entity,
                                 TamerEntity *tamer, int16_t instanceId);
int32_t entityCheckCollision(Entity *a, Entity *entity, int32_t c, int32_t d);
void removeTriangleMenu(void);
void closeInventoryBoxes(void);
void removeUIBox1(void);
void collisionGrace(Entity *a, Entity *entity, int32_t c, int32_t d);
uint8_t entityIsOffScreen(Entity *entity, int32_t w, int32_t h);
void NPCEntityTick(int32_t instanceId);
void NPCEntityTickOverworld(int32_t instanceId, MapDigimonEntity *mapDigimon);
void scriptUnloadEntity(uint8_t scriptId);
void setLoopCountToOne(uint32_t scriptId);
void setPartnerIdling(void);
int32_t tickRemoveMist(void);
void setActiveAnim(uint8_t scriptId, int8_t animId);
void spawnSpriteAtEntity(int32_t scriptId, int8_t nodeId, int16_t sprite);
void spawnSpriteAtLocation(int16_t x, int16_t y, int16_t z, int16_t sprite,
                           int16_t flag);
void loadMapImage1(u_long *tim);
void loadMapImage2(u_long *tim, int8_t id);
void renderNinjamonEffect(int32_t instanceId);
int32_t randomLimit(int32_t max);
int32_t _atan(int32_t dy, int32_t dx);
void createNinjamonEffect(void);
void getDrawPosition(SVECTOR *worldPos, int16_t *outX, int16_t *outY);
void storeMapObjectPosition(int16_t *outX, int16_t *outY, uint8_t a,
                            int16_t count);
void loadMapObjectPosition(int16_t *xData, int16_t *yData, int16_t startIndex,
                           int16_t count);
void moveMapObjects(uint8_t startIndex, int16_t count, int16_t dx, int16_t dy);
int32_t moveMapObjectsWithLimit(uint8_t startIndex, int16_t count, int16_t dx,
                                int16_t dy, int16_t limitX, int16_t limitY);
void setMapObjectsFlag(int16_t start, int16_t count, int8_t flag);
void resetMapObjectAnimation(uint8_t startIndex, int16_t count);
void clearMapAITable(int32_t index);
void removeMapEntities(void);
void clearMapDigimon(void);
void resetEntityOrigin(uint8_t scriptId);
void loadMapDigimon(int16_t *data, int16_t mapId);
void initializeLoadedNPCModels(void);
int32_t tickMoveObjectTo(uint8_t objectIndex, uint8_t moveIndex,
                         int8_t steps, int16_t targetX, int16_t targetY);
void setMovementEnabled(int32_t id, int32_t enabled);

static void *overworld_functions[] = {
	setPartnerIdling,
	setMovementEnabled,
	resetEntityOrigin,
	setLoopCountToOne,
	scriptNPCStartAnimation,
	setActiveAnim,
	NPCEntityTickWaypointWalk,
	tickWaypointWait,
	NPCEntityTickTrackingTamer4,
	NPCEntityTickTrackingTamer3,
	rotateEntity,
	getRotationDifference,
	NPCEntityTickTrackingTamer2,
	NPCEntityIsInTrackingRadius,
	NPCEntityTickTrackingTamer,
	NPCEntityTickLookingAtTamer,
	NPCEntityIsInTrackingRect,
	NPCEntityTickWaypointAI,
	NPCEntityTickOverworld,
	clearMapAITable,
	removeMapEntities,
	clearMapDigimon,
	unloadDigimonModel,
	scriptUnloadEntity,
	NPCEntityTick,
	scriptSetDigimon,
	loadNPCModel,
	loadMapDigimon,
	tickRemoveMist,
	resetMapObjectAnimation,
	spawnSpriteAtEntity,
	spawnSpriteAtLocation,
	getDrawPosition,
	setMapObjectsFlag,
	moveMapObjects,
	tickMoveObjectTo,
	moveMapObjectsWithLimit,
	loadMapObjectPosition,
	renderNinjamonEffect,
	storeMapObjectPosition,
	createNinjamonEffect,
	buildMapOverlayPrim,
	buildSnowflakePrim,
	renderMist,
	renderMapOverlays,
	calcMapObjectOrder,
	loadMapImage2,
	loadMapImage1,
	loadMapObjects,
	clearMapObjects,
};

// clang-format off
int16_t MIST_X_OFFSETS[2] = {
	0xff60, 0x00a0,
};
int16_t MAIN_D_80134228[2] = {
	0x00a0, 0xff60,
};
int16_t MIST_Y_OFFSETS[2] = {
	0xff88, 0x0078,
};
int16_t MIST_CLUT_Y[2] = {
	0x0050, 0x0010,
};
// clang-format on

int16_t MAP_OBJECT_INSTANCE_COUNT;
int8_t NINJAMON_FX_COUNTER;
int8_t NPC_ACTIVE_ANIM[8];

static void *overworld_sbss_order[] = {
	NPC_ACTIVE_ANIM,
	&NINJAMON_FX_COUNTER,
	&MAP_OBJECT_INSTANCE_COUNT,
};

int32_t MAP_OBJECT_MOVE_TO_DATA[10];
LocalMapObject LOCAL_MAP_OBJECTS[180];
int16_t NINJAMON_EFFECT_X[41];
int16_t NINJAMON_EFFECT_Y[41];
int8_t NINJAMON_EFFECT_X_OFFSET[41];
int8_t NINJAMON_EFFECT_Y_OFFSET[41];
int8_t MOVE_OBJECT_DELTA_X[10];
int8_t MOVE_OBJECT_DELTA_Y[10];
MapDigimonEntity MAP_DIGIMON_TABLE[8];
int32_t NPC_IS_WALKING_TOWARDS[8];
int16_t NPC_COLLISION_STATE[8];

static void *overworld_bss_order[] = {
	NPC_COLLISION_STATE,
	NPC_IS_WALKING_TOWARDS,
	MAP_DIGIMON_TABLE,
	MOVE_OBJECT_DELTA_Y,
	MOVE_OBJECT_DELTA_X,
	NINJAMON_EFFECT_Y_OFFSET,
	NINJAMON_EFFECT_X_OFFSET,
	NINJAMON_EFFECT_Y,
	NINJAMON_EFFECT_X,
	LOCAL_MAP_OBJECTS,
	MAP_OBJECT_MOVE_TO_DATA,
};

void clearMapObjects(LocalMapObjectInstance *instances)
{
	int32_t i;
	int32_t j;

	for (i = 0; i < 188; i++) {
		for (j = 0; j < 8; j++) {
			instances->animSprites[j] = -1;
		}
		for (j = 0; j < 8; j++) {
			instances->animTimes[j] = 0;
		}
		instances->orderValue = 0;
		instances->timer = 0;
		instances->currentFrame = -1;
		instances->flag = 1;
		instances++;
	}
}

void loadMapObjects(LocalMapObjectInstance *mapObjects, int16_t *data,
                    int16_t mapId)
{
	LocalMapObjectInstance *obj;
	int32_t i;
	int32_t k;
	int32_t j;
	int16_t count;

	count = *data++;
	for (i = 0; i < count; i++) {
		LOCAL_MAP_OBJECTS[i].texX = *data++;
		LOCAL_MAP_OBJECTS[i].texY = *data++;
		LOCAL_MAP_OBJECTS[i].width = *data++;
		LOCAL_MAP_OBJECTS[i].height = *data++;
		LOCAL_MAP_OBJECTS[i].someX = *data++;
		LOCAL_MAP_OBJECTS[i].someY = *data++;
		LOCAL_MAP_OBJECTS[i].someZ = *data++;
		LOCAL_MAP_OBJECTS[i].clut = *data++;
		LOCAL_MAP_OBJECTS[i].transparency = *data++;
	}
	obj = mapObjects;
	MAP_OBJECT_INSTANCE_COUNT = *data++;
	for (k = 0; k < MAP_OBJECT_INSTANCE_COUNT; k++) {
		for (j = 0; j < 8; j++) {
			mapObjects->animSprites[j] = *data++;
		}
		for (j = 0; j < 8; j++) {
			mapObjects->animTimes[j] = *data++;
		}
		mapObjects->x = *data++;
		mapObjects->y = *data++;
		mapObjects->flag = *data++;
		if (((mapId >= 0x58 && mapId < 0x61) ||
		     (mapId >= 0x84 && mapId < 0x88)) &&
		    k < 0x23) {
			if (k >= 0x14) {
				mapObjects->x = randomLimit(320);
			}
			mapObjects->y = randomLimit(240);
			mapObjects->flag |= 0x80;
		}
		mapObjects++;
	}
	for (k = 0; k < 10; k++) {
		MAP_OBJECT_MOVE_TO_DATA[k] = 0;
	}
}

void loadMapImage1(u_long *tim)
{
	TIM_IMAGE image;

	OpenTIM(tim);
	ReadTIM(&image);
	LoadImage(image.prect, image.paddr);
	DrawSync(0);
	if (image.crect->y != 0x1e0) {
		LoadImage(image.crect, image.caddr);
		DrawSync(0);
	}
}

void loadMapImage2(u_long *tim, int8_t id)
{
	TIM_IMAGE image;
	RECT rect;
	u_long *caddr;
	int32_t i;

	OpenTIM(tim);
	ReadTIM(&image);
	LoadImage(image.prect, image.paddr);
	DrawSync(0);
	if (id != 0) {
		return;
	}

	caddr = image.caddr;
	for (i = 0; i < image.crect->h; i++) {
		setRECT(&rect, i * 16, 486, 16, 1);
		LoadImage(&rect, caddr);
		caddr += 8;
	}
}

void calcMapObjectOrder(LocalMapObjectInstance *instances)
{
	SVECTOR worldPos;
	SVECTOR screen;
	int32_t depth;
	int32_t i;
	int32_t j;
	int16_t val;

	SetRotMatrix(&GsWSMATRIX);
	SetTransMatrix(&GsWSMATRIX);
	for (i = 0; i < MAP_OBJECT_INSTANCE_COUNT; i++) {
		for (j = 0; j < 8; j++) {
			val = instances->animSprites[j];
			if (val == -1) {
				continue;
			}
			if (val == -2) {
				continue;
			}
			worldPos.vx = LOCAL_MAP_OBJECTS[val].someX;
			worldPos.vy = LOCAL_MAP_OBJECTS[val].someY;
			worldPos.vz = LOCAL_MAP_OBJECTS[val].someZ;
			break;
		}
		gte_ldv0(&worldPos);
		gte_rtps();
		gte_stsxy(&screen);
		gte_stszotz(&depth);
		depth = depth >> 2;
		if (depth < 0x23) {
			depth = 0x23;
		}
		if (depth >= 0x1000) {
			depth = 0xff6;
		}
		if (LOCAL_MAP_OBJECTS[val].someY == 0x2710) {
			depth = 0xffe;
		}
		instances->orderValue = depth;
		if (instances->flag & 0x80) {
			instances->orderValue = 0x1e;
		}
		instances->currentFrame = 0;
		instances++;
	}
}

/* MOD (fps): the map sprites (animated overlays, mist, snow) used to be
 * advanced while they were drawn, after each sprite's prim was built. The
 * advance now runs once per tick in tickMapOverlays (late tick of the map
 * object, see lateTickMap), which first records what renderMapOverlays has to
 * draw this tick (the state before the advance, as the original drew it). */
typedef struct {
	int16_t x;
	int16_t y;
	int16_t orderValue;
	int8_t frame;
	int8_t kind; /* 0 not drawn, 1 map sprite, 2 screen sprite, 3 snowflake */
} ModOverlayDraw;

static ModOverlayDraw MOD_OVERLAY_DRAW[188];

static void tickWeather(void);
static void weatherSoundOff(void);
static void renderWeather(void);

static void advanceMapOverlayFrame(LocalMapObjectInstance *instances,
                                   int16_t startFrame)
{
	instances->timer++;
	if (instances->timer == instances->animTimes[startFrame]) {
		instances->currentFrame++;
		instances->timer = 0;
		if (instances->animSprites[instances->currentFrame] == -1 ||
		    instances->currentFrame >= 8) {
			instances->currentFrame = 0;
		}
	}
}

void tickMapOverlays(LocalMapObjectInstance *instances, int16_t screenX,
                     int16_t screenY)
{
	LocalMapObject *obj;
	ModOverlayDraw *draw;
	int32_t i;
	int16_t startFrame;

	if (!MAP_LAYER_ENABLED) {
		weatherSoundOff(); /* MOD (weather) */
		return;
	}

	if (isMistActive()) {
		tickMist();
	}
	tickWeather(); /* MOD (weather) */

	for (i = 0; i < 188; i++) {
		draw = &MOD_OVERLAY_DRAW[i];
		draw->kind = 0;
		startFrame = instances->currentFrame;
		if (instances->animSprites[startFrame] == -1 || startFrame == -1) {
			instances++;
			continue;
		}

		if (instances->animSprites[startFrame] != -2 &&
		    instances->flag != 1) {
			obj = &LOCAL_MAP_OBJECTS[instances->animSprites[startFrame]];
			if (((screenX - 40 < instances->x + obj->width) &&
			     (instances->x < screenX + MOD_SCREEN_W + 40) &&
			     (screenY - 60 < instances->y + obj->height) &&
			     (instances->y < screenY + 300)) ||
			    (instances->flag & 0x80) ||
			    (instances->orderValue < 20)) {
				draw->frame = startFrame;
				draw->orderValue = instances->orderValue;
				draw->y = instances->y;
				if (instances->flag & 0x80) {
					draw->kind = 3;
					/* x moves before the flake is drawn, y after */
					draw->x = tickSnowflake(instances);
					draw->x += instances->x;
				} else {
					draw->kind = (instances->orderValue < 20) ? 2 : 1;
					draw->x = instances->x;
				}
			}
		}
		advanceMapOverlayFrame(instances, startFrame);
		instances++;
	}
}

/* MOD (smooth motion): each flake kind's drift range and fall per tick, as tables (they pay for the fall's
 * interpolation in renderMapOverlays) */
static const uint8_t MOD_SNOW_RANGE[8] = { 6, 2, 4, 6, 6, 2, 2, 2 };
static const uint8_t MOD_SNOW_FALL[8] = { 3, 1, 10, 3, 3, 1, 1, 0 };

void renderMapOverlays(LocalMapObjectInstance *instances, int16_t screenX,
                       int16_t screenY)
{
	POLY_FT4 *prim;
	LocalMapObject *obj;
	LocalMapObjectInstance pos;
	ModOverlayDraw *draw;
	GsOT_TAG *org;
	int32_t i;
	int32_t fall;

	if (!MAP_LAYER_ENABLED) {
		return;
	}

	if (isMistActive()) {
		renderMist();
	}
	renderWeather(); /* MOD (weather): in front of the mist */

	org = ACTIVE_ORDERING_TABLE->org;
	for (i = 0; i < 188; i++, instances++) {
		draw = &MOD_OVERLAY_DRAW[i];
		if (draw->kind == 0) {
			continue;
		}
		obj = &LOCAL_MAP_OBJECTS[instances->animSprites[draw->frame]];
		prim = (POLY_FT4 *)GsGetWorkBase();
		SetPolyFT4(prim);
		if (obj->transparency == 4) {
			SetSemiTrans(prim, 0);
		} else {
			SetSemiTrans(prim, 1);
		}

		pos.x = draw->x;
		pos.y = draw->y;
		if (draw->kind == 3) {
			/* MOD (smooth motion): the flake falls at every frame (back at the top it slides in from above) */
			fall = MOD_SNOW_FALL[instances->animSprites[0] & 7];
			pos.y = modTickLerp(pos.y - fall, pos.y);
			buildSnowflakePrim(prim, &pos, obj);
		} else {
			buildMapOverlayPrim(prim, &pos, obj, screenX, screenY,
			                    draw->kind == 2);
		}

		AddPrim(&org[draw->orderValue], prim);
		prim++;
		GsSetWorkBase((PACKET *)prim);
	}
}

/*
 * MOD (weather): light rain, storm, blizzard, mist and sandstorm on the outdoor screens.
 *
 * What the weather is comes from the calendar alone: every four game hours each climate draws again, from the date,
 * so the answer needs no state, is the same on every screen of a region and survives a save. A screen has a climate
 * when it has a day and night cycle (and Overdell Cemetery, which has none): the original areas by their name
 * (MapEntry.loadingName), a new screen by its record's flags (SCREEN_FLAG_CLIMATE). Everything is drawn without
 * textures (lines, tiles and shaded sheets over the picture) and each particle's place is a function of its number and
 * the time, so nothing is kept per particle either.
 */
#define SCREEN_FLAG_CLIMATE_SHIFT 4 /* ScreenRecordHead.flags bits 4-7: the climate of a new screen */

/* the climate of each original area, two per byte (low nibble first): 0 none, 1 temperate, 2 jungle, 3 mountain,
 * 4 desert, 5 savanna, 6 cold, 7 misty woods, 8 wasteland */
static const uint8_t MOD_AREA_CLIMATE[35] = {
	0x11, 0x11, 0x21, 0x32, 0x30, 0x33, 0x00, 0x00, 0x00, 0x83, /* 0-19 */
	0x44, 0x44, 0x04, 0x00, 0x00, 0x25, 0x31, 0x06, 0x01, 0x47, /* 20-39 */
	0x26, 0x11, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x08, 0x02, /* 40-59 */
	0x00, 0x00, 0x00, 0x00, 0x11,                               /* 60-69 */
};

/* what each climate draws: of thirty-two equal chances, the weather of the first eight (a nibble each); the rest are clear */
static const uint32_t MOD_CLIMATE_DRAWS[8] = {
	0x00002411, /* temperate: rain 2, mist, storm */
	0x00422111, /* jungle: rain 3, storm 2, mist */
	0x00044221, /* mountain: rain, storm 2, mist 2 */
	0x00005555, /* desert: sandstorm 4 */
	0x00002155, /* savanna: sandstorm 2, rain, storm */
	0x00033333, /* cold: blizzard 5 */
	0x00002111, /* misty woods (the mist is always there): rain 3, storm */
	0x00000144, /* wasteland: mist 2, rain */
};

typedef struct {
	int8_t vx, vy;       /* a particle's pixels per tick (a particle goes 12/16 to 19/16 of it) */
	int8_t dx, dy;       /* a line's reach; 0, 0 = a flake */
	uint8_t count;
	uint8_t color[3];    /* the particles, added to the picture */
	uint8_t tint[3];     /* a sheet over the whole picture */
	uint8_t tintMode;    /* its GPU blending: 1 added, 2 subtracted */
} ModWeatherLook;

static const ModWeatherLook MOD_WEATHER_LOOK[5] = {
	{ -3, 15, -2, 10, 44, { 0x38, 0x40, 0x50 }, { 0x0c, 0x0c, 0x06 }, 2 }, /* light rain */
	{ -8, 19, -5, 13, 90, { 0x40, 0x48, 0x58 }, { 0x24, 0x24, 0x14 }, 2 }, /* storm */
	{ -13, 6, 0, 0, 120, { 0xf0, 0xf0, 0xf8 }, { 0x2c, 0x30, 0x38 }, 1 },  /* blizzard */
	{ 0, 0, 0, 0, 0, { 0, 0, 0 }, { 0x1c, 0x1c, 0x20 }, 1 },               /* mist */
	{ -17, 2, -14, 1, 80, { 0x70, 0x58, 0x2c }, { 0x30, 0x22, 0x0a }, 1 }, /* sandstorm */
};

uint8_t MOD_WEATHER;              /* the weather drawn now: 0 clear, else MOD_WEATHER_* */
static uint8_t modWeatherLevel;   /* how much of it: 0-16 (it comes and goes over a few seconds) */
static uint16_t modWeatherTick;
static int16_t modWeatherScreen = -1;

/* Weather sound (SL bank, always loaded): the noise loop of effect 29 (program 1, tone 13), pitched by the key note, plays
 * on one effect voice for as long as the weather lasts and follows its level; thunder is effect 17 (tone 1) a moment after
 * a flash. The note is a pitch (the sample's root is 118: 73 is a low rush, 24 higher a hiss); 0 is silence. */
extern uint32_t getNextFreeChannel(int32_t arg);

static const uint8_t MOD_WEATHER_NOTE[5] = { 94, 92, 76, 0, 73 };   /* rain, storm, blizzard, mist, sandstorm */
static const uint8_t MOD_WEATHER_VOL[5] = { 14, 20, 18, 0, 18 };    /* the loudest the loop gets, of 127 */
static int8_t modWeatherVoice = -1;
static uint8_t modWeatherVoiceVol;

static void weatherSoundOff(void)
{
	if (modWeatherVoice >= 0) {
		if (SpuGetKeyStatus(1 << modWeatherVoice) == SPU_ON) {
			SsUtAutoVol(modWeatherVoice, modWeatherVoiceVol, 0, 6);
			SsUtKeyOffV(modWeatherVoice);
		}
		modWeatherVoice = -1;
	}
}

/* once a tick, with the weather's level and the tick of its lightning (-1 when there is none) */
static void tickWeatherSound(int32_t level, int32_t bolt)
{
	int32_t vol, note;

	note = MOD_WEATHER ? MOD_WEATHER_NOTE[MOD_WEATHER - 1] : 0;
	if (level == 0 || note == 0) {
		weatherSoundOff();
		return;
	}
	vol = MOD_WEATHER_VOL[MOD_WEATHER - 1] * level >> 4;
	if (modWeatherVoice >= 0 && SpuGetKeyStatus(1 << modWeatherVoice) != SPU_ON) {
		modWeatherVoice = -1; /* a battle, a menu or another effect took the voice: start again below */
	}
	if (modWeatherVoice < 0) {
		if ((modWeatherTick & 15) == 0) {
			modWeatherVoice = getNextFreeChannel(0);
			modWeatherVoiceVol = vol;
			SsUtKeyOnV(modWeatherVoice, 1, 1, 13, note, 0, vol, vol);
		}
	} else if (vol != modWeatherVoiceVol) {
		SsUtAutoVol(modWeatherVoice, modWeatherVoiceVol, vol, 6);
		modWeatherVoiceVol = vol;
	}
	if (bolt == 30) { /* the thunder comes after the flash */
		vol = getNextFreeChannel(0);
		SsUtKeyOnV(vol, 1, 1, 1, 50, 0, 40, 40);
	}
}

/* the weather the calendar gives the current screen */
int32_t modWeatherOf(void)
{
	return modWeatherAt(CURRENT_SCREEN);
}

int32_t modWeatherAt(int32_t screen)
{
	MapEntry *entry = getScreenEntry(screen);
	uint32_t climate;
	uint32_t draw;

	/* switched off in OPTIONS; no day and night: indoors. Overdell Cemetery (area 19, screen 35) is outdoors without
	 * day and night: it has its climate all the same */
	if (!MOD_OPT_WEATHER || ((entry->flags & 0x40) && (uint8_t)entry->loadingName != 19)) {
		return 0;
	}
	if (isNewScreen(screen)) {
		climate = (getScreenFlags(screen) >> SCREEN_FLAG_CLIMATE_SHIFT) & 15;
	} else {
		climate = (uint8_t)entry->loadingName;
		climate = climate < 70 ? (MOD_AREA_CLIMATE[climate >> 1] >> ((climate & 1) * 4)) & 15 : 0;
	}
	if (climate == 0 || climate > 8) {
		return 0;
	}
	draw = (((YEAR * 30 + DAY) * 6 + HOUR / 4) * 16 + climate) * 0x9E3779B1u;
	draw = ((draw ^ (draw >> 15)) * 0x85EBCA6Bu) >> 27;
	if (draw >= 8) {
		return 0;
	}
	return (MOD_CLIMATE_DRAWS[climate - 1] >> (draw * 4)) & 15;
}

static void tickWeather(void)
{
	int32_t now = modWeatherOf();
	int32_t bolt, n;

	modWeatherTick = (modWeatherTick + 1) & 0xfff;
	if (modWeatherScreen != CURRENT_SCREEN) { /* arriving: the weather is already there */
		modWeatherScreen = CURRENT_SCREEN;
		MOD_WEATHER = now;
		modWeatherLevel = now ? 16 : 0;
		tickWeatherSound(modWeatherLevel, -1);
		return;
	}
	if (now == MOD_WEATHER) {
		if (now && modWeatherLevel < 16 && (modWeatherTick & 7) == 0) {
			modWeatherLevel++;
		}
	} else if (modWeatherLevel == 0) {
		MOD_WEATHER = now;
	} else if ((modWeatherTick & 7) == 0) {
		modWeatherLevel--;
	}
	bolt = -1;
	if (MOD_WEATHER == MOD_WEATHER_STORM && modWeatherLevel == 16) { /* the lightning of renderWeather: flash at 0 */
		n = ((modWeatherTick >> 7) * 0x9E3779B1u) >> 24;
		if (n & 0x80) {
			bolt = (modWeatherTick & 127) - (n & 63);
		}
	}
	tickWeatherSound(modWeatherLevel, bolt);
}

static void weatherBlend(GsOT_TAG *ot, int32_t mode)
{
	DR_TPAGE *page = (DR_TPAGE *)GsGetWorkBase();

	setDrawTPage(page, 1, 1, getTPage(0, mode, 0, 0));
	addPrim(ot, page);
	GsSetWorkBase((PACKET *)&page[1]);
}

static void weatherSheet(GsOT_TAG *ot, int32_t r, int32_t g, int32_t b)
{
	TILE *tile = (TILE *)GsGetWorkBase();

	setTile(tile);
	setSemiTrans(tile, 1);
	setRGB0(tile, r, g, b);
	setXY0(tile, -MOD_SCREEN_HALF, -120);
	setWH(tile, MOD_SCREEN_W, 240);
	addPrim(ot, tile);
	GsSetWorkBase((PACKET *)&tile[1]);
}

/* The primitives of one ordering table entry are drawn last added first: each group is added before its blending. */
static void renderWeather(void)
{
	const ModWeatherLook *look;
	GsOT_TAG *ot = &ACTIVE_ORDERING_TABLE->org[21];
	LINE_F2 *line;
	POLY_G4 *bank;
	TILE *flake;
	int32_t level = modWeatherLevel;
	int32_t time, i, n, x, y, speed, flash;

	if (level == 0 || MOD_WEATHER == 0) {
		return;
	}
	look = &MOD_WEATHER_LOOK[MOD_WEATHER - 1];
	time = ((modWeatherTick << 12) + MOD_RENDER_ALPHA) >> 4; /* ticks, 8 fraction bits */

	n = look->count * level >> 4;
	for (i = 0; i < n; i++) {
		speed = 12 + (i & 7);
		x = ((uint32_t)i * 0x9E3779B1u >> 16) + ((look->vx * speed * time) >> 12) - MAP_TILE_DATA.cameraX;
		y = ((uint32_t)i * 0x7F4A7C15u >> 16) + ((look->vy * speed * time) >> 12) - MAP_TILE_DATA.cameraY;
		x = x % MOD_SCREEN_W;
		if (x < 0) {
			x += MOD_SCREEN_W;
		}
		x -= MOD_SCREEN_HALF;
		y = (y & 255) - 128;
		if (look->dx == 0 && look->dy == 0) {
			flake = (TILE *)GsGetWorkBase();
			setTile(flake);
			setRGB0(flake, look->color[0], look->color[1], look->color[2]);
			setXY0(flake, x, y);
			setWH(flake, 2 + (i & 1), 2 + (i & 1));
			addPrim(ot, flake);
			GsSetWorkBase((PACKET *)&flake[1]);
		} else {
			line = (LINE_F2 *)GsGetWorkBase();
			setLineF2(line);
			setSemiTrans(line, 1);
			setRGB0(line, look->color[0], look->color[1], look->color[2]);
			setXY2(line, x, y, x + look->dx, y + look->dy);
			addPrim(ot, line);
			GsSetWorkBase((PACKET *)&line[1]);
		}
	}

	if (MOD_WEATHER == MOD_WEATHER_MIST) { /* three banks of mist drifting across, each brightest in its middle */
		for (i = 0; i < 6; i++) {
			n = 0x26 * level >> 4;
			x = (i >> 1) * 0x6000 + ((((i >> 1) + 2) * time) >> 3) - (MAP_TILE_DATA.cameraX << 6);
			x = (((uint32_t)x >> 6) % (MOD_SCREEN_W + 240)) - MOD_SCREEN_HALF - 240 + (i & 1) * 120;
			bank = (POLY_G4 *)GsGetWorkBase();
			setPolyG4(bank);
			setSemiTrans(bank, 1);
			setXY4(bank, x, -120, x + 120, -120, x, 120, x + 120, 120);
			flash = (i & 1) ? n : 0;
			setRGB0(bank, flash, flash, flash);
			setRGB2(bank, flash, flash, flash);
			flash = n - flash;
			setRGB1(bank, flash, flash, flash);
			setRGB3(bank, flash, flash, flash);
			addPrim(ot, bank);
			GsSetWorkBase((PACKET *)&bank[1]);
		}
	}

	flash = 0;
	if (MOD_WEATHER == MOD_WEATHER_STORM && level == 16) { /* lightning: now and then, two short flashes */
		i = ((modWeatherTick >> 7) * 0x9E3779B1u) >> 24;
		n = (modWeatherTick & 127) - (i & 63);
		if ((i & 0x80) && (n == 0 || n == 3)) {
			flash = n == 0 ? 0x50 : 0x38;
		}
	}
	if (flash) {
		weatherSheet(ot, flash, flash, flash);
	}
	weatherBlend(ot, 1); /* particles, mist and lightning are added to the picture */

	weatherSheet(ot, look->tint[0] * level >> 4, look->tint[1] * level >> 4, look->tint[2] * level >> 4);
	weatherBlend(ot, look->tintMode);
}

int32_t isMistActive(void)
{
	if (isNewScreen(CURRENT_SCREEN)) { /* MOD (screens beyond 255): the record's flag (the far layer's CLUT row 0x80) */
		return (getScreenFlags(CURRENT_SCREEN) & SCREEN_FLAG_MIST) != 0;
	}
	if (!((CURRENT_SCREEN >= 115 && CURRENT_SCREEN < 120) ||
	      CURRENT_SCREEN == 121 || CURRENT_SCREEN == 163 ||
	      CURRENT_SCREEN == 220)) {
		return 0;
	}
	if (((CURRENT_SCREEN != 0xa3) && (CURRENT_SCREEN != 0xdc)) ||
	    (isTriggerSet(0x155) != 1)) {
		return 1;
	}
	return 0;
}

void tickMist(void)
{
	int16_t cameraDeltaX;
	int16_t cameraDeltaY;

	if ((CURRENT_SCREEN != 0xdc) && (isTriggerSet(0x94) == 1)) {
		MIST_CLUT_Y[0] = 0xc0;
		MIST_CLUT_Y[1] = 0x80;
	}

	cameraDeltaX = CAMERA_X_PREVIOUS - (int16_t)MAP_TILE_DATA.cameraX;
	cameraDeltaY = CAMERA_Y_PREVIOUS - (int16_t)MAP_TILE_DATA.cameraY;
	MIST_X_OFFSETS[0] += cameraDeltaX;
	if (PLAYTIME_FRAMES % 2 == 0) {
		MIST_X_OFFSETS[0]--;
	}
	if (MIST_X_OFFSETS[0] >= 0xa0) {
		MIST_X_OFFSETS[0] -= 0x280;
	}
	if (MIST_X_OFFSETS[0] < -0x1df) {
		MIST_X_OFFSETS[0] += 0x280;
	}

	MIST_X_OFFSETS[1] = MIST_X_OFFSETS[0] + 0x140;
	if (MIST_X_OFFSETS[1] >= 0xa0) {
		MIST_X_OFFSETS[1] -= 0x280;
	}
	if (MIST_X_OFFSETS[1] < -0x1df) {
		MIST_X_OFFSETS[1] += 0x280;
	}

	MAIN_D_80134228[0] += (int16_t)(cameraDeltaX * 12 / 10);
	if (PLAYTIME_FRAMES % 2 == 0) {
		MAIN_D_80134228[0]++;
	}
	if (MAIN_D_80134228[0] >= 0x1e0) {
		MAIN_D_80134228[0] -= 0x280;
	}
	if (MAIN_D_80134228[0] < -0x9f) {
		MAIN_D_80134228[0] += 0x280;
	}

	MAIN_D_80134228[1] = MAIN_D_80134228[0] + 0x140;
	if (MAIN_D_80134228[1] >= 0x1e0) {
		MAIN_D_80134228[1] -= 0x280;
	}
	if (MAIN_D_80134228[1] < -0x9f) {
		MAIN_D_80134228[1] += 0x280;
	}
	if (MAIN_D_80134228[1] >= 0x1e0) {
		MAIN_D_80134228[1] -= 0x280;
	}
	if (MAIN_D_80134228[1] < -0x9f) {
		MAIN_D_80134228[1] += 0x280;
	}

	MIST_Y_OFFSETS[0] += cameraDeltaY;
	if (MIST_Y_OFFSETS[0] >= 0x78) {
		MIST_Y_OFFSETS[0] -= 0x1e0;
	}
	if (MIST_Y_OFFSETS[0] < -0x167) {
		MIST_Y_OFFSETS[0] += 0x1e0;
	}
	MIST_Y_OFFSETS[1] = MIST_Y_OFFSETS[0] + 0xf0;
	if (MIST_Y_OFFSETS[1] >= 0x78) {
		MIST_Y_OFFSETS[1] -= 0x1e0;
	}
	if (MIST_Y_OFFSETS[1] < -0x167) {
		MIST_Y_OFFSETS[1] += 0x1e0;
	}
}

void renderMist(void)
{
	POLY_FT4 *prim;
	int32_t i;

	for (i = 0; i < 8; i++) {
		prim = (POLY_FT4 *)GsGetWorkBase();
		SetPolyFT4(prim);
		SetSemiTrans(prim, 1);
		if (i < 4) {
			prim->tpage = GetTPage(0, 3, 0x2c0, 0);
			prim->clut = GetClut(0, 0x1e6);
			setPosDataPolyFT4(prim, MIST_X_OFFSETS[i % 2] + MOD_MIST_SHIFT[0],
			                  MIST_Y_OFFSETS[i / 2] + MOD_MIST_SHIFT[1], 0x140,
			                  0xf0);
			setRGB0(prim, 0x96, 0x96, 0x96);
		} else {
			prim->tpage = GetTPage(0, 1, 0x2c0, 0);
			if (CURRENT_SCREEN == 0xa3 || CURRENT_SCREEN == 0xdc) {
				prim->clut = GetClut(0, 0x1e6);
			} else if (CURRENT_SCREEN == 0x77) {
				prim->clut = GetClut(MIST_CLUT_Y[0],
				                     0x1e6);
			} else {
				prim->clut = GetClut(MIST_CLUT_Y[1],
				                     0x1e6);
			}
			/* MOD (fps): + the camera interpolation of the pass */
			prim->x0 = MAIN_D_80134228[i % 2] + MOD_MIST_SHIFT[2];
			prim->x1 = MAIN_D_80134228[i % 2] + MOD_MIST_SHIFT[2] - 0x140;
			prim->x2 = MAIN_D_80134228[i % 2] + MOD_MIST_SHIFT[2];
			prim->x3 = MAIN_D_80134228[i % 2] + MOD_MIST_SHIFT[2] - 0x140;
			prim->y0 = MIST_Y_OFFSETS[(i - 4) / 2] + MOD_MIST_SHIFT[1];
			prim->y1 = MIST_Y_OFFSETS[(i - 4) / 2] + MOD_MIST_SHIFT[1];
			prim->y2 = MIST_Y_OFFSETS[(i - 4) / 2] + MOD_MIST_SHIFT[1] + 0xf0;
			prim->y3 = MIST_Y_OFFSETS[(i - 4) / 2] + MOD_MIST_SHIFT[1] + 0xf0;
			setRGB0(prim, 0x50, 0x50, 0x50);
		}
		if (MOD_WIDE_W) { /* MOD (wide view): the two sheets stretched over the wider picture */
			prim->x0 = prim->x0 * MOD_SCREEN_W / 320;
			prim->x1 = prim->x1 * MOD_SCREEN_W / 320;
			prim->x2 = prim->x2 * MOD_SCREEN_W / 320;
			prim->x3 = prim->x3 * MOD_SCREEN_W / 320;
		}
		setUVDataPolyFT4(prim, 0, 0, 0xff, 0xc8);
		AddPrim(&ACTIVE_ORDERING_TABLE->org[20], prim);
		prim++;
		GsSetWorkBase((PACKET *)prim);
	}
}

/* The snowflake's movement (late tick). Returns this tick's horizontal
 * jitter, which is added to x where the flake is drawn. */
int8_t tickSnowflake(LocalMapObjectInstance *inst)
{
	int32_t randomRange = MOD_SNOW_RANGE[inst->animSprites[0] & 7];
	int8_t horizontalMovement;
	int8_t chance;

	if ((horizontalMovement = randomLimit(randomRange)) > (randomRange / 2)) {
		horizontalMovement = -(horizontalMovement % (randomRange / 2));
	}

	if (randomRange == 6) { /* kinds 0, 3 and 4 drift */
		if ((CURRENT_FRAME % 3) == 0) {
			inst->x += horizontalMovement;
		}
		if (inst->x >= 0x141) {
			inst->x = 0;
		}
		if (inst->x < 0) {
			inst->x = 0x140;
		}
	}

	inst->y += MOD_SNOW_FALL[inst->animSprites[0] & 7];
	if ((inst->y >= 0x83) && (inst->animSprites[0] != 2)) {
		chance = randomLimit(10);
		if ((chance < 2) && (inst->currentFrame == 0)) {
			inst->currentFrame++;
			inst->timer = 0;
		}
		if ((inst->currentFrame >= 2) &&
		    (inst->animSprites[inst->currentFrame + 1] == -1)) {
			inst->currentFrame = 0;
			inst->y = 0;
		}
	}
	if (inst->y >= 0xf1) {
		inst->y = 0;
	}
	return horizontalMovement;
}

/* inst->x already includes the jitter (see tickMapOverlays) */
void buildSnowflakePrim(POLY_FT4 *prim, LocalMapObjectInstance *inst,
                        LocalMapObject *obj)
{
	setPosDataPolyFT4(prim, inst->x * MOD_SCREEN_W / 320 - MOD_SCREEN_HALF, /* MOD (wide view): spread over the picture */
	                  inst->y - 0x78, obj->width, obj->height);
	setRGB0(prim, 0x80, 0x80, 0x80);
	setUVDataPolyFT4(prim, obj->texX % 256, obj->texY % 256,
	                 obj->width - 1, obj->height - 1);
	prim->tpage = GetTPage(0, obj->transparency,
	                       (obj->texX / 256 << 6) + 0x180, 0);
	prim->clut = GetClut(obj->clut * 16, 0x1e6);
}

void buildMapOverlayPrim(POLY_FT4 *prim, LocalMapObjectInstance *inst,
                         LocalMapObject *obj, int16_t arg3, int16_t arg4,
                         int8_t mode)
{
	if (mode == 0) {
		setPosDataPolyFT4(prim,
		                  ((inst->x - 160) - ((int16_t)arg3 - (160 - DRAWING_OFFSET_X))),
		                  ((inst->y - 120) - ((int16_t)arg4 - (120 - DRAWING_OFFSET_Y))),
		                  obj->width, obj->height);
	} else {
		setPosDataPolyFT4(prim, inst->x, inst->y, obj->width,
		                  obj->height);
	}

	setRGB0(prim, 128, 128, 128);

	if (((obj->texX % 256) + obj->width) < 256) {
		if (((obj->texY % 256) + obj->height) < 256) {
			goto fit;
		}
	}
	setUVDataPolyFT4(prim, obj->texX % 256, obj->texY % 256,
	                 (obj->width - 1), (obj->height - 1));
	goto clut;

fit:
	setUVDataPolyFT4(prim, obj->texX % 256, obj->texY % 256, obj->width,
	                 obj->height);

clut:
	if (obj->clut == -1) {
		prim->tpage = GetTPage(1, obj->transparency,
		                       ((obj->texX / 256) << 7) + 384, 0);
		prim->clut = GetClut(0, 480);
	} else if (obj->clut < 16) {
		prim->tpage = GetTPage(0, obj->transparency,
		                       ((obj->texX / 256) << 6) + 384, 0);
		prim->clut = GetClut(obj->clut << 4, 486);
	} else {
		prim->tpage = GetTPage(1, obj->transparency,
		                       ((obj->texX / 256) << 7) + 384, 0);
		prim->clut = GetClut(0, obj->clut + 468);
	}
}

void createNinjamonEffect(void)
{
	int32_t i;

	NINJAMON_FX_COUNTER = 0;
	storeMapObjectPosition(NINJAMON_EFFECT_X, NINJAMON_EFFECT_Y, 0, 0x29);
	for (i = 0; i < 0x29; i++) {
		NINJAMON_EFFECT_X_OFFSET[i] = randomLimit(10) + 12;
		NINJAMON_EFFECT_Y_OFFSET[i] = randomLimit(10) + 3;
	}
	addObjectLate(0xfba, 0, NULL, lateTickNinjamonEffect, NULL);
}

void storeMapObjectPosition(int16_t *outX, int16_t *outY, uint8_t startIndex,
                            int16_t count)
{
	int32_t i;

	for (i = 0; i < count; i++) {
		*outX++ = MAP_TILE_DATA.objects[startIndex + i].x;
		*outY++ = MAP_TILE_DATA.objects[startIndex + i].y;
	}
}

/* MOD (fps): it only moves the map sprites, so it runs as a late tick (it
 * used to be the object's render). */
void renderNinjamonEffect(int32_t instanceId)
{
	lateTickNinjamonEffect(instanceId);
}

void lateTickNinjamonEffect(int32_t instanceId)
{
	LocalMapObjectInstance *data;
	int32_t i;

	data = MAP_TILE_DATA.objects;
	for (i = 0; i < 0x29; i++) {
		data->x += NINJAMON_EFFECT_X_OFFSET[i];
		data->y += NINJAMON_EFFECT_Y_OFFSET[i];
		if (data->x > 0xa0) {
			data->x = NINJAMON_EFFECT_X[i];
			data->y = NINJAMON_EFFECT_Y[i];
			NINJAMON_EFFECT_X_OFFSET[i] = randomLimit(10) + 12;
			NINJAMON_EFFECT_Y_OFFSET[i] = randomLimit(10) + 3;
		}
		data->orderValue = 10;
		data++;
	}
	NINJAMON_FX_COUNTER++;
	if (NINJAMON_FX_COUNTER >= 0x3c) {
		data = MAP_TILE_DATA.objects;
		i = 0;
		while (i < 0x29) {
			data->flag = 1;
			i++;
			data++;
		}
		removeObject(0xfba, 0);
	}
}

void loadMapObjectPosition(int16_t *xData, int16_t *yData, int16_t startIndex,
                           int16_t count)
{
	int32_t i;

	for (i = 0; i < count; i++) {
		MAP_TILE_DATA.objects[startIndex + i].x = *xData++;
		MAP_TILE_DATA.objects[startIndex + i].y = *yData++;
		MAP_TILE_DATA.objects[startIndex + i].flag &= ~0x10;
	}
}

int32_t moveMapObjectsWithLimit(uint8_t startIndex, int16_t count, int16_t dx,
                                int16_t dy, int16_t limitX, int16_t limitY)
{
	int32_t i;

	for (i = 0; i < count; i++) {
		MAP_TILE_DATA.objects[startIndex + i].x += dx;
		MAP_TILE_DATA.objects[startIndex + i].y += dy;
	}
	if (dx > 0) {
		if (MAP_TILE_DATA.objects[startIndex].x >= limitX) {
			return 1;
		}
	} else if (dx < 0) {
		if (MAP_TILE_DATA.objects[startIndex].x <= limitX) {
			return 1;
		}
	}
	if (dy > 0) {
		if (MAP_TILE_DATA.objects[startIndex].y >= limitY) {
			return 1;
		}
	} else if (dy < 0) {
		if (MAP_TILE_DATA.objects[startIndex].y <= limitY) {
			return 1;
		}
	}
	return 0;
}

int32_t tickMoveObjectTo(uint8_t objectIndex, uint8_t moveIndex,
                         int8_t steps, int16_t targetX, int16_t targetY)
{
	if (MAP_OBJECT_MOVE_TO_DATA[moveIndex] == 0) {
		MOVE_OBJECT_DELTA_X[moveIndex] =
			(targetX - MAP_TILE_DATA.objects[objectIndex].x) / steps;
		MOVE_OBJECT_DELTA_Y[moveIndex] =
			(targetY - MAP_TILE_DATA.objects[objectIndex].y) / steps;
		MAP_OBJECT_MOVE_TO_DATA[moveIndex] = 1;
	}

	MAP_TILE_DATA.objects[objectIndex].x += MOVE_OBJECT_DELTA_X[moveIndex];
	MAP_TILE_DATA.objects[objectIndex].y += MOVE_OBJECT_DELTA_Y[moveIndex];

	if (MOVE_OBJECT_DELTA_X[moveIndex] > 0) {
		if (MAP_TILE_DATA.objects[objectIndex].x >= targetX) {
			MAP_TILE_DATA.objects[objectIndex].x = targetX;
		}
	} else if (MOVE_OBJECT_DELTA_X[moveIndex] < 0) {
		if (MAP_TILE_DATA.objects[objectIndex].x <= targetX) {
			MAP_TILE_DATA.objects[objectIndex].x = targetX;
		}
	} else {
		MAP_TILE_DATA.objects[objectIndex].x = targetX;
	}

	if (MOVE_OBJECT_DELTA_Y[moveIndex] > 0) {
		if (MAP_TILE_DATA.objects[objectIndex].y >= targetY) {
			MAP_TILE_DATA.objects[objectIndex].y = targetY;
		}
	} else if (MOVE_OBJECT_DELTA_Y[moveIndex] < 0) {
		if (MAP_TILE_DATA.objects[objectIndex].y <= targetY) {
			MAP_TILE_DATA.objects[objectIndex].y = targetY;
		}
	} else {
		MAP_TILE_DATA.objects[objectIndex].y = targetY;
	}

	if (MAP_TILE_DATA.objects[objectIndex].x == targetX &&
	    MAP_TILE_DATA.objects[objectIndex].y == targetY) {
		MAP_OBJECT_MOVE_TO_DATA[moveIndex] = 0;
		return 1;
	}
	return 0;
}

void moveMapObjects(uint8_t startIndex, int16_t count, int16_t dx, int16_t dy)
{
	int32_t i;

	for (i = 0; i < count; i++) {
		MAP_TILE_DATA.objects[startIndex + i].x += dx;
		MAP_TILE_DATA.objects[startIndex + i].y += dy;
	}
}

void setMapObjectsFlag(int16_t start, int16_t count, int8_t flag)
{
	int32_t i;

	for (i = 0; i < count; i++) {
		MAP_TILE_DATA.objects[start + i].flag = flag;
	}
}

void getDrawPosition(SVECTOR *worldPos, int16_t *outX, int16_t *outY)
{
	SVECTOR screen;

	SetRotMatrix(&GsWSMATRIX);
	SetTransMatrix(&GsWSMATRIX);
	gte_ldv0(worldPos);
	gte_rtps();
	gte_stsxy(&screen);
	*outX = DRAWING_OFFSET_X + (screen.vx + (int16_t)MAP_TILE_DATA.cameraX);
	*outY = DRAWING_OFFSET_Y + (screen.vy + MAP_TILE_DATA.cameraY);
}

void spawnSpriteAtLocation(int16_t x, int16_t y, int16_t z, int16_t sprite,
                           int16_t count)
{
	SVECTOR position;
	int16_t positionsX[30];
	int16_t positionsY[30];
	int16_t screenX;
	int16_t screenY;
	int32_t j;
	int32_t i;

	position.vx = x;
	position.vy = y;
	position.vz = z;
	getDrawPosition(&position, &screenX, &screenY);

	for (i = 0; i < count; i++) {
		for (j = 0; j < 8; j++) {
			if (MAP_TILE_DATA.objects[(long)sprite + i]
			            .animSprites[j] != -2) {
				break;
			}
		}
		positionsX[i] =
			screenX -
			LOCAL_MAP_OBJECTS[MAP_TILE_DATA.objects[(long)sprite + i]
		                                  .animSprites[j]]
					.width /
				2;
		positionsY[i] =
			screenY -
			LOCAL_MAP_OBJECTS[MAP_TILE_DATA.objects[(long)sprite + i]
		                                  .animSprites[j]]
					.height /
				2;
	}

	loadMapObjectPosition(positionsX, positionsY, sprite, count);
}

void spawnSpriteAtEntity(int32_t scriptId, int8_t nodeId, int16_t sprite)
{
	Entity *entity;
	MATRIX *m;

	entity = getEntityFromScriptId((uint8_t *)&scriptId);
	m = &entity->posData[nodeId].posMatrix.workm;
	spawnSpriteAtLocation(m->t[0], m->t[1], m->t[2], sprite, 1);
}

void resetMapObjectAnimation(uint8_t startIndex, int16_t count)
{
	int32_t i;

	for (i = 0; i < count; i++) {
		MAP_TILE_DATA.objects[startIndex + i].timer = 0;
		MAP_TILE_DATA.objects[startIndex + i].currentFrame = 0;
	}
}

int32_t tickRemoveMist(void)
{
	MIST_CLUT_Y[0] += 0x10;
	MIST_CLUT_Y[1] += 0x10;

	if (MIST_CLUT_Y[0] >= 0xc0) {
		MIST_CLUT_Y[0] = 0xc0;
		MIST_CLUT_Y[1] = 0x80;
		return 1;
	}

	return 0;
}

void loadMapDigimon(int16_t *data, int16_t mapId)
{
	Stats *stats;
	int16_t digimonCount;
	int16_t count;
	MapDigimonPath *path;
	int32_t i;
	int32_t j;

	digimonCount = *data++;
	if (SCREEN_ENTRY(mapId).flags & 0x80) {
		for (i = 0; i < digimonCount; i++) {
			MAP_DIGIMON_TABLE[i].typeId = *data++;
			MAP_DIGIMON_TABLE[i].followMode = *data++;
			MAP_DIGIMON_TABLE[i].posX = *data++;
			MAP_DIGIMON_TABLE[i].posY = *data++;
			MAP_DIGIMON_TABLE[i].posZ = *data++;
			MAP_DIGIMON_TABLE[i].rotX = *data++;
			MAP_DIGIMON_TABLE[i].rotY = *data++;
			MAP_DIGIMON_TABLE[i].rotZ = *data++;
			MAP_DIGIMON_TABLE[i].trackingRange = *data++;
			NPC_ENTITIES[i].unk2 = *data++;
			NPC_ENTITIES[i].scriptId = *data++;
			stats = &NPC_ENTITIES[i].digimonEntity.stats;
			stats->base.hp = *data++;
			stats->base.mp = *data++;
			stats->current.currentHP = *data++;
			stats->current.currentMP = *data++;
			stats->base.off = *data++;
			stats->base.def = *data++;
			stats->base.speed = *data++;
			stats->base.brain = *data++;
			NPC_ENTITIES[i].bits = *data++;
			if (!MOD_OPT_NEW_DIGIMON && MAP_DIGIMON_TABLE[i].typeId >= 478 && MAP_DIGIMON_TABLE[i].typeId <= 480) {
				/* MOD (Chaos Generals): with NEW DIGIMON off the rematch slot is the original Machinedramon, sheet and bits included */
				stats->base.hp = 9999;
				stats->base.mp = 9999;
				stats->current.currentHP = 9999;
				stats->current.currentMP = 9999;
				stats->base.off = 999;
				stats->base.def = 800;
				stats->base.speed = 800;
				stats->base.brain = 800;
				NPC_ENTITIES[i].bits = 9999;
			}
			stats->current.chargeMode = *data++;
			NPC_ENTITIES[i].unk1 = *data++;
			stats->base.moves[0] = *data++;
			stats->base.moves[1] = *data++;
			stats->base.moves[2] = *data++;
			stats->base.moves[3] = *data++;
			stats->base.movesPrio[0] = *data++;
			stats->base.movesPrio[1] = *data++;
			stats->base.movesPrio[2] = *data++;
			stats->base.movesPrio[3] = *data++;
			NPC_ENTITIES[i].flee.vx = *data++;
			NPC_ENTITIES[i].flee.vy = *data++;
			NPC_ENTITIES[i].flee.vz = *data++;
			MAP_DIGIMON_TABLE[i].animation = 0;
			path = &MAP_DIGIMON_TABLE[i].path;
			count = *data++;
			for (j = 0; j < 8; j++) {
				path->aiSections[j] = *data++;
			}
			for (j = 0; j < count; j++) {
				path->waypoints[j].vx = *data++;
				path->waypoints[j].vy = *data++;
				path->waypoints[j].vz = *data++;
			}
			path->activeSection = 0;
		}
	}
}

void loadNPCModel(DigimonId digimonId) /* MOD: was u8 */
{
	digimonId = npcSpeciesType(digimonId, 0);
	thunkLoadMMD(digimonId, 0);
}

/* MOD (Chaos summoning): the boss summoning effect (EAB) only plays on NPC slot 0, which on the summit is
 * Machinedramon's. A script that spawns Chaosdramon there gets the species and battle data of the map's own
 * Chaosdramon in slot 0 (position, facing and script id stay slot 0's), and its voice in the effect's sound bank
 * (loaded for Machinedramon by load_ending_boss, which runs first). The next map load restores the slot. */
static void takeOverBossSlot(DigimonId type)
{
	int32_t i;

	for (i = 1; i < 8; i++) {
		if (MAP_DIGIMON_TABLE[i].typeId == type) {
			MAP_DIGIMON_TABLE[0].typeId = type;
			NPC_ENTITIES[0].digimonEntity.stats = NPC_ENTITIES[i].digimonEntity.stats;
			NPC_ENTITIES[0].bits = NPC_ENTITIES[i].bits;
			readVBALLSection(5, type);
			return;
		}
	}
}

int32_t scriptSetDigimon(DigimonId type, uint8_t slot, uint8_t autotalk) /* MOD: type was u8 */
{
	type = npcSpeciesType(type, 0);
	/* MOD (Chaos summoning): NeoCrimson comes out the same way, after the fight with Chaosdramon */
	if (slot == 0 && (type == 289 || type == 402) &&
	    (MAP_DIGIMON_TABLE[0].typeId == 115 || MAP_DIGIMON_TABLE[0].typeId == 289)) {
		takeOverBossSlot(type);
	}
	if (type != npcSpeciesType(MAP_DIGIMON_TABLE[slot].typeId, 0)) {
		return 0;
	}
	if (ENTITY_TABLE[slot + 2] != NULL) {
		removeEntity(ENTITY_TABLE[slot + 2]->type, slot + 2);
	}
	ENTITY_TABLE[slot + 2] = &NPC_ENTITIES[slot].digimonEntity.entity;
	initializeDigimonObject(type, slot + 2, NPCEntityTick);
	setEntityPosition(slot + 2, MAP_DIGIMON_TABLE[slot].posX,
	                  MAP_DIGIMON_TABLE[slot].posY,
	                  MAP_DIGIMON_TABLE[slot].posZ);
	setEntityRotation(slot + 2, MAP_DIGIMON_TABLE[slot].rotX,
	                  MAP_DIGIMON_TABLE[slot].rotY,
	                  MAP_DIGIMON_TABLE[slot].rotZ);
	setupEntityMatrix(slot + 2);
	startAnimation(ENTITY_TABLE[slot + 2],
	               MAP_DIGIMON_TABLE[slot].animation);
	NPC_ENTITIES[slot].autotalk = autotalk;
	NPC_IS_WALKING_TOWARDS[slot] = 0;
	ENTITY_TABLE[slot + 2]->isOnMap = 1;
	ENTITY_TABLE[slot + 2]->isOnScreen =
		entityIsOffScreen(ENTITY_TABLE[slot + 2], 0x140, 0xf0) ^ 1;
	return 1;
}

void NPCEntityTick(int32_t instanceId)
{
	if (ENTITY_TABLE[instanceId]->isOnMap == 0) {
		return;
	}

	switch (GAME_STATE) {
	case 0:
		NPCEntityTickOverworld(instanceId, &MAP_DIGIMON_TABLE[instanceId - 2]);
		break;
	case 1:
	case 2:
	case 3:
		NPCEntityTickBattle(instanceId);
		break;
	case 4:
	case 5:
		STD_tickNPCTournament(instanceId);
		break;
	}
}

void scriptUnloadEntity(uint8_t scriptId)
{
	Entity *entity;
	int32_t i;

	/* MOD (absent NPC): getEntityFromScriptId returns an undefined value when no
	 * placed Digimon has this script id (a story .leave() on an NPC that the
	 * map's presence rules never spawned, or that already left). Freeing the
	 * garbage entity corrupted the heap, and a later big load hung. Unload only
	 * an entity that exists; the tamer and partner ids keep their old path. */
	if (scriptId != 0xfd && scriptId != 0xfc) {
		for (i = 0; i < 8; i++) {
			if ((ENTITY_TABLE[i + 2] != NULL) && (scriptId == NPC_ENTITIES[i].scriptId)) {
				break;
			}
		}
		if (i == 8) {
			return;
		}
	}
	entity = getEntityFromScriptId(&scriptId);
	entity->isOnMap = 0;
	removeEntity(entity->type, scriptId);
}

void unloadDigimonModel(DigimonId digimonType) /* MOD: was u8 */
{
	thunkUnloadModel(digimonType, 0);
}

void clearMapDigimon(void)
{
	int32_t i;
	int32_t j;

	for (i = 0; i < 8; i++) {
		for (j = 0; j < 8; j++) {
			MAP_DIGIMON_TABLE[i].path.aiSections[j] = -1;
			MAP_DIGIMON_TABLE[i].path.waypoints[j].vx = 0;
			MAP_DIGIMON_TABLE[i].path.waypoints[j].vy = 0;
			MAP_DIGIMON_TABLE[i].path.waypoints[j].vz = 0;
		}
		MAP_DIGIMON_TABLE[i].path.activeSection = 0;
		ENTITY_TABLE[i + 2] = NULL;
		ENTITY_TABLE[i + 2]->isOnMap = 0;
		MAP_DIGIMON_TABLE[i].typeId = -1;
		MAP_DIGIMON_TABLE[i].waypointWaitTimer = 0;
		MAP_DIGIMON_TABLE[i].targetAngle = MAP_DIGIMON_TABLE[i].ccDiff =
			MAP_DIGIMON_TABLE[i].cwDiff = 0;
		MAP_DIGIMON_TABLE[i].lookAtTamerState =
			MAP_DIGIMON_TABLE[i].hasWaypointTarget = 0;
		NPC_ACTIVE_ANIM[i] = 0;
	}
}

void removeMapEntities(void)
{
	volatile int32_t unloaded[8];
	Entity *entity;
	int32_t i;
	int32_t j;

	for (j = 0; j < 8; j++) {
		unloaded[j] = -1;
	}
	for (i = 0; i < 8; i++) {
		if (ENTITY_TABLE[i + 2] != NULL) {
			entity = ENTITY_TABLE[i + 2];
			removeEntity(entity->type, i + 2);
			ENTITY_TABLE[i + 2] = NULL;
		}
	}
	for (i = 0; i < 8; i++) {
		if (LOADED_DIGIMON_MODELS[i] != -1) {
			thunkUnloadModel(LOADED_DIGIMON_MODELS[i], 0);
		}
	}
	initializeLoadedNPCModels();
	clearMapAITable(-1);
}

void clearMapAITable(int32_t index)
{
	int32_t i;

	if (index != -1) {
		MAP_DIGIMON_TABLE[index].lookAtTamerState =
			MAP_DIGIMON_TABLE[index].hasWaypointTarget = 0;
		MAP_DIGIMON_TABLE[index].path.activeSection = 0;
	} else {
		for (i = 0; i < 8; i++) {
			MAP_DIGIMON_TABLE[i].lookAtTamerState =
				MAP_DIGIMON_TABLE[i].hasWaypointTarget = 0;
			MAP_DIGIMON_TABLE[i].path.activeSection = 0;
		}
	}
}

void NPCEntityTickOverworld(int32_t instanceId, MapDigimonEntity *mapDigimon)
{
	Entity *entity;
	int32_t inRange;

	if (ENTITY_TABLE[instanceId] == NULL) {
		return;
	}
	if (IS_IN_MENU == 1) {
		return;
	}
	entity = ENTITY_TABLE[instanceId];

	if (NPC_ACTIVE_ANIM[instanceId - 2] == 0) {
		if (mapDigimon->stopAnim == 0) {
			if (mapDigimon->lookAtTamerState == 0) {
#if VERSION_IS(JP)
				NPCEntityTickWaypointAI(mapDigimon, entity);
#else
				NPCEntityTickWaypointAI(mapDigimon, entity, instanceId);
#endif
			}

			switch (mapDigimon->followMode) {
			case 2:
			case 11:
				inRange = NPCEntityIsInTrackingRect(
					mapDigimon,
					&TAMER_ENTITY.entity.posData->location);
				if (inRange == 1 || mapDigimon->lookAtTamerState != 0) {
					NPCEntityTickLookingAtTamer(mapDigimon, entity,
					                            &TAMER_ENTITY);
				}
				break;
			case 3:
			case 4:
			case 5:
			case 12:
			case 13:
			case 14:
				inRange = NPCEntityIsInTrackingRect(
					mapDigimon,
					&TAMER_ENTITY.entity.posData->location);
				if (inRange == 1 || mapDigimon->lookAtTamerState != 0) {
					NPCEntityTickTrackingTamer(mapDigimon, entity,
					                           &TAMER_ENTITY, instanceId);
				}
				break;
			case 6:
			case 15:
				inRange = NPCEntityIsInTrackingRadius(
					&NPC_ENTITIES[instanceId - 2].digimonEntity.entity,
					&TAMER_ENTITY.entity, mapDigimon);
				if (inRange == 1 || mapDigimon->lookAtTamerState != 0) {
					NPCEntityTickTrackingTamer2(mapDigimon, entity,
					                            &TAMER_ENTITY, instanceId, 2);
				}
				break;
			case 7:
			case 16:
				inRange = NPCEntityIsInTrackingRadius(
					&NPC_ENTITIES[instanceId - 2].digimonEntity.entity,
					&TAMER_ENTITY.entity, mapDigimon);
				if (inRange == 1 || mapDigimon->lookAtTamerState != 0) {
					NPCEntityTickTrackingTamer2(mapDigimon, entity,
					                            &TAMER_ENTITY, instanceId, 4);
				}
				break;
			case 8:
			case 9:
			case 17:
			case 18:
				inRange = NPCEntityIsInTrackingRect(
					mapDigimon,
					&TAMER_ENTITY.entity.posData->location);
				if (inRange == 1 || mapDigimon->lookAtTamerState != 0) {
					NPCEntityTickTrackingTamer2(mapDigimon, entity,
					                            &TAMER_ENTITY, instanceId, 2);
				}
				break;
			}

			NPC_COLLISION_STATE[instanceId - 2] =
				entityCheckCollision(NULL, entity, 0, 0);
#if VERSION_IS(JP)
			if (NPC_COLLISION_STATE[instanceId - 2] == 0 &&
			    tamerGetState() == 0) {
				entity->anim.animFlag |= 2;
				if (NPC_ENTITIES[instanceId - 2].autotalk != 0 /* MOD: 2 too (btl.c) */ &&
				    IS_SCRIPT_PAUSED == 1) {
					removeTriangleMenu();
					closeInventoryBoxes();
					removeUIBox1();
					TALKED_TO_ENTITY = instanceId;
					callScriptSection(
						CURRENT_SCRIPT_ID,
						NPC_ENTITIES[instanceId - 2].scriptId, 1);
				}
			}
#else
			if (NPC_COLLISION_STATE[instanceId - 2] == 0 &&
			    tamerGetState() == 0 &&
			    NPC_ENTITIES[instanceId - 2].autotalk != 0 /* MOD: 2 too (btl.c) */) {
				entity->anim.animFlag |= 2;
				if (IS_SCRIPT_PAUSED == 1) {
					removeTriangleMenu();
					closeInventoryBoxes();
					removeUIBox1();
					TALKED_TO_ENTITY = instanceId;
					callScriptSection(
						CURRENT_SCRIPT_ID,
						NPC_ENTITIES[instanceId - 2].scriptId, 1);
				}
			}
#endif
			if (NPC_COLLISION_STATE[instanceId - 2] != -1 &&
			    NPC_IS_WALKING_TOWARDS[instanceId - 2] == 0 &&
			    entity->anim.animId > 1 && entity->anim.animId < 5) {
				collisionGrace(NULL, entity, 0, 0);
			}
		} else {
			if (mapDigimon->animation != 0) {
				mapDigimon->animation = 0;
				startAnimation(entity, mapDigimon->animation);
			}
		}
	}

	entity->isOnScreen = entityIsOffScreen(entity, 0x140, 0xf0) ^ 1;
	tickAnimation(entity);
}

#if VERSION_IS(JP)
void NPCEntityTickWaypointAI(MapDigimonEntity *mapDigimon, Entity *entity)
#else
void NPCEntityTickWaypointAI(MapDigimonEntity *mapDigimon, Entity *entity,
                             int32_t instanceId)
#endif
{
	switch (mapDigimon->path.aiSections[mapDigimon->path.activeSection]) {
	case 0:
		tickWaypointWait(mapDigimon, entity);
		break;
	case 1:
#if VERSION_IS(JP)
		NPCEntityTickWaypointWalk(mapDigimon, entity, 2);
#else
		NPCEntityTickWaypointWalk(mapDigimon, entity, 2, instanceId);
#endif
		break;
	case 2:
#if VERSION_IS(JP)
		NPCEntityTickWaypointWalk(mapDigimon, entity, 4);
#else
		NPCEntityTickWaypointWalk(mapDigimon, entity, 4, instanceId);
#endif
		break;
	}

	if (mapDigimon->path.activeSection >= 8 ||
	    mapDigimon->path.aiSections[mapDigimon->path.activeSection] == -1) {
		mapDigimon->path.activeSection = 0;
	}
}

int32_t NPCEntityIsInTrackingRect(MapDigimonEntity *mapDigimon, VECTOR *location)
{
	if ((mapDigimon->posX + mapDigimon->trackingRange > location->vx) &&
	    (mapDigimon->posX - mapDigimon->trackingRange < location->vx) &&
	    (mapDigimon->posZ + mapDigimon->trackingRange > location->vz) &&
	    (mapDigimon->posZ - mapDigimon->trackingRange < location->vz)) {
		return 1;
	}
	return 0;
}

void NPCEntityTickLookingAtTamer(MapDigimonEntity *mapDigimon, Entity *entity,
                                 TamerEntity *tamer)
{
	if (mapDigimon->lookAtTamerState == 0) {
		mapDigimon->animation = 0;
		startAnimation(entity, mapDigimon->animation);
		mapDigimon->lookAtTamerState = 1;
	} else {
		getRotationDifference(entity->posData,
		                      &tamer->entity.posData->location,
		                      &mapDigimon->targetAngle,
		                      &mapDigimon->ccDiff,
		                      &mapDigimon->cwDiff);
		rotateEntity(&entity->posData->rotation,
		             &mapDigimon->targetAngle, &mapDigimon->ccDiff,
		             &mapDigimon->cwDiff, 0x71);
		if (NPCEntityIsInTrackingRect(mapDigimon, &TAMER_ENTITY.entity.posData->location) == 0) {
			mapDigimon->lookAtTamerState = 0;
			mapDigimon->hasWaypointTarget = 0;
		}
	}
}

// clang-format off
void NPCEntityTickTrackingTamer(mapDigimon, entity, tamer, instanceId)
	MapDigimonEntity *mapDigimon;
	Entity *entity;
	TamerEntity *tamer;
	int16_t instanceId;
// clang-format on
{
	if (mapDigimon->lookAtTamerState == 0) {
		mapDigimon->targetLocation.vx =
			tamer->entity.posData->location.vx;
		mapDigimon->targetLocation.vy =
			tamer->entity.posData->location.vy;
		mapDigimon->targetLocation.vz =
			tamer->entity.posData->location.vz;
		mapDigimon->animation = 2;
		startAnimation(entity, mapDigimon->animation);
		mapDigimon->lookAtTamerState = 1;
	} else {
		NPCEntityTickTrackingTamer3(mapDigimon, entity, instanceId);
	}
}

int32_t NPCEntityIsInTrackingRadius(Entity *entity, Entity *otherEntity,
                                    MapDigimonEntity *mapDigimon)
{
	int32_t dx;
	int32_t dz;
	int32_t dist;
	int32_t radius;

	dx = entity->posData->location.vx - otherEntity->posData->location.vx;
	dz = entity->posData->location.vz - otherEntity->posData->location.vz;
	dist = dx + dz;
	radius = (mapDigimon->trackingRange * 6 / 10) * (mapDigimon->trackingRange * 6 / 10);
	if (dist < radius) {
		return 1;
	}
	return 0;
}

// clang-format off
void NPCEntityTickTrackingTamer2(mapDigimon, entity, tamer, instanceId, animId)
	MapDigimonEntity *mapDigimon;
	Entity *entity;
	TamerEntity *tamer;
	int16_t instanceId;
	uint8_t animId;
// clang-format on
{
	if (mapDigimon->lookAtTamerState == 0) {
		if (mapDigimon->animation != animId) {
			mapDigimon->animation = animId;
			startAnimation(entity, mapDigimon->animation);
		}
		mapDigimon->lookAtTamerState = 1;
	} else {
		NPCEntityTickTrackingTamer4(mapDigimon, entity, tamer, instanceId);
	}
}

void getRotationDifference(PositionData *posData, VECTOR *targetLoc,
                           int16_t *outAngle, int16_t *outCcDiff,
                           int16_t *outCwDiff)
{
	int16_t dx;
	int16_t dz;

	dx = targetLoc->vx - posData->location.vx;
	dz = targetLoc->vz - posData->location.vz;
	*outAngle = _atan(dz, dx);
	if (*outAngle > posData->rotation.vy) {
		*outCwDiff = *outAngle - posData->rotation.vy;
		*outCcDiff = posData->rotation.vy + (4096 - *outAngle);
	} else {
		*outCwDiff = *outAngle + (4096 - posData->rotation.vy);
		*outCcDiff = posData->rotation.vy - *outAngle;
	}
}

int32_t rotateEntity(SVECTOR *rotation, int16_t *targetAngle, int16_t *ccDiff,
                     int16_t *cwDiff, int16_t speed)
{
	int16_t target;
	int16_t cc;
	int16_t cw;

	target = *targetAngle;
	cc = *ccDiff;
	cw = *cwDiff;
	/* MOD: choose a direction for an exact half-turn, too. */
	if (rotation->vy < target) {
		if (cc <= cw) {
			rotation->vy -= speed;
			if ((target - 4096) > rotation->vy) {
				rotation->vy = target;
				return 1;
			}
		} else if (cw < cc) {
			rotation->vy += speed;
			if (target < rotation->vy) {
				rotation->vy = target;
				return 1;
			}
		}
	} else if (target < rotation->vy) {
		if (cc <= cw) {
			rotation->vy -= speed;
			if (rotation->vy < target) {
				rotation->vy = target;
				return 1;
			}
		} else if (cw < cc) {
			rotation->vy += speed;
			if ((target + 4096) < rotation->vy) {
				rotation->vy = target;
				return 1;
			}
		}
	} else {
		rotation->vy = target;
		return 1;
	}
	return 0;
}

void NPCEntityTickTrackingTamer3(MapDigimonEntity *mapDigimon, Entity *entity,
                                 int16_t instanceId)
{
	int16_t currentTileX;
	int16_t currentTileY;
	int16_t targetTileX;
	int16_t targetTileY;

	switch (mapDigimon->lookAtTamerState) {
	case 1:
		mapDigimon->animation = 4;
		startAnimation(entity, mapDigimon->animation);
		mapDigimon->lookAtTamerState = 2;
		break;
	case 2:
		if (NPC_COLLISION_STATE[instanceId - 2] == -1) {
			getRotationDifference(entity->posData,
			                      &mapDigimon->targetLocation,
			                      &mapDigimon->targetAngle,
			                      &mapDigimon->ccDiff,
			                      &mapDigimon->cwDiff);
			rotateEntity(&entity->posData->rotation,
			             &mapDigimon->targetAngle,
			             &mapDigimon->ccDiff, &mapDigimon->cwDiff,
			             0x71);
		}
		getModelTile(&entity->posData->location, &currentTileX,
		             &currentTileY);
		getModelTile(&mapDigimon->targetLocation, &targetTileX,
		             &targetTileY);
		if (((currentTileX == targetTileX) &&
		     (currentTileY == targetTileY)) ||
		    (NPC_COLLISION_STATE[instanceId - 2] == 0)) {
			mapDigimon->animation = 0;
			startAnimation(entity, mapDigimon->animation);
			mapDigimon->waypointWaitTimer = 0;
			mapDigimon->lookAtTamerState = 3;
		}
		break;
	case 3:
		mapDigimon->waypointWaitTimer++;
		if (mapDigimon->waypointWaitTimer >= 40) {
			mapDigimon->animation = 2;
			startAnimation(entity, mapDigimon->animation);
			mapDigimon->targetLocation.vx = mapDigimon->posX;
			mapDigimon->targetLocation.vy = mapDigimon->posY;
			mapDigimon->targetLocation.vz = mapDigimon->posZ;
			mapDigimon->waypointWaitTimer = 0;
			mapDigimon->lookAtTamerState = 4;
		}
		break;
	case 4:
		if (NPC_COLLISION_STATE[instanceId - 2] == -1) {
			getRotationDifference(entity->posData,
			                      &mapDigimon->targetLocation,
			                      &mapDigimon->targetAngle,
			                      &mapDigimon->ccDiff,
			                      &mapDigimon->cwDiff);
			rotateEntity(&entity->posData->rotation,
			             &mapDigimon->targetAngle,
			             &mapDigimon->ccDiff, &mapDigimon->cwDiff,
			             0x71);
		}
		getModelTile(&entity->posData->location, &currentTileX,
		             &currentTileY);
		getModelTile(&mapDigimon->targetLocation, &targetTileX,
		             &targetTileY);
		if ((currentTileX == targetTileX) &&
		    (currentTileY == targetTileY)) {
			mapDigimon->animation = 0;
			startAnimation(entity, mapDigimon->animation);
			mapDigimon->waypointWaitTimer = 0;
			mapDigimon->lookAtTamerState = mapDigimon->hasWaypointTarget = 0;
		}
		break;
	}
}

void NPCEntityTickTrackingTamer4(MapDigimonEntity *mapDigimon, Entity *entity,
                                 TamerEntity *tamer, int16_t instanceId)
{
	int32_t inRadius;
	int16_t currentTileX;
	int16_t currentTileY;
	int16_t targetTileX;
	int16_t targetTileY;

	switch (mapDigimon->lookAtTamerState) {
	case 1:
		inRadius = NPCEntityIsInTrackingRadius(
			&NPC_ENTITIES[instanceId - 2].digimonEntity.entity,
			&tamer->entity, mapDigimon);
		if (inRadius == 1) {
			if (NPC_COLLISION_STATE[instanceId - 2] == -1) {
				getRotationDifference(
					entity->posData,
					&tamer->entity.posData->location,
					&mapDigimon->targetAngle,
					&mapDigimon->ccDiff,
					&mapDigimon->cwDiff);
				rotateEntity(&entity->posData->rotation,
				             &mapDigimon->targetAngle,
				             &mapDigimon->ccDiff,
				             &mapDigimon->cwDiff, 0x71);
			}
		} else {
			mapDigimon->lookAtTamerState = 2;
			mapDigimon->targetLocation.vx = mapDigimon->posX;
			mapDigimon->targetLocation.vy = mapDigimon->posY;
			mapDigimon->targetLocation.vz = mapDigimon->posZ;
		}
		break;
	case 2:
		if (NPC_COLLISION_STATE[instanceId - 2] == -1) {
			getRotationDifference(entity->posData,
			                      &mapDigimon->targetLocation,
			                      &mapDigimon->targetAngle,
			                      &mapDigimon->ccDiff,
			                      &mapDigimon->cwDiff);
			rotateEntity(&entity->posData->rotation,
			             &mapDigimon->targetAngle,
			             &mapDigimon->ccDiff,
			             &mapDigimon->cwDiff, 0x71);
		}
		getModelTile(&entity->posData->location, &currentTileX,
		             &currentTileY);
		getModelTile(&mapDigimon->targetLocation, &targetTileX,
		             &targetTileY);
		if ((currentTileX == targetTileX) &&
		    (currentTileY == targetTileY)) {
			mapDigimon->animation = 0;
			startAnimation(entity, mapDigimon->animation);
			mapDigimon->waypointWaitTimer = 0;
			mapDigimon->lookAtTamerState = 3;
		}
		break;
	case 3:
		mapDigimon->waypointWaitTimer++;
		if (mapDigimon->waypointWaitTimer >= 80) {
			mapDigimon->lookAtTamerState =
				mapDigimon->hasWaypointTarget = 0;
			mapDigimon->waypointWaitTimer = 0;
		}
		break;
	}
}

void tickWaypointWait(MapDigimonEntity *mapDigimon, Entity *entity)
{
	switch (mapDigimon->hasWaypointTarget) {
	case 0:
		if (mapDigimon->animation != 0) {
			mapDigimon->animation = 0;
			startAnimation(entity, mapDigimon->animation);
		}
		mapDigimon->waypointWaitTimer = 0;
		mapDigimon->hasWaypointTarget = 1;
		break;
	case 1:
		mapDigimon->waypointWaitTimer++;
		if (mapDigimon->waypointWaitTimer >=
		    mapDigimon->path.waypoints[mapDigimon->path.activeSection].vx) {
			mapDigimon->hasWaypointTarget = 0;
			mapDigimon->waypointWaitTimer = 0;
			mapDigimon->path.activeSection++;
		}
		break;
	}
}

#if VERSION_IS(JP)
void NPCEntityTickWaypointWalk(MapDigimonEntity *mapDigimon, Entity *entity,
                               int32_t animation)
#else
// clang-format off
void NPCEntityTickWaypointWalk(mapDigimon, entity, animation, instanceId)
	MapDigimonEntity *mapDigimon;
	Entity *entity;
	int32_t animation;
	int16_t instanceId;
// clang-format on
#endif
{
	int16_t currentTileX;
	int16_t currentTileY;
	int16_t targetTileX;
	int16_t targetTileY;

	switch (mapDigimon->hasWaypointTarget) {
	case 0:
		mapDigimon->targetLocation.vx =
			mapDigimon->path.waypoints[mapDigimon->path.activeSection].vx;
		mapDigimon->targetLocation.vy =
			mapDigimon->path.waypoints[mapDigimon->path.activeSection].vy;
		mapDigimon->targetLocation.vz =
			mapDigimon->path.waypoints[mapDigimon->path.activeSection].vz;
		if (mapDigimon->animation != animation) {
			mapDigimon->animation = animation;
			startAnimation(entity, mapDigimon->animation);
		}
		mapDigimon->hasWaypointTarget = 1;
		break;
	case 1:
#if VERSION_IS(JP)
		getRotationDifference(entity->posData, &mapDigimon->targetLocation,
		                      &mapDigimon->targetAngle, &mapDigimon->ccDiff,
		                      &mapDigimon->cwDiff);
		rotateEntity(&entity->posData->rotation, &mapDigimon->targetAngle,
		             &mapDigimon->ccDiff, &mapDigimon->cwDiff, 0x71);
#else
		if (NPC_COLLISION_STATE[instanceId - 2] == -1) {
			getRotationDifference(entity->posData,
			                      &mapDigimon->targetLocation,
			                      &mapDigimon->targetAngle,
			                      &mapDigimon->ccDiff,
			                      &mapDigimon->cwDiff);
			rotateEntity(&entity->posData->rotation,
			             &mapDigimon->targetAngle,
			             &mapDigimon->ccDiff, &mapDigimon->cwDiff,
			             0x71);
		}
#endif
		getModelTile(&entity->posData->location, &currentTileX,
		             &currentTileY);
		getModelTile(&mapDigimon->targetLocation, &targetTileX,
		             &targetTileY);
		if ((currentTileX == targetTileX) &&
		    (currentTileY == targetTileY)) {
			mapDigimon->hasWaypointTarget = 0;
			mapDigimon->path.activeSection++;
		}
		break;
	}
}

void setActiveAnim(uint8_t scriptId, int8_t animId)
{
	NPCEntity *npc;
	int32_t i;

	npc = NPC_ENTITIES;
	for (i = 0; i < 8; i++) {
		if (ENTITY_TABLE[i + 2] == NULL) {
			npc++;
			continue;
		}
		if (npc->scriptId == scriptId) {
			NPC_ACTIVE_ANIM[i] = animId;
			return;
		}
		npc++;
	}
}

void scriptNPCStartAnimation(uint8_t scriptId, int8_t animId)
{
	NPCEntity *npc;
	int32_t i;

	npc = NPC_ENTITIES;
	for (i = 0; i < 8; i++) {
		if (ENTITY_TABLE[i + 2] == NULL) {
			npc++;
			continue;
		}
		if (npc->scriptId == scriptId) {
			startAnimation((Entity *)npc, animId);
			return;
		}
		npc++;
	}
}

void setLoopCountToOne(uint32_t scriptId)
{
	Entity *entity;

	entity = getEntityFromScriptId((uint8_t *)&scriptId);
	entity->anim.loopCount = 1;
}

void resetEntityOrigin(uint8_t scriptId)
{
	NPCEntity *npc;
	MapDigimonPath *path;
	int16_t deltaX;
	int16_t deltaZ;
	int32_t i;
	int32_t j;

	npc = NPC_ENTITIES;
	for (i = 0; i < 8; i++) {
		if (ENTITY_TABLE[i + 2] == NULL) {
			npc++;
			continue;
		}
		if (npc->scriptId == scriptId) {
			break;
		}
		npc++;
	}
	deltaX = npc->digimonEntity.entity.posData->location.vx -
	         MAP_DIGIMON_TABLE[i].posX;
	deltaZ = npc->digimonEntity.entity.posData->location.vz -
	         MAP_DIGIMON_TABLE[i].posZ;
	MAP_DIGIMON_TABLE[i].posX =
		npc->digimonEntity.entity.posData->location.vx;
	MAP_DIGIMON_TABLE[i].posZ =
		npc->digimonEntity.entity.posData->location.vz;
	path = &MAP_DIGIMON_TABLE[i].path;
	for (j = 0; j < 8; j++) {
		if (path->aiSections[j] != 0) {
			if (path->aiSections[j] == -1) {
				break;
			}
			path->waypoints[j].vx += deltaX;
			path->waypoints[j].vz += deltaZ;
		}
	}
}

void setMovementEnabled(int32_t id, int32_t enabled)
{
	int32_t i;

	if (id != -1) {
		if (id == 0) {
			if (enabled == 0) {
				tamerSetState(0);
			} else {
				tamerSetState(6);
			}
		} else if (id == 1) {
			if (enabled == 0) {
				partnerSetState(1);
			} else {
				partnerSetState(11);
			}
		} else {
			MAP_DIGIMON_TABLE[id - 2].stopAnim = enabled;
			if (enabled == 1) {
				clearMapAITable((int16_t)(id - 2));
			}
		}
	} else {
		if (enabled == 0) {
			tamerSetState(0);
			partnerSetState(1);
		} else {
			tamerSetState(6);
			partnerSetState(11);
		}
		for (i = 0; i < 8; i++) {
			MAP_DIGIMON_TABLE[i].stopAnim = enabled;
			if (enabled == 1) {
				clearMapAITable(-1);
			}
		}
	}
}

void setPartnerIdling(void)
{
	startAnimation(&PARTNER_ENTITY.digimonEntity.entity, 0);
}

void renderPlayerMenu(void);
