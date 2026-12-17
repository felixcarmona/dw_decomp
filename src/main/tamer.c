#include <stdio.h>
#include <dw/cards.h>
#include <inline_n.h>
#include <libetc.h>
#include <libgpu.h>
#include <libgs.h>
#include <libgte.h>

#include <dw/caps.h> /* MOD (caps) */
#include <dw/anim.h>
#include <dw/butterfly.h>
#include <dw/clock.h>
#include <dw/dooa.h>
#include <dw/eab.h>
#include <dw/endi.h>
#include <dw/entity.h>
#include <dw/fade.h>
#include <dw/font.h>
#include <dw/ids.h>
#include <dw/level.h>
#include <dw/mod_options.h>
#include <dw/mod_rules.h>
#include <dw/tournament.h>
#include <dw/input.h>
#include <dw/item.h>
#include <dw/kar.h>
#include <dw/main.h>
#include <dw/map.h>
#include <dw/tfs_stream.h>
#include <dw/math.h>
#include <dw/model.h>
#include <dw/murd.h>
#include <dw/params.h>
#include <dw/partner.h>
#include <dw/pstat.h>
#include <dw/species.h>
#include <dw/std.h>
#include <dw/tamer.h>
#include <dw/types.h>
#include <dw/ui.h>
#include <dw/utils.h>
#include <dw/version.h>
#include <dw/screen.h>
#include <text/main/tamer.h>
#include <dw/mod_wide.h>
#include <dw/vs.h> /* MOD (departed partner) */

RECT ITEM_PICKUP_TEXT_AREA = {0, 12, 256, 200};

MESSAGES_TEXT

RECT TAKE_CHEST_TEXT_AREA = {0, 12, 256, 200};
RECT AWARD_SOMETHING_TEXT_AREA = {0, 12, 256, 200};

int8_t HAS_ROTATION_DATA[8];
int8_t PREVIOUS_CAMERA_POS_INITIALIZED;
int32_t HAS_PICKED_UP_ITEM;
int32_t TAMER_LEVEL_AWARD_PENDING;
int32_t MEDAL_AWARD_PENDING;
int8_t TAMER_LEVELS_AWARDED;
int8_t TAMER_STATE;
int8_t TAMER_SUB_STATE;
uint8_t PICKED_UP_DROP_ID;
int8_t TAKE_CHEST_STATE;
int8_t TAKE_ITEM_FRAME_COUNTER;
ItemId TAKE_CHEST_ITEM; /* MOD: was u8 */
int8_t INTERACTED_CHEST;
int16_t MOVE_TO_DELTA_X;
int16_t MOVE_TO_DELTA_Z;
int8_t TALKED_TO_ENTITY;
int32_t TRAINING_COMPLETE;
int8_t IMMORTAL_HOUR;
int32_t HAS_IMMORTAL_HOUR;

static void *tamer_sbss_order[] = {
	&HAS_IMMORTAL_HOUR,
	&IMMORTAL_HOUR,
	&TRAINING_COMPLETE,
	&TALKED_TO_ENTITY,
	&MOVE_TO_DELTA_Z,
	&MOVE_TO_DELTA_X,
	&INTERACTED_CHEST,
	&TAKE_CHEST_ITEM,
	&TAKE_ITEM_FRAME_COUNTER,
	&TAKE_CHEST_STATE,
	&PICKED_UP_DROP_ID,
	&TAMER_SUB_STATE,
	&TAMER_STATE,
	&TAMER_LEVELS_AWARDED,
	&MEDAL_AWARD_PENDING,
	&TAMER_LEVEL_AWARD_PENDING,
	&HAS_PICKED_UP_ITEM,
	&PREVIOUS_CAMERA_POS_INITIALIZED,
	HAS_ROTATION_DATA,
};

extern int8_t GAME_STATE;
extern int32_t HAS_BUTTERFLY;
extern int32_t BUTTERFLY_ID;
extern int32_t SOME_SCRIPT_SYNC_BIT;
extern uint8_t TEXTBOX_OPEN_TIMER;
extern ScreenId TARGET_MAP;
extern uint8_t CURRENT_EXIT;
extern uint8_t PREVIOUS_EXIT;
extern GsRVIEW2 GS_VIEWPOINT;
extern int32_t MAIN_D_80185BB0[3];
extern int32_t MAIN_D_80185BB4[3];
extern int32_t MAIN_D_80185BBC[3];

extern int32_t IS_IN_MENU;
extern int8_t MAIN_D_80134DF9;
extern int16_t MAIN_D_801386A4[16];
extern uint32_t POLLED_INPUT;
extern uint32_t CHANGED_INPUT;
extern int32_t IS_SCRIPT_PAUSED;
extern int8_t ITEM_SCOLD_FLAG;
extern int8_t FADE_PROTECTION_FULL;
extern uint16_t CURRENT_SCRIPT_ID;
extern uint8_t ACTIVE_BGM_FONT;
extern int32_t ACTIVE_FRAMEBUFFER;
extern GsOT *ACTIVE_ORDERING_TABLE;
extern uint8_t SKIP_DAYTIME_TRANSITION;
extern uint16_t CURRENT_FRAME;
extern int16_t MINUTE;
extern int16_t HOUR;
extern int16_t DAY;
extern uint8_t YEAR;
extern int32_t MONEY;
extern int32_t NPC_IS_WALKING_TOWARDS[8];

typedef struct {
	VECTOR location;
	VECTOR trayLocation;
	SVECTOR rotation;
	SVECTOR trayRotation;
	uint16_t trigger;
	ItemId item; /* MOD: was u8 (ids.md step 3); ITEM_NONE = no chest */
	uint8_t isTaken;
	uint8_t tileX;
	uint8_t tileY;
	uint8_t padding;
} Chest;

extern Chest CHEST_ARRAY[8];

typedef struct {
	int16_t spawnX[10];
	int16_t spawnY[10];
	int16_t spawnZ[10];
	int16_t rotation[10];
	int16_t targetMap[10];
	int16_t targetExit[10];
} MapWarps;

uint8_t UNKNOWN_TAMER_DATA[10];
VECTOR ROTATION_DATA[8];
VECTOR STORED_TAMER_POS;
MapWarps MAP_WARPS;
VECTOR PREVIOUS_CAMERA_POS;

static void *tamer_bss_order[] = {
	&PREVIOUS_CAMERA_POS,
	&MAP_WARPS,
	&STORED_TAMER_POS,
	ROTATION_DATA,
	UNKNOWN_TAMER_DATA,
};

void entityLookAtLocation(Entity *entity, VECTOR *pos);
void setupEntityMatrix(int32_t entityId);
void changeMap(int16_t mapId, int16_t exitId);
void addMapNameObject(int32_t mapId);
int32_t modRosterTick(void); /* MOD (roster switch): mod_lab.c */
void renderString(int32_t, int32_t, int32_t, int32_t, int32_t, int32_t,
                  int32_t, int32_t, int32_t);
void renderUIBox(int32_t id);
void setMapLayerEnabled(int32_t enabled);
int32_t isSoundLoaded(int32_t isAsync, int32_t soundId);
void playSound(int32_t vabId, uint32_t note);
void setCameraFollowPlayer(void);
void unsetCameraFollowPlayer(void);
int32_t entityCheckCollision(Entity *a, Entity *b, int32_t c, int32_t d);
void collisionGrace(Entity *a, Entity *b, int32_t c, int32_t d);
int32_t tickEntityWalkTo(/* uint8_t scriptId, uint8_t targetId, int16_t x, int16_t z, int8_t useCamera */);
void setTrigger(uint16_t trigger);
int32_t tickOpenChestTray(int32_t chestId);
int32_t tickCloseChestTray(int32_t chestId);
int32_t hasMove(int32_t moveId);
int32_t isTriggerSet(uint16_t trigger);
extern int16_t TOURNAMENT_WINS;
int32_t hasMedal(uint16_t medal);
int32_t hasDigimonRaised(int32_t digimonId);

void unlockMedal(uint16_t medal);
void closeTriangleMenu(void);
void removeTriangleMenu(void);
void closeInventoryBoxes(void);
void removeUIBox1(void);
void callScriptSection(uint16_t scriptId, uint32_t scriptSection, uint32_t param);
void addGameMenu(void);
void setPartnerIdling(void);
int32_t getTileTrigger(VECTOR *pos);
void getModelTile(VECTOR *pos, int16_t *outTileX, int16_t *outTileY);
int32_t createPoopPile(int16_t tileX, int16_t tileY);
void moveCameraByDiff(VECTOR *prev, VECTOR *cur);
void getRotationDifference(PositionData *data, VECTOR *target,
                           int16_t *outX, int16_t *outY, int16_t *outZ);
int32_t rotateEntity(SVECTOR *rot, int16_t *outX, int16_t *outY,
                     int16_t *outZ, int32_t speed);
