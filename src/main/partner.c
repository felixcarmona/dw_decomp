#include <libgte.h>

#include <dw/anim.h>
#include <dw/butterfly.h>
#include <dw/clock.h>
#include <dw/dooa.h>
#include <dw/entity.h>
#include <dw/evl.h>
#include <dw/fade.h>
#include <dw/ids.h>
#include <dw/level.h>
#include <dw/item.h>
#include <dw/kar.h>
#include <dw/duel_game.h>
#include <dw/main.h>
#include <dw/map.h>
#include <dw/params.h>
#include <dw/partner.h>
#include <dw/pstat.h>
#include <dw/std.h>
#include <dw/tamer.h>
#include <dw/ui.h>
#include <dw/utils.h>
#include <dw/version.h>
#include <dw/mod_rules.h>
#include <dw/mod_options.h>
#include <dw/species.h>
#include <dw/screen.h>
#include <dw/mod_qol.h>

void modWireNpcStart(int32_t slot); /* model.c */

extern int32_t HAS_BUTTERFLY;
extern int32_t BUTTERFLY_ID;
extern int8_t PARTNER_STATE;
extern int8_t PARTNER_SUB_STATE;
extern int16_t EVOLUTION_TARGET;
extern uint8_t HAS_USED_EVOITEM; /* MOD (remodel) */
extern int8_t STOP_DISTANCE_TIMER;
extern uint8_t POOP_TO_EAT;

extern int8_t MAIN_STATE;
extern int8_t GAME_STATE;

extern int32_t IS_IN_MENU;
extern int32_t CURRENT_MENU;
extern int32_t TARGET_MENU;

extern int32_t MEMORY_CARD_ID;
extern int32_t MEMORY_CARD_SLOT;
extern int32_t CHECKED_MEMORY_CARD;

extern VECTOR STORED_TAMER_POS;


extern int8_t ITEM_TAKE_DISTANCE[NUM_ORIGINAL_DIGIMON];

void tickMainMenu(int32_t instanceId);
void renderMainMenu(int32_t instanceId);
void loadMenuOverlay(void);
void closeMenuOverlay(void);
void renderFeedingItem(int32_t instanceId);

void partnerTickOverworld(int32_t instanceId);
void partnerTickNormal(void);
void partnerTickSleep(void);
void partnerTickPraiseScold(int32_t partnerState);
void partnerTickFeedItem(void);
void tickPartnerToilet(void);
void tickWildPoop(void);
void partnerTickDying(void);
void partnerTickEatShit(void);
void partnerTickIdle(void);
void partnerTickEvolving(void);
void partnerTickDying2(void);
void partnerTickWalking(void);
void setPartnerSlowWalking(void);
void setPartnerIdle(void);
int8_t getPartnerTamerCloseness(void);
int32_t checkEatDistance(int32_t distance);
int32_t tickEntityWalkTo();
void partnerTickBattle(int32_t instanceId);
void handleConditionBubble();
int32_t entityIsOffScreen(Entity *entity, int32_t width, int32_t height);
void tickConditionBoundaries();
void unsetCameraFollowPlayer();
void tickPartnerWaypoints();
void entityLookAtLocation(Entity *entity, VECTOR *pos);
void playSound(int32_t vabId, uint32_t note);
void partnerTickCollision();
void tickConditions();
void tickPoopingMechanic();
void tickPoopDetection();
void sleepRegen();
void handleSleeping();
void setCameraFollowPlayer();
void handleSpecialEvolutions(int32_t mode, Entity* partner);
void startGameTime();
void updateTimeOfDay();
void handlePraiseScold();
int32_t partnerWillRefuseItem();
void removeOneSelectedItem();
void partnerHandleFoodFeed(int32_t type);
void createCameraMovement(VECTOR* pos, int32_t instanceId);
void handleToilet();
void getModelTile(VECTOR *pos, int16_t *outTileX, int16_t *outTileY);
int32_t createPoopPile(int16_t tileX, int16_t tileY);
void handleWildPoop();
void deinitializeFishing();
void removeTriangleMenu();
void closeInventoryBoxes();
void removeUIBox1();
void loadMapSounds2(int32_t mapSound);
void isSoundLoaded(int32_t isAsync, int32_t soundId);
void setFishingEnabled();
void setFishingDisabled();
void handleEatingPoop();
int16_t entityCheckCollision(Entity *source, Entity *entity, int32_t arg2,
			     int32_t arg3);
int32_t randomLimit(int32_t limit);
void writePStat(int32_t id, int32_t value);
uint8_t readPStat(int32_t id);
int32_t scriptEvolutionTarget(void); /* MOD: the wide register of routine 12 (script_interp.c) */
void addTamerLevel(int32_t chance, int32_t amount);
int32_t getMapSoundId(int32_t mapId);
void loadMapSounds(int32_t soundId);
void checkShopMap(int32_t mapId);
void checkArenaMap(int32_t mapId);
void readMapTFS(int32_t mapId);

int8_t IS_STANDING_STILL;
int8_t EMOTION_ANIM_TIMEOUT;
uint8_t HEALTH_SHOE_FRAMES;
int16_t MAIN_D_80134E28;
int16_t WILD_POOP_ID;
int8_t PARTNER_ANIMATION;
int32_t SOME_SCRIPT_SYNC_BIT;
int16_t EVO_SEQUENCE_UNUSED;

static void *partner_sbss_order[] = {
	&EVO_SEQUENCE_UNUSED,
	&SOME_SCRIPT_SYNC_BIT,
#if VERSION_IS(JP)
	&WILD_POOP_ID,
	&MAIN_D_80134E28,
	&HEALTH_SHOE_FRAMES,
	&IS_STANDING_STILL,
	&EMOTION_ANIM_TIMEOUT,
	&PARTNER_ANIMATION,
#else
	&PARTNER_ANIMATION,
	&WILD_POOP_ID,
	&MAIN_D_80134E28,
	&HEALTH_SHOE_FRAMES,
	&EMOTION_ANIM_TIMEOUT,
	&IS_STANDING_STILL,
#endif
};

VECTOR TOILET_TARGET_POS1;
VECTOR TOILET_TARGET_POS2;

static void *partner_text_order[] = {
	getScriptSyncBit,
	callDigimonRoutine,
	partnerStartAnimation,
	partnerGetState,
	setSomeDyingState,
	checkEatDistance,
	partnerSetState,
	setPartnerIdle,
	updateConditionAnimation,
	setPartnerSlowWalking,
	getPartnerTamerCloseness,
	partnerTickWalking,
	partnerTickDying2,
	partnerTickEvolving,
	partnerTickIdle,
	partnerTickEatShit,
	partnerTickDying,
	tickWildPoop,
	tickPartnerToilet,
	partnerTickFeedItem,
	partnerTickPraiseScold,
	partnerTickSleep,
	partnerTickNormal,
	partnerTickOverworld,
	partnerTick
};