void tickTamerWaypoints(void);
void loadMapDigimon(uint8_t *data, int16_t a);
void tamerTickBattle(int32_t instanceId);
void tickConditionBoundaries(void);
void handlePostBattleTiredness(void);
int32_t getEntityScreenPos(Entity *entity, int32_t flag, DVECTOR *outPos);
int32_t isUIBoxAvailable(int32_t id);
void playBGM(int16_t bgmId);
void readMapTFS(int32_t mapId);
void initializeDaytimeTransition(int32_t mode);
int32_t handleBattleStart(int32_t instanceId);
void loadBattleData(int32_t a, int32_t b);
int32_t BTL_battleMain(void);
int32_t isKeyDown(uint32_t key);
int32_t modFeedTick(void); /* MOD (feed menu), mod_feed.c */
void memcpy(uint8_t *dst, uint8_t *src, uint32_t size);
int32_t strlen(char *s);
void setupPartnerOnWarp(int32_t x, int32_t y, int32_t z, int32_t rotationY);
extern int32_t DRAWING_OFFSET_X;
extern int32_t DRAWING_OFFSET_Y;
extern GsOT GS_ORDERING_TABLE[2];
extern PACKET GS_WORK_BASES[2][0x14000];
extern MATRIX GsWSMATRIX;
extern int32_t FADE_PROTECTION;

void tamerTickBattle(int32_t instanceId);
void tamerTickOverworld(int16_t instanceId);
void tamerTickWalkingState();
void tamerTickChangeMap(void);
void tamerTickPickupItem(void);
void tamerTickTakeChest(void);
void tamerTickIdle(void);
void tamerTickTraining(void);
void tamerTickPraiseScold(int8_t state);
void tamerTickFishing(void);
void tamerTickOpening(void);
void tamerTickEnding(void);
void tamerTickSicknessLostLife(void);
void tamerTickMachinedramonSpawn(void);
void tamerTickBattleLostLife(void);
void tamerTickAwardSomething(void);

void tamerTick(int16_t instanceId);
void renderItemPickupTextbox(int32_t instanceId);
void renderAwardSomethingTextbox(int32_t instanceId);
void setTamerDirection(int32_t direction);
void setupTamerOnWarp(int16_t x, int16_t y, int16_t z, int16_t rotationY);
int16_t getMapRotation(void);
void advanceBattleTime(int32_t result);
void addTamerLevel(int32_t chance, int32_t amount);
void checkItemPickup(void);
void checkMedalConditions(void);
uint8_t checkChestCollision(void);
void checkPendingAwards(void);
void tamerTickPickupItem(void);
void tamerTickTakeChest(void);
void tamerTickAwardSomething(void);
void tamerTickWalkingState();
void tamerTickChangeMap(void);
void tamerTickPraiseScold(int8_t state);
void tamerTickOpening(void);
void tamerTickEnding(void);
void tamerTickSicknessLostLife(void);
void tamerTickMachinedramonSpawn(void);
void tamerTickBattleLostLife(void);
void tamerTickIdle(void);
void tamerTickTraining(void);

static void *tamer_functions[] = {
	renderAwardSomethingTextbox,
	isTrainingComplete,
	addTamerLevel,
	checkChestCollision,
	worldPosToScreenPos2,
	tickEntityMoveToAxis,
	tickEntityMoveTo,
	tickEntitySetRotation,
	tickLookAtEntity,
	getEntityFromScriptId,
	tickEntityWalkTo,
	startAnimationTamer,
	tamerGetState,
	tamerSetFullState,
	advanceBattleTime,
	startBattle,
	renderItemPickupTextbox,
	checkPendingAwards,
	checkMedalConditions,
	checkMapInteraction,
	checkItemPickup,
	setTamerDirection,
	getMapRotation,
	tamerTickAwardSomething,
	tamerTickBattleLostLife,
	tamerTickMachinedramonSpawn,
	tamerTickSicknessLostLife,
	tamerTickEnding,
	tamerTickOpening,
	tamerTickPraiseScold,
	tamerTickTraining,
	tamerTickIdle,
	tamerTickTakeChest,
	tamerTickPickupItem,
	tamerTickChangeMap,
	tamerSetState,
	tamerTickWalkingState,
	tamerTickOverworld,
	setupTamerOnWarp,
	loadMapEntities,
	tamerTick,
	initializeTamer,
};

void initializeTamer(int32_t type, int32_t posX, int32_t posY, int32_t posZ,
		     int32_t rotX, int32_t rotY, int32_t rotZ)
{
	int32_t i;

	PLAYER_SHADOW_ENABLED = 1;
	thunkLoadMMD(type, 2);

	ENTITY_TABLE[0] = &TAMER_ENTITY.entity;

	initializeDigimonObject(type, 0, (TickFunction)tamerTick);
	setEntityPosition(0, posX, posY, posZ);
	setEntityRotation(0, rotX, rotY, rotZ);
	setupEntityMatrix(0);

	STORED_TAMER_POS.vx = posX;
	STORED_TAMER_POS.vy = posY;
	STORED_TAMER_POS.vz = posZ;

	startAnimation(ENTITY_TABLE[0], 0);

	GAME_STATE = 0;
	ENTITY_TABLE[0]->isOnMap = 1;
	ENTITY_TABLE[0]->isOnScreen = 1;

	for (i = 0; i < 8; ++i) {
		HAS_ROTATION_DATA[i] = 0;
	}

	for (i = 0; i < 10; ++i) {
		UNKNOWN_TAMER_DATA[i] = 0;
	}

	PREVIOUS_CAMERA_POS_INITIALIZED = 0;
	HAS_PICKED_UP_ITEM = 0;
	STORED_TAMER_POS = TAMER_ENTITY.entity.posData->location;
	TAMER_LEVEL_AWARD_PENDING = 0;
	MEDAL_AWARD_PENDING = 0;
	IS_IN_MENU = 0;
	TAMER_LEVELS_AWARDED = 1;
}

// clang-format off
void loadMapEntities(data, mapId, warpIdx)
	uint8_t *data;
	int16_t mapId;
	int16_t warpIdx;
// clang-format on
{
	int16_t x;
	int16_t spawnY;
	int16_t z;
	int16_t rotation;

	memcpy((void *)&MAP_WARPS, data, sizeof(MAP_WARPS));
	data += sizeof(MAP_WARPS);

	x = MAP_WARPS.spawnX[warpIdx];
	spawnY = MAP_WARPS.spawnY[warpIdx];
	z = MAP_WARPS.spawnZ[warpIdx];
	rotation = MAP_WARPS.rotation[warpIdx];

	setupTamerOnWarp(x, spawnY, z, rotation);

	if ((rotation <= 0x200) || (rotation > 0xe00)) {
		z += 200;
	} else if ((rotation > 0x200) && (rotation <= 0x600)) {
		x += 200;
	} else if ((rotation > 0x600) && (rotation <= 0xa00)) {
		z -= 200;
	} else if ((rotation > 0xa00) && (rotation <= 0xe00)) {
		x -= 200;
	}

	setupPartnerOnWarp(x, spawnY, z, (rotation + 0x800) % 0x1000);
	loadMapDigimon(data, mapId);
	STORED_TAMER_POS = TAMER_ENTITY.entity.posData->location;
}

void setupTamerOnWarp(int16_t x, int16_t y, int16_t z, int16_t rotationY)
{
	setEntityPosition(0, x, y, z);
	setEntityRotation(0, TAMER_ENTITY.entity.posData->rotation.vx, rotationY,
	                  TAMER_ENTITY.entity.posData->rotation.vz);
	setupEntityMatrix(0);
	startAnimation(ENTITY_TABLE[0], 0);
}

void tamerTick(int16_t instanceId)
{
	if (((GAME_STATE != 0) || (TAMER_STATE != 0)) && (HAS_BUTTERFLY == 0)) {
		unsetButterfly(BUTTERFLY_ID);
		HAS_BUTTERFLY = -1;
	}
	switch (GAME_STATE) {
	case 0:
		tamerTickOverworld(instanceId);
		break;
	case 1:
	case 2:
	case 3:
		tamerTickBattle(instanceId);
		break;
	case 4:
	case 5:
		STD_tickTamerTournament(instanceId);
	default:
		break;
	}
}

void modBtlPreloadTick(void); /* MOD (quick battle start), btl.c */

void tamerTickOverworld(int16_t instanceId)
{
#if VERSION_IS(JP_TRIAL) || VERSION_IS(JP_BOMBOM)
	if ((DAY >= 5) && (IS_SCRIPT_PAUSED == 1)) {
		return;
	}
#endif
	switch (TAMER_STATE) {
	case 0:
		tamerTickWalkingState(instanceId);
		modWalkTick(); /* MOD (walk form): the Rookie again (after a battle or the status page) */
		modBtlPreloadTick(); /* MOD (quick battle start), btl.c */
		break;
	case 1:
		tamerSetState(6);
		break;
	case 5:
		tamerTickChangeMap();
		break;
	case 7:
		tamerTickPickupItem();
		break;
	case 14:
		tamerTickTakeChest();
		break;
	case 6:
		tamerTickIdle();
		break;
	case 8:
		tamerTickTraining();
		break;
	case 9:
	case 13:
		tamerTickPraiseScold(TAMER_STATE);
		break;
	case 11:
		tamerTickFishing();
		break;
	case 12:
		KAR_tick();
		break;
	case 15:
		tamerTickOpening();
		break;
	case 16:
		tamerTickEnding();
		break;
	case 17:
		tamerTickSicknessLostLife();
		break;
	case 18:
		tamerTickMachinedramonSpawn();
		break;
	case 19:
		tamerTickBattleLostLife();
		break;
	case 20:
		tamerTickAwardSomething();
	default:
		break;
	}

	tickAnimation(&TAMER_ENTITY.entity);
}

void tamerTickWalkingState(void)
{
	int16_t rotation;
	int16_t quadrant;

	tickTamerWaypoints();

	if (modRosterTick()) { /* MOD (roster switch): SELECT + L1/R1; screen jump: SELECT + L2/R2, mod_lab.c */
		return;
	}

	if ((isKeyDown(0x10) != 0) &&
	    (IS_SCRIPT_PAUSED == 1) &&
#if VERSION_EQUAL_OR_NEWER(US)
	    (FADE_PROTECTION == 0) &&
#endif
	    (UI_BOX_DATA[0].state != 1) &&
	    (UI_BOX_DATA[0].frame == 0)) {
		addGameMenu();
		tamerSetState(1);
		startAnimation(&TAMER_ENTITY.entity, 0);
		unsetCameraFollowPlayer();

		copyVector(&STORED_TAMER_POS, &TAMER_ENTITY.entity.posData->location);
		IS_IN_MENU = 1;

		stopGameTime();
		setPartnerIdling();
		return;
	}

	if (((POLLED_INPUT & 0x1000) != 0) ||
	    ((POLLED_INPUT & 0x4000) != 0) ||
	    ((POLLED_INPUT & 0x8000) != 0) ||
	    ((POLLED_INPUT & 0x2000) != 0)) {
		if (((POLLED_INPUT & 2) != 0) || /* MOD (run button): walking moves from R1 to R2, R1 runs (map.c) */
		    ((POLLED_INPUT & CANCEL_BUTTON) != 0)) {
			if (TAMER_ENTITY.entity.anim.animId != 2) {
				startAnimation(&TAMER_ENTITY.entity, 2);
			}
		} else if (TAMER_ENTITY.entity.anim.animId != 3) {
			startAnimation(&TAMER_ENTITY.entity, 3);
		}
		ITEM_SCOLD_FLAG = 0;
	} else if (TAMER_ENTITY.entity.anim.animId != 0) {
		startAnimation(&TAMER_ENTITY.entity, 0);
	}

	rotation = getMapRotation();
	quadrant = (int16_t)(rotation / 0x200);
	if ((rotation % 0x200) >= 0x100) {
		quadrant++;
	}
	rotation = (int16_t)(quadrant * 0x200);

	if ((POLLED_INPUT & 0x1000) != 0) {
		if ((POLLED_INPUT & 0x8000) != 0) {
			setTamerDirection((int16_t)(rotation + 0x600));
		} else if ((POLLED_INPUT & 0x2000) != 0) {
			setTamerDirection((int16_t)(rotation + 0xa00));
		} else {
			setTamerDirection((int16_t)(rotation + 0x800));
		}
	} else if ((POLLED_INPUT & 0x4000) != 0) {
		if ((POLLED_INPUT & 0x8000) != 0) {
			setTamerDirection((int16_t)(rotation + 0x200));
		} else if ((POLLED_INPUT & 0x2000) != 0) {
			setTamerDirection((int16_t)(rotation + 0xe00));
		} else {
			setTamerDirection((int16_t)(rotation + 0));
		}
	} else if ((POLLED_INPUT & 0x8000) != 0) {
		setTamerDirection((int16_t)(rotation + 0x400));
	} else if ((POLLED_INPUT & 0x2000) != 0) {
		setTamerDirection((int16_t)(rotation + 0xc00));
	}

	checkItemPickup();
	checkMapInteraction();
	if (modFeedTick()) { /* Square care is available only while ordinary field control remains. */
		return;
	}
	checkMedalConditions();
	checkPendingAwards();

	copyVector(&STORED_TAMER_POS, &TAMER_ENTITY.entity.posData->location);
}

int16_t getMapRotation(void)
{
	int16_t angle;
	int16_t dx;
	int16_t dz;

	dx = (int16_t)(GS_VIEWPOINT.vpx - GS_VIEWPOINT.vrx);
	dz = (int16_t)(GS_VIEWPOINT.vpz - GS_VIEWPOINT.vrz);
	angle = (int16_t)_atan(dz, dx);
	return angle;
}

// clang-format off
void setTamerDirection(direction)
	int16_t direction;
// clang-format on
{
	if (direction > 0xfff) {
		direction -= 0x1000;
	}
	TAMER_ENTITY.entity.posData->rotation.vy = direction;
}

void checkItemPickup(void)
{
	DroppedItem *item;
	int32_t i;
	int16_t tileX;
	int16_t tileY;

	getModelTile(&TAMER_ENTITY.entity.posData->location, &tileX, &tileY);
	item = DROPPED_ITEMS;
	PICKED_UP_DROP_ID = 0xff;
	for (i = 0; i < 11; ++i) {
		if (item->worldItem.type == ITEM_NONE) {
			++item;
			continue;
		}

		if ((tileX - 1 > item->tileX) ||
		    (item->tileX > tileX + 1)) {
			goto next;
		}

		if ((tileY - 1 > item->tileY) ||
		    (item->tileY > tileY + 1)) {
			goto next;
		}

		PICKED_UP_DROP_ID = i;

		if (HAS_PICKED_UP_ITEM != 1) {
			tamerSetState(7);
			HAS_PICKED_UP_ITEM = 1;
		}
		break;
next:
		++item;
	}

	if (PICKED_UP_DROP_ID == 0xff) {
		HAS_PICKED_UP_ITEM = 0;
	}
}

void checkMapInteraction(void)
{
	int16_t collision;
	uint8_t trigger;

	collision = entityCheckCollision(&PARTNER_ENTITY.digimonEntity.entity,
	                                 &TAMER_ENTITY.entity, 0, 0);
	if ((collision >= 2) && (collision < 10)) {
		TAMER_ENTITY.entity.anim.animFlag |= 2;
		/* MOD: autotalk 2 (touch talk, runs from other fights, btl.c) talks on touch like 1 */
		if (((NPC_ENTITIES[collision - 2].autotalk != 0) ||
		     ((CHANGED_INPUT & CONFIRM_BUTTON) != 0)) &&
		    (IS_SCRIPT_PAUSED == 1)) {
			TALKED_TO_ENTITY = collision;
			removeTriangleMenu();
			closeInventoryBoxes();
			removeUIBox1();
			callScriptSection(CURRENT_SCRIPT_ID,
			                  NPC_ENTITIES[TALKED_TO_ENTITY - 2].scriptId, 1);
		}
	} else if (collision == 10) {
		collisionGrace(NULL, ENTITY_TABLE[0], 0, 0);
	}

	if (TAMER_STATE != 0) {
		return;
	}

	trigger = getTileTrigger(&ENTITY_TABLE[0]->posData->location);
	if (trigger == 120) {
		if (((PARTNER_PARA.condition & 8) != 0) &&
		    (IS_SCRIPT_PAUSED == 1)) {
			callScriptSection(0, 0x4e2, 0);
		}
	} else if ((trigger >= 110) && (trigger < 120)) {
		TARGET_MAP = MAP_WARPS.targetMap[trigger - 110];
		MAIN_D_80134DF9 = trigger - 110;
		CURRENT_EXIT = MAP_WARPS.targetExit[trigger - 110];
		PREVIOUS_EXIT = trigger - 110;

		tamerSetState(5);
		unsetCameraFollowPlayer();
		stopGameTime();
	} else if ((trigger > 50) && (trigger < 80)) {
		if (IS_SCRIPT_PAUSED == 1) {
			callScriptSection(CURRENT_SCRIPT_ID, trigger, 0);
		}
	} else if ((trigger >= 80) && (trigger < 110)) {
		if (((CHANGED_INPUT & CONFIRM_BUTTON) != 0) &&
		    (IS_SCRIPT_PAUSED == 1)) {
			callScriptSection(CURRENT_SCRIPT_ID, trigger, 0);
		}
	}

	trigger = checkChestCollision();
	if ((trigger != 0xff) && ((CHANGED_INPUT & CONFIRM_BUTTON) != 0)) {
		INTERACTED_CHEST = trigger;
		tamerSetState(14);
	}
}

/* MOD (classic and Horizon medals): is the OPTIONS switch a row waits for on */
static int32_t modMedalSwitchOn(ModMedal *m)
{
	return !(((m->flags & MOD_MEDAL_NEW_DIGIMON) && !MOD_OPT_NEW_DIGIMON) || ((m->flags & MOD_MEDAL_NEW_CARDS) && !MOD_OPT_NEW_CARDS) ||
	         ((m->flags & MOD_MEDAL_STORY) && !MOD_OPT_STORY));
}

/* MOD (classic and Horizon medals): a medal that is not shown, because the switch its content belongs to is off */
int32_t modMedalHidden(int32_t medal)
{
	int32_t i;

	if (medal == MOD_MEDAL_HARD_CLEAR) {
		return 1; /* no medal asks for a difficulty: slot 26 stays, never awarded and never shown */
	}
	for (i = 0; i < MOD_MEDAL_MAX; i++) {
		if (MOD_MEDALS[i].medal == medal && (MOD_MEDALS[i].flags & MOD_MEDAL_HIDE) && !modMedalSwitchOn(&MOD_MEDALS[i])) {
			return 1;
		}
	}
	return 0;
}