void partnerTick(int32_t instanceId)
{
	if (((GAME_STATE != 0) || (PARTNER_STATE != 1)) &&
	    (HAS_BUTTERFLY == 0)) {
		unsetButterfly(BUTTERFLY_ID);
		HAS_BUTTERFLY = -1;
	}
	switch (GAME_STATE) {
	case 0:
		partnerTickOverworld(instanceId);
		break;
	case 1:
	case 2:
	case 3:
		partnerTickBattle(instanceId);
		break;
	case 4:
	case 5:
		STD_tickPartnerTournament(instanceId);
	default:
		break;
	}
}

void partnerTickOverworld(int32_t instanceId)
{
	if (IS_IN_MENU == 1) {
		tickAnimation(&PARTNER_ENTITY.digimonEntity.entity);
	} else {
		switch (PARTNER_STATE) {
		case 1:
			refreshColdCache(); /* MOD (cold animations) */
			partnerTickNormal();
			break;
		case 3:
			partnerTickSleep();
			break;
		case 4:
		case 15:
			partnerTickPraiseScold(PARTNER_STATE);
			break;
		case 5:
			partnerTickFeedItem();
			break;
		case 6:
			tickPartnerToilet();
			break;
		case 7:
			tickWildPoop();
			break;
		case 8:
			partnerTickDying();
			break;
		case 9:
			partnerTickEatShit();
			break;
		case 10:
			handleConditionBubble();
		case 12:
			break;
		case 11:
			partnerTickIdle();
			break;
		case 13:
			partnerTickEvolving();
			break;
		case 14:
			partnerTickDying2();
		default:
			break;
		}

		PARTNER_ENTITY.digimonEntity.entity.isOnScreen =
			entityIsOffScreen(&PARTNER_ENTITY.digimonEntity.entity, 320, 240) ^ 1;

		tickConditionBoundaries();
		tickAnimation(&PARTNER_ENTITY.digimonEntity.entity);
	}
}

void partnerTickNormal(void)
{
	partnerTickCollision();
	partnerTickWalking();
	tickConditions();
	if (PARTNER_ENTITY.digimonEntity.entity.type != MOD_CARE_FREE_SPECIES) { /* MOD (care-free partner): no poop */
		tickPoopingMechanic();
	}
	tickPoopDetection();
	handleConditionBubble();
}

void partnerTickSleep(void)
{
	switch (PARTNER_SUB_STATE) {
	case 0:
		stopGameTime();
		unsetCameraFollowPlayer();
		if (getPartnerTamerCloseness() != 2) {
			startAnimation(&PARTNER_ENTITY.digimonEntity.entity, 2);
		}
		tamerSetState(6);
		tickPartnerWaypoints();
		PARTNER_SUB_STATE = 1;
		break;
	case 1:
		entityLookAtLocation(&TAMER_ENTITY.entity,
                                     &PARTNER_ENTITY.digimonEntity.entity.posData->location);
		entityLookAtLocation(&PARTNER_ENTITY.digimonEntity.entity,
                                     &TAMER_ENTITY.entity.posData->location);
		if (getPartnerTamerCloseness() == 2) {
			playSound(0, 15);
			startAnimation(&TAMER_ENTITY.entity, 8);
			startAnimation(&PARTNER_ENTITY.digimonEntity.entity, 0);
			PARTNER_SUB_STATE = 2;
		}
		break;
	case 2:
		if (TAMER_ENTITY.entity.anim.animFrame >=
                    TAMER_ENTITY.entity.anim.frameCount) {
			startAnimation(&PARTNER_ENTITY.digimonEntity.entity, 11);
			PARTNER_SUB_STATE = 3;
		}
		break;
	case 3:
		if (PARTNER_ENTITY.digimonEntity.entity.anim.animFrame >=
		    PARTNER_ENTITY.digimonEntity.entity.anim.frameCount) {
			startAnimation(&PARTNER_ENTITY.digimonEntity.entity, 9);
			PARTNER_SUB_STATE = 4;
		}
		break;
	case 4:
		if (PARTNER_ENTITY.digimonEntity.entity.anim.animFrame >=
		    PARTNER_ENTITY.digimonEntity.entity.anim.frameCount - 5) {
			fadeToBlack(40);
			PARTNER_SUB_STATE = 5;
		}
		break;
	case 5:
		if (FADE_OUT_CURRENT > 39) {
			sleepRegen();
			handleSleeping();
			MOD_EVO_CANCEL = 0; /* MOD (evolution cancel): a cancelled evolution is offered again after the night */
			if (UI_BOX_DATA[0].state == 0) {
				CHECKED_MEMORY_CARD = 0x10;
				if ((MEMORY_CARD_ID == -1) ||
                                    (MEMORY_CARD_SLOT == -1)) {
					CURRENT_MENU = -1;
					TARGET_MENU = -1;
				}
				else {
					CURRENT_MENU = -2;
					TARGET_MENU = 40;
					MAIN_STATE = 1;
				}
				loadMenuOverlay(); /* MOD (menu overlay): tickMainMenu and renderMainMenu are in MENU_REL.BIN */
				addObject(5000, 0, tickMainMenu, renderMainMenu);
				PARTNER_SUB_STATE = 6;
			}
		}
		break;
	case 6:
		if (CURRENT_MENU == -1) {
			removeObject(5000, 0);
			closeMenuOverlay(); /* MOD (menu overlay): the curling screen's KAR shares its slot */
			fadeFromBlack(40);
			startAnimation(&PARTNER_ENTITY.digimonEntity.entity, 0);
			updateTimeOfDay();
			PARTNER_SUB_STATE = 7;
		}
		break;
	case 7:
		if (FADE_IN_CURRENT > 34) {
			PARTNER_STATE = 1;
			tamerSetState(0);
			setCameraFollowPlayer();
			handleSpecialEvolutions(2, &PARTNER_ENTITY.digimonEntity.entity);
			startGameTime();
		}
		break;
	default:
		break;
	}
}

void partnerTickPraiseScold(int32_t partnerState)
{
	switch (PARTNER_SUB_STATE) {
	case 0:
		unsetCameraFollowPlayer();
		tickPartnerWaypoints();
		if (getPartnerTamerCloseness() != 2) {
			startAnimation(&PARTNER_ENTITY.digimonEntity.entity, 2);
		}
		PARTNER_SUB_STATE = 1;
		MAIN_D_80134E28 = 0;
		break;
	case 1:
		++MAIN_D_80134E28;
		entityLookAtLocation(&TAMER_ENTITY.entity,
                                     &PARTNER_ENTITY.digimonEntity.entity.posData->location);
		entityLookAtLocation(&PARTNER_ENTITY.digimonEntity.entity,
                                     &TAMER_ENTITY.entity.posData->location);
		if (getPartnerTamerCloseness() == 2) {
			startAnimation(&PARTNER_ENTITY.digimonEntity.entity, 0);
			if (partnerState == 15) {
				playSound(0, 14);
				tamerSetState(13);
			}
			else {
				tamerSetState(9);
			}
			PARTNER_SUB_STATE = 2;
		}
		break;
	case 2:
		if (TAMER_ENTITY.entity.anim.animId == 0) {
#if !VERSION_IS(US)
			handlePraiseScold(partnerState);
#else
			handlePraiseScold();
#endif
			PARTNER_SUB_STATE = 3;
		}
		break;
	case 3:
		if (PARTNER_ENTITY.digimonEntity.entity.anim.loopCount == 255) {
			PARTNER_ENTITY.digimonEntity.entity.anim.loopCount = 1;
		}
		if (PARTNER_ENTITY.digimonEntity.entity.anim.animFrame >=
		    PARTNER_ENTITY.digimonEntity.entity.anim.frameCount) {
			partnerSetState(1);
			tamerSetState(0);
			setCameraFollowPlayer();
			handleSpecialEvolutions(3, ENTITY_TABLE[1]);
		}
		break;
	default:
		break;
	}
}