/* MOD (medals as data): how far the condition of a MOD_MEDALS row is: the count reached, and in *need the count that
 * awards the medal (a condition that is not a count: 0 or 1 of 1) */
int32_t modMedalCount(ModMedal *m, int32_t *need)
{
	int32_t i;
	int32_t have;
	int32_t end;
	BaseStats *bs;

	have = 0;
	*need = 1;
	switch (m->kind) {
	case MOD_MEDAL_ALL_TRIGGERS:
		*need = m->b;
		for (i = 0; i < m->b; i++) {
			have += isTriggerSet(m->a + i) != 0;
		}
		break;
	case MOD_MEDAL_WINS:
		*need = m->a;
		have = TOURNAMENT_WINS;
		break;
	case MOD_MEDAL_ALL_CARDS:
		*need = 0;
		end = m->b > 0 ? m->b : NUM_CARDS;
		for (i = 0; i < end; i++) {
			if (modCardIsReal(i)) {
				++*need;
				have += getCardAmount(i) != 0;
			}
		}
		if (have == *need && m->a >= 0 && isTriggerSet(m->a) == 0) {
			--have; /* every card, but the game is not beaten yet */
		}
		break;
	case MOD_MEDAL_ALL_MOVES:
	case MOD_MEDAL_EVERY_MOVE: /* MOD (technique medals): the first a techniques, and with EVERY_MOVE those of the new rows */
		*need = m->a;
		for (i = 0; i < m->a; i++) {
			have += hasMove(i) != 0;
		}
		if (m->kind == MOD_MEDAL_EVERY_MOVE) {
			*need += NUM_NEW_MOVES;
			for (i = 0; i < NUM_NEW_MOVES; i++) {
				have += hasMove(NEW_MOVE_FIRST + i) != 0;
			}
		}
		break;
	case MOD_MEDAL_STATS:
		bs = &PARTNER_ENTITY.digimonEntity.stats.base;
		have = bs->hp >= m->a && bs->mp >= m->a && bs->off >= m->b && bs->def >= m->b && bs->brain >= m->b &&
		       bs->speed >= m->b;
		break;
	case MOD_MEDAL_MONEY:
		have = MONEY == m->a;
		break;
	case MOD_MEDAL_YEAR:
		have = YEAR == m->a;
		break;
	case MOD_MEDAL_ALL_RAISED:
		*need = m->b - m->a;
		for (i = m->a; i < m->b; i++) {
			have += hasDigimonRaised((uint16_t)i) != 0;
		}
		break;
	case MOD_MEDAL_FISH:
		*need = m->a;
		have = PARTNER_PARA.fishCaught;
		break;
	case MOD_MEDAL_ALL_PARTNERS:
		*need = getSpeciesPartnerCount();
		for (i = 0; i < *need; i++) {
			have += hasDigimonRaised((uint16_t)getSpeciesPartnerId(i)) != 0;
		}
		break;
	case MOD_MEDAL_RESIDENTS:
		have = modCityResidents(m->a, need);
		break;
	case MOD_MEDAL_ALL_CUPS: /* MOD (milestone medals) */
		*need = 0;
		for (i = 0; i < 64; i++) {
			if (((uint32_t)(i < 32 ? m->a : m->b) >> (i & 31)) & 1) {
				++*need;
				end = modCupWonTrigger(i);
				have += end >= 0 && isTriggerSet(end) != 0;
			}
		}
		break;
	case MOD_MEDAL_TAMER_LEVEL:
		*need = m->a;
		have = TAMER_ENTITY.tamerLevel;
		break;
	}
	return have > *need ? *need : have;
}

/* MOD (medals as data): does the condition of a MOD_MEDALS row hold */
int32_t modMedalHolds(ModMedal *m)
{
	int32_t need;

	return modMedalSwitchOn(m) && modMedalCount(m, &need) == need && need > 0;
}

/* MOD (medals as data): the medals checked every tick, from MOD_MEDALS (content/tables/medals.json) */
void checkMedalConditions(void)
{
	int32_t i;
	ModMedal *m;

	for (i = 0; i < MOD_MEDAL_MAX; i++) {
		m = &MOD_MEDALS[i];
		if (m->medal < 0 || (m->flags & MOD_MEDAL_TICK) == 0 || hasMedal(m->medal) != 0 || !modMedalHolds(m)) {
			continue;
		}
		unlockMedal(m->medal);
		MEDAL_AWARD_PENDING = 1;
		if (m->flags & MOD_MEDAL_LEVEL_UP) {
			++TAMER_ENTITY.tamerLevel;
			if (TAMER_ENTITY.tamerLevel >= 11) {
				TAMER_ENTITY.tamerLevel = 10;
			}
		}
	}
}

void checkPendingAwards(void)
{
	if ((TAMER_LEVEL_AWARD_PENDING == 1) || (MEDAL_AWARD_PENDING == 1)) {
		tamerSetState(0x14);
		stopGameTime();
	}
}

void renderItemPickupTextbox(int32_t instanceId)
{
	int32_t halfLength; /* MOD (item names): the US code uses it too */
#if !VERSION_IS(US)

	renderString(0xf, -0x7d, 0x2d, 0x48, 0xc, 0, 0xc, 5, 0);
#endif
	if (TAKE_CHEST_STATE == 0) {
#if !VERSION_IS(US)
		renderString(0, -0x7d, 0x39, 0x30, 0xc, 0, 0x24, 5, 0);
		renderString(0xf, -0x4d, 0x39, 0x60, 0xc, 0, 0x18, 5, 0);
		halfLength = strlen(ITEM_NAME(TAKE_CHEST_ITEM)) / 2;
		renderString(0, halfLength * 12 - 0x4d, 0x39, 0x24, 0xc, 0x30, 0x24, 5, 0);
#else
		renderString(0, 0xffffff83, 0x39, 0x5a, 0xc, 0, 0x24, 5, 0);
		/* MOD (item names): the name's row copied as wide as the name (was 96 pixels; the box is 262 wide) */
		halfLength = measureStringMode(ITEM_NAME(TAKE_CHEST_ITEM), FIT_VANILLA);
		renderString(0xf, 0xffffff83, 0x2d, halfLength > 0x60 ? halfLength : 0x60, 0xc, 0, 0x18, 5, 0);
#endif
	} else if (TAKE_CHEST_STATE == 1) {
		renderString(0, 0xffffff83, 0x39, 0xf0, 0xc, 0, 0x18, 5, 0);
	} else {
		renderString(0, 0xffffff83, 0x39, 0x90, 0xc, 0, 0x18, 5, 0);
	}

	renderUIBox(1);
	++TEXTBOX_OPEN_TIMER;
}

extern int8_t MOD_TFS_SAME_MAP; /* tfs_stream.c */
void modResumeFieldMusic(void); /* sound_async.c */
void tfsStreamHoldPrefetch(void); /* tfs_stream.c */
void deinitializeFishing(void);
void setUpFishingMap(uint32_t mapId);

int8_t startBattle(int16_t instanceId)
{
	int8_t result;
	int32_t battleData;

	GAME_STATE = 1;
	tfsStreamInvalidate(); /* MOD (memreclaim): the battle reuses the load area */
	/* MOD (fishing maps): BTL_REL is read over FISH_REL's code; the fishing world object must not outlive it */
	deinitializeFishing();
	copyVector(&STORED_TAMER_POS, &TAMER_ENTITY.entity.posData->location);

	unsetCameraFollowPlayer();
	closeTriangleMenu();
	stopGameTime();

	battleData = handleBattleStart(instanceId);
	loadBattleData(instanceId, battleData);
	result = BTL_battleMain();

	GAME_STATE = 0;

	/* MOD (fishing maps): won or fled, the tamer stays on the screen and gets the fishing world back; read before
	 * the TFS ring is asked to hold anything. A lost fight reloads a map, which sets it up itself. */
	if (result != -1) {
		setUpFishingMap(CURRENT_SCREEN);
	}

	if (result == -1) {
		PARTNER_PARA.happiness -= careAmt(MOD_CARE_LOST_HAPPY); /* MOD (care rules as data) */
		PARTNER_PARA.discipline -= careAmt(MOD_CARE_LOST_DISC);
		partnerSetState(-1);
		SKIP_DAYTIME_TRANSITION = 1;
	} else if (result == 0) {
		PARTNER_PARA.happiness -= careAmt(MOD_CARE_FLED_HAPPY);
		PARTNER_PARA.discipline -= careAmt(MOD_CARE_FLED_DISC);
		PARTNER_PARA.tiredness += careAmt(MOD_CARE_FLED_TIRED);
		handlePostBattleTiredness();
		SKIP_DAYTIME_TRANSITION = 1;
	} else if (result == 1) {
		/*
		 * MOD (post-battle stall): the two reads that stood the picture still on the way back, the field's music font
		 * (playBGM) and the background's header (readMapTFS, a seek to the start of the .TFS for palettes already
		 * resident). The header is not read again, and the font goes through the file queue like the battle's (QUICK
		 * BATTLES on); the ring opens at once and leaves the slots under the font alone until it is in.
		 */
		modResumeFieldMusic();
		MOD_TFS_SAME_MAP = 1;
		readMapTFS(CURRENT_SCREEN);
		MOD_TFS_SAME_MAP = 0;
		tfsStreamHoldPrefetch();
		STORED_TAMER_POS = TAMER_ENTITY.entity.posData->location;
		partnerSetState(1);
		PARTNER_PARA.happiness += careAmt(MOD_CARE_WON_HAPPY);
		handlePostBattleTiredness();
		++PARTNER_PARA.battles;
		departedLifeCount(0); /* MOD (departed partner) */
		SKIP_DAYTIME_TRANSITION = 0;
	}

	tickConditionBoundaries();

	ACTIVE_FRAMEBUFFER = GsGetActiveBuff();
	GsSetWorkBase(GS_WORK_BASES[ACTIVE_FRAMEBUFFER]);
	GsClearOt(0, 0, GS_ORDERING_TABLE + ACTIVE_FRAMEBUFFER);
	ACTIVE_ORDERING_TABLE = GS_ORDERING_TABLE + ACTIVE_FRAMEBUFFER;

	advanceBattleTime(result);

	return result;
}