void partnerTickFeedItem(void)
{
	int32_t isClose;
	int32_t type;
	int16_t unused1 = 0;
	int16_t unused2 = 0;

	switch (PARTNER_SUB_STATE) {
	case 0:
		if (checkEatDistance(getItemTakeDistance(PARTNER_ENTITY.digimonEntity.entity.type)) == 1) {
			PARTNER_SUB_STATE = 1;
		}
		else {
			PARTNER_SUB_STATE = 2;
		}
		startAnimation(&PARTNER_ENTITY.digimonEntity.entity, 2);
		PARTNER_ENTITY.digimonEntity.entity.posData->rotation.vy += 2048;
		tickPartnerWaypoints();
		break;
	case 1:
		entityLookAtLocation(&TAMER_ENTITY.entity,
                                     &PARTNER_ENTITY.digimonEntity.entity.posData->location);
		if (checkEatDistance(getItemTakeDistance(PARTNER_ENTITY.digimonEntity.entity.type)) == 0) {
			PARTNER_SUB_STATE = 3;
		}
		break;
	case 2:
		entityLookAtLocation(&TAMER_ENTITY.entity,
                                     &PARTNER_ENTITY.digimonEntity.entity.posData->location);
		entityLookAtLocation(&PARTNER_ENTITY.digimonEntity.entity,
                                     &TAMER_ENTITY.entity.posData->location);
		if (checkEatDistance(getItemTakeDistance(PARTNER_ENTITY.digimonEntity.entity.type)) == 1) {
			PARTNER_SUB_STATE = 3;
		}
		break;
	case 3:
		entityLookAtLocation(&PARTNER_ENTITY.digimonEntity.entity,
                                     &TAMER_ENTITY.entity.posData->location);
		startAnimationTamer(5);
		playSound(0, 12);
		startAnimation(&PARTNER_ENTITY.digimonEntity.entity, 0);
		addObject(0xfa7, 0, 0, renderFeedingItem);
		PARTNER_SUB_STATE = 4;
		break;
	case 4:
		if (7 < TAMER_ENTITY.entity.anim.animFrame) {
			isClose = partnerWillRefuseItem();
			if (isClose == 0) {
				if (TAMER_ITEM.worldItem.type == 0x20) {
					/* MOD (potty): a Portable Potty is used, not eaten: the toilet clip plays and the item leaves the hand */
					removeObject(0xfa7, 0);
					startAnimation(&PARTNER_ENTITY.digimonEntity.entity, 10);
				} else {
					startAnimation(&PARTNER_ENTITY.digimonEntity.entity, 8);
				}
				PARTNER_SUB_STATE = 5;
			}
			else {
				startAnimation(&PARTNER_ENTITY.digimonEntity.entity, 13);
				PARTNER_SUB_STATE = 7;
			}
		}
		break;
	case 5:
		if ((PARTNER_ENTITY.digimonEntity.entity.anim.animFrame == 11) &&
		    (PARTNER_ENTITY.digimonEntity.entity.anim.animId == 8)) {
			removeObject(0xfa7, 0);
		}
		if (PARTNER_ENTITY.digimonEntity.entity.anim.animFrame == 15) {
			startAnimation(&TAMER_ENTITY.entity, 0);
		}
		if (PARTNER_ENTITY.digimonEntity.entity.anim.animFrame >=
		    PARTNER_ENTITY.digimonEntity.entity.anim.frameCount) {
			PARTNER_SUB_STATE = 6;
		}
		break;
	case 6:
		if (PARTNER_ENTITY.digimonEntity.entity.anim.animFrame >=
		    PARTNER_ENTITY.digimonEntity.entity.anim.frameCount) {
			type = TAMER_ITEM.worldItem.type;
			PARTNER_STATE = 1;

			tamerSetState(0);
			setCameraFollowPlayer();

			if (ITEM_FUNCTIONS[TAMER_ITEM.worldItem.type] != NULL) {
				ITEM_FUNCTIONS[TAMER_ITEM.worldItem.type](TAMER_ITEM.worldItem.type);
			}

			removeOneSelectedItem();
			removeTamerItem();
			partnerHandleFoodFeed(type);
		}
		break;
	case 7:
		if (PARTNER_ENTITY.digimonEntity.entity.anim.animFrame >=
		    PARTNER_ENTITY.digimonEntity.entity.anim.frameCount) {
			removeObject(0xfa7, 0);
			startAnimation(&PARTNER_ENTITY.digimonEntity.entity, 0);
			startAnimationTamer(4);
			PARTNER_SUB_STATE = 8;
		}
		break;
	case 8:
		if (TAMER_ENTITY.entity.anim.animFrame >=
                    TAMER_ENTITY.entity.anim.frameCount) {
			tamerSetState(0);
			PARTNER_STATE = 1;
			removeTamerItem();
			setCameraFollowPlayer();
		}
		break;
	default:
		break;
	}
}

void tickPartnerToilet(void)
{
	VECTOR *location;
	ToiletData *toilet;

	location = &PARTNER_ENTITY.digimonEntity.entity.posData->location;
	toilet = getScreenToilet(CURRENT_SCREEN); /* MOD (screens beyond 255): TOILET_DATA[toiletId - 1] or the record's */

	switch (PARTNER_SUB_STATE) {
	case 0:
		tamerSetState(6);
		unsetCameraFollowPlayer();
		TOILET_TARGET_POS1.vx = toilet->posX1;
		TOILET_TARGET_POS1.vy = location->vy;
		TOILET_TARGET_POS1.vz = toilet->posY1;
		TOILET_TARGET_POS2.vx = toilet->posX2;
		TOILET_TARGET_POS2.vy = location->vy;
		TOILET_TARGET_POS2.vz = toilet->posY2;
		createCameraMovement(&TOILET_TARGET_POS2, 20);
		startAnimation(&PARTNER_ENTITY.digimonEntity.entity, 4);
		PARTNER_SUB_STATE = 1;
		break;
	case 1:
		entityLookAtLocation(&TAMER_ENTITY.entity, location);
		if (tickEntityWalkTo(0xfc, 0xff, TOILET_TARGET_POS1.vx,
                                            TOILET_TARGET_POS1.vz, 0) == 1) {
			PARTNER_SUB_STATE = 2;
		}
		break;
	case 2:
		entityLookAtLocation(&TAMER_ENTITY.entity, location);
		if (tickEntityWalkTo(0xfc, 0xff, TOILET_TARGET_POS2.vx,
                                            TOILET_TARGET_POS2.vz, 0) == 1) {
			startAnimation(&PARTNER_ENTITY.digimonEntity.entity, 10);
			PARTNER_SUB_STATE = 3;
		}
		break;
	case 3:
		if (PARTNER_ENTITY.digimonEntity.entity.anim.animFrame >=
		    PARTNER_ENTITY.digimonEntity.entity.anim.frameCount) {
			handleToilet();
			createCameraMovement(&TAMER_ENTITY.entity.posData->location, 20);
			startAnimation(&PARTNER_ENTITY.digimonEntity.entity, 2);
			PARTNER_SUB_STATE = 4;
		}
		break;
	case 4:
		entityLookAtLocation(&TAMER_ENTITY.entity, location);
		if (tickEntityWalkTo(0xfc, 0xff, TOILET_TARGET_POS1.vx,
                                            TOILET_TARGET_POS1.vz, 0) == 1) {
			SOME_SCRIPT_SYNC_BIT = 1;
		}
	default:
		break;
	}
}