// clang-format off
void advanceBattleTime(result)
	int8_t result;
// clang-format on
{
	/* MOD (care rules as data): a fight takes MOD_CARE_BATTLE_TIME frames of game time (20 = a minute); what it costs the partner follows from the periods of the care rules */
	MINUTE += careAmt(MOD_CARE_BATTLE_TIME) / 20;

	CURRENT_FRAME += careAmt(MOD_CARE_BATTLE_TIME);
	if (MINUTE > 59) {
		++HOUR;
		MINUTE -= 60;

		--PARTNER_PARA.remainingLifetime;
		if (PARTNER_PARA.remainingLifetime < 0) {
			PARTNER_PARA.remainingLifetime = 0;
		}

		if ((PARTNER_PARA.condition & 1) != 0) {
			++PARTNER_PARA.sicknessCounter;
			++PARTNER_PARA.missedSleepHours;
		}

		if ((PARTNER_PARA.condition & 0x40) != 0) {
			++PARTNER_PARA.sicknessTries;
		}

		if ((PARTNER_PARA.condition & 0x20) != 0) {
			++PARTNER_PARA.injuryTimer;
		}

		if ((PARTNER_PARA.condition & 0x40) != 0) {
			++PARTNER_PARA.sicknessTimer;
		}

		if (0x17 < HOUR) {
			++DAY;
			HOUR = 0;
			CURRENT_FRAME = MINUTE * 20;
			if (0x1d < DAY) {
				DAY = 0;
				++YEAR;
				if (YEAR > 99) {
					YEAR = 0;
				}
			}
		}
	}

	if ((PARTNER_PARA.condition & 4) != 0) {
		PARTNER_PARA.starvationTimer -= careGet(MOD_CARE_HUNGER_STARVE_PERIOD) > 0 ? careAmt(MOD_CARE_BATTLE_TIME) / careGet(MOD_CARE_HUNGER_STARVE_PERIOD) : 0;
		if ((PARTNER_PARA.starvationTimer < 1) &&
		    (PARTNER_PARA.energyLevel <
		     RAISE_ROW(PARTNER_ENTITY.digimonEntity.entity.type).energyThreshold)) {
			++PARTNER_PARA.careMistakes;
		}
	} else {
		PARTNER_PARA.foodLevel -= careGet(MOD_CARE_HUNGER_FOOD_PERIOD) > 0 ? careAmt(MOD_CARE_BATTLE_TIME) / careGet(MOD_CARE_HUNGER_FOOD_PERIOD) : 0;
	}

	if ((PARTNER_PARA.condition & 8) != 0) {
		PARTNER_PARA.poopingTimer -= careAmt(MOD_CARE_BATTLE_TIME);
	} else {
		PARTNER_PARA.poopLevel -= careGet(MOD_CARE_POOP_PERIOD) > 0 ? careAmt(MOD_CARE_BATTLE_TIME) / careGet(MOD_CARE_POOP_PERIOD) : 0;
	}

	updateMinuteHand(HOUR, MINUTE);

	if (result == 1) {
		int8_t flags;

		flags = SCREEN_ENTRY(CURRENT_SCREEN).flags & 0x40;
		if (flags == 0) {
			if (HOUR == MOD_DAYTIME[MOD_DT_DUSK]) {
				initializeDaytimeTransition(0);
			} else if (HOUR == MOD_DAYTIME[MOD_DT_NIGHT]) {
				initializeDaytimeTransition(1);
			} else if (HOUR == MOD_DAYTIME[MOD_DT_DAWN]) {
				initializeDaytimeTransition(2);
			}
		}
	}
}

// clang-format off
void tamerSetFullState(state, substate)
	int16_t state;
	int16_t substate;
// clang-format on
{
	TAMER_STATE = state;
	TAMER_SUB_STATE = substate;
}

int32_t tamerGetState(void)
{
	return TAMER_STATE;
}

// clang-format off
void startAnimationTamer(animId)
	int16_t animId;
// clang-format on
{
	startAnimation(&TAMER_ENTITY.entity, animId);
}

/* MOD (partner walk): an exact target tile can be skipped even by a normal
 * step near its edge. Finish within one root-travel step, and bound waits for
 * stopped clips or blocked paths. Only the partner owns this small watchdog;
 * NPC and tamer walks retain their original arrival rules. */
extern int32_t MOD_FPS_TICKS;
static struct {
	uint32_t lastTick;
	int16_t x, z, screen;
	uint16_t ticks;
	uint8_t target;
} partnerWalk;

static int32_t modPartnerWalkArrived(Entity *e, VECTOR *to, uint8_t target, int8_t camera)
{
	int32_t reach;
	uint32_t tick;

	tick = (uint32_t)MOD_FPS_TICKS;
	if (partnerWalk.ticks == 0 ||
	    (tick - partnerWalk.lastTick > 1) ||
	    partnerWalk.screen != CURRENT_SCREEN || partnerWalk.target != target ||
	    (target == 0xff && (partnerWalk.x != to->vx || partnerWalk.z != to->vz))) {
		partnerWalk.ticks = 0;
		partnerWalk.x = to->vx;
		partnerWalk.z = to->vz;
		partnerWalk.screen = CURRENT_SCREEN;
		partnerWalk.target = target;
	}
	if (partnerWalk.ticks == 0 || tick != partnerWalk.lastTick) {
		partnerWalk.ticks++;
	}
	partnerWalk.lastTick = tick;
	reach = abs(e->anim.momentum->delta[8]) + abs(e->anim.momentum->subValue[8]);
	reach = reach * abs(e->posData->scale.vz) / 4096 + 1;
	if ((target == 0xff && abs(to->vx - e->posData->location.vx) <= reach &&
	     abs(to->vz - e->posData->location.vz) <= reach) || partnerWalk.ticks >= 600) {
		if (camera == 1) {
			moveCameraByDiff(&e->posData->location, to);
		}
		setEntityPosition(1, to->vx, to->vy, to->vz);
		return 1;
	}
	return 0;
}

// clang-format off
int32_t tickEntityWalkTo(scriptId, targetId, x, z, useCamera)
	uint8_t scriptId;
	uint8_t targetId;
	int16_t x;
	int16_t z;
	int8_t useCamera;
// clang-format on
{
	Entity *e;
	Entity *target;
	VECTOR from;
	VECTOR to;
	int16_t fromTileX;
	int16_t fromTileY;
	int16_t toTileX;
	int16_t toTileY;
	int16_t col;

	col = -1;
	e = getEntityFromScriptId(&scriptId);

	if (scriptId >= 2) {
		NPC_IS_WALKING_TOWARDS[scriptId - 2] = 1;
	}

	from = e->posData->location;

	if (targetId == 0xFF) {
		to.vx = x;
		to.vy = e->posData->location.vy;
		to.vz = z;
	} else {
		target = getEntityFromScriptId(&targetId);
		to = target->posData->location;
	}

	if ((PREVIOUS_CAMERA_POS_INITIALIZED == 0) && (useCamera == 1)) {
		PREVIOUS_CAMERA_POS = from;
		PREVIOUS_CAMERA_POS_INITIALIZED = 1;
	}

	getModelTile(&from, &fromTileX, &fromTileY);
	getModelTile(&to, &toTileX, &toTileY);
	entityLookAtLocation(e, &to);

	if (useCamera == 1) {
		moveCameraByDiff(&PREVIOUS_CAMERA_POS, &from);
		PREVIOUS_CAMERA_POS = from;
	}

	if (targetId != 0xFF) {
		col = entityCheckCollision(0, e, 0, 0);
	}

	if (((fromTileX == toTileX) && (fromTileY == toTileY)) || ((col != -1) && (col < 9)) ||
	    (scriptId == 1 && modPartnerWalkArrived(e, &to, targetId, useCamera))) {
		if (scriptId == 1) {
			partnerWalk.ticks = 0;
		}
		PREVIOUS_CAMERA_POS_INITIALIZED = 0;

		if (scriptId >= 2) {
			NPC_IS_WALKING_TOWARDS[scriptId - 2] = 0;
		}

		return 1;
	}

	return 0;
}