void tickWildPoop(void)
{
	short tileX;
	short tileY;

	switch (PARTNER_SUB_STATE) {
	case 0:
		startAnimation(&PARTNER_ENTITY.digimonEntity.entity, 4);
		tamerSetState(6);
		entityLookAtLocation(&TAMER_ENTITY.entity,
                                     &PARTNER_ENTITY.digimonEntity.entity.posData->location);
		unsetCameraFollowPlayer();
		PARTNER_SUB_STATE = 1;
		break;
	case 1:
		entityLookAtLocation(&PARTNER_ENTITY.digimonEntity.entity,
                                     &TAMER_ENTITY.entity.posData->location);
		if (getPartnerTamerCloseness() > 0) {
			startAnimation(ENTITY_TABLE[1], 10);
			PARTNER_SUB_STATE = 2;
		}
		break;
	case 2:
		if (PARTNER_ENTITY.digimonEntity.entity.anim.animFrame >=
		    PARTNER_ENTITY.digimonEntity.entity.anim.frameCount) {
			getModelTile(&PARTNER_ENTITY.digimonEntity.entity.posData->location,
                                     &tileX, &tileY);
			WILD_POOP_ID = createPoopPile(tileX, tileY);
			handleWildPoop();
			startAnimation(ENTITY_TABLE[1], 12);
			PARTNER_SUB_STATE = 3;
		}
		break;
	case 3:
		if (PARTNER_ENTITY.digimonEntity.entity.anim.animFrame >=
		    PARTNER_ENTITY.digimonEntity.entity.anim.frameCount) {
			tamerSetState(0);
			PARTNER_STATE = 1;
			setCameraFollowPlayer();
			modTamerLevelEvent(MOD_TL_EATS_POOP_CHANCE, -1); /* MOD (tamer level as data) */
		}
		break;
	default:
		break;
	}
}

void partnerTickDying(void)
{
	int32_t value;

	switch (PARTNER_SUB_STATE) {
	case 0:
		deinitializeFishing();
		removeTriangleMenu();
		closeInventoryBoxes();
		removeUIBox1();
		startAnimation(&PARTNER_ENTITY.digimonEntity.entity, 2);
		entityLookAtLocation(&TAMER_ENTITY.entity,
                                     &PARTNER_ENTITY.digimonEntity.entity.posData->location);
		unsetCameraFollowPlayer();
		loadDynamicLibrary(9, 0, 0, 0, 0);
		loadMapSounds2(19);
		isSoundLoaded(0, 8);
		PARTNER_SUB_STATE = 1;
		break;
	case 1:
		entityLookAtLocation(&PARTNER_ENTITY.digimonEntity.entity, &(TAMER_ENTITY.entity.posData)->location);
		if (getPartnerTamerCloseness() > 0) {
			isSoundLoaded(0, 8);
			DOOA_tick((PartnerEntity*)ENTITY_TABLE[1], GENERAL_BUFFER_PTR + DOOA_WORK_OFFSET, 0);
			setFishingDisabled();
			tamerSetState(6);
			unsetCameraFollowPlayer();
			PARTNER_SUB_STATE = 2;
		}
		break;
	case 2:
		value = DOOA_tick((PartnerEntity*)ENTITY_TABLE[1], GENERAL_BUFFER_PTR + DOOA_WORK_OFFSET, 1);
		if (value == -1) {
			setFishingEnabled();
			PARTNER_PARA.remainingLifetime = modNewGame(MOD_NG_BIRTH_LIFETIME);
			PARTNER_PARA.sicknessTimer = 0;
			PARTNER_PARA.injuryTimer = 0;
			STORED_TAMER_POS =
                                TAMER_ENTITY.entity.posData->location;
			SOME_SCRIPT_SYNC_BIT = 1;
		}
		break;
	default:
		break;
	}
}

void partnerTickEatShit(void)
{
	int16_t tileX;
	int16_t posY;
	int16_t tileY;
	VECTOR target;

	tileX = (WORLD_POOP[POOP_TO_EAT].x - 50) * 100 + 50;
	posY = ENTITY_TABLE[1]->posData->location.vy;
	tileY = (50 - WORLD_POOP[POOP_TO_EAT].y) * 100 - 50;
	target.vx = tileX;
	target.vy = posY;
	target.vz = tileY;

	switch (PARTNER_SUB_STATE) {
	case 0:
		startAnimationTamer(0);
		tamerSetState(6);
		unsetCameraFollowPlayer();
		startAnimation(ENTITY_TABLE[1], 2);
		tickPartnerWaypoints();
		PARTNER_SUB_STATE = 1;
		break;
	case 1:
		entityLookAtLocation(ENTITY_TABLE[0],
				     &PARTNER_ENTITY.digimonEntity.entity.posData->location);
		if (tickEntityWalkTo(0xfc, 0xff, target.vx, target.vz, 0) == 1) {
			startAnimation(ENTITY_TABLE[1], 8);
			PARTNER_SUB_STATE = 3;
		}
		break;
	case 3:
		if (PARTNER_ENTITY.digimonEntity.entity.anim.animFrame >=
		    PARTNER_ENTITY.digimonEntity.entity.anim.frameCount) {
			handleEatingPoop();
			partnerSetState(1);
			startAnimation(ENTITY_TABLE[1], 0);
			tamerSetState(0);
			setCameraFollowPlayer();
		}
		break;
	default:
		break;
	}
}

void partnerTickIdle(void)
{
	if (PARTNER_SUB_STATE == 0) {
		startAnimation(&PARTNER_ENTITY.digimonEntity.entity, 0);
		PARTNER_SUB_STATE = 1;
	}
}