int32_t tickLookAtEntity(uint8_t scriptId1, uint8_t scriptId2)
{
	Entity *target;
	int32_t result;
	Entity *entity;
	int8_t entityId;
	int32_t i;
	int16_t rotX;
	int16_t rotZ;
	int16_t rotY;

	if (scriptId1 == 0xfd) {
		entityId = 0;
	} else if (scriptId1 == 0xfc) {
		entityId = 1;
	} else {
		for (i = 0; i < 8; i++) {
			if (scriptId1 == NPC_ENTITIES[i].scriptId) {
				entityId = i + 2;
				break;
			}
		}
	}

	result = 0;
	switch (HAS_ROTATION_DATA[entityId]) {
	case 0:
		target = getEntityFromScriptId(&scriptId2);
		ROTATION_DATA[entityId] = target->posData->location;
		HAS_ROTATION_DATA[entityId] = 1;
		break;
	case 1:
		entity = getEntityFromScriptId(&scriptId1);
		getRotationDifference(entity->posData,
		                      &ROTATION_DATA[entityId],
		                      &rotX, &rotY, &rotZ);
		result = rotateEntity(&entity->posData->rotation, &rotX,
				      &rotY, &rotZ, 0x200);
		if (result == 1) {
			HAS_ROTATION_DATA[entityId] = 0;
		}
		break;
	}

	return result;
}

int32_t tickEntitySetRotation(uint32_t scriptId, int16_t rotationY)
{
	Entity *entity;

	entity = getEntityFromScriptId((uint8_t *)&scriptId);
	entity->posData->rotation.vy = rotationY;
	return 1;
}

int32_t tickEntityMoveTo(scriptId1, scriptId2, targetX, targetZ, speed,
			 withCamera)
	uint8_t scriptId1;
	uint8_t scriptId2;
	int16_t targetX;
	int32_t targetZ;
	int8_t speed;
	int8_t withCamera;
{
#ifdef __MWERKS__
	extern void setEntityPosition(int32_t entityId, long x, long y, long z);
#endif
	Entity *entity;
	Entity *targetEntity;
	int8_t finishedX;
	int8_t finishedZ;

	entity = getEntityFromScriptId(&scriptId1);
	if (PREVIOUS_CAMERA_POS_INITIALIZED == 0) {
		if (scriptId2 == 0xff) {
			MOVE_TO_DELTA_X =
				(targetX - entity->posData->location.vx) / speed;
			MOVE_TO_DELTA_Z =
				(targetZ - entity->posData->location.vz) / speed;
		} else {
			targetEntity = getEntityFromScriptId(&scriptId2);
			MOVE_TO_DELTA_X =
				(targetEntity->posData->location.vx -
				 entity->posData->location.vx) / speed;
			MOVE_TO_DELTA_Z =
				(targetEntity->posData->location.vz -
				 entity->posData->location.vz) / speed;
		}
		PREVIOUS_CAMERA_POS_INITIALIZED = 1;
		PREVIOUS_CAMERA_POS = entity->posData->location;
	} else {
		setEntityPosition(scriptId1,
		                  entity->posData->location.vx + MOVE_TO_DELTA_X,
		                  entity->posData->location.vy,
		                  entity->posData->location.vz + MOVE_TO_DELTA_Z);
		setupEntityMatrix(scriptId1);

		/* A sub-step remainder rounds to zero: snap that axis to its target. */
		finishedX = finishedZ = 0;
		if (MOVE_TO_DELTA_X < 0) {
			if (targetX >= entity->posData->location.vx) {
				entity->posData->location.vx = targetX;
				finishedX = 1;
			}
		} else if (MOVE_TO_DELTA_X == 0 || targetX <= entity->posData->location.vx) {
			entity->posData->location.vx = targetX;
			finishedX = 1;
		}

		if (MOVE_TO_DELTA_Z < 0) {
			if (entity->posData->location.vz <= targetZ) {
				entity->posData->location.vz = targetZ;
				finishedZ = 1;
			}
		} else if (MOVE_TO_DELTA_Z == 0 || entity->posData->location.vz >= targetZ) {
			entity->posData->location.vz = targetZ;
			finishedZ = 1;
		}

		if ((finishedX == 1) && (finishedZ == 1)) {
			PREVIOUS_CAMERA_POS_INITIALIZED = 0;
			return 1;
		}
	}

	if (withCamera == 1) {
		moveCameraByDiff(&PREVIOUS_CAMERA_POS,
		                 &entity->posData->location);
		PREVIOUS_CAMERA_POS = entity->posData->location;
	}

	return 0;
}

int32_t tickEntityMoveToAxis(scriptId, target, axis, speed, withCamera)
	uint8_t scriptId;
	int32_t target;
	int8_t axis;
	int8_t speed;
	int8_t withCamera;
{
#ifdef __MWERKS__
	extern void setEntityPosition(int32_t entityId, long x, long y, long z);
#endif
	Entity *entity;
	long *axisValue;
	int8_t finishedX;
	int8_t finishedZ;

	entity = getEntityFromScriptId(&scriptId);
	if (axis == 0) {
		axisValue = &entity->posData->location.vx;
	} else if (axis == 1) {
		axisValue = &entity->posData->location.vy;
	} else {
		axisValue = &entity->posData->location.vz;
	}

	if (PREVIOUS_CAMERA_POS_INITIALIZED == 0) {
		MOVE_TO_DELTA_X = (target - *axisValue) / speed;
		PREVIOUS_CAMERA_POS = entity->posData->location;
		PREVIOUS_CAMERA_POS_INITIALIZED = 1;
	} else {
		*axisValue += MOVE_TO_DELTA_X;
		setEntityPosition(scriptId, entity->posData->location.vx,
		                  entity->posData->location.vy,
		                  entity->posData->location.vz);
		setupEntityMatrix(scriptId);
		finishedX = finishedZ = 0;

		if (MOVE_TO_DELTA_X < 0) {
			if (*axisValue <= target) {
				*axisValue = target;
				PREVIOUS_CAMERA_POS_INITIALIZED = 0;
				return 1;
			}
		} else if (MOVE_TO_DELTA_X == 0 || *axisValue >= target) {
			*axisValue = target;
			PREVIOUS_CAMERA_POS_INITIALIZED = 0;
			return 1;
		}
	}

	if (withCamera == 1) {
		moveCameraByDiff(&PREVIOUS_CAMERA_POS,
		                 &entity->posData->location);
		PREVIOUS_CAMERA_POS = entity->posData->location;
	}
	return 0;
}

Entity *getEntityFromScriptId(uint8_t *scriptId)
{
	int32_t i;

	if (*scriptId == 0xfd) {
		*scriptId = 0;
		return ENTITY_TABLE[0];
	}
	if (*scriptId == 0xfc) {
		*scriptId = 1;
		return ENTITY_TABLE[1];
	}
	for (i = 0; i < 8; i++) {
		if ((ENTITY_TABLE[i + 2] != 0) &&
		    (*scriptId == NPC_ENTITIES[i].scriptId)) {
			*scriptId = i + 2;
			return ENTITY_TABLE[i + 2];
		}
	}
}

void worldPosToScreenPos2(int16_t *x, int16_t *y, int16_t *z)
{
	SVECTOR v;
	SVECTOR sxy;

	SetRotMatrix(&GsWSMATRIX);
	SetTransMatrix(&GsWSMATRIX);
	v.vx = *x;
	v.vy = *y;
	v.vz = *z;
	gte_ldv0(&v);
	gte_rtps();
	gte_stsxy((long *)&sxy);
	*x = (int16_t)sxy.vx - (MOD_SCREEN_HALF - DRAWING_OFFSET_X);
	*y = sxy.vy - (0x78 - DRAWING_OFFSET_Y);
}

uint8_t checkChestCollision(void)
{
	int32_t i;
	int16_t tileX;
	int16_t tileY;

	getModelTile(&TAMER_ENTITY.entity.posData->location, &tileX, &tileY);

	for (i = 0; i < 8; ++i) {
		if ((CHEST_ARRAY[i].item != ITEM_NONE) &&
		    (CHEST_ARRAY[i].tileX - 1) <= tileX &&
		    (tileX <= CHEST_ARRAY[i].tileX + 1) &&
		    (CHEST_ARRAY[i].tileY - 1) <= tileY &&
		    (tileY <= CHEST_ARRAY[i].tileY + 1)) {
			return i;
		}
	}

	return 0xff;
}

// clang-format off
/* MOD (tamer level as data): the chances come from MOD_TAMER_LEVEL (-1 = the event does not exist), tools/balance.py build writes them
 * from content/tables/tamer-level.json */
int16_t MOD_TAMER_LEVEL[MOD_TAMER_LEVEL_SIZE] = { [0 ... MOD_TAMER_LEVEL_SIZE - 1] = -1 };

/* MOD (tamer perks): the value of a perk at the tamer's level: its second step once reached, else its first, else 0 */
int32_t modTamerPerk(int32_t slot)
{
	int16_t *p = &MOD_TAMER_LEVEL[slot];
	int32_t level = TAMER_ENTITY.tamerLevel;

	if (p[2] >= 0 && level >= p[2]) {
		return p[3];
	}
	return p[0] >= 0 && level >= p[0] ? p[1] : 0;
}