void partnerTickEvolving(void)
{
	int32_t value;

	switch (PARTNER_SUB_STATE) {
	case 0:
		stopGameTime();
		removeTriangleMenu();
		closeInventoryBoxes();
		removeUIBox1();
		setFishingDisabled();
		unsetCameraFollowPlayer();
		entityLookAtLocation(&TAMER_ENTITY.entity,
                                     &PARTNER_ENTITY.digimonEntity.entity.posData->location);
		startAnimation(&PARTNER_ENTITY.digimonEntity.entity, 2);
		PARTNER_SUB_STATE = 1;
		break;
	case 1:
		entityLookAtLocation(&PARTNER_ENTITY.digimonEntity.entity,
                                     &TAMER_ENTITY.entity.posData->location);
		if (getPartnerTamerCloseness() > 0) {
			getEvoSequenceState((PartnerEntity*)ENTITY_TABLE[1],
                                            GENERAL_BUFFER_PTR, &PARTNER_PARA,
                                            EVOLUTION_TARGET, 0);
			EVO_SEQUENCE_UNUSED = 0;
			PARTNER_SUB_STATE = 2;
		}
		break;
	case 2:
		value = getEvoSequenceState((PartnerEntity*)ENTITY_TABLE[1],
                                            GENERAL_BUFFER_PTR, &PARTNER_PARA,
                                            EVOLUTION_TARGET, 1);
		if (value == -1) {
			startGameTime();
			EVOLUTION_TARGET = -1;
			HAS_USED_EVOITEM = 0; /* MOD: set by a remodel (digimon routine 18) for this evolution only */
			loadMapSounds(getMapSoundId(CURRENT_SCREEN));
			checkShopMap(CURRENT_SCREEN);
			checkArenaMap(CURRENT_SCREEN);
			readMapTFS(CURRENT_SCREEN);
			setFishingEnabled();
			partnerSetState(1);
			if (SOME_SCRIPT_SYNC_BIT == 0) {
				SOME_SCRIPT_SYNC_BIT = 1;
			}
			else {
				tamerSetState(0);
				setCameraFollowPlayer();
			}
		}
		break;
	default:
		break;
	}
}

void partnerTickDying2(void)
{
	int32_t value;

	switch (PARTNER_SUB_STATE) {
	case 0:
		DOOA_getSequenceState(0, 0);
		PARTNER_SUB_STATE = 1;
		break;
	case 1:
		value = DOOA_getSequenceState(0, 1);
		if (value == -1) {
			loadMapSounds(getMapSoundId(CURRENT_SCREEN));
			readMapTFS(CURRENT_SCREEN);
			setFishingEnabled();
			PARTNER_PARA.remainingLifetime = modNewGame(MOD_NG_BIRTH_LIFETIME);
			PARTNER_PARA.evoTimer = 0;
			PARTNER_PARA.sicknessTimer = 0;
			PARTNER_PARA.injuryTimer = 0;
			STORED_TAMER_POS =
                                TAMER_ENTITY.entity.posData->location;
			SOME_SCRIPT_SYNC_BIT = 1;
			PARTNER_SUB_STATE = 2;
			writePStat(PSTAT_TIME_SPEED, 0);
		}
		break;
	default:
		break;
	}
}

/* These reviewed native idles keep their complete72-tick performance while
 * stationary, but may yield to a slow-follow request at any field tick. */
static int32_t partnerReviewedIdleMayWalk(EntityAnim *anim)
{
	int32_t type = modShownType(&PARTNER_ENTITY.digimonEntity.entity); /* MOD (walk form): the model's clips */
	return (type == 189 || type == 201) && anim->animId == 0 &&
	       anim->frameCount == 73;
}

/* Reviewed normal walks: three24-tick steps inside one72-tick acting span.
 * Switch only for a pending navigation/needs change, not every step, so the
 * complete native head/tail acting continues during ordinary slow following. */
static int32_t partnerReviewedWalkCycleEnd(EntityAnim *anim)
{
	int32_t type = modShownType(&PARTNER_ENTITY.digimonEntity.entity); /* MOD (walk form): the model's clips */
	/* Other long imported field walks yield to a pending navigation or needs
	 * change after 24 logic ticks, reusing animation state: no timer, no allocation. */
	if (type >= 180 && type != 189 && type != 201 &&
	    (anim->animId == 2 || anim->animId == 3) &&
	    anim->frameCount >= 41 && anim->loopCount != 0) {
		return anim->animFrame >= 26;
	}
	return (type == 189 || type == 201) && anim->animId == 2 &&
	       anim->frameCount == 73 && anim->loopCount != 0 &&
	       anim->animFrame >= 26 && (anim->animFrame - 2) % 24 == 0;
}

/* MOD (tamer perks): HP and MP back, never past the partner's own (the Health shoe's sum, shared) */
static uint16_t PERK_RECOVERY_FRAMES;

static void partnerRecover(int32_t hp, int32_t mp)
{
	Stats *s = &PARTNER_ENTITY.digimonEntity.stats;

	hp += s->current.currentHP;
	mp += s->current.currentMP;
	s->current.currentHP = hp > s->base.hp ? s->base.hp : hp;
	s->current.currentMP = mp > s->base.mp ? s->base.mp : mp;
}