/* MOD (tamer perks): under the level's line, the perk the level that was gained or lost holds, with the value it has now */
static void drawTamerPerkLine(void)
{
	static const char *const text[MOD_TL_PERK_COUNT] = { TAMER_STR_PERK_RECOVERY, TAMER_STR_PERK_LINE, TAMER_STR_PERK_BITS,
		                                             TAMER_STR_PERK_LEARN, TAMER_STR_PERK_LIFE };
	char buf[64];
	int32_t level = TAMER_ENTITY.tamerLevel + (TAMER_LEVELS_AWARDED != 1);
	int32_t i;

	for (i = 0; i < MOD_TL_PERK_COUNT * 2; i++) {
		if (MOD_TAMER_LEVEL[MOD_TL_PERKS + i * 2] == level) {
			sprintf(buf, text[i / 2], modTamerPerk(MOD_TL_PERKS + (i / 2) * 4));
			drawString(buf, 0, 0x84);
			break;
		}
	}
}

void modTamerLevelEvent(int32_t slot, int32_t amount)
{
	if (MOD_TAMER_LEVEL[slot] >= 0) {
		addTamerLevel(MOD_TAMER_LEVEL[slot], amount);
	}
}

void addTamerLevel(chance, amount)
	int16_t chance;
	int8_t amount;
// clang-format on
{
	int32_t r;

	r = randomLimit(100);
	if (r < chance) {
		TAMER_ENTITY.tamerLevel += amount;
		if ((0 <= TAMER_ENTITY.tamerLevel) &&
		    (TAMER_ENTITY.tamerLevel < 11)) {
			clearTextArea();

			if (amount >= 1) {
				TAMER_LEVELS_AWARDED = 1;
			} else {
				TAMER_LEVELS_AWARDED = -1;
			}

			TAMER_LEVEL_AWARD_PENDING = 1;
		}

		if (TAMER_ENTITY.tamerLevel < 0) {
			TAMER_ENTITY.tamerLevel = 0;
		}

		if (TAMER_ENTITY.tamerLevel > 10) {
			TAMER_ENTITY.tamerLevel = 10;
		}
	}
}

int32_t isTrainingComplete(void)
{
	if (TRAINING_COMPLETE == 1) {
		TRAINING_COMPLETE = 0;
		return 1;
	}
	return 0;
}

void renderAwardSomethingTextbox(int32_t instanceId)
{
	renderString(0, 0xffffff83, 0x2d, 0xf0, 0x24, 0, 0x78, 5, 0);
	renderUIBox(1);
	++TEXTBOX_OPEN_TIMER;
}

// clang-format off
void tamerSetState(state)
	int16_t state;
// clang-format on
{
	TAMER_STATE = state;
	TAMER_SUB_STATE = 0;
}

void tamerTickChangeMap(void)
{
	switch (TAMER_SUB_STATE) {
	case 0:
		fadeToBlack(0x14);
		startAnimationTamer(2);
		TAMER_SUB_STATE = 1;
		break;
	case 1:
		if (FADE_OUT_CURRENT == 10) {
			addMapNameObject(TARGET_MAP);
		}
		if (0x13 < FADE_OUT_CURRENT) {
			changeMap(TARGET_MAP, CURRENT_EXIT);
			STORED_TAMER_POS = TAMER_ENTITY.entity.posData->location;
			fadeFromBlack(0x14);
			removeObject(0xfa1, TARGET_MAP);
			TAMER_SUB_STATE = 2;
		}
		break;
	case 2:
		if (0x13 < FADE_IN_CURRENT) {
			tamerSetState(0);
			partnerSetState(1);
			checkMapInteraction();
			STORED_TAMER_POS = TAMER_ENTITY.entity.posData->location;
			startGameTime();
		}
	default:
		break;
	}
}

void tamerTickPickupItem(void)
{
	RECT textRect;
	RECT targetRect;
	RECT sourceRect;
	DVECTOR screenPos;

	textRect = ITEM_PICKUP_TEXT_AREA;

	switch (TAMER_SUB_STATE) {
	case 0:
		startAnimation(ENTITY_TABLE[0], 0xc);
		unsetCameraFollowPlayer();
		clearTextSubArea(&textRect);
		drawString(DIGIMON_NAME(0), 0, 0xc);
		drawString(ITEM_NAME(DROPPED_ITEMS[PICKED_UP_DROP_ID].worldItem.type),
		           0, 0x18);
		drawString(MAIN_D_801341FC, 0, 0x24);
		TAKE_CHEST_STATE = 0;
		TAKE_ITEM_FRAME_COUNTER = 0;
		TAMER_SUB_STATE = 1;
		break;
	case 1:
		if (isUIBoxAvailable(1) == 1) {
			setRECT(&targetRect, -130, 42, 262, 59);
			getEntityScreenPos(ENTITY_TABLE[0], 1, &screenPos);
			setRECT(&sourceRect,
				screenPos.vx - 5,
				screenPos.vy - 5,
				10, 10);
			TAKE_CHEST_ITEM =
				DROPPED_ITEMS[PICKED_UP_DROP_ID].worldItem.type;
			createAnimatedUIBox(1, 0, 2, &targetRect, &sourceRect, 0,
			                    renderItemPickupTextbox);
			TAMER_SUB_STATE = 2;
		}
		break;
	case 2:
		++TAKE_ITEM_FRAME_COUNTER;
		if ((isKeyDown(CONFIRM_BUTTON) != 0) && (4 < TAKE_ITEM_FRAME_COUNTER)) {
			if (TAKE_ITEM_FRAME_COUNTER < 0x3c) {
				playSound(0, 3);
			}
			if (giveItem(DROPPED_ITEMS[PICKED_UP_DROP_ID].worldItem.type, 0) == 0) {
				drawString(MAIN_D_80122D68, 0, 0x18);
				TAKE_ITEM_FRAME_COUNTER = 0;
				TAKE_CHEST_STATE = 1;
				TAMER_SUB_STATE = 3;
			} else {
				playSound(0, 7);
				TAMER_SUB_STATE = 4;
			}
		}
		break;
	case 3:
		++TAKE_ITEM_FRAME_COUNTER;
		if ((isKeyDown(CONFIRM_BUTTON) != 0) && (4 < TAKE_ITEM_FRAME_COUNTER)) {
			if (TAKE_ITEM_FRAME_COUNTER < 0x3c) {
				playSound(0, 3);
			}
			TAMER_SUB_STATE = 4;
		}
		break;
	case 4:
		getEntityScreenPos(ENTITY_TABLE[0], 1, &screenPos);
		setRECT(&textRect,
			screenPos.vx - 5,
			screenPos.vy - 5,
			10, 10);
		removeAnimatedUIBox(1, &textRect);
		if (TAKE_CHEST_STATE == 0) {
			pickupItem(PICKED_UP_DROP_ID);
		}
		tamerSetState(0);
		setCameraFollowPlayer();
	default:
		break;
	}

	if (9 < TAKE_ITEM_FRAME_COUNTER) {
		TAKE_ITEM_FRAME_COUNTER = 10;
	}
}

void tamerTickTakeChest(void)
{
	RECT textRect;
	RECT targetRect;
	RECT sourceRect;
	DVECTOR screenPos;

	textRect = TAKE_CHEST_TEXT_AREA;

	switch (TAMER_SUB_STATE) {
	case 0:
		startAnimation(ENTITY_TABLE[0], 0);
		partnerSetState(0xb);
		unsetCameraFollowPlayer();
		entityLookAtLocation(ENTITY_TABLE[0],
				     &CHEST_ARRAY[INTERACTED_CHEST].location);
		clearTextSubArea(&textRect);
		drawString(DIGIMON_NAME(0), 0, 0xc);
		if (CHEST_ARRAY[INTERACTED_CHEST].isTaken == 0) {
			drawString(ITEM_NAME(CHEST_ARRAY[INTERACTED_CHEST].item),
			           0, 0x18);
			drawString(MAIN_D_801341FC, 0, 0x24);
			TAKE_CHEST_STATE = 0;
		} else {
			drawString(MAIN_D_80122D80, 0, 0x18);
			TAKE_CHEST_STATE = 2;
		}
		TAMER_SUB_STATE = 1;
		break;
	case 1:
		if (isUIBoxAvailable(1) == 1) {
			if (tickOpenChestTray(INTERACTED_CHEST) == 1) {
				setRECT(&targetRect, -130, 42, 262, 59);
				getEntityScreenPos(ENTITY_TABLE[0], 1,
						   &screenPos);
				setRECT(&sourceRect,
					screenPos.vx - 5,
					screenPos.vy - 5,
					10, 10);
				TAKE_CHEST_ITEM =
					CHEST_ARRAY[INTERACTED_CHEST].item;
				createAnimatedUIBox(1, 0, 2, &targetRect,
						    &sourceRect, 0,
				                    renderItemPickupTextbox);
				TAKE_ITEM_FRAME_COUNTER = 0;
				if (TAKE_CHEST_STATE == 0) {
					TAMER_SUB_STATE = 2;
				} else {
					TAMER_SUB_STATE = 4;
				}
			}
		}
		break;
	case 2:
		++TAKE_ITEM_FRAME_COUNTER;
		if (((POLLED_INPUT & CONFIRM_BUTTON) != 0) &&
		    (5 < TAKE_ITEM_FRAME_COUNTER)) {
			TAKE_ITEM_FRAME_COUNTER = 0;
			if (giveItem(TAKE_CHEST_ITEM, 0) == 0) {
				drawString(MAIN_D_80122D68, 0, 0x18);
				TAKE_CHEST_STATE = 1;
				TAMER_SUB_STATE = 3;
			} else {
				setTrigger(CHEST_ARRAY[INTERACTED_CHEST].trigger);
				TAMER_SUB_STATE = 4;
			}
		}
		break;
	case 3:
		if (tickCloseChestTray(INTERACTED_CHEST) == 1) {
			TAMER_SUB_STATE = 4;
		}
		break;
	case 4:
		++TAKE_ITEM_FRAME_COUNTER;
		if (((POLLED_INPUT & CONFIRM_BUTTON) != 0) &&
		    (5 < TAKE_ITEM_FRAME_COUNTER)) {
			getEntityScreenPos(&TAMER_ENTITY.entity, 1,
					   &screenPos);
			setRECT(&textRect,
				screenPos.vx - 5,
				screenPos.vy - 5,
				10, 10);
			removeAnimatedUIBox(1, &textRect);
			if (TAKE_CHEST_STATE == 0) {
				giveItem(TAKE_CHEST_ITEM, 1);
			}
			tamerSetState(0);
			partnerSetState(1);
			setCameraFollowPlayer();
		}
	default:
		break;
	}

	if (9 < TAKE_ITEM_FRAME_COUNTER) {
		TAKE_ITEM_FRAME_COUNTER = 10;
	}
}