void partnerTickWalking(void)
{
	EntityAnim *anim;
	int32_t isUnhappy;
	int8_t closeness;
	int8_t collision;

	anim = &PARTNER_ENTITY.digimonEntity.entity.anim;
	closeness = getPartnerTamerCloseness();
	isUnhappy = PARTNER_PARA.condition & 0x10;

	if (closeness == 0) {
		if (((anim->animId == 2) || (anim->animId == 3)) &&
		    (isUnhappy == 0)) {
			if (anim->loopCount == 0xff) {
				anim->loopCount = 1;
			}
			if (anim->loopCount == 0 || partnerReviewedWalkCycleEnd(anim)) {
				PARTNER_ANIMATION = 4;
			}
		}
		else if ((anim->animId != 4) && (isUnhappy == 0)) {
			PARTNER_ANIMATION = 4;
		}
		else {
			if (isUnhappy == 0) {
				PARTNER_ANIMATION = 4;
			}
			else {
				PARTNER_ANIMATION = 2;
			}
			if (PARTNER_ANIMATION != anim->animId) {
				startAnimation(&PARTNER_ENTITY.digimonEntity.entity,
					       (uint8_t)PARTNER_ANIMATION);
			}
		}
#if VERSION_EQUAL_OR_NEWER(JP_TRIAL)
		IS_STANDING_STILL = 1;
#endif
	}
	else if (closeness == 1) {
		if (anim->animId == 4 || partnerReviewedIdleMayWalk(anim)) {
			setPartnerSlowWalking();
		}
		else if ((anim->animId != 2) && (anim->animId != 3)) {
			if (anim->loopCount == 0xff) {
				anim->loopCount = 1;
			}
			if (anim->animFrame >= anim->frameCount) {
				setPartnerSlowWalking();
			}
		}
		else if (anim->loopCount == 0 ||
		         (anim->animId == 2 && partnerReviewedWalkCycleEnd(anim) &&
		          (PARTNER_PARA.condition & 0x63))) {
			setPartnerSlowWalking();
		}

		EMOTION_ANIM_TIMEOUT = -1;
#if VERSION_EQUAL_OR_NEWER(JP_TRIAL)
		IS_STANDING_STILL = 1;
#endif
	}
	else if (closeness == 2) {
		if ((anim->animId == 0) || (anim->animId == 1)) {
#if VERSION_IS(JP)
			if (IS_STANDING_STILL != 0) {
#else
			if (IS_STANDING_STILL != 2) {
#endif
				updateConditionAnimation();
			}
		}

		if ((anim->animId > 1) && (anim->animId < 5)) {
			collision = entityCheckCollision(NULL,
					 &PARTNER_ENTITY.digimonEntity.entity,
					 0, 0);
			if (anim->loopCount == 0xff) {
				anim->loopCount = 1;
			}
			if ((anim->loopCount == 0) || (collision == 0) || partnerReviewedWalkCycleEnd(anim)) {
				EMOTION_ANIM_TIMEOUT = randomLimit(5) + 1;
				setPartnerIdle();
#if VERSION_IS(JP)
				IS_STANDING_STILL = 0;
#endif
				STOP_DISTANCE_TIMER = 0;
			}
		}

		if ((anim->animId == 0) || (anim->animId == 1)) {
			if (STOP_DISTANCE_TIMER >
			    anim->frameCount * EMOTION_ANIM_TIMEOUT) {
				updateConditionAnimation();
			}
		}

		if ((anim->animId >= 5) && (anim->animId < 8) &&
		    ((anim->animFlag & 1) != 1)) {
			EMOTION_ANIM_TIMEOUT = randomLimit(5) + 1;
			setPartnerIdle();
			STOP_DISTANCE_TIMER = 0;
		}
		else if ((anim->animId != 0) && (anim->animId != 1)) {
			if ((anim->animFlag & 1) != 1) {
				EMOTION_ANIM_TIMEOUT = randomLimit(5) + 1;
				setPartnerIdle();
				STOP_DISTANCE_TIMER = 0;
			}
		}

		STOP_DISTANCE_TIMER++;
#if VERSION_EQUAL_OR_NEWER(JP_TRIAL)
		IS_STANDING_STILL = 2;
#endif
	}

	if (PARTNER_ANIMATION != anim->animId) {
		startAnimation(&PARTNER_ENTITY.digimonEntity.entity,
			       (uint8_t)PARTNER_ANIMATION);
		STOP_DISTANCE_TIMER = 0;
	}

	if ((TAMER_ENTITY.entity.anim.animId == 2) &&
	    (getItemCount(0x25) != 0)) {
		if (HEALTH_SHOE_FRAMES >= 20) {
			partnerRecover(5, 5);
			HEALTH_SHOE_FRAMES = 0;
		}
		HEALTH_SHOE_FRAMES++;
	}

	/* MOD (tamer perks): while the tamer walks or runs, the perk's percent of the partner's HP and MP comes back per game
	 * hour (1200 frames), a hundredth at a time */
	if (TAMER_ENTITY.entity.anim.animId == 2 || TAMER_ENTITY.entity.anim.animId == 3) {
		PERK_RECOVERY_FRAMES += modTamerPerk(MOD_TL_PERK_RECOVERY);
		if (PERK_RECOVERY_FRAMES >= 1200) {
			PERK_RECOVERY_FRAMES -= 1200;
			partnerRecover(PARTNER_ENTITY.digimonEntity.stats.base.hp / 100 + 1,
			               PARTNER_ENTITY.digimonEntity.stats.base.mp / 100 + 1);
		}
	}
}

extern int16_t MOD_CAM_CFG[]; /* MOD (camera), map.c: [5] = trailCap */
#define MOD_CAM_TRAIL_CAP (MOD_CAM_CFG[5])

int8_t getPartnerTamerCloseness(void)
{
	VECTOR *tamerLocation;
	VECTOR *partnerLocation;
	int32_t distance;
	int32_t sprintDistanceSquared;
	int32_t walkDistance;
	int16_t radius;

	tamerLocation = &TAMER_ENTITY.entity.posData->location;
	partnerLocation = &PARTNER_ENTITY.digimonEntity.entity.posData->location;
	distance = (tamerLocation->vx - partnerLocation->vx) * (tamerLocation->vx - partnerLocation->vx) +
		   (tamerLocation->vz - partnerLocation->vz) * (tamerLocation->vz - partnerLocation->vz);

	radius = DIGI_PARA(PARTNER_ENTITY.digimonEntity.entity.type).radius;
	walkDistance = radius * 5 / 2;
	sprintDistanceSquared = radius * 7 / 2;
	/* MOD (camera): a big partner trails closer (0: off; MOD_CAM_CFG in map.c) */
	if (MOD_CAM_TRAIL_CAP > 0 && walkDistance > MOD_CAM_TRAIL_CAP) {
		sprintDistanceSquared = sprintDistanceSquared * MOD_CAM_TRAIL_CAP / walkDistance;
		walkDistance = MOD_CAM_TRAIL_CAP;
	}
	walkDistance = walkDistance * walkDistance;
	sprintDistanceSquared = sprintDistanceSquared * sprintDistanceSquared;

	if (distance > sprintDistanceSquared) {
		return 0;
	}
	if (distance >= walkDistance) {
		return 1;
	}
	return 2;
}

void setPartnerSlowWalking(void)
{
	if (((PARTNER_PARA.condition & 0x1) != 0) ||
	    ((PARTNER_PARA.condition & 0x2) != 0) ||
	    ((PARTNER_PARA.condition & 0x20) != 0) ||
	    ((PARTNER_PARA.condition & 0x40) != 0)) {
		PARTNER_ANIMATION = 3;
	} else {
		PARTNER_ANIMATION = 2;
	}

	startAnimation(ENTITY_TABLE[1], (uint8_t)PARTNER_ANIMATION);
}

void updateConditionAnimation(void)
{
	int32_t cond;
	uint8_t anim;
#if VERSION_IS(US)
	int32_t v;
#endif

#if !VERSION_IS(US)
	cond = PARTNER_PARA.condition;
	anim = PARTNER_ENTITY.digimonEntity.entity.anim.animId;
	if (PARTNER_PARA.condition == 0) {
#else
	v = (cond = PARTNER_PARA.condition);
	anim = PARTNER_ENTITY.digimonEntity.entity.anim.animId;
	if (v == 0) {
#endif
		if (PARTNER_PARA.happiness < -0x1E) {
			PARTNER_ANIMATION = 7;
		} else if (PARTNER_PARA.happiness >= 0x1F) {
			PARTNER_ANIMATION = 5;
		} else {
			setPartnerIdle();
		}
	} else if ((cond & 0x20) || (cond & 0x40)) {
		if (anim != 0xE) {
			PARTNER_ANIMATION = 0xE;
		}
	} else if (cond & 8) {
		if (anim != 0x10) {
			PARTNER_ANIMATION = 0x10;
		}
	} else if (cond & 4) {
		if (anim != 0xF) {
			PARTNER_ANIMATION = 0xF;
		}
	} else if (cond & 2) {
		if (anim != 0x12) {
			PARTNER_ANIMATION = 0x12;
		}
	} else if (cond & 1) {
		if (anim != 0x11) {
			PARTNER_ANIMATION = 0x11;
		}
	} else if (cond & 0x10) {
		if (anim != 0x13) {
			PARTNER_ANIMATION = 0x13;
		}
	}
}



void setPartnerIdle(void)
{
	Entity *wolf = &PARTNER_ENTITY.digimonEntity.entity;
	/* Finish a braking step selected from the moving paw phase. These eight
	 * resident programs are specific to the armoured wolf's field overlay. */
	if (wolf->type == 191 && !(PARTNER_PARA.condition & 0x63) &&
	    (wolf->anim.animId == 2 || wolf->anim.animId == 4)) {
		static const uint8_t stops[8] __attribute__((section(".rodata.modWolfStops"))) = {6, 20, 26, 28, 29, 30, 31, 32};
		int32_t period = wolf->anim.animId == 2 ? 18 : 14;
		int32_t phase = ((wolf->anim.animFrame * 4 + period / 2) / period) & 3;
		PARTNER_ANIMATION = stops[phase + (wolf->anim.animId == 4 ? 4 : 0)];
		startAnimation(wolf, (uint8_t)PARTNER_ANIMATION);
		return;
	}
	if (((PARTNER_ANIMATION != 1) &&
	     (PARTNER_ANIMATION != 0))
#if VERSION_EQUAL_OR_NEWER(JP_TRIAL)
	    || (IS_STANDING_STILL != 2)
#endif
	) {
		if ((((PARTNER_PARA.condition & 0x1) != 0) ||
		     ((PARTNER_PARA.condition & 0x2) != 0)) ||
		    (((PARTNER_PARA.condition & 0x20) != 0 ||
		      ((PARTNER_PARA.condition & 0x40) != 0)))) {
			PARTNER_ANIMATION = 1;
		} else {
			PARTNER_ANIMATION = 0;
		}

		startAnimation(&PARTNER_ENTITY.digimonEntity.entity,
			       (uint8_t)PARTNER_ANIMATION);
	}
}

void partnerSetState(state)
int16_t state;
{
	PARTNER_STATE = state;
	PARTNER_SUB_STATE = 0;
}

int32_t checkEatDistance(distance)
int8_t distance;
{
	int16_t tamerX;
	int16_t tamerZ;
	int16_t partnerX;
	int16_t partnerZ;
	int32_t targetDistance;
	int32_t partnerDistance;

	targetDistance = distance * 200 / 10 + 160;
	tamerX = (int16_t)TAMER_ENTITY.entity.posData->location.vx;
	tamerZ = (int16_t)TAMER_ENTITY.entity.posData->location.vz;
	partnerX = (int16_t)PARTNER_ENTITY.digimonEntity.entity.posData->location.vx;
	partnerZ = (int16_t)PARTNER_ENTITY.digimonEntity.entity.posData->location.vz;
	partnerDistance = (tamerX - partnerX) * (tamerX - partnerX) + (tamerZ - partnerZ) * (tamerZ - partnerZ);
	if (partnerDistance < 0) {
		partnerDistance = -partnerDistance;
	}
	if (targetDistance * targetDistance >= partnerDistance) {
		return 1;
	} else {
		return 0;
	}
}

void setSomeDyingState(void)
{
	tamerSetState(6);
	PARTNER_STATE = 8;
	PARTNER_SUB_STATE = 2;
	unsetCameraFollowPlayer();
}

int32_t partnerGetState(void)
{
	return PARTNER_STATE;
}

void partnerStartAnimation(animId)
int16_t animId;
{
	startAnimation(&PARTNER_ENTITY.digimonEntity.entity, (uint8_t)animId);
}

int32_t hasMove(int32_t moveId);
void learnMove(int32_t moveId);

/* MOD (brains lesson): the main executable's copy of the brains gym's tables (TRN overlay: TRN_D_8008F14C, the eight
   techniques of each element's row, and TRN_D_8008F184, the weight of each rank in specialty slots 0..2), stored by rank:
   row k holds the k-th technique of every element, then rank k's three slot weights. tools/balance.py writes it from
   the same JSON as the overlay's (content/tables/brain-training.json). */
uint8_t MOD_BRAIN_LEARN[8][NUM_ELEMENTS + 3] = {
	{ 2, 43, 12, 37, 23, 24, 55, 0, 0, 0, 0, 0, 0, 15, 10 },
	{ 5, 44, 10, 38, 19, 26, 49, 0, 0, 0, 0, 0, 25, 13, 8 },
	{ 0, 42, 13, 32, 20, 31, 50, 0, 0, 0, 0, 0, 22, 11, 7 },
	{ 4, 46, 9, 35, 21, 27, 53, 0, 0, 0, 0, 0, 20, 9, 5 },
	{ 3, 45, 11, 34, 18, 30, 54, 0, 0, 0, 0, 0, 18, 8, 2 },
	{ 1, 41, 14, 36, 16, 28, 51, 0, 0, 0, 0, 0, 15, 7, 0 },
	{ 6, 40, 8, 39, 17, 25, 52, 0, 0, 0, 0, 0, 12, 6, 0 },
	{ 7, 47, 15, 33, 22, 29, 56, 0, 0, 0, 0, 0, 10, 5, 0 },
};

/* MOD (brains lesson): the technique TRN_tryLearnMove would try to teach now, or 0xff. For each specialty slot, the
   first technique of its element's row the partner does not know and has in its own list, with that rank's weight in
   the slot; the slot with the highest weight wins (a tie: the first). Brains training then teaches it only when the
   weight beats a roll of 0..99, so a weight of 0 is never taught: none here either. */
static int32_t brainLessonMove(void)
{
	DigimonPara *para = digimonPara(PARTNER_ENTITY.digimonEntity.entity.type);
	int32_t move = 0xff, best = 0;
	int32_t i, k, j, e, m, w;

	for (i = 0; i < 3; i++) {
		e = para->special[i];
		if (e >= NUM_ELEMENTS) continue;
		for (k = 0; k < 8; k++) {
			m = MOD_BRAIN_LEARN[k][e];
			if (hasMove(m) == 1) continue;
			for (j = 0; j < 16 && para->moves[j] != m; j++);
			if (j < 16) {
				w = (int8_t)MOD_BRAIN_LEARN[k][NUM_ELEMENTS + i];
				if (w > best) {
					best = w;
					move = m;
				}
				break;
			}
		}
	}
	return move;
}

void callDigimonRoutine(routine)
uint8_t routine;
{
	int32_t i;
	int32_t state; /* MOD (remodel) */

	switch (routine) {
	case 0:
		partnerSetState(6);
		SOME_SCRIPT_SYNC_BIT = 0;
		break;
	case 11: /* MOD: Sukamon sweeps the whole island's poop */
		for (i = 0; i < 100; i++) {
			WORLD_POOP[i].map = -1;
			WORLD_POOP[i].size = 0;
		}
		break;
	case 1:
		KAR_start();
		tamerSetState(12);
		partnerSetState(11);
		SOME_SCRIPT_SYNC_BIT = 0;
		break;
	case 2:
		EVOLUTION_TARGET = sukamonBackupSpecies();
		partnerSetState(13);
		SOME_SCRIPT_SYNC_BIT = 0;
		break;
	case 3:
		partnerSetState(8);
		SOME_SCRIPT_SYNC_BIT = 0;
		break;
	case 4:
		partnerSetState(14);
		SOME_SCRIPT_SYNC_BIT = 0;
		break;
	case 5:
		tamerSetState(15);
		partnerSetState(11);
		SOME_SCRIPT_SYNC_BIT = 0;
		break;
	case 6:
		tamerSetState(16);
		partnerSetState(11);
		SOME_SCRIPT_SYNC_BIT = 0;
		break;
	case 7:
		tamerSetState(17);
		partnerSetState(12);
		if ((TAMER_ENTITY.entity.anim.animId == 2) ||
		    (TAMER_ENTITY.entity.anim.animId == 3)) {
			startAnimation(&TAMER_ENTITY.entity, 0);
		}
		if ((PARTNER_ENTITY.digimonEntity.entity.anim.animId > 1) &&
		    (PARTNER_ENTITY.digimonEntity.entity.anim.animId < 5)) {
			startAnimation(&PARTNER_ENTITY.digimonEntity.entity, 0);
		}
		SOME_SCRIPT_SYNC_BIT = 0;
		break;
	case 8:
		tamerSetState(18);
		partnerSetState(11);
		SOME_SCRIPT_SYNC_BIT = 0;
		break;
	case 9:
		tamerSetState(19);
		partnerSetState(12);
		if ((TAMER_ENTITY.entity.anim.animId == 2) ||
		    (TAMER_ENTITY.entity.anim.animId == 3)) {
			startAnimation(&TAMER_ENTITY.entity, 0);
		}
		if ((PARTNER_ENTITY.digimonEntity.entity.anim.animId > 1) &&
		    (PARTNER_ENTITY.digimonEntity.entity.anim.animId < 5)) {
			startAnimation(&PARTNER_ENTITY.digimonEntity.entity, 0);
		}
		SOME_SCRIPT_SYNC_BIT = 0;
		break;
	case 10:
		EVOLUTION_TARGET = readPStat(PSTAT_254);
		partnerSetState(13);
		SOME_SCRIPT_SYNC_BIT = 0;
		break;
	case 12:
	case 15:
	case 18:
		/* MOD: an evolution the partner has to have earned. The target (any id) comes in a wide register; it starts
		   only when the options allow the species, its model fits and the partner has the stats the target asks for.
		   p254 tells the script: 1 started, 0 refused. Routine 15 is routine 10 for any id: forced, so it does not
		   ask for the stats, but the options and the model still decide.
		   Routine 18 is a remodel: forced as 15, a change of form and nothing more (EVL_applyEvolution gives no
		   stats, no lifetime and no tamer level while HAS_USED_EVOITEM is set), once per egg (bit 7 of the line's
		   rewound). It reads p254: 0 only asks, anything else starts it; it answers 2 when this egg had its
		   remodel, 1 it can (or it started), 0 refused. */
		i = scriptEvolutionTarget();
		state = routine == 18 ? readPStat(PSTAT_254) : 1;
		writePStat(PSTAT_254, 0);
		if (routine == 18 && (MOD_PARTNER_LINE.rewound & 0x80)) {
			writePStat(PSTAT_254, 2);
		} else if (modSpeciesAllowed(i) && isPartnerModelFit(i) &&
		    (routine != 12 ||
		     (evoRequirementsMet(PARTNER_ENTITY.digimonEntity.entity.type, i, 0, 0) & EVO_MET_STATS))) {
			writePStat(PSTAT_254, 1);
			if (state != 0) {
				if (routine == 18) {
					HAS_USED_EVOITEM = 1;
					MOD_PARTNER_LINE.rewound |= 0x80;
				}
				EVOLUTION_TARGET = i;
				partnerSetState(13);
			}
		}
		SOME_SCRIPT_SYNC_BIT = 0;
		break;
	case 13: /* MOD (partner rewind): can the save machine rewind the partner? (p254, p253; mod_qol.c) */
		modPartnerLineQuery(0);
		SOME_SCRIPT_SYNC_BIT = 1; /* a question: no scene will end to set it */
		break;
	case 14: /* MOD (partner rewind): the rewind's evolution scene into the form before (p254 = 1 started) */
		modPartnerLineQuery(1);
		SOME_SCRIPT_SYNC_BIT = 0;
		break;
	case 16:
		/* MOD (age to the evolution check): the partner alone lives the hours to its level's next check (the hours
		   MOD_EVO_TIMING gives, as tickConditions tests them): they come off its lifetime and add to its age; the world
		   clock, the care timers and the stats stay as they are, and the field's evolution tick runs the check once the
		   script ends. p254: 1 done, 0 no check ahead (an Ultimate or a Mega, the hours already reached, an evolution
		   held), 2 the hours would use up its life. */
		i = DIGI_PARA(PARTNER_ENTITY.digimonEntity.entity.type).level;
		writePStat(PSTAT_254, 0);
		if (i >= LEVEL_FRESH && i <= LEVEL_CHAMPION && MOD_EVO_TIMING[i] > PARTNER_PARA.evoTimer &&
		    !(MOD_EVO_CANCEL & MOD_EVO_CANCEL_HELD)) {
			i = MOD_EVO_TIMING[i] - PARTNER_PARA.evoTimer;
			writePStat(PSTAT_254, 2);
			if (PARTNER_PARA.remainingLifetime > i) {
				PARTNER_PARA.evoTimer += i;
				PARTNER_PARA.remainingLifetime -= i;
				PARTNER_PARA.age += i / 24;
				writePStat(PSTAT_254, 1);
			}
		}
		/* Nothing waits: the evolution the hours bring starts after the script, and ending with the bit at 0 it takes
		   it for the script's own scene and leaves the tamer in its evolving state for good. */
		SOME_SCRIPT_SYNC_BIT = 1;
		break;
	case 17:
		/* MOD (brains lesson): the partner learns the technique brains training would teach it next (brainLessonMove).
		   p254: the technique learned, or 0xff when brains training has nothing left to teach it. */
		i = brainLessonMove();
		if (i != 0xff) learnMove(i);
		writePStat(PSTAT_254, i);
		SOME_SCRIPT_SYNC_BIT = 1; /* as routine 16: no scene follows */
		break;
	case 20: /* MOD (data transformation): the NPC of slot 1 comes apart into wireframe data */
		modWireNpcStart(1);
		break;
	case 19:
		/* MOD (new digimon check): p254 = 1 with the NEW DIGIMON option on, 0 with it off (a scene of imported
		   Digimon asks before it starts). */
		writePStat(PSTAT_254, MOD_OPT_NEW_DIGIMON != 0);
		SOME_SCRIPT_SYNC_BIT = 1; /* as routine 16: no scene follows */
		break;
	case 21:
		/* MOD (card duels, docs/mods/card-duels.md): a duel against the deck in p138 (0 any); p139 = 1 won, 2 lost,
		   3 a draw. The overlay goes where curling's does and the scene changes screen afterwards. */
		loadDynamicLibrary(DUEL_REL, 0, 0, 0, 0);
		DUEL_start();
		break;
	default:
		break;
	}
}

int32_t getScriptSyncBit(void)
{
	return SOME_SCRIPT_SYNC_BIT;
}