void tamerTickIdle(void)
{
	if (TAMER_SUB_STATE == 0) {
		startAnimation(&TAMER_ENTITY.entity, 0);
		TAMER_SUB_STATE = 1;
	}
}

void tamerTickTraining(void)
{
	switch (TAMER_SUB_STATE) {
	case 0:
		startAnimation(&TAMER_ENTITY.entity, 10);
		TAMER_SUB_STATE = 1;
		break;
	case 1:
		entityLookAtLocation(&TAMER_ENTITY.entity,
		                     &PARTNER_ENTITY.digimonEntity.entity.posData->location);
	default:
		break;
	}
}

void tamerTickPraiseScold(int8_t state)
{
	int32_t type;

	switch (TAMER_SUB_STATE) {
	case 0:
		if (state == 0xd) {
			type = PARTNER_ENTITY.digimonEntity.entity.type;
			if ((DIGI_PARA(type).level < 4) ||
			    (type == 0xd) ||
			    (type == 0x1b) ||
			    (type == 0x38)) {
				startAnimation(&TAMER_ENTITY.entity, 0x26);
			} else {
				startAnimation(&TAMER_ENTITY.entity, 0x27);
			}
			startAnimation(&PARTNER_ENTITY.digimonEntity.entity,
				       0xb);

			TAMER_SUB_STATE = 1;
		} else {
			playSound(0, 0xd);
			startAnimation(&TAMER_ENTITY.entity, 7);
			if (ITEM_SCOLD_FLAG == 1) {
				startAnimation(&PARTNER_ENTITY.digimonEntity.entity,
					       0x19);
			} else {
				startAnimation(&PARTNER_ENTITY.digimonEntity.entity,
					       0xc);
			}
		}
		TAMER_SUB_STATE = 1;
		break;
	case 1:
		if (TAMER_ENTITY.entity.anim.animFrame >=
		    TAMER_ENTITY.entity.anim.frameCount) {
			tamerSetState(6);
		}
	default:
		break;
	}
}

void tamerTickOpening(void)
{
	switch (TAMER_SUB_STATE) {
	case 0:
		TAMER_SUB_STATE = 1;
		break;
	case 1:
		setMapLayerEnabled(1);
		SOME_SCRIPT_SYNC_BIT = 1;
	default:
		break;
	}
}

void tamerTickEnding(void)
{
	switch (TAMER_SUB_STATE) {
	case 0:
		isSoundLoaded(0, 8);
		ENDI_tickEnding(ENTITY_TABLE[0], 0);
		TAMER_SUB_STATE = 1;
		break;
	case 1:
		if (0 > ENDI_tickEnding(ENTITY_TABLE[0], 1)) {
			SOME_SCRIPT_SYNC_BIT = 1;
		}
	default:
		break;
	}
}

void tamerTickSicknessLostLife(void)
{
	switch (TAMER_SUB_STATE) {
	case 0:
		loadDynamicLibrary(MURD_REL, 0, 0, 0, 0);
		MURD_tick((PartnerEntity *)ENTITY_TABLE[1], 0);
		TAMER_SUB_STATE = 1;
		break;
	case 1:
		if ((0 > MURD_tick((PartnerEntity *)ENTITY_TABLE[1], 1)) &&
		    (0 > DOOA_tick((PartnerEntity *)ENTITY_TABLE[1],
				   GENERAL_BUFFER_PTR + DOOA_WORK_OFFSET, 1))) {
			SOME_SCRIPT_SYNC_BIT = 1;
		}
	default:
		break;
	}
}

void tamerTickMachinedramonSpawn(void)
{
	switch (TAMER_SUB_STATE) {
	case 0:
		EAB_tick(ENTITY_TABLE[2], 0);
		TAMER_SUB_STATE = 1;
		break;
	case 1:
		if (0 > EAB_tick(ENTITY_TABLE[2], 1)) {
			SOME_SCRIPT_SYNC_BIT = 1;
		}
	default:
		break;
	}
}

void tamerTickBattleLostLife(void)
{
	switch (TAMER_SUB_STATE) {
	case 0:
		loadDynamicLibrary(MURD_REL, 0, 0, 0, 0);
		MURD_tick((PartnerEntity *)ENTITY_TABLE[1], 0);
		TAMER_SUB_STATE = 1;
		break;
	case 1:
		if (0 > MURD_tick((PartnerEntity *)ENTITY_TABLE[1], 1)) {
			SOME_SCRIPT_SYNC_BIT = 1;
		}
	default:
		break;
	}
}

void tamerTickAwardSomething(void)
{
	RECT textRect;
	RECT targetRect;
	RECT sourceRect;
	DVECTOR screenPos;

	textRect = AWARD_SOMETHING_TEXT_AREA;

	switch (TAMER_SUB_STATE) {
	case 0:
		stopGameTime();
		startAnimation(&TAMER_ENTITY.entity, 0);
		partnerSetState(0xb);
		unsetCameraFollowPlayer();
		if (MEDAL_AWARD_PENDING == 1) {
			TAMER_SUB_STATE = 1;
		} else if (TAMER_LEVEL_AWARD_PENDING == 1) {
			clearTextArea();
			if (TAMER_LEVELS_AWARDED == 1) {
				setTextColor(7);
				drawString(MAIN_D_80122D94, 0, 0x78);
			} else {
				setTextColor(3);
				drawString(MAIN_D_80122DAC, 0, 0x78);
			}
			TAMER_SUB_STATE = 6; /* MOD (tamer perks): the perk's line next frame, as the medal's lines */
		} else {
			TAMER_SUB_STATE = 4;
		}
		break;
	case 1:
		clearTextArea();
		setTextColor(7);
		drawString(MAIN_D_80122DC8, 0, 0x78);
		TAMER_SUB_STATE = 2;
		break;
	case 2:
		drawString(MAIN_D_80122DDC, 0, 0x84);
		TAMER_SUB_STATE = 3;
		break;
	case 3:
		drawString(MAIN_D_80122DF4, 0, 0x90);
		setTextColor(1);
		TAMER_SUB_STATE = 4;
		break;
	case 6: /* MOD (tamer perks) */
		setTextColor(1);
		drawTamerPerkLine();
		TAMER_SUB_STATE = 4;
		break;
	case 4:
		if (isUIBoxAvailable(1) == 1) {
			setRECT(&targetRect, -130, 42, 262, 59);
			getEntityScreenPos(ENTITY_TABLE[0], 1, &screenPos);
			setRECT(&sourceRect,
				screenPos.vx - 5,
				screenPos.vy - 5,
				10, 10);
			TAKE_CHEST_ITEM =
				CHEST_ARRAY[INTERACTED_CHEST].item;
			createAnimatedUIBox(1, 0, 2, &targetRect, &sourceRect,
					    0, renderAwardSomethingTextbox);
			TAMER_SUB_STATE = 5;
			playSound(0, 7);
		}
		break;
	case 5:
		if ((POLLED_INPUT & CONFIRM_BUTTON) != 0) {
			TAKE_ITEM_FRAME_COUNTER = 0;
			getEntityScreenPos(&TAMER_ENTITY.entity, 1,
					   &screenPos);
			setRECT(&textRect,
				screenPos.vx - 5,
				screenPos.vy - 5,
				10, 10);
			removeAnimatedUIBox(1, &textRect);
			tamerSetState(0);
			partnerSetState(1);
			setCameraFollowPlayer();
			startGameTime();
			MEDAL_AWARD_PENDING = 0;
			TAMER_LEVEL_AWARD_PENDING = 0;
			startGameTime();
			setTextColor(1);
		}
	default:
		break;
	}
}
