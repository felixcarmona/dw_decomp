#include <malloc.h>
#include <stdlib.h>
#include <string.h>

#include <libetc.h>
#include <libgs.h>
#include <libgte.h>
#include <libspu.h>

#include <dw/anim.h>
#include <dw/entity.h>
#include <dw/evl.h>
#include <dw/file.h>
#include <dw/file_queue.h>
#include <dw/file_table.h>
#include <dw/ids.h>
#include <dw/memmap.h>
#include <dw/mod_fps.h>
#include <dw/model.h>
#include <dw/params.h>
#include <dw/species.h>
#include <dw/version.h>
#include <dw/world_object.h>
#include <dw/vs.h>
#include <dw/mod_rules.h>

uint8_t *trimNpcModel(int32_t type, uint8_t *mmd, int32_t size); /* MOD (memreclaim) */

void invalidateColdAnimation(void); /* MOD (cold animations) */
extern uint8_t PARTNER_MODEL_BUFFER[];
extern uint8_t TAMER_MODEL_BUFFER[];

extern GsOT *ACTIVE_ORDERING_TABLE;
void renderDropShadow(Entity *entity);
void setRotTransMatrix(MATRIX *m);
int32_t addScreenPolyFT4(POLY_FT4 *poly, SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3);
void updateTMDTextureData(char *tmd, int32_t clutX, int32_t x, int32_t y, int32_t tpage);
extern PositionData TAMER_POSITION_DATA[];
extern PositionData PARTNER_POSITION_DATA[];
extern MomentumData TAMER_MOMENTUM_DATA[];
extern MomentumData PARTNER_MOMENTUM_DATA[];

void handleNullModel(void);
void concatStrings(char *dst, char *src1, char *src2);
void initializePosData(PositionData *posData);
void loadDigimonTexture(int32_t digiType, char *path,
                        ModelComponent *component);
ModelComponent *loadMMD(int32_t digiType, int32_t modelType);
void uploadModelTexture(void *textureData, ModelComponent *component);
/*
 * MOD (imported field animation transitions): the blend states come from the heap the screen's models load into, and
 * the heap gate does not count them. A screen load starts animations between its model loads (the partner's arrival,
 * each imported NPC's first pose), so on the tightest screens the states took the bytes the last model needed, and
 * the loading card stayed forever (Birdra Transport 207 with an imported partner and Hawkmon). Every model and entity
 * allocation drops the states first; a blend in progress ends at once and the next motion starts a new one.
 */
void modSmoothMapReset(void);
/* MOD (walk form): a WALK AS ROOKIE swap is loading (below loadMMD). This file's small data is not linked: .bss.walk */
static int8_t walkSwapping __attribute__((section(".bss.walk")));

void renderFlatDigimon(Entity *entity);
void renderDigimon(/* int32_t instanceId */);
void renderWireframed(GsDOBJ2 *obj, int32_t wireFrameShare);

/* MOD (data transformation): a script turns one NPC into wireframe data, or builds one up out of it (partner.c).
 * By the vblank count, so it takes about two seconds whatever the frame rate; it ends by itself. */
static uint8_t modWireNpc __attribute__((section(".bss.walk"))); /* render instance id (NPC slot + 2), 0 = none */
static int32_t modWireStart __attribute__((section(".bss.walk")));

void modWireNpcStart(int32_t slot)
{
	modWireNpc = slot + 2;
	modWireStart = VSync(-1);
}

static int32_t modWireNpcShare(void)
{
	int32_t time = VSync(-1) - modWireStart;
	int32_t share = time < 128 ? time / 8 : 16;

	if (time > 240) { /* the script has despawned a dissolved NPC by now */
		modWireNpc = 0;
		return 16;
	}
	return 16 - share;
}
void uploadModelTexture(void *textureData, ModelComponent *component);

static void *model_functions[] = {
	applyMMD,
	loadMMDAsync,
	uploadModelTexture,
	getEntityType,
	getEntityModelComponent,
	unloadModel,
	loadMMD,
	initializeModelComponents,
	handleNullModel,
	concatStrings,
	loadDigimonTexture,
	resetFlattenGlobal,
	renderWireframed,
	setEntityRotation,
	setEntityPosition,
	setupEntityMatrix,
	removeEntity,
	renderDigimon,
	initializeDigimonObject,
	thunkUnloadModel,
	thunkLoadMMD,
	renderFlatDigimon,
	initializePosData,
};

// clang-format off
SkeletonBone SKELETON_BOTAMON[3] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
};

int32_t PARTNER_WIREFRAME_TOTAL = 0x00000010;

int32_t ENTITY1_WIREFRAME_TOTAL = 0x00000010;

int32_t PLAYER_SHADOW_ENABLED = 0x00000001;

int16_t WIREFRAME_COLOR_MIN = 0x0037;

int16_t WIREFRAME_COLOR_MAX = 0x00ff;

char STR_DIGIMON_FILE_NAME_BOYS[] = "BOYS";

char STR_DIGIMON_FILE_NAME_BOTA[] = "BOTA";

char STR_DIGIMON_FILE_NAME_KORO[] = "KORO";

char STR_DIGIMON_FILE_NAME_AGUM[] = "AGUM";

char STR_DIGIMON_FILE_NAME_BETA[] = "BETA";

char STR_DIGIMON_FILE_NAME_GREY[] = "GREY";

char STR_DIGIMON_FILE_NAME_DEVI[] = "DEVI";

char STR_DIGIMON_FILE_NAME_AIRD[] = "AIRD";

char STR_DIGIMON_FILE_NAME_TYRA[] = "TYRA";

char STR_DIGIMON_FILE_NAME_MERA[] = "MERA";

char STR_DIGIMON_FILE_NAME_SEAD[] = "SEAD";

char STR_DIGIMON_FILE_NAME_NUME[] = "NUME";

char STR_DIGIMON_FILE_NAME_MTGR[] = "MTGR";

char STR_DIGIMON_FILE_NAME_MAME[] = "MAME";

char STR_DIGIMON_FILE_NAME_MONZ[] = "MONZ";

char STR_DIGIMON_FILE_NAME_PUNI[] = "PUNI";

char STR_DIGIMON_FILE_NAME_TUNO[] = "TUNO";

char STR_DIGIMON_FILE_NAME_GABU[] = "GABU";

char STR_DIGIMON_FILE_NAME_ELEC[] = "ELEC";

char STR_DIGIMON_FILE_NAME_KABU[] = "KABU";

char STR_DIGIMON_FILE_NAME_ANGE[] = "ANGE";

char STR_DIGIMON_FILE_NAME_BIRD[] = "BIRD";

char STR_DIGIMON_FILE_NAME_GARU[] = "GARU";

char STR_DIGIMON_FILE_NAME_YUKI[] = "YUKI";

char STR_DIGIMON_FILE_NAME_HOEE[] = "HOEE";

char STR_DIGIMON_FILE_NAME_VEGI[] = "VEGI";

char STR_DIGIMON_FILE_NAME_SKUL[] = "SKUL";

char STR_DIGIMON_FILE_NAME_MTMA[] = "MTMA";

char STR_DIGIMON_FILE_NAME_VEDA[] = "VEDA";

char STR_DIGIMON_FILE_NAME_POYO[] = "POYO";

char STR_DIGIMON_FILE_NAME_TOKO[] = "TOKO";

char STR_DIGIMON_FILE_NAME_PATA[] = "PATA";

char STR_DIGIMON_FILE_NAME_KUNE[] = "KUNE";

char STR_DIGIMON_FILE_NAME_UNIM[] = "UNIM";

char STR_DIGIMON_FILE_NAME_OGRE[] = "OGRE";

char STR_DIGIMON_FILE_NAME_SHEL[] = "SHEL";

char STR_DIGIMON_FILE_NAME_CENT[] = "CENT";

char STR_DIGIMON_FILE_NAME_BAKE[] = "BAKE";

char STR_DIGIMON_FILE_NAME_DORI[] = "DORI";

char STR_DIGIMON_FILE_NAME_SCUM[] = "SCUM";

char STR_DIGIMON_FILE_NAME_ANDR[] = "ANDR";

char STR_DIGIMON_FILE_NAME_GIRO[] = "GIRO";

char STR_DIGIMON_FILE_NAME_ETEM[] = "ETEM";

char STR_DIGIMON_FILE_NAME_YURA[] = "YURA";

char STR_DIGIMON_FILE_NAME_TANE[] = "TANE";

char STR_DIGIMON_FILE_NAME_PIYO[] = "PIYO";

char STR_DIGIMON_FILE_NAME_PALM[] = "PALM";

char STR_DIGIMON_FILE_NAME_MONO[] = "MONO";

char STR_DIGIMON_FILE_NAME_LEOM[] = "LEOM";

char STR_DIGIMON_FILE_NAME_SIRA[] = "SIRA";

char STR_DIGIMON_FILE_NAME_COCA[] = "COCA";

char STR_DIGIMON_FILE_NAME_KUWA[] = "KUWA";

char STR_DIGIMON_FILE_NAME_MOJA[] = "MOJA";

char STR_DIGIMON_FILE_NAME_NANI[] = "NANI";

char STR_DIGIMON_FILE_NAME_MGDR[] = "MGDR";

char STR_DIGIMON_FILE_NAME_PICC[] = "PICC";

char STR_DIGIMON_FILE_NAME_DIGI[] = "DIGI";

char STR_DIGIMON_FILE_NAME_PENM[] = "PENM";

char STR_DIGIMON_FILE_NAME_IGAM[] = "IGAM";

char STR_DIGIMON_FILE_NAME_HOUO[] = "HOUO";

char STR_DIGIMON_FILE_NAME_HKAB[] = "HKAB";

char STR_DIGIMON_FILE_NAME_MGSD[] = "MGSD";

char STR_DIGIMON_FILE_NAME_wEAG[] = "wEAG";

char STR_DIGIMON_FILE_NAME_PANJ[] = "PANJ";

char STR_DIGIMON_FILE_NAME_GGDR[] = "GGDR";

char STR_DIGIMON_FILE_NAME_MTET[] = "MTET";

char STR_DIGIMON_FILE_NAME_VAND[] = "VAND";

char STR_DIGIMON_FILE_NAME_YANM[] = "YANM";

char STR_DIGIMON_FILE_NAME_GOTU[] = "GOTU";

char STR_DIGIMON_FILE_NAME_FLAR[] = "FLAR";

char STR_DIGIMON_FILE_NAME_WARU[] = "WARU";

char STR_DIGIMON_FILE_NAME_YKAG[] = "YKAG";

char STR_DIGIMON_FILE_NAME_HYOG[] = "HYOG";

char STR_DIGIMON_FILE_NAME_PCSC[] = "PCSC";

char STR_DIGIMON_FILE_NAME_DOKU[] = "DOKU";

char STR_DIGIMON_FILE_NAME_SIMA[] = "SIMA";

char STR_DIGIMON_FILE_NAME_TANK[] = "TANK";

char STR_DIGIMON_FILE_NAME_REDV[] = "REDV";

char STR_DIGIMON_FILE_NAME_JMOJ[] = "JMOJ";

char STR_DIGIMON_FILE_NAME_NISE[] = "NISE";

char STR_DIGIMON_FILE_NAME_GOBR[] = "GOBR";

char STR_DIGIMON_FILE_NAME_TUTI[] = "TUTI";

char STR_DIGIMON_FILE_NAME_PSYC[] = "PSYC";

char STR_DIGIMON_FILE_NAME_MODO[] = "MODO";

char STR_DIGIMON_FILE_NAME_TOYA[] = "TOYA";

char STR_DIGIMON_FILE_NAME_PIDD[] = "PIDD";

char STR_DIGIMON_FILE_NAME_ARUR[] = "ARUR";

char STR_DIGIMON_FILE_NAME_GERE[] = "GERE";

char STR_DIGIMON_FILE_NAME_VARM[] = "VARM";

char STR_DIGIMON_FILE_NAME_FUGA[] = "FUGA";

char STR_DIGIMON_FILE_NAME_TKKA[] = "TKKA";

char STR_DIGIMON_FILE_NAME_MRIS[] = "MRIS";

char STR_DIGIMON_FILE_NAME_GARD[] = "GARD";

char STR_DIGIMON_FILE_NAME_MCHO[] = "MCHO";

char STR_DIGIMON_FILE_NAME_ICEM[] = "ICEM";

char STR_DIGIMON_FILE_NAME_AKAT[] = "AKAT";

char STR_DIGIMON_FILE_NAME_TUKA[] = "TUKA";

char STR_DIGIMON_FILE_NAME_SHAM[] = "SHAM";

char STR_DIGIMON_FILE_NAME_CLEA[] = "CLEA";

char STR_DIGIMON_FILE_NAME_ZASS[] = "ZASS";

char STR_DIGIMON_FILE_NAME_ICDV[] = "ICDV";

char STR_DIGIMON_FILE_NAME_DKRZ[] = "DKRZ";

char STR_DIGIMON_FILE_NAME_SNDY[] = "SNDY";

char STR_DIGIMON_FILE_NAME_SNGB[] = "SNGB";

char STR_DIGIMON_FILE_NAME_BLMR[] = "BLMR";

char STR_DIGIMON_FILE_NAME_GRUR[] = "GRUR";

char STR_DIGIMON_FILE_NAME_SABD[] = "SABD";

char STR_DIGIMON_FILE_NAME_SOUL[] = "SOUL";

char STR_DIGIMON_FILE_NAME_GOLE[] = "GOLE";

char STR_DIGIMON_FILE_NAME_OTAM[] = "OTAM";

char STR_DIGIMON_FILE_NAME_GECO[] = "GECO";

char STR_DIGIMON_FILE_NAME_TENT[] = "TENT";

char STR_DIGIMON_FILE_NAME_WRSE[] = "WRSE";

char STR_DIGIMON_FILE_NAME_INSE[] = "INSE";

char STR_DIGIMON_FILE_NAME_tAKA[] = "tAKA";

char STR_DIGIMON_FILE_NAME_MUGE[] = "MUGE";

char STR_DIGIMON_FILE_NAME_ANLG[] = "ANLG";

char STR_DIGIMON_FILE_NAME_JIJI[] = "JIJI";

char STR_DIGIMON_FILE_NAME_TENS[] = "TENS";

char STR_DIGIMON_FILE_NAME_TONO[] = "TONO";

char STR_DIGIMON_FILE_NAME_SCUD[] = "SCUD";

char STR_DIGIMON_FILE_NAME_JURE[] = "JURE";

char STR_DIGIMON_FILE_NAME_HAGU[] = "HAGU";

char STR_DIGIMON_FILE_NAME_BRIK[] = "BRIK";

char STR_DIGIMON_FILE_NAME_TIRS[] = "TIRS";

char STR_DIGIMON_FILE_NAME_EGOB[] = "EGOB";

char STR_DIGIMON_FILE_NAME_BRAK[] = "BRAK";

char STR_DIGIMON_FILE_NAME_PUTI[] = "PUTI";

char STR_DIGIMON_FILE_NAME_EBET[] = "EBET";

char STR_DIGIMON_FILE_NAME_EGRE[] = "EGRE";

char STR_DIGIMON_FILE_NAME_EDEV[] = "EDEV";

char STR_DIGIMON_FILE_NAME_EAIR[] = "EAIR";

char STR_DIGIMON_FILE_NAME_ETYR[] = "ETYR";

char STR_DIGIMON_FILE_NAME_EMER[] = "EMER";

char STR_DIGIMON_FILE_NAME_ESEA[] = "ESEA";

char STR_DIGIMON_FILE_NAME_ENUM[] = "ENUM";

char STR_DIGIMON_FILE_NAME_EMTG[] = "EMTG";

char STR_DIGIMON_FILE_NAME_EMAM[] = "EMAM";

char STR_DIGIMON_FILE_NAME_EMON[] = "EMON";

char STR_DIGIMON_FILE_NAME_EGAB[] = "EGAB";

char STR_DIGIMON_FILE_NAME_EELE[] = "EELE";

char STR_DIGIMON_FILE_NAME_EKAB[] = "EKAB";

char STR_DIGIMON_FILE_NAME_EANG[] = "EANG";

char STR_DIGIMON_FILE_NAME_EBIR[] = "EBIR";

char STR_DIGIMON_FILE_NAME_EGAR[] = "EGAR";

char STR_DIGIMON_FILE_NAME_EYUK[] = "EYUK";

char STR_DIGIMON_FILE_NAME_EHOE[] = "EHOE";

char STR_DIGIMON_FILE_NAME_EVEG[] = "EVEG";

char STR_DIGIMON_FILE_NAME_ESKU[] = "ESKU";

char STR_DIGIMON_FILE_NAME_EMTM[] = "EMTM";

char STR_DIGIMON_FILE_NAME_EVED[] = "EVED";

char STR_DIGIMON_FILE_NAME_EPAT[] = "EPAT";

char STR_DIGIMON_FILE_NAME_EKUN[] = "EKUN";

char STR_DIGIMON_FILE_NAME_EUNI[] = "EUNI";

char STR_DIGIMON_FILE_NAME_EOGR[] = "EOGR";

char STR_DIGIMON_FILE_NAME_ESHE[] = "ESHE";

char STR_DIGIMON_FILE_NAME_ECEN[] = "ECEN";

char STR_DIGIMON_FILE_NAME_EBAK[] = "EBAK";

char STR_DIGIMON_FILE_NAME_EDOR[] = "EDOR";

char STR_DIGIMON_FILE_NAME_ESCU[] = "ESCU";

char STR_DIGIMON_FILE_NAME_EAND[] = "EAND";

char STR_DIGIMON_FILE_NAME_EGIR[] = "EGIR";

char STR_DIGIMON_FILE_NAME_EETE[] = "EETE";

char STR_DIGIMON_FILE_NAME_EPIY[] = "EPIY";

char STR_DIGIMON_FILE_NAME_EPAL[] = "EPAL";

char STR_DIGIMON_FILE_NAME_EMNO[] = "EMNO";

char STR_DIGIMON_FILE_NAME_ELEO[] = "ELEO";

char STR_DIGIMON_FILE_NAME_ESIR[] = "ESIR";

char STR_DIGIMON_FILE_NAME_ECOC[] = "ECOC";

char STR_DIGIMON_FILE_NAME_EKUW[] = "EKUW";

char STR_DIGIMON_FILE_NAME_EMOJ[] = "EMOJ";

char STR_DIGIMON_FILE_NAME_ENAN[] = "ENAN";

char STR_DIGIMON_FILE_NAME_EMGD[] = "EMGD";

char STR_DIGIMON_FILE_NAME_EPIC[] = "EPIC";

char STR_DIGIMON_FILE_NAME_EDIG[] = "EDIG";

char STR_DIGIMON_FILE_NAME_EIGA[] = "EIGA";

char STR_DIGIMON_FILE_NAME_EPEN[] = "EPEN";

char STR_DIGIMON_FILE_NAME_EVAN[] = "EVAN";

char STR_DIGIMON_FILE_NAME_CEGR[] = "CEGR";

char STR_DIGIMON_FILE_NAME_CEMG[] = "CEMG";

char MAIN_D_801340E4[] = ".MMD";

char MAIN_D_801340EC[] = ".TMD";

char MAIN_D_801340F4[] = ".MTN";

SkeletonBone SKELETON_HIRO[17] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x02 },
	{ 0x03, 0x04 },
	{ 0x04, 0x05 },
	{ 0x05, 0x02 },
	{ 0x06, 0x07 },
	{ 0x07, 0x08 },
	{ 0xff, 0x01 },
	{ 0x08, 0x0a },
	{ 0x09, 0x0b },
	{ 0x0a, 0x0c },
	{ 0x0b, 0x0a },
	{ 0x0c, 0x0e },
	{ 0x0d, 0x0f },
};

SkeletonBone SKELETON_GABUMON[22] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0xff, 0x02 },
	{ 0x04, 0x05 },
	{ 0x05, 0x06 },
	{ 0x06, 0x07 },
	{ 0xff, 0x02 },
	{ 0x07, 0x09 },
	{ 0x08, 0x0a },
	{ 0x09, 0x0b },
	{ 0x03, 0x01 },
	{ 0xff, 0x0d },
	{ 0x0a, 0x0e },
	{ 0x0b, 0x0f },
	{ 0x0c, 0x10 },
	{ 0xff, 0x0d },
	{ 0x0d, 0x12 },
	{ 0x0e, 0x13 },
	{ 0x0f, 0x14 },
};

SkeletonBone SKELETON_BETAMON[24] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0xff, 0x01 },
	{ 0x01, 0x02 },
	{ 0xff, 0x03 },
	{ 0x02, 0x04 },
	{ 0x06, 0x02 },
	{ 0x07, 0x06 },
	{ 0xff, 0x02 },
	{ 0x08, 0x08 },
	{ 0x09, 0x09 },
	{ 0xff, 0x02 },
	{ 0x0c, 0x0b },
	{ 0x0d, 0x0c },
	{ 0x00, 0x01 },
	{ 0x03, 0x0e },
	{ 0x04, 0x0f },
	{ 0x05, 0x10 },
	{ 0xff, 0x0e },
	{ 0x0a, 0x12 },
	{ 0x0b, 0x13 },
	{ 0xff, 0x0e },
	{ 0x0e, 0x15 },
	{ 0x0f, 0x16 },
};

SkeletonBone SKELETON_GREYMON[26] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0x03, 0x04 },
	{ 0xff, 0x02 },
	{ 0x04, 0x06 },
	{ 0x05, 0x07 },
	{ 0x06, 0x08 },
	{ 0xff, 0x02 },
	{ 0x0a, 0x0a },
	{ 0x0b, 0x0b },
	{ 0x0c, 0x0c },
	{ 0x10, 0x01 },
	{ 0x11, 0x0e },
	{ 0x12, 0x0f },
	{ 0x13, 0x10 },
	{ 0xff, 0x0e },
	{ 0x07, 0x12 },
	{ 0x08, 0x13 },
	{ 0x09, 0x14 },
	{ 0xff, 0x0e },
	{ 0x0d, 0x16 },
	{ 0x0e, 0x17 },
	{ 0x0f, 0x18 },
};

SkeletonBone SKELETON_DEVIMON[28] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0xff, 0x02 },
	{ 0x01, 0x03 },
	{ 0xff, 0x02 },
	{ 0x05, 0x05 },
	{ 0x06, 0x06 },
	{ 0x07, 0x07 },
	{ 0x08, 0x08 },
	{ 0xff, 0x02 },
	{ 0x09, 0x0a },
	{ 0x0a, 0x0b },
	{ 0x0b, 0x0c },
	{ 0x0c, 0x0d },
	{ 0xff, 0x02 },
	{ 0x02, 0x0f },
	{ 0xff, 0x02 },
	{ 0x03, 0x11 },
	{ 0x04, 0x01 },
	{ 0xff, 0x13 },
	{ 0x0d, 0x14 },
	{ 0x0e, 0x15 },
	{ 0x0f, 0x16 },
	{ 0xff, 0x13 },
	{ 0x10, 0x18 },
	{ 0x11, 0x19 },
	{ 0x12, 0x1a },
};

SkeletonBone SKELETON_TYRANNOMON[27] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x01, 0x01 },
	{ 0x02, 0x02 },
	{ 0x03, 0x03 },
	{ 0x07, 0x02 },
	{ 0x08, 0x05 },
	{ 0x09, 0x06 },
	{ 0x0b, 0x07 },
	{ 0x0a, 0x07 },
	{ 0x0c, 0x07 },
	{ 0x10, 0x02 },
	{ 0x11, 0x0b },
	{ 0x12, 0x0c },
	{ 0x14, 0x0d },
	{ 0x13, 0x0d },
	{ 0x15, 0x0d },
	{ 0x00, 0x01 },
	{ 0x04, 0x11 },
	{ 0x05, 0x12 },
	{ 0x06, 0x13 },
	{ 0x0d, 0x11 },
	{ 0x0e, 0x15 },
	{ 0x0f, 0x16 },
	{ 0x16, 0x11 },
	{ 0x17, 0x18 },
	{ 0x18, 0x19 },
};

SkeletonBone SKELETON_MERAMON[22] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0xff, 0x02 },
	{ 0x01, 0x03 },
	{ 0xff, 0x02 },
	{ 0x02, 0x05 },
	{ 0x03, 0x06 },
	{ 0x04, 0x07 },
	{ 0xff, 0x02 },
	{ 0x05, 0x09 },
	{ 0x06, 0x0a },
	{ 0x07, 0x0b },
	{ 0x08, 0x01 },
	{ 0xff, 0x0d },
	{ 0x09, 0x0e },
	{ 0x0a, 0x0f },
	{ 0x0b, 0x10 },
	{ 0xff, 0x0d },
	{ 0x0c, 0x12 },
	{ 0x0d, 0x13 },
	{ 0x0e, 0x14 },
};

SkeletonBone SKELETON_METALGREYMON[30] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0x03, 0x04 },
	{ 0xff, 0x02 },
	{ 0x04, 0x06 },
	{ 0x05, 0x07 },
	{ 0x06, 0x08 },
	{ 0xff, 0x02 },
	{ 0x07, 0x0a },
	{ 0x08, 0x0b },
	{ 0x09, 0x0c },
	{ 0xff, 0x02 },
	{ 0x0a, 0x0e },
	{ 0xff, 0x02 },
	{ 0x0b, 0x10 },
	{ 0x0c, 0x01 },
	{ 0x0d, 0x12 },
	{ 0x0e, 0x13 },
	{ 0x0f, 0x14 },
	{ 0xff, 0x12 },
	{ 0x10, 0x16 },
	{ 0x11, 0x17 },
	{ 0x12, 0x18 },
	{ 0xff, 0x12 },
	{ 0x13, 0x1a },
	{ 0x14, 0x1b },
	{ 0x15, 0x1c },
};

SkeletonBone SKELETON_MONZAEMON[14] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0xff, 0x02 },
	{ 0x01, 0x03 },
	{ 0xff, 0x02 },
	{ 0x02, 0x05 },
	{ 0xff, 0x02 },
	{ 0x03, 0x07 },
	{ 0xff, 0x01 },
	{ 0xff, 0x09 },
	{ 0x04, 0x0a },
	{ 0xff, 0x09 },
	{ 0x05, 0x0c },
};

SkeletonBone SKELETON_GOBURIMON[23] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0x03, 0x04 },
	{ 0xff, 0x02 },
	{ 0x04, 0x06 },
	{ 0x05, 0x07 },
	{ 0x06, 0x08 },
	{ 0xff, 0x02 },
	{ 0x07, 0x0a },
	{ 0x08, 0x0b },
	{ 0x09, 0x0c },
	{ 0x0a, 0x01 },
	{ 0xff, 0x0e },
	{ 0x0b, 0x0f },
	{ 0x0c, 0x10 },
	{ 0x0d, 0x11 },
	{ 0xff, 0x0e },
	{ 0x0e, 0x13 },
	{ 0x0f, 0x14 },
	{ 0x10, 0x15 },
};

SkeletonBone SKELETON_SUKAMON[21] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0xff, 0x02 },
	{ 0x03, 0x05 },
	{ 0x04, 0x06 },
	{ 0x05, 0x07 },
	{ 0xff, 0x02 },
	{ 0x06, 0x09 },
	{ 0x07, 0x0a },
	{ 0x08, 0x0b },
	{ 0xff, 0x01 },
	{ 0xff, 0x0d },
	{ 0x0c, 0x0e },
	{ 0xff, 0x0e },
	{ 0xff, 0x10 },
	{ 0x09, 0x11 },
	{ 0x0a, 0x12 },
	{ 0x0b, 0x13 },
};

SkeletonBone SKELETON_ETEMON[27] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0xff, 0x02 },
	{ 0x01, 0x03 },
	{ 0x02, 0x04 },
	{ 0xff, 0x02 },
	{ 0x03, 0x06 },
	{ 0x04, 0x07 },
	{ 0x05, 0x08 },
	{ 0xff, 0x02 },
	{ 0x06, 0x0a },
	{ 0x07, 0x0b },
	{ 0x08, 0x0c },
	{ 0x09, 0x01 },
	{ 0xff, 0x0e },
	{ 0x0a, 0x0f },
	{ 0x0b, 0x10 },
	{ 0x0c, 0x11 },
	{ 0xff, 0x0e },
	{ 0x0d, 0x13 },
	{ 0x0e, 0x14 },
	{ 0x0f, 0x15 },
	{ 0xff, 0x0e },
	{ 0x10, 0x17 },
	{ 0x11, 0x18 },
	{ 0x12, 0x19 },
};

SkeletonBone SKELETON_FRIGIMON[19] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0xff, 0x02 },
	{ 0x02, 0x04 },
	{ 0x03, 0x05 },
	{ 0x04, 0x06 },
	{ 0xff, 0x02 },
	{ 0x05, 0x08 },
	{ 0x06, 0x09 },
	{ 0x07, 0x0a },
	{ 0xff, 0x01 },
	{ 0xff, 0x0c },
	{ 0x08, 0x0d },
	{ 0x09, 0x0e },
	{ 0xff, 0x0c },
	{ 0x0a, 0x10 },
	{ 0x0b, 0x11 },
};

SkeletonBone SKELETON_ANDROMON[21] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0xff, 0x02 },
	{ 0x02, 0x04 },
	{ 0x03, 0x05 },
	{ 0x04, 0x06 },
	{ 0xff, 0x02 },
	{ 0x05, 0x08 },
	{ 0x06, 0x09 },
	{ 0x07, 0x0a },
	{ 0x08, 0x01 },
	{ 0xff, 0x0c },
	{ 0x09, 0x0d },
	{ 0x0a, 0x0e },
	{ 0x0b, 0x0f },
	{ 0xff, 0x0c },
	{ 0x0c, 0x11 },
	{ 0x0d, 0x12 },
	{ 0x0e, 0x13 },
};

SkeletonBone SKELETON_GIROMON[11] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0xff, 0x02 },
	{ 0x01, 0x03 },
	{ 0x02, 0x04 },
	{ 0x03, 0x05 },
	{ 0xff, 0x02 },
	{ 0x04, 0x07 },
	{ 0x05, 0x08 },
	{ 0x06, 0x09 },
};

SkeletonBone SKELETON_ANGEMON[26] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x0a, 0x02 },
	{ 0x0b, 0x04 },
	{ 0x0c, 0x05 },
	{ 0x0d, 0x02 },
	{ 0x0e, 0x07 },
	{ 0x0f, 0x08 },
	{ 0x03, 0x02 },
	{ 0x02, 0x0a },
	{ 0x07, 0x02 },
	{ 0x06, 0x0c },
	{ 0x04, 0x02 },
	{ 0x05, 0x02 },
	{ 0x08, 0x02 },
	{ 0x09, 0x02 },
	{ 0x10, 0x01 },
	{ 0x12, 0x12 },
	{ 0x13, 0x13 },
	{ 0x14, 0x14 },
	{ 0x15, 0x12 },
	{ 0x16, 0x16 },
	{ 0x17, 0x17 },
	{ 0x11, 0x12 },
};

SkeletonBone SKELETON_PALMON[31] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0x03, 0x04 },
	{ 0xff, 0x03 },
	{ 0x0e, 0x06 },
	{ 0xff, 0x03 },
	{ 0x0a, 0x08 },
	{ 0xff, 0x03 },
	{ 0x0b, 0x0a },
	{ 0xff, 0x03 },
	{ 0x0c, 0x0c },
	{ 0xff, 0x03 },
	{ 0x0d, 0x0e },
	{ 0xff, 0x02 },
	{ 0x04, 0x10 },
	{ 0x05, 0x11 },
	{ 0x06, 0x12 },
	{ 0xff, 0x02 },
	{ 0x07, 0x14 },
	{ 0x08, 0x15 },
	{ 0x09, 0x16 },
	{ 0xff, 0x01 },
	{ 0xff, 0x18 },
	{ 0x0f, 0x19 },
	{ 0x10, 0x1a },
	{ 0xff, 0x18 },
	{ 0x11, 0x1c },
	{ 0x12, 0x1d },
};

SkeletonBone SKELETON_UNIMON[27] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0x03, 0x04 },
	{ 0x04, 0x02 },
	{ 0x05, 0x02 },
	{ 0x06, 0x02 },
	{ 0x07, 0x08 },
	{ 0x08, 0x09 },
	{ 0x09, 0x0a },
	{ 0x0a, 0x02 },
	{ 0x0b, 0x0c },
	{ 0x0c, 0x0d },
	{ 0x0d, 0x0e },
	{ 0x0e, 0x02 },
	{ 0x0f, 0x10 },
	{ 0x10, 0x11 },
	{ 0x11, 0x12 },
	{ 0x12, 0x13 },
	{ 0x13, 0x10 },
	{ 0x14, 0x15 },
	{ 0x15, 0x16 },
	{ 0x16, 0x17 },
	{ 0x17, 0x10 },
	{ 0x18, 0x19 },
};

SkeletonBone SKELETON_VEGIEMON[20] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0xff, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0xff, 0x03 },
	{ 0x03, 0x05 },
	{ 0xff, 0x02 },
	{ 0x04, 0x07 },
	{ 0x05, 0x08 },
	{ 0x06, 0x09 },
	{ 0x07, 0x0a },
	{ 0x08, 0x0b },
	{ 0xff, 0x02 },
	{ 0x09, 0x0d },
	{ 0x0a, 0x0e },
	{ 0x0b, 0x0f },
	{ 0x0c, 0x10 },
	{ 0x0d, 0x11 },
	{ 0x00, 0x01 },
};

SkeletonBone SKELETON_BIYOMON[22] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0xff, 0x02 },
	{ 0x03, 0x05 },
	{ 0x04, 0x06 },
	{ 0x05, 0x07 },
	{ 0xff, 0x02 },
	{ 0x06, 0x09 },
	{ 0x07, 0x0a },
	{ 0x08, 0x0b },
	{ 0xff, 0x02 },
	{ 0x09, 0x0d },
	{ 0xff, 0x01 },
	{ 0xff, 0x0f },
	{ 0x0a, 0x10 },
	{ 0x0b, 0x11 },
	{ 0xff, 0x0f },
	{ 0x0c, 0x13 },
	{ 0x0d, 0x14 },
};

SkeletonBone SKELETON_KUNEMON[28] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x0b, 0x01 },
	{ 0x08, 0x02 },
	{ 0x05, 0x03 },
	{ 0x00, 0x04 },
	{ 0x01, 0x05 },
	{ 0x02, 0x05 },
	{ 0xff, 0x05 },
	{ 0x03, 0x08 },
	{ 0xff, 0x05 },
	{ 0x04, 0x0a },
	{ 0xff, 0x04 },
	{ 0x06, 0x0c },
	{ 0xff, 0x04 },
	{ 0x07, 0x0e },
	{ 0xff, 0x03 },
	{ 0x09, 0x10 },
	{ 0xff, 0x03 },
	{ 0x0a, 0x12 },
	{ 0xff, 0x02 },
	{ 0x0c, 0x14 },
	{ 0xff, 0x02 },
	{ 0x0d, 0x16 },
	{ 0x0e, 0x01 },
	{ 0x0f, 0x18 },
	{ 0x10, 0x19 },
	{ 0x11, 0x1a },
};

SkeletonBone SKELETON_TOKOMON[11] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0x03, 0x02 },
	{ 0x04, 0x05 },
	{ 0x05, 0x02 },
	{ 0x06, 0x02 },
	{ 0x07, 0x02 },
	{ 0x08, 0x02 },
};

SkeletonBone SKELETON_CENTARUMON[27] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x07, 0x01 },
	{ 0x00, 0x02 },
	{ 0x01, 0x03 },
	{ 0x02, 0x03 },
	{ 0x03, 0x05 },
	{ 0x04, 0x06 },
	{ 0x05, 0x03 },
	{ 0x06, 0x08 },
	{ 0x08, 0x02 },
	{ 0x09, 0x0a },
	{ 0x0a, 0x0b },
	{ 0x0b, 0x02 },
	{ 0x0c, 0x0d },
	{ 0x0d, 0x0e },
	{ 0x0e, 0x01 },
	{ 0x17, 0x10 },
	{ 0x18, 0x11 },
	{ 0x0f, 0x10 },
	{ 0x10, 0x13 },
	{ 0x11, 0x14 },
	{ 0x12, 0x15 },
	{ 0x13, 0x10 },
	{ 0x14, 0x17 },
	{ 0x15, 0x18 },
	{ 0x16, 0x19 },
};

SkeletonBone SKELETON_KOROMON[7] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0x03, 0x02 },
	{ 0x04, 0x05 },
};

SkeletonBone SKELETON_NANIMON[20] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0xff, 0x02 },
	{ 0x01, 0x03 },
	{ 0x02, 0x04 },
	{ 0x03, 0x05 },
	{ 0xff, 0x02 },
	{ 0x04, 0x07 },
	{ 0x05, 0x08 },
	{ 0x06, 0x09 },
	{ 0xff, 0x01 },
	{ 0xff, 0x0b },
	{ 0x07, 0x0c },
	{ 0x08, 0x0d },
	{ 0x09, 0x0e },
	{ 0xff, 0x0b },
	{ 0x0a, 0x10 },
	{ 0x0b, 0x11 },
	{ 0x0c, 0x12 },
};

SkeletonBone SKELETON_SKULLGREYMON[26] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0x03, 0x04 },
	{ 0x04, 0x02 },
	{ 0xff, 0x02 },
	{ 0x05, 0x07 },
	{ 0x06, 0x08 },
	{ 0x07, 0x09 },
	{ 0xff, 0x02 },
	{ 0x08, 0x0b },
	{ 0x09, 0x0c },
	{ 0x0a, 0x0d },
	{ 0x0b, 0x01 },
	{ 0xff, 0x0f },
	{ 0x0e, 0x10 },
	{ 0x0f, 0x11 },
	{ 0x10, 0x12 },
	{ 0xff, 0x0f },
	{ 0x11, 0x14 },
	{ 0x12, 0x15 },
	{ 0x13, 0x16 },
	{ 0x0c, 0x0f },
	{ 0x0d, 0x18 },
};

SkeletonBone SKELETON_NUMEMON[22] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0x03, 0x04 },
	{ 0x04, 0x05 },
	{ 0x05, 0x03 },
	{ 0x06, 0x07 },
	{ 0x07, 0x08 },
	{ 0x08, 0x01 },
	{ 0x09, 0x0a },
	{ 0x0a, 0x0b },
	{ 0x0b, 0x0c },
	{ 0x0c, 0x01 },
	{ 0x0d, 0x0e },
	{ 0x0e, 0x0f },
	{ 0x0f, 0x10 },
	{ 0x10, 0x01 },
	{ 0x11, 0x12 },
	{ 0x12, 0x13 },
	{ 0x13, 0x14 },
};

SkeletonBone SKELETON_BAKEMON[10] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0x03, 0x04 },
	{ 0x04, 0x02 },
	{ 0x05, 0x06 },
	{ 0x06, 0x07 },
	{ 0x07, 0x02 },
};

SkeletonBone SKELETON_BIRDRAMON[24] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0x03, 0x04 },
	{ 0x04, 0x02 },
	{ 0x05, 0x06 },
	{ 0x06, 0x07 },
	{ 0x07, 0x02 },
	{ 0x08, 0x09 },
	{ 0x09, 0x0a },
	{ 0x0a, 0x02 },
	{ 0x0b, 0x0c },
	{ 0x0c, 0x0d },
	{ 0x0d, 0x0e },
	{ 0x0e, 0x02 },
	{ 0x0f, 0x10 },
	{ 0x10, 0x11 },
	{ 0x11, 0x12 },
	{ 0x12, 0x02 },
	{ 0x13, 0x14 },
	{ 0x14, 0x15 },
	{ 0x15, 0x16 },
};

SkeletonBone SKELETON_YURAMON[9] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0x03, 0x04 },
	{ 0x04, 0x02 },
	{ 0x05, 0x06 },
	{ 0x06, 0x07 },
};

SkeletonBone SKELETON_PIXIMON[26] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0xff, 0x02 },
	{ 0x01, 0x03 },
	{ 0x02, 0x04 },
	{ 0x03, 0x05 },
	{ 0xff, 0x02 },
	{ 0x04, 0x07 },
	{ 0x05, 0x08 },
	{ 0x06, 0x09 },
	{ 0xff, 0x0a },
	{ 0x07, 0x0b },
	{ 0xff, 0x02 },
	{ 0x08, 0x0d },
	{ 0xff, 0x02 },
	{ 0x09, 0x0f },
	{ 0xff, 0x01 },
	{ 0xff, 0x11 },
	{ 0x0a, 0x12 },
	{ 0x0b, 0x13 },
	{ 0x0c, 0x14 },
	{ 0xff, 0x11 },
	{ 0x0d, 0x16 },
	{ 0x0e, 0x17 },
	{ 0x0f, 0x18 },
};

SkeletonBone SKELETON_DRIMOGEMON[28] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0x03, 0x02 },
	{ 0xff, 0x02 },
	{ 0x04, 0x06 },
	{ 0x05, 0x07 },
	{ 0x06, 0x08 },
	{ 0x07, 0x08 },
	{ 0x08, 0x08 },
	{ 0xff, 0x02 },
	{ 0x09, 0x0c },
	{ 0x0a, 0x0d },
	{ 0x0b, 0x0e },
	{ 0x0c, 0x0e },
	{ 0x0d, 0x0e },
	{ 0x0e, 0x01 },
	{ 0x0f, 0x12 },
	{ 0xff, 0x12 },
	{ 0x10, 0x14 },
	{ 0x11, 0x15 },
	{ 0x12, 0x16 },
	{ 0xff, 0x12 },
	{ 0x13, 0x18 },
	{ 0x14, 0x19 },
	{ 0x15, 0x1a },
};

SkeletonBone SKELETON_WHAMON[12] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x01, 0x01 },
	{ 0x02, 0x02 },
	{ 0x00, 0x01 },
	{ 0x05, 0x04 },
	{ 0x06, 0x05 },
	{ 0x07, 0x06 },
	{ 0xff, 0x04 },
	{ 0x03, 0x08 },
	{ 0xff, 0x04 },
	{ 0x04, 0x0a },
};

SkeletonBone SKELETON_YANMAMON[30] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0x03, 0x03 },
	{ 0x04, 0x03 },
	{ 0x05, 0x02 },
	{ 0x06, 0x02 },
	{ 0x07, 0x02 },
	{ 0x08, 0x02 },
	{ 0x09, 0x02 },
	{ 0x0a, 0x0b },
	{ 0x0b, 0x0c },
	{ 0x0c, 0x02 },
	{ 0x0d, 0x0e },
	{ 0x0e, 0x0f },
	{ 0x0f, 0x02 },
	{ 0x10, 0x11 },
	{ 0x11, 0x02 },
	{ 0x12, 0x13 },
	{ 0x13, 0x02 },
	{ 0x14, 0x15 },
	{ 0x15, 0x02 },
	{ 0x16, 0x17 },
	{ 0x17, 0x02 },
	{ 0x18, 0x19 },
	{ 0x19, 0x1a },
	{ 0x1a, 0x1b },
	{ 0x1b, 0x1c },
};

SkeletonBone SKELETON_GOTSUMON[22] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0xff, 0x02 },
	{ 0x03, 0x05 },
	{ 0x04, 0x06 },
	{ 0x05, 0x07 },
	{ 0xff, 0x02 },
	{ 0x06, 0x09 },
	{ 0x07, 0x0a },
	{ 0x08, 0x0b },
	{ 0x09, 0x01 },
	{ 0xff, 0x0d },
	{ 0x0a, 0x0e },
	{ 0x0b, 0x0f },
	{ 0x0c, 0x10 },
	{ 0xff, 0x0d },
	{ 0x0d, 0x12 },
	{ 0x0e, 0x13 },
	{ 0x0f, 0x14 },
};

SkeletonBone SKELETON_JIJIMON[17] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x02 },
	{ 0x03, 0x04 },
	{ 0x04, 0x05 },
	{ 0x05, 0x02 },
	{ 0x06, 0x07 },
	{ 0x07, 0x08 },
	{ 0x08, 0x01 },
	{ 0x09, 0x0a },
	{ 0x0a, 0x0b },
	{ 0x0b, 0x0c },
	{ 0x0c, 0x0a },
	{ 0x0d, 0x0e },
	{ 0x0e, 0x0f },
};

SkeletonBone SKELETON_PENGUINMON[25] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0x03, 0x03 },
	{ 0x04, 0x03 },
	{ 0x05, 0x06 },
	{ 0x06, 0x03 },
	{ 0x07, 0x08 },
	{ 0x08, 0x02 },
	{ 0x09, 0x0a },
	{ 0x0a, 0x0b },
	{ 0x0b, 0x02 },
	{ 0x0c, 0x0d },
	{ 0x0d, 0x0e },
	{ 0xff, 0x01 },
	{ 0xff, 0x10 },
	{ 0xff, 0x11 },
	{ 0x0e, 0x12 },
	{ 0x0f, 0x13 },
	{ 0xff, 0x10 },
	{ 0xff, 0x15 },
	{ 0x10, 0x16 },
	{ 0x11, 0x17 },
};

SkeletonBone SKELETON_MOJYAMON[18] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x03, 0x02 },
	{ 0x04, 0x03 },
	{ 0x05, 0x04 },
	{ 0x06, 0x02 },
	{ 0x07, 0x06 },
	{ 0x08, 0x07 },
	{ 0x02, 0x02 },
	{ 0x01, 0x02 },
	{ 0xff, 0x01 },
	{ 0x09, 0x0b },
	{ 0x0a, 0x0c },
	{ 0x0b, 0x0d },
	{ 0x0c, 0x0b },
	{ 0x0d, 0x0f },
	{ 0x0e, 0x10 },
};

SkeletonBone SKELETON_TANEMON[10] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0x03, 0x03 },
	{ 0x04, 0x02 },
	{ 0x05, 0x02 },
	{ 0x06, 0x02 },
	{ 0x07, 0x02 },
};

SkeletonBone SKELETON_COELAMON[20] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0x03, 0x04 },
	{ 0x04, 0x03 },
	{ 0x05, 0x06 },
	{ 0x06, 0x03 },
	{ 0x07, 0x08 },
	{ 0x08, 0x03 },
	{ 0x09, 0x02 },
	{ 0x0a, 0x0b },
	{ 0x0b, 0x0c },
	{ 0x0c, 0x0d },
	{ 0x0d, 0x0d },
	{ 0x0e, 0x0f },
	{ 0x0f, 0x0d },
	{ 0x10, 0x11 },
	{ 0x11, 0x0c },
};

SkeletonBone SKELETON_VADEMON[16] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0xff, 0x01 },
	{ 0xff, 0x02 },
	{ 0x01, 0x03 },
	{ 0x02, 0x04 },
	{ 0x03, 0x05 },
	{ 0xff, 0x04 },
	{ 0x04, 0x07 },
	{ 0x05, 0x08 },
	{ 0x06, 0x09 },
	{ 0xff, 0x04 },
	{ 0x07, 0x0b },
	{ 0x08, 0x0c },
	{ 0x09, 0x0d },
	{ 0x00, 0x01 },
};

SkeletonBone SKELETON_SEADRAMON[17] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x04, 0x01 },
	{ 0x00, 0x02 },
	{ 0x01, 0x03 },
	{ 0x03, 0x03 },
	{ 0x02, 0x03 },
	{ 0x05, 0x01 },
	{ 0x06, 0x07 },
	{ 0x07, 0x08 },
	{ 0x08, 0x09 },
	{ 0x09, 0x0a },
	{ 0x0a, 0x0b },
	{ 0x0b, 0x0c },
	{ 0x0c, 0x0d },
	{ 0x0e, 0x07 },
	{ 0x0d, 0x07 },
};

SkeletonBone SKELETON_MEGASEADRAMON[15] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x02, 0x01 },
	{ 0x00, 0x02 },
	{ 0x01, 0x03 },
	{ 0x03, 0x01 },
	{ 0x04, 0x05 },
	{ 0x05, 0x06 },
	{ 0x06, 0x07 },
	{ 0x07, 0x08 },
	{ 0x08, 0x09 },
	{ 0x09, 0x0a },
	{ 0x0a, 0x0b },
	{ 0x0b, 0x05 },
	{ 0x0c, 0x05 },
};

SkeletonBone SKELETON_OGREMON[18] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0x03, 0x02 },
	{ 0x04, 0x05 },
	{ 0x05, 0x06 },
	{ 0x06, 0x02 },
	{ 0x07, 0x08 },
	{ 0x08, 0x09 },
	{ 0x09, 0x01 },
	{ 0x0a, 0x0b },
	{ 0x0b, 0x0c },
	{ 0x0c, 0x0d },
	{ 0x0d, 0x0b },
	{ 0x0e, 0x0f },
	{ 0x0f, 0x10 },
};

SkeletonBone SKELETON_ELECMON[25] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0x03, 0x03 },
	{ 0x04, 0x03 },
	{ 0x05, 0x02 },
	{ 0x06, 0x07 },
	{ 0x07, 0x02 },
	{ 0x08, 0x09 },
	{ 0x09, 0x02 },
	{ 0x0a, 0x0b },
	{ 0x0b, 0x02 },
	{ 0x0c, 0x0d },
	{ 0xff, 0x02 },
	{ 0x0d, 0x0f },
	{ 0x0e, 0x0f },
	{ 0x0f, 0x0f },
	{ 0x10, 0x0f },
	{ 0x11, 0x0f },
	{ 0x12, 0x0f },
	{ 0x13, 0x0f },
	{ 0x14, 0x0f },
	{ 0x15, 0x0f },
};

SkeletonBone SKELETON_KABUTERIMON[28] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0x07, 0x02 },
	{ 0x08, 0x05 },
	{ 0x09, 0x06 },
	{ 0x0a, 0x02 },
	{ 0x0b, 0x08 },
	{ 0x0c, 0x09 },
	{ 0x0d, 0x02 },
	{ 0x0e, 0x0b },
	{ 0x0f, 0x0c },
	{ 0x10, 0x02 },
	{ 0x11, 0x0e },
	{ 0x12, 0x0f },
	{ 0x03, 0x02 },
	{ 0x04, 0x02 },
	{ 0x05, 0x02 },
	{ 0x06, 0x02 },
	{ 0x13, 0x01 },
	{ 0x14, 0x15 },
	{ 0x15, 0x16 },
	{ 0x16, 0x17 },
	{ 0x17, 0x15 },
	{ 0x18, 0x19 },
	{ 0x19, 0x1a },
};

SkeletonBone SKELETON_BRACHIOMON[21] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0x03, 0x04 },
	{ 0x04, 0x05 },
	{ 0x05, 0x06 },
	{ 0x06, 0x07 },
	{ 0x07, 0x08 },
	{ 0x08, 0x02 },
	{ 0x09, 0x0a },
	{ 0x0a, 0x02 },
	{ 0x0b, 0x0c },
	{ 0x0c, 0x02 },
	{ 0x0d, 0x0e },
	{ 0x0e, 0x02 },
	{ 0x0f, 0x10 },
	{ 0x10, 0x02 },
	{ 0x11, 0x12 },
	{ 0x12, 0x13 },
};

SkeletonBone SKELETON_LEOMON[23] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0x03, 0x02 },
	{ 0x04, 0x05 },
	{ 0x05, 0x06 },
	{ 0x06, 0x02 },
	{ 0x07, 0x08 },
	{ 0x08, 0x09 },
	{ 0x09, 0x01 },
	{ 0x0a, 0x0b },
	{ 0x0b, 0x0c },
	{ 0x0c, 0x0d },
	{ 0x0d, 0x0b },
	{ 0x0e, 0x0f },
	{ 0x0f, 0x10 },
	{ 0x10, 0x11 },
	{ 0x11, 0x0b },
	{ 0x12, 0x13 },
	{ 0x13, 0x14 },
	{ 0x14, 0x15 },
};

SkeletonBone SKELETON_MONOCHROMON[24] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0x03, 0x04 },
	{ 0xff, 0x02 },
	{ 0x04, 0x06 },
	{ 0x05, 0x07 },
	{ 0x06, 0x08 },
	{ 0x07, 0x06 },
	{ 0x08, 0x0a },
	{ 0x09, 0x0b },
	{ 0x0a, 0x01 },
	{ 0x0b, 0x0d },
	{ 0x0c, 0x0e },
	{ 0x0d, 0x0f },
	{ 0xff, 0x0d },
	{ 0x0e, 0x11 },
	{ 0x0f, 0x12 },
	{ 0x10, 0x13 },
	{ 0x11, 0x11 },
	{ 0x12, 0x15 },
	{ 0x13, 0x16 },
};

SkeletonBone SKELETON_KUWAGAMON[30] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0x03, 0x03 },
	{ 0x04, 0x03 },
	{ 0x09, 0x02 },
	{ 0x0a, 0x07 },
	{ 0x0b, 0x08 },
	{ 0x0c, 0x02 },
	{ 0x0d, 0x0a },
	{ 0x0e, 0x0b },
	{ 0x0f, 0x02 },
	{ 0x10, 0x0d },
	{ 0x11, 0x0e },
	{ 0x12, 0x02 },
	{ 0x13, 0x10 },
	{ 0x14, 0x11 },
	{ 0x05, 0x02 },
	{ 0x06, 0x02 },
	{ 0x07, 0x02 },
	{ 0x08, 0x02 },
	{ 0x15, 0x01 },
	{ 0x16, 0x17 },
	{ 0x17, 0x18 },
	{ 0x18, 0x19 },
	{ 0x19, 0x17 },
	{ 0x1a, 0x1b },
	{ 0x1b, 0x1c },
};

SkeletonBone SKELETON_HERCULESKABUTERIMON[26] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0x07, 0x02 },
	{ 0x08, 0x05 },
	{ 0x09, 0x02 },
	{ 0x0a, 0x07 },
	{ 0x0b, 0x02 },
	{ 0x0c, 0x09 },
	{ 0x0d, 0x0a },
	{ 0x0e, 0x02 },
	{ 0x0f, 0x0c },
	{ 0x10, 0x0d },
	{ 0x03, 0x02 },
	{ 0x04, 0x02 },
	{ 0x05, 0x02 },
	{ 0x06, 0x02 },
	{ 0x11, 0x01 },
	{ 0x12, 0x13 },
	{ 0x13, 0x14 },
	{ 0x14, 0x15 },
	{ 0x15, 0x13 },
	{ 0x16, 0x17 },
	{ 0x17, 0x18 },
};

SkeletonBone SKELETON_WARUMONZAEMON[12] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x02 },
	{ 0x03, 0x04 },
	{ 0x04, 0x02 },
	{ 0x05, 0x06 },
	{ 0x06, 0x07 },
	{ 0x07, 0x02 },
	{ 0x08, 0x02 },
	{ 0x09, 0x02 },
};

SkeletonBone SKELETON_PHOENIXMON[31] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0x03, 0x04 },
	{ 0x04, 0x02 },
	{ 0x05, 0x06 },
	{ 0x06, 0x07 },
	{ 0x07, 0x02 },
	{ 0x08, 0x09 },
	{ 0x09, 0x0a },
	{ 0x0a, 0x02 },
	{ 0x0b, 0x0c },
	{ 0x0c, 0x0d },
	{ 0x0d, 0x02 },
	{ 0x0e, 0x0f },
	{ 0x0f, 0x10 },
	{ 0x10, 0x02 },
	{ 0x11, 0x12 },
	{ 0x12, 0x02 },
	{ 0x13, 0x14 },
	{ 0x14, 0x02 },
	{ 0x15, 0x02 },
	{ 0x16, 0x17 },
	{ 0x17, 0x02 },
	{ 0x18, 0x19 },
	{ 0x19, 0x02 },
	{ 0x1a, 0x1b },
	{ 0x1b, 0x02 },
	{ 0x1c, 0x1d },
};

SkeletonBone SKELETON_DIGITAMAMON[12] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x01 },
	{ 0x02, 0x01 },
	{ 0x03, 0x01 },
	{ 0x04, 0x01 },
	{ 0x05, 0x06 },
	{ 0x06, 0x07 },
	{ 0x07, 0x01 },
	{ 0x08, 0x09 },
	{ 0x09, 0x0a },
};

SkeletonBone SKELETON_KOKATORIMON[21] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0x03, 0x04 },
	{ 0x04, 0x02 },
	{ 0x05, 0x06 },
	{ 0x06, 0x07 },
	{ 0x07, 0x02 },
	{ 0x08, 0x09 },
	{ 0x09, 0x0a },
	{ 0x12, 0x02 },
	{ 0x0a, 0x02 },
	{ 0x0b, 0x0d },
	{ 0x0c, 0x0e },
	{ 0x0d, 0x0f },
	{ 0x0e, 0x02 },
	{ 0x0f, 0x11 },
	{ 0x10, 0x12 },
	{ 0x11, 0x13 },
};

SkeletonBone SKELETON_SHELLMON[15] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x01, 0x01 },
	{ 0x02, 0x02 },
	{ 0x03, 0x03 },
	{ 0x04, 0x04 },
	{ 0xff, 0x02 },
	{ 0x05, 0x06 },
	{ 0x06, 0x07 },
	{ 0x07, 0x08 },
	{ 0xff, 0x02 },
	{ 0x08, 0x0a },
	{ 0x09, 0x0b },
	{ 0x0a, 0x0c },
	{ 0x00, 0x01 },
};

SkeletonBone SKELETON_PATAMON[23] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0x03, 0x04 },
	{ 0x04, 0x05 },
	{ 0x05, 0x03 },
	{ 0x06, 0x07 },
	{ 0x07, 0x08 },
	{ 0x08, 0x02 },
	{ 0x09, 0x0a },
	{ 0x0a, 0x0b },
	{ 0x0b, 0x02 },
	{ 0x0c, 0x0d },
	{ 0x0d, 0x0e },
	{ 0x0e, 0x01 },
	{ 0x0f, 0x10 },
	{ 0x10, 0x11 },
	{ 0x11, 0x12 },
	{ 0x12, 0x10 },
	{ 0x13, 0x14 },
	{ 0x14, 0x15 },
};

SkeletonBone SKELETON_FLAREIZAMON[22] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0x03, 0x04 },
	{ 0x04, 0x05 },
	{ 0x05, 0x02 },
	{ 0x06, 0x07 },
	{ 0x07, 0x08 },
	{ 0x08, 0x02 },
	{ 0x09, 0x0a },
	{ 0x0a, 0x0b },
	{ 0x0b, 0x01 },
	{ 0x0c, 0x0d },
	{ 0x0d, 0x0e },
	{ 0x0e, 0x0d },
	{ 0x0f, 0x10 },
	{ 0x10, 0x11 },
	{ 0x11, 0x0d },
	{ 0x12, 0x13 },
	{ 0x13, 0x14 },
};

SkeletonBone SKELETON_HAGURUMON[5] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x01 },
	{ 0x02, 0x01 },
};

SkeletonBone SKELETON_MAMEMON[19] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0xff, 0x01 },
	{ 0x04, 0x02 },
	{ 0x05, 0x03 },
	{ 0x06, 0x04 },
	{ 0xff, 0x01 },
	{ 0x01, 0x06 },
	{ 0x02, 0x07 },
	{ 0x03, 0x08 },
	{ 0x00, 0x01 },
	{ 0xff, 0x0a },
	{ 0x07, 0x0b },
	{ 0x08, 0x0c },
	{ 0x09, 0x0d },
	{ 0xff, 0x0a },
	{ 0x0a, 0x0f },
	{ 0x0b, 0x10 },
	{ 0x0c, 0x11 },
};

SkeletonBone SKELETON_METALMAMEMON[19] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0xff, 0x01 },
	{ 0x03, 0x02 },
	{ 0x04, 0x03 },
	{ 0x05, 0x04 },
	{ 0xff, 0x01 },
	{ 0x01, 0x06 },
	{ 0x02, 0x07 },
	{ 0xff, 0x08 },
	{ 0x00, 0x01 },
	{ 0xff, 0x0a },
	{ 0x06, 0x0b },
	{ 0x07, 0x0c },
	{ 0x08, 0x0d },
	{ 0xff, 0x0a },
	{ 0x09, 0x0f },
	{ 0x0a, 0x10 },
	{ 0x0b, 0x11 },
};

SkeletonBone SKELETON_GUARDROMON[19] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x02 },
	{ 0x03, 0x02 },
	{ 0x04, 0x02 },
	{ 0x05, 0x06 },
	{ 0x06, 0x07 },
	{ 0x07, 0x02 },
	{ 0x08, 0x09 },
	{ 0x09, 0x0a },
	{ 0xff, 0x01 },
	{ 0x0a, 0x0c },
	{ 0x0b, 0x0d },
	{ 0x0c, 0x0e },
	{ 0x0d, 0x0c },
	{ 0x0e, 0x10 },
	{ 0x0f, 0x11 },
};

SkeletonBone SKELETON_MACHINEDRAMON[32] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0x03, 0x04 },
	{ 0x04, 0x05 },
	{ 0x05, 0x06 },
	{ 0x06, 0x03 },
	{ 0x07, 0x08 },
	{ 0x08, 0x09 },
	{ 0x09, 0x03 },
	{ 0x0a, 0x0b },
	{ 0x0b, 0x0c },
	{ 0x0c, 0x03 },
	{ 0x0d, 0x0e },
	{ 0x0e, 0x0f },
	{ 0x0f, 0x03 },
	{ 0x10, 0x11 },
	{ 0x11, 0x12 },
	{ 0x12, 0x12 },
	{ 0x13, 0x12 },
	{ 0x14, 0x01 },
	{ 0x15, 0x16 },
	{ 0x16, 0x17 },
	{ 0x17, 0x18 },
	{ 0x18, 0x16 },
	{ 0x19, 0x1a },
	{ 0x1a, 0x1b },
	{ 0x1b, 0x16 },
	{ 0x1c, 0x1d },
	{ 0x1d, 0x1e },
};

SkeletonBone SKELETON_MARKET_MANAGER[16] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0x03, 0x04 },
	{ 0x04, 0x02 },
	{ 0x05, 0x06 },
	{ 0x06, 0x07 },
	{ 0x07, 0x01 },
	{ 0x08, 0x09 },
	{ 0x09, 0x0a },
	{ 0x0a, 0x0b },
	{ 0x0b, 0x09 },
	{ 0x0c, 0x0d },
	{ 0x0d, 0x0e },
};

SkeletonBone SKELETON_KING_SUKAMON[21] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0xff, 0x02 },
	{ 0x03, 0x05 },
	{ 0x04, 0x06 },
	{ 0x05, 0x07 },
	{ 0xff, 0x02 },
	{ 0x06, 0x09 },
	{ 0x07, 0x0a },
	{ 0x08, 0x0b },
	{ 0xff, 0x01 },
	{ 0xff, 0x0d },
	{ 0x0c, 0x0e },
	{ 0xff, 0x0e },
	{ 0xff, 0x10 },
	{ 0x09, 0x11 },
	{ 0x0a, 0x12 },
	{ 0x0b, 0x13 },
};

SkeletonBone SKELETON_MEGADRAMON[29] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0x03, 0x04 },
	{ 0xff, 0x02 },
	{ 0x04, 0x06 },
	{ 0x05, 0x07 },
	{ 0x06, 0x08 },
	{ 0x08, 0x08 },
	{ 0x07, 0x08 },
	{ 0xff, 0x02 },
	{ 0x09, 0x0c },
	{ 0x0a, 0x0d },
	{ 0x0b, 0x0e },
	{ 0x0c, 0x0e },
	{ 0x0d, 0x0e },
	{ 0xff, 0x02 },
	{ 0x0e, 0x12 },
	{ 0xff, 0x02 },
	{ 0x0f, 0x14 },
	{ 0x10, 0x01 },
	{ 0x11, 0x16 },
	{ 0x12, 0x17 },
	{ 0x13, 0x18 },
	{ 0x14, 0x19 },
	{ 0x15, 0x1a },
	{ 0x16, 0x1b },
};

SkeletonBone SKELETON_MYOTISMON[25] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x02 },
	{ 0x03, 0x02 },
	{ 0x04, 0x02 },
	{ 0x05, 0x02 },
	{ 0x06, 0x02 },
	{ 0x07, 0x08 },
	{ 0x08, 0x02 },
	{ 0x09, 0x0a },
	{ 0x0a, 0x0b },
	{ 0x0b, 0x0c },
	{ 0x0c, 0x02 },
	{ 0x0d, 0x0e },
	{ 0x0e, 0x0f },
	{ 0x0f, 0x10 },
	{ 0x10, 0x02 },
	{ 0x11, 0x12 },
	{ 0x12, 0x13 },
	{ 0x13, 0x14 },
	{ 0x14, 0x12 },
	{ 0x15, 0x16 },
	{ 0x16, 0x17 },
};

SkeletonBone SKELETON_GARURUMON[26] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0x03, 0x04 },
	{ 0xff, 0x02 },
	{ 0x04, 0x06 },
	{ 0x05, 0x07 },
	{ 0x06, 0x08 },
	{ 0xff, 0x02 },
	{ 0x07, 0x0a },
	{ 0x08, 0x0b },
	{ 0x09, 0x0c },
	{ 0x0a, 0x01 },
	{ 0x11, 0x0e },
	{ 0x12, 0x0f },
	{ 0x13, 0x10 },
	{ 0xff, 0x0e },
	{ 0x0b, 0x12 },
	{ 0x0c, 0x13 },
	{ 0x0d, 0x14 },
	{ 0xff, 0x0e },
	{ 0x0e, 0x16 },
	{ 0x0f, 0x17 },
	{ 0x10, 0x18 },
};

SkeletonBone SKELETON_TANKMON[17] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x02 },
	{ 0x03, 0x04 },
	{ 0x04, 0x05 },
	{ 0x05, 0x04 },
	{ 0x06, 0x07 },
	{ 0x07, 0x04 },
	{ 0x08, 0x09 },
	{ 0xff, 0x02 },
	{ 0x09, 0x0b },
	{ 0x0a, 0x0b },
	{ 0xff, 0x02 },
	{ 0x0b, 0x0e },
	{ 0x0c, 0x0e },
};

SkeletonBone SKELETON_SHOGUNGEKOMON[28] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0x03, 0x04 },
	{ 0xff, 0x01 },
	{ 0x04, 0x06 },
	{ 0x05, 0x06 },
	{ 0xff, 0x01 },
	{ 0x06, 0x09 },
	{ 0x07, 0x0a },
	{ 0x08, 0x0b },
	{ 0x09, 0x0c },
	{ 0x0a, 0x09 },
	{ 0x0b, 0x0e },
	{ 0x0c, 0x0f },
	{ 0x0d, 0x10 },
	{ 0x0e, 0x11 },
	{ 0xff, 0x01 },
	{ 0x0f, 0x13 },
	{ 0x10, 0x14 },
	{ 0x11, 0x15 },
	{ 0x12, 0x16 },
	{ 0x13, 0x13 },
	{ 0x14, 0x18 },
	{ 0x15, 0x19 },
	{ 0x16, 0x1a },
};

SkeletonBone SKELETON_CHERRYMON[26] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x02 },
	{ 0x03, 0x02 },
	{ 0x04, 0x01 },
	{ 0x05, 0x06 },
	{ 0x06, 0x07 },
	{ 0x07, 0x01 },
	{ 0x08, 0x09 },
	{ 0x09, 0x0a },
	{ 0x0a, 0x01 },
	{ 0x0b, 0x0c },
	{ 0x0c, 0x0d },
	{ 0x0d, 0x01 },
	{ 0x0e, 0x0f },
	{ 0x0f, 0x10 },
	{ 0x10, 0x01 },
	{ 0x11, 0x12 },
	{ 0x12, 0x01 },
	{ 0x13, 0x14 },
	{ 0x14, 0x01 },
	{ 0x15, 0x16 },
	{ 0x16, 0x01 },
	{ 0x17, 0x18 },
};

SkeletonBone SKELETON_TINMON[7] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x02 },
	{ 0x03, 0x02 },
	{ 0x04, 0x01 },
};

SkeletonBone SKELETON_AIRDRAMON[20] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x01 },
	{ 0x03, 0x04 },
	{ 0x04, 0x05 },
	{ 0x05, 0x06 },
	{ 0x06, 0x07 },
	{ 0x07, 0x08 },
	{ 0x08, 0x09 },
	{ 0x09, 0x0a },
	{ 0xff, 0x04 },
	{ 0x0a, 0x0c },
	{ 0x0b, 0x0d },
	{ 0x0c, 0x0e },
	{ 0xff, 0x04 },
	{ 0x0d, 0x10 },
	{ 0x0e, 0x11 },
	{ 0x0f, 0x12 },
};

SkeletonBone SKELETON_TENTOMON[27] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x01 },
	{ 0x02, 0x03 },
	{ 0x03, 0x03 },
	{ 0x04, 0x03 },
	{ 0x05, 0x03 },
	{ 0x06, 0x01 },
	{ 0x07, 0x08 },
	{ 0x08, 0x08 },
	{ 0x09, 0x08 },
	{ 0x0a, 0x0b },
	{ 0x0b, 0x08 },
	{ 0x0c, 0x0d },
	{ 0x0d, 0x01 },
	{ 0x0e, 0x0f },
	{ 0x0f, 0x01 },
	{ 0x10, 0x11 },
	{ 0x11, 0x01 },
	{ 0x12, 0x13 },
	{ 0x13, 0x01 },
	{ 0x14, 0x15 },
	{ 0x15, 0x01 },
	{ 0x16, 0x17 },
	{ 0x17, 0x01 },
	{ 0x18, 0x19 },
};

SkeletonBone SKELETON_GEKOMON[22] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0x03, 0x04 },
	{ 0x04, 0x02 },
	{ 0x05, 0x02 },
	{ 0x06, 0x07 },
	{ 0x07, 0x08 },
	{ 0x08, 0x02 },
	{ 0x09, 0x0a },
	{ 0x0a, 0x0b },
	{ 0xff, 0x01 },
	{ 0x0b, 0x0d },
	{ 0x0c, 0x0e },
	{ 0x0d, 0x0f },
	{ 0x0e, 0x10 },
	{ 0x0f, 0x0d },
	{ 0x10, 0x12 },
	{ 0x11, 0x13 },
	{ 0x12, 0x14 },
};

SkeletonBone SKELETON_OTAMAMON[15] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x03 },
	{ 0x03, 0x02 },
	{ 0x04, 0x05 },
	{ 0x05, 0x01 },
	{ 0x06, 0x07 },
	{ 0x07, 0x08 },
	{ 0x08, 0x09 },
	{ 0x09, 0x07 },
	{ 0x0a, 0x0b },
	{ 0x0b, 0x07 },
	{ 0x0c, 0x0d },
};

SkeletonBone SKELETON_ANALOGMAN[18] = {
	{ 0xff, 0xff },
	{ 0xff, 0x00 },
	{ 0x00, 0x01 },
	{ 0x01, 0x02 },
	{ 0x02, 0x02 },
	{ 0x03, 0x04 },
	{ 0x04, 0x05 },
	{ 0x05, 0x06 },
	{ 0x06, 0x02 },
	{ 0x07, 0x08 },
	{ 0x08, 0x09 },
	{ 0xff, 0x01 },
	{ 0x09, 0x0b },
	{ 0x0a, 0x0c },
	{ 0x0b, 0x0d },
	{ 0x0c, 0x0b },
	{ 0x0d, 0x0f },
	{ 0x0e, 0x10 },
};

SkeletonBone *DIGIMON_SKELETONS[NUM_ORIGINAL_DIGIMON] = {
	SKELETON_HIRO,
	SKELETON_BOTAMON,
	SKELETON_KOROMON,
	SKELETON_GABUMON,
	SKELETON_BETAMON,
	SKELETON_GREYMON,
	SKELETON_DEVIMON,
	SKELETON_AIRDRAMON,
	SKELETON_TYRANNOMON,
	SKELETON_MERAMON,
	SKELETON_SEADRAMON,
	SKELETON_NUMEMON,
	SKELETON_METALGREYMON,
	SKELETON_MAMEMON,
	SKELETON_MONZAEMON,
	SKELETON_BOTAMON,
	SKELETON_BOTAMON,
	SKELETON_GABUMON,
	SKELETON_ELECMON,
	SKELETON_KABUTERIMON,
	SKELETON_ANGEMON,
	SKELETON_BIRDRAMON,
	SKELETON_GARURUMON,
	SKELETON_FRIGIMON,
	SKELETON_WHAMON,
	SKELETON_VEGIEMON,
	SKELETON_SKULLGREYMON,
	SKELETON_METALMAMEMON,
	SKELETON_VADEMON,
	SKELETON_BOTAMON,
	SKELETON_TOKOMON,
	SKELETON_PATAMON,
	SKELETON_KUNEMON,
	SKELETON_UNIMON,
	SKELETON_OGREMON,
	SKELETON_SHELLMON,
	SKELETON_CENTARUMON,
	SKELETON_BAKEMON,
	SKELETON_DRIMOGEMON,
	SKELETON_SUKAMON,
	SKELETON_ANDROMON,
	SKELETON_GIROMON,
	SKELETON_ETEMON,
	SKELETON_YURAMON,
	SKELETON_TANEMON,
	SKELETON_BIYOMON,
	SKELETON_PALMON,
	SKELETON_MONOCHROMON,
	SKELETON_LEOMON,
	SKELETON_COELAMON,
	SKELETON_KOKATORIMON,
	SKELETON_KUWAGAMON,
	SKELETON_MOJYAMON,
	SKELETON_NANIMON,
	SKELETON_MEGADRAMON,
	SKELETON_PIXIMON,
	SKELETON_DIGITAMAMON,
	SKELETON_PENGUINMON,
	SKELETON_MAMEMON,
	SKELETON_PHOENIXMON,
	SKELETON_HERCULESKABUTERIMON,
	SKELETON_MEGASEADRAMON,
	NULL,
	SKELETON_LEOMON,
	SKELETON_MEGADRAMON,
	SKELETON_ETEMON,
	SKELETON_MYOTISMON,
	SKELETON_YANMAMON,
	SKELETON_GOTSUMON,
	SKELETON_FLAREIZAMON,
	SKELETON_WARUMONZAEMON,
	SKELETON_GABUMON,
	SKELETON_OGREMON,
	SKELETON_SUKAMON,
	SKELETON_KUNEMON,
	SKELETON_UNIMON,
	SKELETON_TANKMON,
	SKELETON_VEGIEMON,
	SKELETON_MOJYAMON,
	SKELETON_DRIMOGEMON,
	SKELETON_GOBURIMON,
	SKELETON_FRIGIMON,
	SKELETON_GABUMON,
	SKELETON_BETAMON,
	SKELETON_GABUMON,
	SKELETON_ANGEMON,
	SKELETON_PALMON,
	SKELETON_NUMEMON,
	SKELETON_MONOCHROMON,
	SKELETON_OGREMON,
	SKELETON_GIROMON,
	SKELETON_SHELLMON,
	SKELETON_GUARDROMON,
	SKELETON_PENGUINMON,
	SKELETON_GOTSUMON,
	SKELETON_KOKATORIMON,
	SKELETON_PATAMON,
	SKELETON_GOBURIMON,
	SKELETON_GABUMON,
	SKELETON_VEGIEMON,
	SKELETON_DEVIMON,
	SKELETON_FLAREIZAMON,
	SKELETON_YANMAMON,
	SKELETON_GOBURIMON,
	SKELETON_MERAMON,
	SKELETON_GARURUMON,
	SKELETON_BIRDRAMON,
	SKELETON_BAKEMON,
	SKELETON_FRIGIMON,
	SKELETON_OTAMAMON,
	SKELETON_GEKOMON,
	SKELETON_TENTOMON,
	SKELETON_MEGASEADRAMON,
	SKELETON_GOTSUMON,
	NULL,
	SKELETON_MACHINEDRAMON,
	SKELETON_ANALOGMAN,
	SKELETON_JIJIMON,
	SKELETON_MARKET_MANAGER,
	SKELETON_SHOGUNGEKOMON,
	SKELETON_KING_SUKAMON,
	SKELETON_CHERRYMON,
	SKELETON_HAGURUMON,
	SKELETON_TINMON,
	SKELETON_TYRANNOMON,
	SKELETON_GOBURIMON,
	SKELETON_BRACHIOMON,
	SKELETON_BOTAMON,
	SKELETON_BETAMON,
	SKELETON_GREYMON,
	SKELETON_DEVIMON,
	SKELETON_AIRDRAMON,
	SKELETON_TYRANNOMON,
	SKELETON_MERAMON,
	SKELETON_SEADRAMON,
	SKELETON_NUMEMON,
	SKELETON_METALGREYMON,
	SKELETON_MAMEMON,
	SKELETON_MONZAEMON,
	SKELETON_GABUMON,
	SKELETON_ELECMON,
	SKELETON_KABUTERIMON,
	SKELETON_ANGEMON,
	SKELETON_BIRDRAMON,
	SKELETON_GARURUMON,
	SKELETON_FRIGIMON,
	SKELETON_WHAMON,
	SKELETON_VEGIEMON,
	SKELETON_SKULLGREYMON,
	SKELETON_METALMAMEMON,
	SKELETON_VADEMON,
	SKELETON_PATAMON,
	SKELETON_KUNEMON,
	SKELETON_UNIMON,
	SKELETON_OGREMON,
	SKELETON_SHELLMON,
	SKELETON_CENTARUMON,
	SKELETON_BAKEMON,
	SKELETON_DRIMOGEMON,
	SKELETON_SUKAMON,
	SKELETON_ANDROMON,
	SKELETON_GIROMON,
	SKELETON_ETEMON,
	SKELETON_BIYOMON,
	SKELETON_PALMON,
	SKELETON_MONOCHROMON,
	SKELETON_LEOMON,
	SKELETON_COELAMON,
	SKELETON_KOKATORIMON,
	SKELETON_KUWAGAMON,
	SKELETON_MOJYAMON,
	SKELETON_NANIMON,
	SKELETON_MEGADRAMON,
	SKELETON_PIXIMON,
	SKELETON_DIGITAMAMON,
	SKELETON_MAMEMON,
	SKELETON_PENGUINMON,
	SKELETON_MYOTISMON,
	SKELETON_GREYMON,
	SKELETON_METALGREYMON,
};

int16_t PARTNER_WIREFRAME_SUB[40] = {
	0x0010, 0x0010, 0x0010, 0x0010, 0x0010, 0x0010, 0x0010, 0x0010,
	0x0010, 0x0010, 0x0010, 0x0010, 0x0010, 0x0010, 0x0010, 0x0010,
	0x0010, 0x0010, 0x0010, 0x0010, 0x0010, 0x0010, 0x0010, 0x0010,
	0x0010, 0x0010, 0x0010, 0x0010, 0x0010, 0x0010, 0x0010, 0x0010,
	0x0010, 0x0010, 0x0010, 0x0010, 0x0010, 0x0010, 0x0010, 0x0010,
};

int8_t WIREFRAME_RNG_TABLE[16] = {
	0x06, 0x03, 0x0b, 0x08, 0x0a, 0x0d, 0x01, 0x04,
	0x0e, 0x07, 0x0c, 0x0f, 0x05, 0x02, 0x09, 0x00,
};

char MAIN_D_8011D190[] = "ALLTIM.TIM";

char *PTR_DIGIMON_FILE_NAMES[NUM_ORIGINAL_DIGIMON] = {
	STR_DIGIMON_FILE_NAME_BOYS,
	STR_DIGIMON_FILE_NAME_BOTA,
	STR_DIGIMON_FILE_NAME_KORO,
	STR_DIGIMON_FILE_NAME_AGUM,
	STR_DIGIMON_FILE_NAME_BETA,
	STR_DIGIMON_FILE_NAME_GREY,
	STR_DIGIMON_FILE_NAME_DEVI,
	STR_DIGIMON_FILE_NAME_AIRD,
	STR_DIGIMON_FILE_NAME_TYRA,
	STR_DIGIMON_FILE_NAME_MERA,
	STR_DIGIMON_FILE_NAME_SEAD,
	STR_DIGIMON_FILE_NAME_NUME,
	STR_DIGIMON_FILE_NAME_MTGR,
	STR_DIGIMON_FILE_NAME_MAME,
	STR_DIGIMON_FILE_NAME_MONZ,
	STR_DIGIMON_FILE_NAME_PUNI,
	STR_DIGIMON_FILE_NAME_TUNO,
	STR_DIGIMON_FILE_NAME_GABU,
	STR_DIGIMON_FILE_NAME_ELEC,
	STR_DIGIMON_FILE_NAME_KABU,
	STR_DIGIMON_FILE_NAME_ANGE,
	STR_DIGIMON_FILE_NAME_BIRD,
	STR_DIGIMON_FILE_NAME_GARU,
	STR_DIGIMON_FILE_NAME_YUKI,
	STR_DIGIMON_FILE_NAME_HOEE,
	STR_DIGIMON_FILE_NAME_VEGI,
	STR_DIGIMON_FILE_NAME_SKUL,
	STR_DIGIMON_FILE_NAME_MTMA,
	STR_DIGIMON_FILE_NAME_VEDA,
	STR_DIGIMON_FILE_NAME_POYO,
	STR_DIGIMON_FILE_NAME_TOKO,
	STR_DIGIMON_FILE_NAME_PATA,
	STR_DIGIMON_FILE_NAME_KUNE,
	STR_DIGIMON_FILE_NAME_UNIM,
	STR_DIGIMON_FILE_NAME_OGRE,
	STR_DIGIMON_FILE_NAME_SHEL,
	STR_DIGIMON_FILE_NAME_CENT,
	STR_DIGIMON_FILE_NAME_BAKE,
	STR_DIGIMON_FILE_NAME_DORI,
	STR_DIGIMON_FILE_NAME_SCUM,
	STR_DIGIMON_FILE_NAME_ANDR,
	STR_DIGIMON_FILE_NAME_GIRO,
	STR_DIGIMON_FILE_NAME_ETEM,
	STR_DIGIMON_FILE_NAME_YURA,
	STR_DIGIMON_FILE_NAME_TANE,
	STR_DIGIMON_FILE_NAME_PIYO,
	STR_DIGIMON_FILE_NAME_PALM,
	STR_DIGIMON_FILE_NAME_MONO,
	STR_DIGIMON_FILE_NAME_LEOM,
	STR_DIGIMON_FILE_NAME_SIRA,
	STR_DIGIMON_FILE_NAME_COCA,
	STR_DIGIMON_FILE_NAME_KUWA,
	STR_DIGIMON_FILE_NAME_MOJA,
	STR_DIGIMON_FILE_NAME_NANI,
	STR_DIGIMON_FILE_NAME_MGDR,
	STR_DIGIMON_FILE_NAME_PICC,
	STR_DIGIMON_FILE_NAME_DIGI,
	STR_DIGIMON_FILE_NAME_PENM,
	STR_DIGIMON_FILE_NAME_IGAM,
	STR_DIGIMON_FILE_NAME_HOUO,
	STR_DIGIMON_FILE_NAME_HKAB,
	STR_DIGIMON_FILE_NAME_MGSD,
	STR_DIGIMON_FILE_NAME_wEAG,
	STR_DIGIMON_FILE_NAME_PANJ,
	STR_DIGIMON_FILE_NAME_GGDR,
	STR_DIGIMON_FILE_NAME_MTET,
	STR_DIGIMON_FILE_NAME_VAND,
	STR_DIGIMON_FILE_NAME_YANM,
	STR_DIGIMON_FILE_NAME_GOTU,
	STR_DIGIMON_FILE_NAME_FLAR,
	STR_DIGIMON_FILE_NAME_WARU,
	STR_DIGIMON_FILE_NAME_YKAG,
	STR_DIGIMON_FILE_NAME_HYOG,
	STR_DIGIMON_FILE_NAME_PCSC,
	STR_DIGIMON_FILE_NAME_DOKU,
	STR_DIGIMON_FILE_NAME_SIMA,
	STR_DIGIMON_FILE_NAME_TANK,
	STR_DIGIMON_FILE_NAME_REDV,
	STR_DIGIMON_FILE_NAME_JMOJ,
	STR_DIGIMON_FILE_NAME_NISE,
	STR_DIGIMON_FILE_NAME_GOBR,
	STR_DIGIMON_FILE_NAME_TUTI,
	STR_DIGIMON_FILE_NAME_PSYC,
	STR_DIGIMON_FILE_NAME_MODO,
	STR_DIGIMON_FILE_NAME_TOYA,
	STR_DIGIMON_FILE_NAME_PIDD,
	STR_DIGIMON_FILE_NAME_ARUR,
	STR_DIGIMON_FILE_NAME_GERE,
	STR_DIGIMON_FILE_NAME_VARM,
	STR_DIGIMON_FILE_NAME_FUGA,
	STR_DIGIMON_FILE_NAME_TKKA,
	STR_DIGIMON_FILE_NAME_MRIS,
	STR_DIGIMON_FILE_NAME_GARD,
	STR_DIGIMON_FILE_NAME_MCHO,
	STR_DIGIMON_FILE_NAME_ICEM,
	STR_DIGIMON_FILE_NAME_AKAT,
	STR_DIGIMON_FILE_NAME_TUKA,
	STR_DIGIMON_FILE_NAME_SHAM,
	STR_DIGIMON_FILE_NAME_CLEA,
	STR_DIGIMON_FILE_NAME_ZASS,
	STR_DIGIMON_FILE_NAME_ICDV,
	STR_DIGIMON_FILE_NAME_DKRZ,
	STR_DIGIMON_FILE_NAME_SNDY,
	STR_DIGIMON_FILE_NAME_SNGB,
	STR_DIGIMON_FILE_NAME_BLMR,
	STR_DIGIMON_FILE_NAME_GRUR,
	STR_DIGIMON_FILE_NAME_SABD,
	STR_DIGIMON_FILE_NAME_SOUL,
	STR_DIGIMON_FILE_NAME_GOLE,
	STR_DIGIMON_FILE_NAME_OTAM,
	STR_DIGIMON_FILE_NAME_GECO,
	STR_DIGIMON_FILE_NAME_TENT,
	STR_DIGIMON_FILE_NAME_WRSE,
	STR_DIGIMON_FILE_NAME_INSE,
	STR_DIGIMON_FILE_NAME_tAKA,
	STR_DIGIMON_FILE_NAME_MUGE,
	STR_DIGIMON_FILE_NAME_ANLG,
	STR_DIGIMON_FILE_NAME_JIJI,
	STR_DIGIMON_FILE_NAME_TENS,
	STR_DIGIMON_FILE_NAME_TONO,
	STR_DIGIMON_FILE_NAME_SCUD,
	STR_DIGIMON_FILE_NAME_JURE,
	STR_DIGIMON_FILE_NAME_HAGU,
	STR_DIGIMON_FILE_NAME_BRIK,
	STR_DIGIMON_FILE_NAME_TIRS,
	STR_DIGIMON_FILE_NAME_EGOB,
	STR_DIGIMON_FILE_NAME_BRAK,
	STR_DIGIMON_FILE_NAME_PUTI,
	STR_DIGIMON_FILE_NAME_EBET,
	STR_DIGIMON_FILE_NAME_EGRE,
	STR_DIGIMON_FILE_NAME_EDEV,
	STR_DIGIMON_FILE_NAME_EAIR,
	STR_DIGIMON_FILE_NAME_ETYR,
	STR_DIGIMON_FILE_NAME_EMER,
	STR_DIGIMON_FILE_NAME_ESEA,
	STR_DIGIMON_FILE_NAME_ENUM,
	STR_DIGIMON_FILE_NAME_EMTG,
	STR_DIGIMON_FILE_NAME_EMAM,
	STR_DIGIMON_FILE_NAME_EMON,
	STR_DIGIMON_FILE_NAME_EGAB,
	STR_DIGIMON_FILE_NAME_EELE,
	STR_DIGIMON_FILE_NAME_EKAB,
	STR_DIGIMON_FILE_NAME_EANG,
	STR_DIGIMON_FILE_NAME_EBIR,
	STR_DIGIMON_FILE_NAME_EGAR,
	STR_DIGIMON_FILE_NAME_EYUK,
	STR_DIGIMON_FILE_NAME_EHOE,
	STR_DIGIMON_FILE_NAME_EVEG,
	STR_DIGIMON_FILE_NAME_ESKU,
	STR_DIGIMON_FILE_NAME_EMTM,
	STR_DIGIMON_FILE_NAME_EVED,
	STR_DIGIMON_FILE_NAME_EPAT,
	STR_DIGIMON_FILE_NAME_EKUN,
	STR_DIGIMON_FILE_NAME_EUNI,
	STR_DIGIMON_FILE_NAME_EOGR,
	STR_DIGIMON_FILE_NAME_ESHE,
	STR_DIGIMON_FILE_NAME_ECEN,
	STR_DIGIMON_FILE_NAME_EBAK,
	STR_DIGIMON_FILE_NAME_EDOR,
	STR_DIGIMON_FILE_NAME_ESCU,
	STR_DIGIMON_FILE_NAME_EAND,
	STR_DIGIMON_FILE_NAME_EGIR,
	STR_DIGIMON_FILE_NAME_EETE,
	STR_DIGIMON_FILE_NAME_EPIY,
	STR_DIGIMON_FILE_NAME_EPAL,
	STR_DIGIMON_FILE_NAME_EMNO,
	STR_DIGIMON_FILE_NAME_ELEO,
	STR_DIGIMON_FILE_NAME_ESIR,
	STR_DIGIMON_FILE_NAME_ECOC,
	STR_DIGIMON_FILE_NAME_EKUW,
	STR_DIGIMON_FILE_NAME_EMOJ,
	STR_DIGIMON_FILE_NAME_ENAN,
	STR_DIGIMON_FILE_NAME_EMGD,
	STR_DIGIMON_FILE_NAME_EPIC,
	STR_DIGIMON_FILE_NAME_EDIG,
	STR_DIGIMON_FILE_NAME_EIGA,
	STR_DIGIMON_FILE_NAME_EPEN,
	STR_DIGIMON_FILE_NAME_EVAN,
	STR_DIGIMON_FILE_NAME_CEGR,
	STR_DIGIMON_FILE_NAME_CEMG,
};

char MAIN_D_8011D46C[12] = "CHDAT\\TMD0\\";

char MAIN_D_8011D478[12] = "CHDAT\\MTN0\\";

char MAIN_D_8011D484[12] = "CHDAT\\MMD0\\";
// clang-format on

ModelComponent NPC_MODELS[5];
int32_t NPC_MODEL_TAKEN[5];
ModelComponent TAMER_MODEL;
ModelComponent PARTNER_MODEL;
ModelComponent UNKNOWN_MODEL[16];
int32_t UNKNOWN_MODEL_TAKEN[16];

static void *model_bss_order[] = {
	UNKNOWN_MODEL_TAKEN,
	UNKNOWN_MODEL,
	&PARTNER_MODEL,
	&TAMER_MODEL,
	NPC_MODEL_TAKEN,
	NPC_MODELS,
};

static inline int8_t *model_s8ptr(uint8_t *arg0)
{
	return (int8_t *)arg0;
}

void initializePosData(PositionData *posData)
{
	RotMatrix(&posData->rotation, &posData->posMatrix.coord);
	ScaleMatrix(&posData->posMatrix.coord, &posData->scale);
	TransMatrix(&posData->posMatrix.coord, &posData->location);
	posData->posMatrix.flg = 0;
}

void renderFlatDigimon(Entity *entity)
{
	uint8_t *sprite;
	int32_t half;
	int32_t i;
	VECTOR *loc;
	MATRIX m;
	SVECTOR in[4];
	SVECTOR out[4];
	ModelComponent *model;
	POLY_FT4 *prim;
	int16_t height;

	model = getEntityModelComponent(entity->type, getEntityType(entity));
	sprite = getFlatSprite(model); /* MOD (flat sprites): where this texture has the frames, and their CLUT row */
	prim = (POLY_FT4 *)GsGetWorkBase();
	SetPolyFT4(prim);
	setRGB0(prim, 0x80, 0x80, 0x80);
	prim->tpage = model->pixelPage;
	/* MOD (fps): the blink advances on the first render pass of a tick only;
	 * it happens before drawing, so the other passes draw the same frame */
	if (entity->flatSprite < 2 && MOD_RENDER_PASS == 0) {
		if ((entity->flatTimer % 10) == 0) {
			entity->flatSprite = (entity->flatSprite + 1) & 1;
		}
		++entity->flatTimer;
	}
	i = entity->flatSprite & 3; /* idle, idle 2, attack, hurt */
	prim->clut = model->clutPage + (sprite[8 + i] << 6);
	sprite += i * 2;
	setUVWH(prim, sprite[0], model->pixelOffsetY + sprite[1], 0xF, 0xF);
	height = DIGI_PARA(modShownType(entity)).height; /* MOD (walk form) */
	half = height / 2;
	in[0].vx = 0;
	in[0].vy = -height;
	in[0].vz = -half;
	in[1].vx = 0;
	in[1].vy = -height;
	in[1].vz = half;
	in[2].vx = 0;
	in[2].vy = 0;
	in[2].vz = -half;
	in[3].vx = 0;
	in[3].vy = 0;
	in[3].vz = half;
	loc = &entity->posData->location;
	RotMatrix(&entity->posData->rotation, &m);
	ScaleMatrix(&m, &entity->posData->scale);
	for (i = 0; i < 4; i++) {
		ApplyMatrixSV(&m, &in[i], &out[i]);
		out[i].vx += (int16_t)loc->vx;
		out[i].vy += (int16_t)loc->vy;
		out[i].vz += (int16_t)loc->vz;
	}
	addScreenPolyFT4(prim, &out[0], &out[1], &out[2], &out[3]);
}

ModelComponent *thunkLoadMMD(int32_t digiType, int32_t modelType)
{
	return loadMMD(digiType, modelType);
}

void thunkUnloadModel(int32_t digiType, int32_t modelType)
{
	unloadModel(digiType, modelType);
}

void initializeDigimonObject(int32_t type, int32_t instanceId,
                             TickFunction tick)
{
	Entity *entity;
	PositionData *pos;
	int16_t *anim;
	SkeletonBone *bone;
	ModelComponent *model;
	int32_t i;
	int32_t boneCount;
	int32_t entityType;
	int32_t shown;

	if (instanceId < 0 || instanceId >= ENTITY_MAX) {
		return;
	}
	entity = ENTITY_TABLE[instanceId];
	entityType = getEntityType(entity);
	entity->type = type;
	shown = modShownType(entity); /* MOD (walk form): the partner's bones are the model's in its buffer */
	boneCount = DIGI_PARA(shown).boneCount;
	switch (entityType) {
	case 2:
		entity->posData = TAMER_POSITION_DATA;
		entity->anim.momentum = TAMER_MOMENTUM_DATA;
		break;
	case 3:
		entity->posData = PARTNER_POSITION_DATA;
		entity->anim.momentum = PARTNER_MOMENTUM_DATA;
		break;
	case 0:
		modSmoothMapReset(); /* MOD (imported field animation transitions): never live while models load */
		entity->posData = malloc3(boneCount * sizeof(PositionData));
		entity->anim.momentum = malloc3(boneCount * sizeof(MomentumData));
		break;
	}
	model = getEntityModelComponent(type, entityType);
	entity->animPtr = model->animTablePtr;
	pos = entity->posData;
	bone = getDigimonSkeleton(shown); /* MOD (species) */
	for (i = 0; i < boneCount; ++pos, ++bone, ++i) {
		if (bone->objIndex != -1) {
			GsLinkObject4((u_long)model->modelPtr->obj, &pos->obj, bone->objIndex);
		} else {
			pos->obj.tmd = NULL;
		}
		if (bone->parentIndex != -1) {
			GsInitCoordinate2(&entity->posData[bone->parentIndex].posMatrix, &pos->posMatrix);
		} else {
			GsInitCoordinate2(NULL, &pos->posMatrix);
		}
		pos->obj.attribute = 0;
		pos->obj.coord2 = &pos->posMatrix;
	}
	anim = (int16_t *)((char *)entity->animPtr + *entity->animPtr);
	++anim;
	pos = entity->posData;
	pos->scale.vx = pos->scale.vy = pos->scale.vz = modModelScale(shown); /* MOD (species rules as data): 0x1800 for Meteormon, else 0x1000 */
	pos->rotation.vx = 0;
	pos->rotation.vy = 0;
	pos->rotation.vz = 0;
	pos->location.vx = 0;
	pos->location.vy = 0;
	pos->location.vz = 0;
	initializePosData(pos);
	for (i = 1; i < boneCount; i++) {
		++pos;
		pos->scale.vx = 0x1000, pos->scale.vy = 0x1000, pos->scale.vz = 0x1000;
		pos->rotation.vx = *anim++;
		pos->rotation.vy = *anim++;
		pos->rotation.vz = *anim++;
		pos->location.vx = *anim++;
		pos->location.vy = *anim++;
		pos->location.vz = *anim++;
		initializePosData(pos);
	}
	/* MOD (imported field animation transitions): a new entity has no motion to blend from. Its animId is the last
	 * model's, so the first start read as a transition out of it, and the model grew out of scattered bones for
	 * four ticks (every imported species on the new game's partner page). 0xFF is no slot, so no blend starts. */
	entity->anim.animId = 0xFF;
	startAnimation(entity, 0);
	if (!walkSwapping) { /* MOD (walk form): a swap keeps the partner's object */
		addObject((int16_t)type, (int16_t)instanceId, tick, renderDigimon);
	}
}

int32_t modPartnerFitScale(void); /* MOD (camera), map.c */
void modPartnerFitMeasure(int32_t px, int32_t s);
int32_t worldPosToScreenPos(SVECTOR *pos, DVECTOR *out);

/* MOD (camera): the screen y of a bone's origin (its world matrix from GsGetLws) */
static int32_t modBoneScreenY(MATRIX *lw)
{
	SVECTOR v;
	DVECTOR out;

	v.vx = lw->t[0];
	v.vy = lw->t[1];
	v.vz = lw->t[2];
	worldPosToScreenPos(&v, &out);
	return out.vy;
}

/* MOD (camera): the bones' world matrices are rebuilt by the next GsGetLws */
static void modFlagBones(PositionData *pos, int32_t boneCount)
{
	int32_t i;

	for (i = 0; i < boneCount; i++) {
		pos[i].posMatrix.flg = 0;
	}
}

#include "smooth_runtime.inc"

extern int8_t MOD_TICK_FAST; /* main.c (battle speed) */
extern int8_t MOD_REAL_TICK;

void renderDigimon(instanceId)
	int16_t instanceId;
{
	PositionData *pos;
	MATRIX lw;
	MATRIX ls;
	int32_t boneCount;
	int32_t i;
	int32_t fit;
	int32_t smoothCount;
	MATRIX rootSave;
	int32_t y0 = 0x7fff;
	int32_t y1 = -0x7fff;
	int32_t wire = 0x10;
	int32_t wireMin = 0;
	int32_t scaled;
	int32_t ghost;
	VECTOR fxScale;

	if (ENTITY_TABLE[instanceId]->isOnMap != 2) {
		if (ENTITY_TABLE[instanceId]->isOnMap == 0) {
			return;
		}
		if (ENTITY_TABLE[instanceId]->isOnScreen == 0) {
			return;
		}
	}
	pos = ENTITY_TABLE[instanceId]->posData;
	boneCount = DIGI_PARA(modShownType(ENTITY_TABLE[instanceId])).boneCount; /* MOD (walk form) */
	smoothCount = modSmoothDrawBegin(instanceId);
	/* MOD (camera): a big partner drawn smaller on a screen it does not fit (map.c) */
	fit = instanceId == 1 ? modPartnerFitScale() : 0x1000;
	fxScale.vx = fxScale.vy = fxScale.vz = fit;
	if (instanceId == 1) { /* MOD (walk form): the change of form draws it in wire and out of size */
		wire = modWalkFxModel(&fxScale);
		wireMin = WIREFRAME_COLOR_MIN;
		if (wire != 0x10) {
			WIREFRAME_COLOR_MIN = 0xB0;
		} else {
			wire = PARTNER_WIREFRAME_TOTAL;
		}
	}
	ghost = instanceId > 2 && departedGhost(ENTITY_TABLE[instanceId]->type);
	scaled = fxScale.vx != 0x1000 || fxScale.vy != 0x1000;
	if (scaled) {
		rootSave = pos->posMatrix.coord;
		ScaleMatrix(&pos->posMatrix.coord, &fxScale);
		modFlagBones(pos, boneCount);
	}
	for (i = 0; i < boneCount; pos++, i++) {
		if (pos->obj.tmd == NULL) {
			continue;
		}
		GsGetLws(pos->obj.coord2, &lw, &ls);
		if (instanceId == 1) { /* MOD (camera): the bones' spread on screen */
			int32_t y;

			y = modBoneScreenY(&lw);
			if (y < y0) {
				y0 = y;
			}
			if (y > y1) {
				y1 = y;
			}
		}
		GsSetLightMatrix(&lw);
		GsSetLsMatrix(&ls);
		if (ENTITY_TABLE[instanceId]->flatSprite != -1) {
			continue;
		}
		if (MOD_TICK_FAST && !MOD_REAL_TICK) {
			continue; /* MOD (battle speed): this frame is thrown away; sorting the model only cost time */
		}
		/* MOD (packet budget): a bone emits at most one POLY_GT4 (52 B)
		 * per primitive (attribute 0, no subdivision) */
		if (!modPacketFits(((struct TMD_STRUCT *)pos->obj.tmd)->primn * sizeof(POLY_GT4))) {
			continue;
		}
		if (instanceId == modWireNpc) { /* MOD (data transformation) */
			int32_t share = modWireNpcShare();

			if (share != 0x10) {
				renderWireframed(&pos->obj, share);
				continue;
			}
		}
		if (instanceId == 1) {
			if (wire != 0x10) {
				renderWireframed(&pos->obj, wire);
				continue;
			}
			if (PARTNER_WIREFRAME_SUB[i] != 0x10) {
				renderWireframed(&pos->obj, PARTNER_WIREFRAME_SUB[i]);
				continue;
			}
			GsSortObject4(&pos->obj, ACTIVE_ORDERING_TABLE, 2, getScratchAddr(0));
			continue;
		}
		if (instanceId == 2) {
			if (ENTITY1_WIREFRAME_TOTAL != 0x10) {
				renderWireframed(&pos->obj, ENTITY1_WIREFRAME_TOTAL);
				continue;
			}
			GsSortObject4(&pos->obj, ACTIVE_ORDERING_TABLE, 2, getScratchAddr(0));
			continue;
		}
		/* MOD (departed partner): the spirit is drawn half-transparent; the bones are the slot's, so the bit is
		 * taken off again for whoever stands there next */
		if (ghost) pos->obj.attribute |= DEPARTED_GHOST_ATTR;
		else pos->obj.attribute &= ~0x70000000;
		GsSortObject4(&pos->obj, ACTIVE_ORDERING_TABLE, 2, getScratchAddr(0));
	}
	/* >=: a body drawn from one bone spreads over 0 px and must still replace what the last partner measured */
	if (instanceId == 1) {
		WIREFRAME_COLOR_MIN = wireMin;
		if (y1 >= y0 && fxScale.vx == fit && fxScale.vy == fit) {
			modPartnerFitMeasure(y1 - y0, fit);
		}
	}
	if (scaled) { /* MOD (camera): the tick's root matrix back */
		pos = ENTITY_TABLE[instanceId]->posData;
		pos->posMatrix.coord = rootSave;
		modFlagBones(pos, boneCount);
	}
	modSmoothDrawEnd(instanceId, smoothCount);
	if (ENTITY_TABLE[instanceId]->flatSprite != -1) {
		renderFlatDigimon(ENTITY_TABLE[instanceId]);
	}
	if (instanceId == 0) {
		if (PLAYER_SHADOW_ENABLED == 0) {
			return;
		}
		renderDropShadow(ENTITY_TABLE[instanceId]);
		return;
	}
	renderDropShadow(ENTITY_TABLE[instanceId]);
}

void removeEntity(int32_t objectId, int32_t entityId)
{
	Entity *entity;

	modSmoothForget(entityId);
	removeObject((int16_t)objectId, (int16_t)entityId);
	if ((entityId != 1) && (entityId != 0)) {
		entity = ENTITY_TABLE[entityId];
		free3(entity->anim.momentum);
		free3(entity->posData);
		ENTITY_TABLE[entityId] = NULL;
	}
}

void setupEntityMatrix(int32_t entityId)
{
	PositionData *posData;

	if ((entityId >= 0) && (entityId < ENTITY_MAX)) {
		posData = ENTITY_TABLE[entityId]->posData;
		RotMatrix(&posData->rotation, &posData->posMatrix.coord);
		ScaleMatrix(&posData->posMatrix.coord, &posData->scale);
		TransMatrix(&posData->posMatrix.coord, &posData->location);
		posData->posMatrix.flg = 0;
	}
}

void setEntityPosition(int32_t entityId, int32_t x, int32_t y, int32_t z)
{
	VECTOR *location;

	if ((entityId >= 0) && (entityId < ENTITY_MAX)) {
		location = &ENTITY_TABLE[entityId]->posData->location;
		location->vx = x;
		location->vy = y;
		location->vz = z;
		ENTITY_TABLE[entityId]->anim.locX = location->vx << 15;
		ENTITY_TABLE[entityId]->anim.locY = location->vy << 15;
		ENTITY_TABLE[entityId]->anim.locZ = location->vz << 15;
	}
}

void setEntityRotation(entityId, x, y, z)
	int32_t entityId;
int16_t x;
int16_t y;
int16_t z;
{
	SVECTOR *rotation;

	if ((entityId >= 0) && (entityId < ENTITY_MAX)) {
		rotation = &ENTITY_TABLE[entityId]->posData->rotation;
		rotation->vx = x;
		rotation->vy = y;
		rotation->vz = z;
	}
}

#if !VERSION_IS(US)
void renderWireframed(GsDOBJ2 *obj, int32_t wireFrameShare)
{
	LINE_F4 *lf3;
	TMD_P_TG4 *quad;
	TMD_P_TG3 *tri;
	struct TMD_STRUCT *tmd;
	int32_t i;
	u_char *prim;
	int32_t primn;
	SVECTOR *vert;
	SVECTOR *normal;
	u_char *pk;
	CVECTOR col;
	long p;
	long flag;
	long otz;
	MATRIX m;
	GsCOORDINATE2 *coord;
	POLY_GT3 *gt3;
	POLY_GT4 *gt4;
	LINE_F2 *lf2;
	int8_t color;

	color = WIREFRAME_COLOR_MIN + modRenderRand() % (WIREFRAME_COLOR_MAX - WIREFRAME_COLOR_MIN);
	tmd = (struct TMD_STRUCT *)obj->tmd;
	vert = (SVECTOR *)tmd->vertop;
	normal = (SVECTOR *)tmd->nortop;
	prim = (u_char *)tmd->primtop;
	primn = tmd->primn;
	pk = (u_char *)GsGetWorkBase();
	col.r = col.g = col.b = 0x80;
	coord = obj->coord2;
	if (coord->flg == 0) {
		coord->flg = 1;
		MulMatrix0(&coord->coord, &coord->super->workm, &coord->workm);
	}
	MulMatrix0(&GsLIGHTWSMATRIX, &coord->workm, &m);
	SetLightMatrix(&m);
	CompMatrix(&GsWSMATRIX, &coord->workm, &m);
	setRotTransMatrix(&m);
	for (i = 0; i < primn; i++) {
		if ((prim[3] & 0xFC) == 0x34) {
			tri = (TMD_P_TG3 *)prim;
			if (WIREFRAME_RNG_TABLE[i & 0xF] < wireFrameShare) {
				gt3 = (POLY_GT3 *)pk;
				if (0 < RotNclip3(&vert[tri->v0], &vert[tri->v1],
				                  &vert[tri->v2], (long *)&gt3->x0, (long *)&gt3->x1,
				                  (long *)&gt3->x2, &p, &otz, &flag)) {
					NormalColorCol3(&normal[tri->n0],
					                &normal[tri->n1],
					                &normal[tri->n2], &col, (CVECTOR *)&gt3->r0,
					                (CVECTOR *)&gt3->r1, (CVECTOR *)&gt3->r2);
					setUV3(gt3, tri->tu0, tri->tv0, tri->tu1, tri->tv1, tri->tu2, tri->tv2);
					gt3->clut = tri->clut;
					gt3->tpage = tri->tpage;
					setPolyGT3(gt3);
					otz = otz >> 2;
					AddPrim(ACTIVE_ORDERING_TABLE->org + otz, gt3);
					pk = (u_char *)++gt3;
				}
			} else {
				lf3 = (LINE_F4 *)pk;
				if (0 < RotNclip3(&vert[tri->v0], &vert[tri->v1],
				                  &vert[tri->v2], (long *)&lf3->x0, (long *)&lf3->x1,
				                  (long *)&lf3->x2, &p, &otz, &flag)) {
					lf3->x3 = lf3->x0;
					lf3->y3 = lf3->y0;
					setlen(lf3, 6);
					setcode(lf3, 0x4C);
					lf3->pad = 0x55555555;
					lf3->r0 = lf3->g0 = lf3->b0 = color;
					otz = otz >> 2;
					AddPrim(ACTIVE_ORDERING_TABLE->org + otz, lf3);
					pk = (u_char *)(lf3 + 1);
				}
			}
			prim = (u_char *)(tri + 1);
		} else if ((prim[3] & 0xFC) == 0x3C) {
			quad = (TMD_P_TG4 *)prim;
			if (WIREFRAME_RNG_TABLE[i & 0xF] < wireFrameShare) {
				gt4 = (POLY_GT4 *)pk;
				if (0 < RotNclip4(&vert[quad->v0], &vert[quad->v1],
				                  &vert[quad->v2], &vert[quad->v3],
				                  (long *)&gt4->x0, (long *)&gt4->x1, (long *)&gt4->x2, (long *)&gt4->x3, &p,
				                  &otz, &flag)) {
					NormalColorCol3(&normal[quad->n0],
					                &normal[quad->n1],
					                &normal[quad->n2], &col, (CVECTOR *)&gt4->r0,
					                (CVECTOR *)&gt4->r1, (CVECTOR *)&gt4->r2);
					NormalColorCol(&normal[quad->n3], &col, (CVECTOR *)&gt4->r3);
					setUV4(gt4, quad->tu0, quad->tv0, quad->tu1, quad->tv1, quad->tu2, quad->tv2, quad->tu3, quad->tv3);
					gt4->clut = quad->clut;
					gt4->tpage = quad->tpage;
					setPolyGT4(gt4);
					otz = otz >> 2;
					AddPrim(ACTIVE_ORDERING_TABLE->org + otz, gt4);
					pk = (u_char *)++gt4;
				}
			} else {
				lf3 = (LINE_F4 *)pk;
				if (0 < RotNclip4(&vert[quad->v0], &vert[quad->v1],
				                  &vert[quad->v2], &vert[quad->v3],
				                  (long *)&lf3->x0, (long *)&lf3->x1, (long *)&lf3->x3, (long *)&lf3->x2, &p,
				                  &otz, &flag)) {
					setlen(lf3, 6);
					setcode(lf3, 0x4C);
					lf3->pad = 0x55555555;
					lf3->r0 = lf3->g0 = lf3->b0 = color;
					otz = otz >> 2;
					AddPrim(ACTIVE_ORDERING_TABLE->org + otz, lf3);
					lf2 = (LINE_F2 *)(lf3 + 1);
					setLineF2(lf2);
					lf2->r0 = lf2->g0 = lf2->b0 = color;
					setXY2(lf2, lf3->x3, lf3->y3, lf3->x0, lf3->y0);
					AddPrim(ACTIVE_ORDERING_TABLE->org + otz, lf2);
					pk = (u_char *)++lf2;
				}
			}
			prim = prim + 0x24;
		} else {
			break;
		}
	}
	GsSetWorkBase((PACKET *)pk);
}
#else
/* MOD (flat textured in wire): imported models also carry FT3/FT4 faces (one normal each) and the wire
 * loop only walks GT3/GT4, stopping the whole bone at the first other face. Writes the Gouraud twin of a flat
 * face and returns the bytes the flat one takes. */
static int32_t modWireGouraud(const u_char *flat, uint32_t *twin)
{
	int32_t corners = flat[3] & 8 ? 4 : 3;
	int32_t head = corners + 1; /* words: header and one uv a corner */
	const u_short *from = (const u_short *)((const uint32_t *)flat + head); /* n0 v0 v1 v2 [v3 pad] */
	u_short *to = (u_short *)(twin + head);
	int32_t i;

	for (i = 0; i < head; i++) {
		twin[i] = ((const uint32_t *)flat)[i];
	}
	((u_char *)twin)[3] |= 0x10;
	for (i = 0; i < corners; i++) {
		to[i * 2] = from[0];
		to[i * 2 + 1] = from[i + 1];
	}
	return (head + corners - 1) * 4;
}

void renderWireframed(GsDOBJ2 *obj, int32_t wireFrameShare)
{
	int32_t primn;
	CVECTOR col;
	long p;
	long flag;
	long otz;
	MATRIX m;
	struct TMD_STRUCT *tmd;
	SVECTOR *vert;
	SVECTOR *normal;
	u_char *prim;
	TMD_P_TG3 *tri;
	TMD_P_TG4 *quad;
	GsCOORDINATE2 *coord;
	u_char *pk;
	int32_t start;
	uint32_t cur;
	int32_t i;
	int8_t color;
	int16_t min;
	uint32_t twin[9];
	u_char *next;
	POLY_GT3 *gt3;
	POLY_GT4 *gt4;
	LINE_F4 *lf3;
	LINE_F2 *lf2;

	min = WIREFRAME_COLOR_MIN;
	color = min + modRenderRand() % (WIREFRAME_COLOR_MAX - min);
	tmd = (struct TMD_STRUCT *)obj->tmd;
	vert = (SVECTOR *)tmd->vertop;
	normal = (SVECTOR *)tmd->nortop;
	prim = (u_char *)tmd->primtop;
	primn = tmd->primn;
	pk = (u_char *)GsGetWorkBase();
	col.r = col.g = col.b = 0x80;
	coord = obj->coord2;
	if (coord->flg == 0) {
		coord->flg = 1;
		MulMatrix0(&coord->coord, &coord->super->workm, &coord->workm);
	}
	MulMatrix0(&GsLIGHTWSMATRIX, &coord->workm, &m);
	SetLightMatrix(&m);
	CompMatrix(&GsWSMATRIX, &coord->workm, &m);
	setRotTransMatrix(&m);
	for (i = 0; i < primn; i++) {
		next = NULL;
		if ((prim[3] & 0xF5) == 0x24) { /* lit ones: the others carry a colour, not a normal */
			next = prim + modWireGouraud(prim, twin);
			prim = (u_char *)twin;
		}
		if ((prim[3] & 0xFC) == 0x34) {
			tri = (TMD_P_TG3 *)prim;
			cur = (uint32_t)prim;
			if (WIREFRAME_RNG_TABLE[i & 0xF] < wireFrameShare) {
				gt3 = (POLY_GT3 *)pk;
				start = (int32_t)pk;
				if (0 < RotNclip3(&vert[tri->v0], &vert[tri->v1],
				                  &vert[tri->v2], (long *)&gt3->x0, (long *)&gt3->x1,
				                  (long *)&gt3->x2, &p, &otz, &flag)) {
					NormalColorCol3(&normal[tri->n0],
					                &normal[tri->n1],
					                &normal[tri->n2], &col, (CVECTOR *)&gt3->r0,
					                (CVECTOR *)&gt3->r1, (CVECTOR *)&gt3->r2);
					setUV3(gt3, tri->tu0, tri->tv0, tri->tu1, tri->tv1, tri->tu2, tri->tv2);
					gt3->clut = tri->clut;
					gt3->tpage = tri->tpage;
					setPolyGT3(gt3);
					otz = otz >> 2;
					AddPrim(ACTIVE_ORDERING_TABLE->org + otz, gt3);
					pk = (u_char *)(start + sizeof(POLY_GT3));
				}
			} else {
				lf3 = (LINE_F4 *)pk;
				start = (int32_t)pk;
				if (0 < RotNclip3(&vert[tri->v0], &vert[tri->v1],
				                  &vert[tri->v2], (long *)&lf3->x0, (long *)&lf3->x1,
				                  (long *)&lf3->x2, &p, &otz, &flag)) {
					lf3->x3 = lf3->x0;
					lf3->y3 = lf3->y0;
					setlen(lf3, 6);
					setcode(lf3, 0x4C);
					lf3->pad = 0x55555555;
					lf3->b0 = color;
					lf3->g0 = color;
					lf3->r0 = color;
					otz = otz >> 2;
					AddPrim(ACTIVE_ORDERING_TABLE->org + otz, lf3);
					pk = (u_char *)(start + sizeof(LINE_F4));
				}
			}
			prim = (u_char *)(cur + 0x1C);
		} else if ((prim[3] & 0xFC) == 0x3C) {
			quad = (TMD_P_TG4 *)prim;
			if (WIREFRAME_RNG_TABLE[i & 0xF] < wireFrameShare) {
				gt4 = (POLY_GT4 *)pk;
				start = (int32_t)pk;
				if (0 < RotNclip4(&vert[quad->v0], &vert[quad->v1],
				                  &vert[quad->v2], &vert[quad->v3],
				                  (long *)&gt4->x0, (long *)&gt4->x1, (long *)&gt4->x2, (long *)&gt4->x3, &p,
				                  &otz, &flag)) {
					NormalColorCol3(&normal[quad->n0],
					                &normal[quad->n1],
					                &normal[quad->n2], &col, (CVECTOR *)&gt4->r0,
					                (CVECTOR *)&gt4->r1, (CVECTOR *)&gt4->r2);
					NormalColorCol(&normal[quad->n3], &col, (CVECTOR *)&gt4->r3);
					setUV4(gt4, quad->tu0, quad->tv0, quad->tu1, quad->tv1, quad->tu2, quad->tv2, quad->tu3, quad->tv3);
					gt4->clut = quad->clut;
					gt4->tpage = quad->tpage;
					setPolyGT4(gt4);
					otz = otz >> 2;
					AddPrim(ACTIVE_ORDERING_TABLE->org + otz, gt4);
					pk = (u_char *)(start + sizeof(POLY_GT4));
				}
			} else {
				lf3 = (LINE_F4 *)pk;
				if (0 < RotNclip4(&vert[quad->v0], &vert[quad->v1],
				                  &vert[quad->v2], &vert[quad->v3],
				                  (long *)&lf3->x0, (long *)&lf3->x1, (long *)&lf3->x3, (long *)&lf3->x2, &p,
				                  &otz, &flag)) {
					setlen(lf3, 6);
					setcode(lf3, 0x4C);
					lf3->pad = 0x55555555;
					lf3->b0 = color;
					lf3->g0 = color;
					lf3->r0 = color;
					otz = otz >> 2;
					AddPrim(ACTIVE_ORDERING_TABLE->org + otz, lf3);
					lf2 = (LINE_F2 *)(pk + sizeof(LINE_F4));
					setLineF2(lf2);
					lf2->b0 = color;
					lf2->g0 = color;
					lf2->r0 = color;
					setXY2(lf2, lf3->x3, lf3->y3, lf3->x0, lf3->y0);
					AddPrim(ACTIVE_ORDERING_TABLE->org + otz, lf2);
					pk = (u_char *)lf2 + sizeof(LINE_F2);
				}
			}
			prim = (u_char *)((uint32_t)prim + 0x24);
		} else { /* a face the wire does not draw: step over it, the rest of the bone still shows */
			prim += 4 + prim[1] * 4;
		}
		if (next != NULL) {
			prim = next;
		}
	}
	GsSetWorkBase((PACKET *)pk);
}
#endif

void resetFlattenGlobal(void)
{
	int32_t i;

	TAMER_ENTITY.entity.flatSprite = -1;

	PARTNER_ENTITY.digimonEntity.entity.flatTimer = 0;
	PARTNER_ENTITY.digimonEntity.entity.flatSprite = -1;

	for (i = 0; i < 8; i++) {
		NPC_ENTITIES[i].digimonEntity.entity.flatTimer = 0;
		NPC_ENTITIES[i].digimonEntity.entity.flatSprite = -1;
	}
}

void loadDigimonTexture(int32_t digiType, char *path,
                        ModelComponent *component)
{
	void *buffer;
	char *p;
	char *file;
	int32_t sector;
	int32_t sectors;

	if (NULL == (p = strrchr(path, '\\'))) {
		p = path;
	} else {
		p++;
	}
	/* MOD (species): ALLTIM.TIM entry `type`, or the new species' texture in DIGI.DAT */
	getDigimonTextureRef(digiType, &file, &sector, &sectors);

	modSmoothMapReset(); /* MOD (imported field animation transitions): the first heap use of every model load */
	/* MOD (walk form): a swap stages the texture in the partner's buffer, which the model is read into next: the
	 * field's heap may not have 0x4800 bytes free */
	buffer = walkSwapping ? PARTNER_MODEL_BUFFER : malloc3(0x4800);

	readFileSectors(file, buffer, sector, sectors);
	/* MOD (departed partner): a textured face is see-through only where its colour has the top bit, so the spirit's
	 * palette (an NPC's: column 2 onwards) gets it on every colour but the transparent one (renderDigimon) */
	if ((component->clutPage & 0x3F) >= 2 && departedGhost(digiType) && (((uint32_t *)buffer)[1] & 8)) {
		uint16_t *c = (uint16_t *)buffer + 10;
		int32_t n = c[-2] * c[-1];

		for (; n > 0; n--, c++) {
			if (*c != 0) *c |= 0x8000;
		}
	}
	uploadModelTexture(buffer, component);

	if (!walkSwapping) {
		free3(buffer);
	}
}

void concatStrings(char *dst, char *src1, char *src2)
{
	while (*src1 != '\0') {
		*dst++ = *src1++;
	}

	while (*src2 != '\0') {
		*dst++ = *src2++;
	}

	*dst = '\0';
}

void handleNullModel(void)
{
}

void initializeModelComponents(void)
{
	ModelComponent t;
	int32_t i;

	t.useCount = 0;
	t.modelPtr = NULL;
	t.animTablePtr = NULL;
	t.mmdPtr = NULL;
	t.pixelPage = 0;
	t.clutPage = 0;
	t.pixelOffsetX = t.pixelOffsetY = 0;
	t.modelId = -1;
	t.digiType = -1;

	for (i = 0; i < 5; ++i) {
		NPC_MODELS[i] = t;
	}

	for (i = 0; i < 5; ++i) {
		NPC_MODEL_TAKEN[i] = 0;
	}

	for (i = 0; i < 16; ++i) {
		UNKNOWN_MODEL[i] = t;
	}

	for (i = 0; i < 16; ++i) {
		UNKNOWN_MODEL_TAKEN[i] = 0;
	}
}

/*
 * MOD (species): the size and the contents of a type's MMD: CHDAT\MMDn\NAME.MMD
 * for the original models, a sector range of DIGI.DAT for new species.
 */
static int32_t getDigimonModelFileSize(int32_t type, char *path)
{
	char *file;
	int32_t sector;
	int32_t size;

	getDigimonModelRef(type, &file, &sector, &size);
	if (file != NULL) {
		return size;
	}
	return lookupFileSize(path);
}

static void readDigimonModel(int32_t type, char *path, void *buffer)
{
	char *file;
	int32_t sector;
	int32_t size;

	getDigimonModelRef(type, &file, &sector, &size);
	if (file != NULL) {
		readFileSectors(file, buffer, sector, (size + 0x7FF) >> 11);
	} else {
		readFile(path, buffer);
	}
}

/* No read of staged bytes survives this call. The TFS ring ends at the
 * staging start; pending CD/SPU sound transfers finish before reusing it. */
int32_t compactNpcModel(int32_t type, uint8_t *mmd, int32_t size);
extern int8_t GAME_STATE;
void modWalkStageSpoilt(void); /* MOD (walk form): the NPC stage is the walk stage */
__attribute__((noinline)) uint8_t *loadStagedNpcModel(int32_t type, char *path, int32_t size)
{
    uint8_t *stage = (uint8_t *)NPC_STAGE_ADDR;
    uint8_t *model;
    int32_t compact;
    while (isFileReadQueueBusy()) tickFileReadQueue(0);
    SpuIsTransferCompleted(1);
    modWalkStageSpoilt();
    readDigimonModel(type, path, stage);
    compact = compactNpcModel(type, stage, size);
    model = malloc3(compact);
    if (model != NULL) memcpy(model, stage, compact);
    return model;
}

/*
 * MOD (partners-npc-c): NPC characters that can also be the partner get a
 * partner-only model file: the partner needs some 45 animation slots, while
 * the NPC model has the few its scenes play and is loaded into the shared
 * NPC heap on the screens where the character appears (a grown file there
 * would take heap from the other NPCs). Partner loads (loadMMD and
 * loadMMDAsync with class 3: Continue, evolution, reincarnation, VS) read
 * these names instead; NPC loads keep PTR_DIGIMON_FILE_NAMES. A name whose
 * FILE_OFFSET_TABLE entry has no sector (the file was not added to the disc)
 * falls back to the NPC model.
 */
typedef struct {
	int16_t type;
	char name[6];
} PartnerModelFile;

static PartnerModelFile PARTNER_MODEL_FILES[] = {
	{ DIGIMON_MACHINEDRAMON, "MUGP" }, /* MOD (machinedramon) */
	{ DIGIMON_JIJIMON, "JIJP" },       /* MOD (jijimon) */
	{ DIGIMON_ANALOGMAN, "ANLP" },     /* MOD (analogman) */
	{ -1, "" },
};

static char *getPartnerModelName(int32_t type)
{
	PartnerModelFile *p;
	FileEntry *f;
	char file[16];

	for (p = PARTNER_MODEL_FILES; p->type >= 0; p++) {
		if (p->type != type) {
			continue;
		}
		concatStrings(file, p->name, MAIN_D_801340E4);
        f = findFileEntry(file);
        if (f && f->sector) return p->name;
	}
	return getDigimonModelName(type); /* MOD (integration): species names */
}

/* The same partner setup for a direct load and an asynchronous apply. */
static __attribute__((noinline)) ModelComponent *initializePartnerModel(void)
{
	ModelComponent *m = &PARTNER_MODEL;
	invalidateColdAnimation();
	MOD_PARTNER_SHOWN = 0; /* MOD (walk form): the buffer takes the model it is asked for */
	m->pixelPage = 0x15;
	m->clutPage = 0x7A01;
	m->pixelOffsetX = 0;
	m->pixelOffsetY = 0x80;
	m->modelId = 0;
	m->mmdPtr = PARTNER_MODEL_BUFFER;
	return m;
}

ModelComponent *loadMMD(int32_t digiType, int32_t modelType)
{
	ModelComponent *m;
	char path[32];
	char *name;
	int32_t i;
	int32_t slot;
	int32_t k;

	m = NULL;
	if (modelType == 1) {
		return m;
	}
	if (!isValidDigimonType(digiType)) { /* MOD (species): was digiType < 0 || >= 0xB4 */
		return 0;
	}
	if (modelType == 0) {
		slot = -1;
		for (m = NPC_MODELS, i = 0; i < 5; m++, i++) {
			if (m->useCount == 0) {
				slot = i;
			} else if (m->digiType == digiType) {
				break;
			}
		}
		if (i == 5) {
			if (slot == -1) {
				return 0;
			}
			m = &NPC_MODELS[slot];
			m->digiType = digiType;
		}
		++m->useCount;
		if (m->useCount != 1) {
			return m;
		}
		k = 0;
		while (NPC_MODEL_TAKEN[k] != 0 && k < 5) {
			++k;
		}
		if (k == 5) {
			return 0;
		}
		NPC_MODEL_TAKEN[k] = 1;
		m->pixelPage = k / 2 + 0x16;
		m->clutPage = ((((k << 4) + 0x20) >> 4) & 0x3F) | 0x7A00;
		m->pixelOffsetX = 0;
		m->pixelOffsetY = (k % 2) << 7;
		m->modelId = k;
		name = getDigimonModelName(digiType);
		loadDigimonTexture(digiType, name, m);
		concatStrings(path, MAIN_D_8011D484, name);
		concatStrings(path, path, MAIN_D_801340E4);
		path[9] = digiType / 30 + '0';
        {
            int32_t size = getDigimonModelFileSize(digiType, path);
            if (GAME_STATE == 0 && size > 0 && ((size + 0x7FF) & ~0x7FF) <= NPC_STAGE_MAX) {
                m->mmdPtr = loadStagedNpcModel(digiType, path, size);
            } else {
                m->mmdPtr = malloc3((size + 0x7FF) & ~0x7FF);
                if (m->mmdPtr != NULL) {
                    readDigimonModel(digiType, path, m->mmdPtr);
                    m->mmdPtr = trimNpcModel(digiType, m->mmdPtr, size);
                }
            }
            if (m->mmdPtr == NULL) { handleNullModel(); return NULL; }
        }
		m->modelPtr = (TMDModel *)((char *)m->mmdPtr + ((long *)m->mmdPtr)[0]);
		m->animTablePtr = (long *)((char *)m->mmdPtr + ((long *)m->mmdPtr)[1]);
		GsMapModelingData((u_long *)&m->modelPtr->flags);
		updateTMDTextureData((char *)m->modelPtr, m->pixelPage, m->pixelOffsetX, m->pixelOffsetY,
		                     m->clutPage - 0x7A00);
		return m;
	}
	if (modelType == 2) {
		m = &TAMER_MODEL;
		m->pixelPage = 0x15;
		m->clutPage = 0x7A00;
		m->pixelOffsetX = 0;
		m->pixelOffsetY = 0;
		m->modelId = 0;
		m->mmdPtr = TAMER_MODEL_BUFFER;
	} else if (modelType == 3) {
		m = initializePartnerModel();
	} else {
		return 0;
	}
	/* MOD (tamer looks): a chosen look brings its own texture and model */
	if (modelType != 2 || digiType != 0 || !modLoadTamerLook(m)) {
		/* MOD (partners-npc-c): the partner may have its own file */
		name = (modelType == 3) ? getPartnerModelName(digiType) : getDigimonModelName(digiType);
		loadDigimonTexture(digiType, name, m);
		concatStrings(path, MAIN_D_8011D484, name);
		concatStrings(path, path, MAIN_D_801340E4);
		path[9] = digiType / 30 + '0';
		if (modelType == 3 && getDigimonModelFileSize(digiType, path) > PARTNER_MMD_MAX) {
			return 0; /* MOD (scale): never past PARTNER_MODEL_BUFFER (isPartnerModelFit) */
		}
		readDigimonModel(digiType, path, m->mmdPtr);
	}
	m->modelPtr = (TMDModel *)((char *)m->mmdPtr + ((long *)m->mmdPtr)[0]);
	m->animTablePtr = (long *)((char *)m->mmdPtr + ((long *)m->mmdPtr)[1]);
	GsMapModelingData((u_long *)&m->modelPtr->flags);
	updateTMDTextureData((char *)m->modelPtr, m->pixelPage, m->pixelOffsetX, m->pixelOffsetY,
	                     m->clutPage - 0x7A00);
	return m;
}

/*
 * MOD (walk form): WALK AS ROOKIE. In the field the partner's buffer holds its Rookie's model and texture; the
 * entity keeps its own type. The swap reads the other model into the same buffer (the texture staged in it first:
 * no heap), links the bones again without a new object, and puts the partner back where it stood, in the same
 * motion. Anything that needs the real model (an overlay: battle, training, shops; the status page; a technique's
 * motion) asks modWalkReal first; the field takes the Rookie again when the tamer walks free (modWalkTick) or at the
 * next screen (modWalkScreen). With the option off nothing here runs a swap: MOD_PARTNER_SHOWN stays 0.
 */
#include <dw/level.h>
#include <dw/mod_options.h>
#include <dw/tfs_stream.h>
#include "walk_rookie.inc"
extern int32_t IS_IN_MENU;
extern int32_t IS_SCRIPT_PAUSED;
extern int8_t PARTNER_STATE;
extern int8_t TAMER_STATE;
extern int16_t MOD_WALK_SWAP_VBLANKS;	/* the last swap's length in vertical blanks (measuring); mod_species.c */
static int8_t walkHold __attribute__((section(".bss.walk")));	/* the real model stays until the next screen */
static int32_t walkKey = -1;	/* the partner type and options walkWant answered for */
static int16_t walkWant __attribute__((section(".bss.walk")));
/* the punishment forms and their only descendants keep their own model (tools/walk_rookie.py EXCEPTIONS) */
static const uint8_t WALK_OWN[] = { 11, 39, 53, 28, 14, 120, 56 };

int32_t modShownType(Entity *e)
{
	return (e == &PARTNER_ENTITY.digimonEntity.entity && MOD_PARTNER_SHOWN > 0) ? MOD_PARTNER_SHOWN : e->type;
}

static int32_t walkOwn(int32_t type)
{
	int32_t i;

	for (i = 0; i < (int32_t)sizeof(WALK_OWN); i++) {
		if (WALK_OWN[i] == type) {
			return 1;
		}
	}
	return 0;
}

/* NEW DIGIMON off: the first parent of the original rows that leads down to a Rookie */
static int32_t walkDown(int32_t type, int32_t depth)
{
	int32_t i;
	int32_t r;

	if (type < 1 || type >= NUM_EVOLVING_DIGIMON || depth > 3 || walkOwn(type)) {
		return 0;
	}
	if (DIGI_PARA(type).level == LEVEL_ROOKIE) {
		return depth ? type : 0;
	}
	for (i = 0; i < 5; i++) {
		if ((r = walkDown(EVOLUTION_PATHS[type - 1].from[i], depth + 1)) != 0) {
			return r;
		}
	}
	return 0;
}

/* the species the partner walks as (0: its own) */
static int32_t walkRookieOf(int32_t type)
{
	int32_t r;

	if (!MOD_OPT_WALK_ROOKIE || walkOwn(type)) {
		return 0;
	}
	if (MOD_OPT_NEW_DIGIMON) {
		r = (type > 0 && type < WALK_ROOKIE_TYPES) ? WALK_ROOKIE_INDEX[type] : 0;
		r = r ? WALK_ROOKIES[r - 1] : 0;
	} else {
		r = walkDown(type, 0);
	}
	if (r <= 0 || r == type || !isValidDigimonType(r) || !isPartnerModelFit(r) || DIGI_PARA(r).boneCount > 34) {
		return 0;
	}
	return r;
}

/* the partner stays where it stood, in the motion it was in, now linked to the model in its buffer */
static void walkRelink(int32_t shown, VECTOR *loc, SVECTOR *rot, int32_t anim)
{
	Entity *e = &PARTNER_ENTITY.digimonEntity.entity;
	PositionData *pos = e->posData;
	int32_t real = e->type;

	MOD_PARTNER_SHOWN = shown == real ? 0 : shown;
	walkSwapping = 1;
	initializeDigimonObject(real, 1, NULL);
	walkSwapping = 0;
	pos->location = *loc;
	pos->rotation = *rot;
	startAnimation(e, anim);
	if (e->anim.animId != anim) {
		startAnimation(e, 0);
	}
	setupEntityMatrix(1);
}

/* the partner's buffer takes `shown`'s model, read now (0: not done) */
static int32_t walkLoad(int32_t shown)
{
	Entity *e = &PARTNER_ENTITY.digimonEntity.entity;
	PositionData *pos = e->posData;
	int32_t anim = e->anim.animId;
	int32_t t1 = VSync(-1);
	int32_t t0;
	VECTOR loc;
	SVECTOR rot;

	if (pos == NULL || !isValidDigimonType(e->type) || !isPartnerModelFit(shown)) {
		return 0;
	}
	while (isFileReadQueueBusy()) {
		tickFileReadQueue(0);
	}
	loc = pos->location;
	rot = pos->rotation;
	tfsStreamWaitIdle();
	walkSwapping = 1;
	t0 = loadMMD(shown, 3) != NULL;
	walkSwapping = 0;
	if (t0) {
		walkRelink(shown, &loc, &rot, anim);
	}
	MOD_WALK_SWAP_VBLANKS = VSync(-1) - t1;
	return t0;
}

/*
 * MOD (walk form, the change of form): the other model is read ahead, in the background, into the world scratch
 * (WALK_STAGE: its MMD, then its texture), so a change takes no reading: while the partner walks as the Rookie its own
 * model waits there for the next battle, and after a battle the Rookie is read while the field runs. A change copies
 * it into the partner's buffer at the peak of a short effect (walkFx). Whatever writes the scratch (an NPC's model, a
 * sound bank, an overlay) spoils it: the sum is checked before every use, and a spoilt or missing stage falls back to
 * the direct read (walkLoad). Reads are queued only when the queue, the background stream and the sound transfers are
 * idle, so queueing never waits.
 */
#include <dw/graphics.h>
#include <dw/mod_wide.h>
void renderFXParticle(SVECTOR *pos, int32_t size, RGB8 *color);	/* map.c */
#define WALK_STAGE	((uint8_t *)WORLD_SCRATCH_START)
#define WALK_STAGE_END	((uint8_t *)OVL_MENU_BASE)
#define WALK_TIM_SIZE	0x4800
int32_t isFileReadQueueIdle(void);
int32_t modFieldMusicPending(void);	/* sound_async.c */
extern int8_t MOD_BTL_PRELOAD;		/* btl.c */
extern int8_t MOD_BTL_PRELOAD_BLOCKED;
typedef struct {
	int16_t type;		/* the species read or being read */
	int8_t state;		/* 0 nothing, 1 being read, 2 ready, 3 this type cannot be staged */
	uint8_t reading[2];
	uint8_t check;
	int32_t size;
	uint32_t sum;
	uint8_t *tim;
} WalkStage;
static WalkStage walkStage __attribute__((section(".bss.walk")));

static uint32_t walkSum(void)
{
	uint32_t *p = (uint32_t *)WALK_STAGE;
	uint32_t *end = (uint32_t *)(walkStage.tim + WALK_TIM_SIZE);
	uint32_t s = 0;

	for (; p < end; p += 2) {
		s = (s << 1 | s >> 31) + *p;
	}
	return s;
}

/* no read of the stage is left in flight */
void modWalkDrain(void)
{
	while (walkStage.state == 1 && (walkStage.reading[0] || walkStage.reading[1])) {
		tickFileReadQueue(0);
	}
}

static void walkStageDrop(void)
{
	modWalkDrain();
	walkStage.state = 0;
}

void modWalkStageSpoilt(void)
{
	walkStage.state = 0;
}

static int32_t walkStageReady(int32_t type)
{
	if (walkStage.state == 1 && !walkStage.reading[0] && !walkStage.reading[1]) {
		walkStage.sum = walkSum();
		walkStage.state = 2;
	}
	return walkStage.state == 2 && walkStage.type == type;
}

/* 1: the read is queued (or under way), 0: not now, -1: this type is read directly */
static int32_t walkStageStart(int32_t type)
{
	char path[32];
	char *name;
	char *file;
	char *tim;
	int32_t sector;
	int32_t size;
	int32_t timSector;
	int32_t timSectors;
	int32_t r;

	if (walkStage.type == type && walkStage.state == 3) {
		return -1;
	}
	if (walkStage.state == 1) {
		return walkStage.type == type;
	}
	if (!isFileReadQueueIdle() || tfsStreamBusy() || modFieldMusicPending() || !SpuIsTransferCompleted(SPU_TRANSFER_PEEK)) {
		return 0;
	}
	walkStage.type = type;
	walkStage.state = 3;
	if (!isValidDigimonType(type) || !isPartnerModelFit(type)) {
		return -1;
	}
	name = getPartnerModelName(type);
	concatStrings(path, MAIN_D_8011D484, name);
	concatStrings(path, path, MAIN_D_801340E4);
	path[9] = type / 30 + '0';
	getDigimonModelRef(type, &file, &sector, &size);
	if (file == NULL) {
		size = lookupFileSize(path);
	}
	getDigimonTextureRef(type, &tim, &timSector, &timSectors);
	walkStage.size = size;
	walkStage.tim = WALK_STAGE + ((size + 0x7FF) & ~0x7FF);
	if (size <= 0 || timSectors << 11 > WALK_TIM_SIZE || walkStage.tim + WALK_TIM_SIZE > WALK_STAGE_END) {
		return -1;
	}
	walkStage.state = 1;
	walkStage.reading[1] = 0;
	r = addFileReadRequestSection(tim, walkStage.tim, timSector, timSectors, &walkStage.reading[0], 0, 0);
	if (r >= 0) {
		if (file != NULL) {
			r = addFileReadRequestSection(file, WALK_STAGE, sector, (size + 0x7FF) >> 11, &walkStage.reading[1], 0, 0);
		} else {
			r = addFileReadRequestLookup(path, WALK_STAGE, &walkStage.reading[1], 0, 0);
		}
	}
	if (r < 0) {
		modWalkDrain();
		walkStage.state = 3;
		return -1;
	}
	return 1;
}

/* the partner's buffer takes `shown`'s model from the stage (0: the stage does not hold it, intact) */
static int32_t walkFromStage(int32_t shown)
{
	Entity *e = &PARTNER_ENTITY.digimonEntity.entity;
	PositionData *pos = e->posData;
	int32_t anim = e->anim.animId;
	int32_t t1 = VSync(-1);
	int32_t i;
	ModelComponent *m;
	VECTOR loc;
	SVECTOR rot;

	if (pos == NULL || !isValidDigimonType(e->type) || !walkStageReady(shown)) {
		return 0;
	}
	if (walkSum() != walkStage.sum) {
		walkStage.state = 0;
		return 0;
	}
	loc = pos->location;
	rot = pos->rotation;
	modSmoothMapReset();
	m = initializePartnerModel();
	uploadModelTexture(walkStage.tim, m);
	/* by words: memcpy is the BIOS's, a byte at a time from ROM (a whole model took 21 blanks) */
	for (i = 0; i < (walkStage.size + 3) >> 2; i++) {
		((uint32_t *)m->mmdPtr)[i] = ((uint32_t *)WALK_STAGE)[i];
	}
	m->modelPtr = (TMDModel *)((char *)m->mmdPtr + ((long *)m->mmdPtr)[0]);
	m->animTablePtr = (long *)((char *)m->mmdPtr + ((long *)m->mmdPtr)[1]);
	GsMapModelingData((u_long *)&m->modelPtr->flags);
	updateTMDTextureData((char *)m->modelPtr, m->pixelPage, m->pixelOffsetX, m->pixelOffsetY, m->clutPage - 0x7A00);
	walkRelink(shown, &loc, &rot, anim);
	MOD_WALK_SWAP_VBLANKS = VSync(-1) - t1;
	return 1;
}

/* from the stage (once its read has landed), else read now */
static int32_t walkSwapTo(int32_t shown)
{
	if (walkFromStage(shown)) {
		return 1;
	}
	modWalkDrain();
	return walkFromStage(shown) || walkLoad(shown);
}

static int32_t walkIsShown(int32_t type)
{
	return type == PARTNER_ENTITY.digimonEntity.entity.type ? MOD_PARTNER_SHOWN <= 0 : MOD_PARTNER_SHOWN == type;
}

/*
 * The effect (an object while it plays, WALK_FX_ID), a small evolution. Before the peak the body on screen turns
 * into the wire frame of the game's own evolution and stretches (to its own form) or is pressed down (to the Rookie)
 * while a ring of light closes on it and a pillar of light rises; the model changes at the peak, under the light;
 * then the new body comes out of the wire frame with a short pop of its size, the pillar thins away, a ring of light
 * leaves along the ground and another runs over the body, and the old body's pieces (taken from its mesh) fly off
 * turning, or fall into the Rookie. Gold to the partner's own form, blue to the Rookie. A short one (the new body out
 * of the wire frame, a ring, sparks) marks the changes around the menus. Its time is counted in vertical blanks, so
 * it plays the same at 20 and 60 frames a second; only the tick changes the model, the render passes only draw.
 */
#define WALK_FX_ID	0x81A
#define WALK_FX_FULL	1	/* after a battle: the partner back to its Rookie */
#define WALK_FX_BATTLE	2	/* a battle about to start: the Rookie back to its own form */
#define WALK_FX_SHORT	3	/* the menus */
#define WALK_FX_PEAK	8
#define WALK_FX_TAIL	14
#define WALK_FX_SHORT_TAIL	8
#define WALK_FX_BATTLE_PEAK	6	/* a battle is waiting: shorter */
#define WALK_FX_BATTLE_TAIL	8
#define WALK_FX_PEAK_OF(m)	((m) == WALK_FX_SHORT ? 0 : (m) == WALK_FX_BATTLE ? WALK_FX_BATTLE_PEAK : WALK_FX_PEAK)
#define WALK_FX_TAIL_OF(m)	((m) == WALK_FX_SHORT ? WALK_FX_SHORT_TAIL : (m) == WALK_FX_BATTLE ? WALK_FX_BATTLE_TAIL : WALK_FX_TAIL)
#define WALK_FX_CAP	75	/* a stage still not read by then: read directly */
#define WALK_SHARDS	40
typedef struct {
	int8_t mode;
	int8_t swapped;
	int8_t afterBattle;	/* the next change to the Rookie plays the whole effect */
	int8_t gate;		/* a battle is waiting on the effect */
	int16_t target;
	int16_t shards;
	int16_t height;
	int16_t gateWaits;
	int32_t up;		/* to the partner's own form */
	int32_t start;
	int32_t swapAt;
	SVECTOR centre;
	SVECTOR shard[WALK_SHARDS];	/* a point of the old mesh, world; pad: its seed */
} WalkFx;
static WalkFx walkFx __attribute__((section(".bss.walk")));
static void walkApply(int32_t async);

/* the partner's centre and height, from its bones */
static void walkFxMeasure(void)
{
	Entity *e = &PARTNER_ENTITY.digimonEntity.entity;
	PositionData *pd = e->posData;
	int32_t n = DIGI_PARA(modShownType(e)).boneCount;
	int32_t top = 0x7fff;
	int32_t b;
	int32_t y;
	MATRIX lw;

	for (b = 0; b < n; b++) {
		GsGetLw(&pd[b].posMatrix, &lw);
		if (lw.t[1] < top) {
			top = lw.t[1];
		}
	}
	y = pd->location.vy;
	top = (y - top) * 5 / 4;
	walkFx.height = top < 120 ? 120 : top > 900 ? 900 : top;
}

/* points of the mesh on screen now, in the world: the pieces start from them */
static void walkFxCapture(void)
{
	Entity *e = &PARTNER_ENTITY.digimonEntity.entity;
	PositionData *pd = e->posData;
	int32_t n = DIGI_PARA(modShownType(e)).boneCount;
	struct TMD_STRUCT *obj;
	SVECTOR *s = walkFx.shard;
	SVECTOR *v;
	MATRIX lw;
	int32_t k;
	int32_t g;

	walkFx.shards = 0;
	for (g = 0; g < WALK_SHARDS * 3 && walkFx.shards < WALK_SHARDS; g++) {
		obj = (struct TMD_STRUCT *)pd[g % n].obj.tmd;
		if (obj == NULL || (pd[g % n].obj.attribute & GsDOFF) || obj->vern < 1) {
			continue;
		}
		GsGetLw(pd[g % n].obj.coord2, &lw);
		v = (SVECTOR *)obj->vertop + (g * 37) % obj->vern;
		for (k = 0; k < 3; k++) {
			(&s->vx)[k] = ((lw.m[k][0] * v->vx + lw.m[k][1] * v->vy + lw.m[k][2] * v->vz) >> 12) + lw.t[k];
		}
		s->pad = g * 29;
		s++;
		walkFx.shards++;
	}
}

static void walkFxSwap(void)
{
	int32_t ok;

	if (walkFx.mode != WALK_FX_SHORT) {
		walkFxCapture();
	}
	ok = walkSwapTo(walkFx.target);
	if (!ok && walkFx.target != PARTNER_ENTITY.digimonEntity.entity.type) {
		walkWant = MOD_PARTNER_SHOWN; /* not again until the partner or the options change */
	}
	walkFxMeasure();
	walkFx.swapped = 1;
	walkFx.swapAt = VSync(-1);
}

static void walkFxEnd(void)
{
	if (walkFx.mode) {
		removeObject(WALK_FX_ID, 0);
		if (walkFx.mode == WALK_FX_FULL) {
			walkFx.afterBattle = 0;
		}
		walkFx.mode = 0;
	}
}

static void walkFxTick(int32_t id __attribute__((unused)))
{
	int32_t now = VSync(-1);
	int32_t r;

	if (walkFx.swapped) {
		if (now - walkFx.swapAt >= WALK_FX_TAIL_OF(walkFx.mode)) {
			walkFxEnd();
		}
		return;
	}
	r = walkStageReady(walkFx.target) ? 2 : walkStageStart(walkFx.target);
	if (now - walkFx.start < WALK_FX_PEAK_OF(walkFx.mode)) {
		return;
	}
	if (r == 2 || r < 0 || now - walkFx.start > WALK_FX_CAP) {
		walkFxSwap();
	}
}

/* how far the phase is, 0..4096: to the peak, then to the end */
static int32_t walkFxT(void)
{
	int32_t d = VSync(-1) - walkFx.start;
	int32_t n = WALK_FX_PEAK_OF(walkFx.mode);

	if (walkFx.swapped) {
		d = VSync(-1) - walkFx.swapAt;
		n = WALK_FX_TAIL_OF(walkFx.mode);
	}
	return d >= n ? 4096 : d < 0 ? 0 : d * 4096 / n;
}

/*
 * renderDigimon, the partner: the share of its faces drawn whole (16: all, as renderWireframed counts) and its size
 * (1/4096 an axis) while the effect plays. Before the peak the body goes to wire and is stretched or pressed; after
 * it the new one fills in and its size settles past 1.
 */
int32_t modWalkFxModel(VECTOR *sv)
{
	int32_t t;
	int32_t w;
	int32_t s;
	int32_t sy;
	int32_t a;
	int32_t b;

	if (!walkFx.mode || (!walkFx.swapped && walkFx.mode == WALK_FX_SHORT)) {
		return 16;
	}
	t = walkFxT();
	if (!walkFx.swapped) {
		w = 16 - (t * 18 >> 12);
		sy = 4096 + ((walkFx.up ? 560 : -1300) * t >> 12);
		s = 4096 - ((walkFx.up ? 420 : 500) * t >> 12);
	} else {
		a = walkFx.up ? 3000 : 5300;
		b = walkFx.up ? 4360 : 3880;
		s = t < 2048 ? a + ((b - a) * t >> 11) : b + ((4096 - b) * (t - 2048) >> 11);
		if (walkFx.mode == WALK_FX_SHORT) {
			s = (s + 4096) >> 1;
		}
		sy = s;
		w = t / 150;
	}
	sv->vx = sv->vx * s >> 12;
	sv->vy = sv->vy * sy >> 12;
	sv->vz = sv->vz * s >> 12;
	return w < 0 ? 0 : w > 16 ? 16 : w;
}

/* the light's colour at `lum`, `white` (0..83) towards white: gold to the own form, blue to the Rookie */
static uint32_t walkFxTint(int32_t lum, int32_t white)
{
	int32_t g;
	int32_t b;

	lum = lum < 0 ? 0 : lum > 255 ? 255 : lum;
	g = lum * (200 + white) >> 8;
	b = lum * (90 + white * 2) >> 8;
	g = g > 255 ? 255 : g;
	b = b > 255 ? 255 : b;
	return walkFx.up ? lum | g << 8 | b << 16 : b | g << 8 | lum << 16;
}

static void walkFxDot(int32_t x, int32_t y, int32_t z, int32_t size, uint32_t c)
{
	SVECTOR p;

	if (size > 0) {
		p.vx = x;
		p.vy = y;
		p.vz = z;
		renderFXParticle(&p, size, (RGB8 *)&c);
	}
}

/* light added to the picture: four corners, a colour each; z a depth as worldPosToScreenPos gives it (< 0: over all) */
static void walkFxQuad(DVECTOR *xy, uint32_t *c, int32_t z)
{
	POLY_GT4 *prim;
	uint32_t *q;
	int32_t i;

	if (z < 0) {
		z = 1;
	} else {
		z = (z >> 4) - 0x38;
		if (z <= 0x20 || z >= 0x1000) {
			return;
		}
	}
	if (!modPacketFits(sizeof(POLY_GT4))) {
		return;
	}
	prim = (POLY_GT4 *)GsGetWorkBase();
	q = (uint32_t *)&prim->r0;
	for (i = 0; i < 4; i++, q += 3) {
		q[0] = c[i];
		q[1] = *(uint32_t *)&xy[i];
		q[2] = 251 | 254 << 8;
	}
	SetPolyGT4(prim);
	SetSemiTrans(prim, 1);
	prim->tpage = GetTPage(0, 1, 896, 448);
	prim->clut = GetClut(256, 502);
	AddPrim(ACTIVE_ORDERING_TABLE->org + z, prim);
	GsSetWorkBase((PACKET *)(prim + 1));
}

/* a ring of light lying at height y round the partner: `col` at radius r, fading to nothing w further in */
static void walkFxRing(int32_t y, int32_t r, int32_t w, uint32_t col)
{
	SVECTOR p;
	DVECTOR xy[4];
	uint32_t c[4];
	int32_t i;
	int32_t k;
	int32_t z = 0;
	int32_t rr;

	c[0] = c[1] = col;
	c[2] = c[3] = 0;
	p.vy = y;
	for (i = 0; i <= 12; i++) {
		xy[0] = xy[1];
		xy[2] = xy[3];
		for (k = 0; k < 2; k++) {
			rr = r - k * w;
			rr = rr < 0 ? 0 : rr;
			p.vx = walkFx.centre.vx + (rr * rcos(i * 341) >> 12);
			p.vz = walkFx.centre.vz + (rr * rsin(i * 341) >> 12);
			z = worldPosToScreenPos(&p, &xy[1 + k * 2]);
		}
		if (i) {
			walkFxQuad(xy, c, z);
		}
	}
}

/* the pillar of light from the ground at the partner, `hw` wide each side at its foot, white inside */
static void walkFxBeam(int32_t foot, int32_t hw, int32_t lum)
{
	SVECTOR p;
	DVECTOR o[2];
	DVECTOR xy[4];
	uint32_t c[4];
	int32_t z;
	int32_t k;
	int32_t w;

	p.vx = walkFx.centre.vx;
	p.vz = walkFx.centre.vz;
	p.vy = foot - walkFx.height * 2;
	worldPosToScreenPos(&p, &o[1]);
	p.vy = foot;
	z = worldPosToScreenPos(&p, &o[0]);
	w = hw * (o[0].vy - o[1].vy) / (walkFx.height * 2);
	c[0] = c[2] = 0;
	c[1] = walkFxTint(lum, 10);
	for (k = 0; k < 4; k++) {
		if (k == 2) {
			w /= 3;
			c[1] = walkFxTint(lum, 83);
		}
		c[3] = (c[1] >> 2) & 0x3F3F3F;
		xy[1] = o[0];
		xy[3] = o[1];
		xy[0] = o[0];
		xy[2] = o[1];
		xy[0].vx += k & 1 ? w : -w;
		xy[2].vx += k & 1 ? w : -w;
		walkFxQuad(xy, c, z - walkFx.height);
	}
}

/* the old body's pieces at t: to the own form they fly off, turning and fading; to the Rookie they fall into it */
static void walkFxShards(int32_t t, int32_t e)
{
	SVECTOR *s = walkFx.shard;
	SVECTOR p;
	DVECTOR o[2];
	DVECTOR xy[4];
	uint32_t c[4];
	int32_t h = walkFx.height;
	int32_t i;
	int32_t k;
	int32_t z;
	int32_t f;
	int32_t a;
	int32_t rad;
	int32_t px;
	int32_t lum;

	if (!walkFx.up) {
		e = t * 3 / 2;
		e = e * e >> 12;
		if (e >= 4096) {
			return;
		}
	}
	p = walkFx.centre;
	worldPosToScreenPos(&p, &o[0]);
	p.vy -= h;
	worldPosToScreenPos(&p, &o[1]);
	px = o[0].vy - o[1].vy; /* the body's height in pixels */
	lum = walkFx.up ? 255 * (4096 - (t * t >> 12)) >> 12 : 150 + (105 * e >> 12);
	c[0] = walkFxTint(lum, 83);
	c[1] = c[2] = c[3] = walkFxTint(lum * 3 >> 2, 0);
	for (i = 0; i < walkFx.shards; i++, s++) {
		if (walkFx.up) {
			f = e * (56 + (s->pad & 63)) >> 5; /* 1.75 to 3.7 times as far from the centre */
			a = e * h >> 13;
		} else {
			f = -e;
			a = 0;
		}
		p.vx = s->vx + ((s->vx - walkFx.centre.vx) * f >> 12) + (a * rcos(s->pad << 4) >> 11);
		p.vy = s->vy + ((s->vy - walkFx.centre.vy) * f >> 12) - a;
		p.vz = s->vz + ((s->vz - walkFx.centre.vz) * f >> 12) + (a * rsin(s->pad << 4) >> 11);
		z = worldPosToScreenPos(&p, &o[0]);
		a = (s->pad << 4) + (s->pad & 1 ? t : -t);
		f = px * (4096 - (t >> 1)) >> 14;
		for (k = 0; k < 3; k++) {
			rad = 2 + (f * (3 + ((s->pad >> (k * 2)) & 3)) >> 3);
			xy[k].vx = o[0].vx + (rad * rcos(a + k * 1365) >> 12);
			xy[k].vy = o[0].vy + (rad * rsin(a + k * 1365) >> 12);
		}
		xy[3] = xy[2];
		walkFxQuad(xy, c, z);
	}
}

static void walkFxRender(int32_t id __attribute__((unused)))
{
	PositionData *pd = PARTNER_ENTITY.digimonEntity.entity.posData;
	int32_t shortFx = walkFx.mode == WALK_FX_SHORT;
	int32_t h = walkFx.height;
	int32_t r = h * 5 / 8;
	int32_t t = walkFxT();
	int32_t q = 4096 - t;
	int32_t e = 4096 - (q * q >> 12); /* fast, then slow */
	int32_t d = VSync(-1) - walkFx.swapAt;
	int32_t foot;
	int32_t cx;
	int32_t cz;
	int32_t i;
	int32_t a;
	int32_t rr;
	int32_t g;
	DVECTOR xy[4];
	uint32_t c[4];

	if (pd == NULL) {
		return;
	}
	cx = walkFx.centre.vx = pd->location.vx;
	cz = walkFx.centre.vz = pd->location.vz;
	foot = pd->location.vy;
	walkFx.centre.vy = foot - h / 2;
	if (!walkFx.swapped) {
		if (shortFx) {
			return;
		}
		/* gathering: the ring closes, the pillar rises, sparks turn in, the glow grows */
		walkFxRing(foot, r * (9200 - (6400 * t >> 12)) >> 12, r / 2, walkFxTint(70 + (185 * t >> 12), 20));
		walkFxBeam(foot, r * (1200 + t) >> 12, 230 * (t * t >> 12) >> 12);
		g = t * t >> 12;
		rr = r * (5800 - t) >> 12;
	} else {
		/* the peak: a pulse of light over the picture, the glow shrinks into the new body */
		if (!shortFx && (g = 4096 - t * 6) > 0) {
			for (i = 0; i < 4; i++) {
				xy[i].vx = i & 1 ? MOD_SCREEN_HALF : -MOD_SCREEN_HALF;
				xy[i].vy = i & 2 ? 120 : -120;
				c[i] = (30 * g >> 12) * 0x010101;
			}
			walkFxQuad(xy, c, -1);
		}
		g = 4096 - t * 5;
		rr = r * (2000 + (t * 7 >> 3)) >> 12;
		/* a ring leaves along the ground, another runs over the body */
		walkFxRing(foot, r * (2700 + (8600 * e >> 12)) >> 12, r * 2 / 3, walkFxTint(255 * q >> 12, 30));
		if (!shortFx) {
			walkFxRing(foot - (h * (walkFx.up ? e : q) >> 12), r * 7 / 8, r / 3, walkFxTint(210 * q >> 12, 60));
			walkFxBeam(foot, r * 5 * q >> 14, 230 * (q * q >> 12) >> 12);
			walkFxShards(t, e);
		}
	}
	if (g > 0) {
		walkFxDot(cx, walkFx.centre.vy, cz, (h * 3 / 4) * g >> 12, walkFxTint(255 * g >> 12, 60));
	}
	for (i = 0; i < 8; i++) {
		a = i * 512 + d * 90;
		walkFxDot(cx + (rr * rcos(a) >> 12), foot - (i * h / 8 + d * h / 7) % (h * 5 / 4), cz + (rr * rsin(a) >> 12),
			  (h / 16 + (i % 3) * h / 32) * (walkFx.swapped ? q : 4096) >> 12, walkFxTint(230, i & 1 ? 83 : 0));
	}
}

static void walkFxCancel(void)
{
	walkFx.gate = 0;
	walkFxEnd();
}

/* 1: the effect is playing (the change happens at its peak) */
static int32_t walkFxStart(int32_t mode, int32_t target)
{
	walkFxCancel();
	if (PARTNER_ENTITY.digimonEntity.entity.posData == NULL) {
		return 0;
	}
	walkFx.mode = mode;
	walkFx.target = target;
	walkFx.start = VSync(-1);
	walkFx.swapAt = walkFx.start;
	walkFx.swapped = walkIsShown(target);
	walkFx.shards = 0;
	walkFx.up = target == PARTNER_ENTITY.digimonEntity.entity.type;
	walkFxMeasure();
	if (!addObject(WALK_FX_ID, 0, walkFxTick, walkFxRender)) {
		walkFx.mode = 0;
		return 0;
	}
	return 1;
}

void modWalkReal(int32_t hold)
{
	int32_t real = PARTNER_ENTITY.digimonEntity.entity.type;

	if (hold) {
		walkHold = 1;
	}
	walkFxCancel();
	if (MOD_PARTNER_SHOWN > 0) {
		walkSwapTo(real);
		if (!hold) {
			walkFxStart(WALK_FX_SHORT, real); /* the status page */
		}
	}
	modWalkDrain(); /* an overlay may be read over the stage */
}

/* loadBattleData: the battle has the partner's own model whatever started it, and the stage will be written over */
void modWalkBattle(void)
{
	walkFxCancel();
	if (MOD_PARTNER_SHOWN > 0) {
		walkSwapTo(PARTNER_ENTITY.digimonEntity.entity.type);
	}
	walkStageDrop();
	walkFx.afterBattle = 1;
}

/*
 * SCRIPT_OP_START_BATTLE: 1 while the battle has to wait. The partner walking as its Rookie changes back in the field,
 * with the effect, before the battle starts; the battle never sees the Rookie nor the effect. Nothing waits when the
 * partner shows its own model (the option off, a Rookie, the exceptions).
 */
int32_t modWalkBattleGate(void)
{
	if (walkFx.gate) {
		if (walkFx.mode == WALK_FX_BATTLE && ++walkFx.gateWaits < 150 && VSync(-1) - walkFx.start < 240) {
			return 1;
		}
		walkFxCancel();
		return 0;
	}
	walkFxCancel();
	/* following, or held still by the script that starts the battle (11, 12; 10 a condition bubble) */
	if (MOD_PARTNER_SHOWN <= 0 || GAME_STATE != 0 || (PARTNER_STATE != 1 && (PARTNER_STATE < 10 || PARTNER_STATE > 12))) {
		return 0;
	}
	if (!walkFxStart(WALK_FX_BATTLE, PARTNER_ENTITY.digimonEntity.entity.type)) {
		return 0;
	}
	walkFx.gate = 1;
	walkFx.gateWaits = 0;
	return 1;
}

/* the real model is staged ahead while the partner walks as its Rookie (after the quick battle read ahead) */
static void walkPrefetch(void)
{
	int32_t real = PARTNER_ENTITY.digimonEntity.entity.type;

	if (MOD_PARTNER_SHOWN <= 0 || (MOD_OPT_QUICK_BATTLE && MOD_BTL_PRELOAD != 2 && !MOD_BTL_PRELOAD_BLOCKED)) {
		return;
	}
	if (walkStageReady(real)) {
		if ((++walkStage.check & 63) == 0 && walkSum() != walkStage.sum) {
			walkStage.state = 0;
		}
		return;
	}
	walkStageStart(real);
}

/* async: the field runs, the change plays the effect when the other model is staged; else it is read now */
static void walkApply(int32_t async)
{
	int32_t type = PARTNER_ENTITY.digimonEntity.entity.type;
	int32_t key = type | MOD_OPT_WALK_ROOKIE << 16 | MOD_OPT_NEW_DIGIMON << 17;
	int32_t target;

	if (walkHold || GAME_STATE != 0) {
		return;
	}
	if (key != walkKey) {
		walkKey = key;
		walkWant = walkRookieOf(type);
	}
	target = walkWant ? walkWant : type;
	if (walkWant == MOD_PARTNER_SHOWN) {
		if (async && !walkFx.mode) {
			walkPrefetch();
		}
		return;
	}
	if (!async) {
		walkFxCancel();
		if (!walkLoad(target)) {
			walkWant = MOD_PARTNER_SHOWN; /* not again until the partner or the options change */
		}
		return;
	}
	if (walkFx.mode) {
		if (VSync(-1) - walkFx.start < 300) {
			return;
		}
		walkFxCancel(); /* its object went with the others */
	}
	if (walkStageReady(target) || walkStageStart(target) < 0) {
		walkFxStart(walkFx.afterBattle && walkWant ? WALK_FX_FULL : WALK_FX_SHORT, target);
	}
}

void modWalkTick(void)
{
	if (IS_IN_MENU || PARTNER_STATE != 1 || TAMER_STATE != 0 || IS_SCRIPT_PAUSED != 1 || tfsStreamBusy()) {
		return;
	}
	walkApply(1);
}

void modWalkScreen(int32_t apply)
{
	if (!apply) {
		walkHold = 0;
		walkFx.afterBattle = 0;
		walkFxCancel();
		modWalkDrain();
	} else {
		walkApply(0);
	}
}

/* MOD (tamer looks): the tamer on screen takes the chosen look. Same skeleton and animation slots: only its objects are linked again. */
void lookTamerRelook(void)
{
	Entity *entity = &TAMER_ENTITY.entity;
	PositionData *pos = entity->posData;
	SkeletonBone *bone = getDigimonSkeleton(0);
	int32_t i;

	loadMMD(0, 2);
	entity->animPtr = TAMER_MODEL.animTablePtr;
	for (i = 0; i < DIGI_PARA(0).boneCount; ++pos, ++bone, ++i) {
		if (bone->objIndex != -1) {
			GsLinkObject4((u_long)TAMER_MODEL.modelPtr->obj, &pos->obj, bone->objIndex);
		}
	}
	startAnimation(entity, 0);
}

void unloadModel(int32_t digiType, int32_t modelType)
{
	int32_t i;
	int32_t j;
	ModelComponent *m;

	if (modelType == 0) {
		for (m = NPC_MODELS, i = 0; i < 5; ++m, ++i) {
			if (m->digiType == digiType) {
				break;
			}
		}
		if (i != 5) {
			--m->useCount;
			if (m->useCount == 0) {
				m->digiType = -1;
				if (m->mmdPtr != NULL) {
					free3(m->mmdPtr);
				}
				m->modelPtr = NULL;
				m->animTablePtr = NULL;
				m->mmdPtr = NULL;
				if (m->modelId != -1) {
					NPC_MODEL_TAKEN[m->modelId] = 0;
				}
				m->modelId = -1;
			}
		}
	} else if (modelType == 1) {
		for (m = UNKNOWN_MODEL, j = 0; j < 16; ++m, ++j) {
			if (m->useCount == digiType) {
				break;
			}
		}
		if (j != 16) {
			m->useCount = 0;
			if (m->modelId != -1) {
				UNKNOWN_MODEL_TAKEN[m->modelId] = 0;
			}
			m->modelId = -1;
		}
	}
}

ModelComponent *getEntityModelComponent(int32_t instance, int32_t type)
{
	ModelComponent *p;
	int32_t i;

	if (type == 2) {
		p = &TAMER_MODEL;
	} else if (type == 3) {
		p = &PARTNER_MODEL;
	} else if (type == 0) {
		if ((instance < 0) || (instance >= NUM_DIGIMON)) {
			return NULL;
		}
		for (p = NPC_MODELS, i = 0; i < 5; p++, i++) {
			if (p->digiType == instance) {
				break;
			}
		}
		if (i == 5) {
			return NULL;
		}
		if (p->useCount == 0) {
			return NULL;
		}
	} else if (type == 1) {
		if ((instance < 0) || (instance >= 0x96)) {
			return NULL;
		}
		p = &UNKNOWN_MODEL[instance];
		if (p->useCount == 0) {
			return NULL;
		}
	}

	return p;
}

int32_t getEntityType(Entity *entity)
{
	int32_t i;

	for (i = 0; i < 10; i++) {
		if (ENTITY_TABLE[i] == entity) {
			break;
		}
	}
	switch (i) {
	case 0:
		return 2;
	case 1:
		return 3;
	case 10:
		return -1;
	default:
		return 0;
	}
}

void uploadModelTexture(void *textureData, ModelComponent *component)
{
	GsIMAGE img;
	RECT rect;

	GsGetTimInfo((unsigned long *)textureData + 1, &img);

	img.px = ((component->pixelPage % 16) << 6) + component->pixelOffsetX;
	img.py = ((component->pixelPage / 16) << 8) + component->pixelOffsetY;
	img.cx = (component->clutPage & 0x3f) << 4;
	img.cy = component->clutPage >> 6;

	setRECT(&rect, img.px, img.py, img.pw, img.ph);
	LoadImage(&rect, img.pixel);

	if ((img.pmode >> 3) & 1) {
		setRECT(&rect, img.cx, img.cy, img.cw, img.ch);
		LoadImage(&rect, img.clut);
	}
	loadFlatSprite(textureData, component); /* MOD (flat sprites) */

	DrawSync(0);
}

int32_t loadMMDAsync(int32_t digimonType, int32_t entityType, int32_t buffer,
                     EvoModelData *modelData, uint8_t *readComplete)
{
	ModelComponent *m;
	char path[32];
	char *name;
	int32_t i;
	int32_t slot;
	char *tim;
	char *file;
	int32_t sector;
	int32_t size;

	if (!isValidDigimonType(digimonType)) { /* MOD (species) */
		return 0;
	}
	if (entityType == 0) {
		slot = -1;
		for (m = NPC_MODELS, i = 0; i < 5; m++, i++) {
			if (m->useCount == 0) {
				slot = i;
			} else if (m->digiType == digimonType) {
				break;
			}
		}
		if (i == 5) {
			if (slot == -1) {
				return 0;
			}
			m = &NPC_MODELS[slot];
			m->digiType = digimonType;
		}
		++m->useCount;
		if (m->useCount != 1) {
			return 0;
		}
	} else if (entityType == 2) {
		m = &TAMER_MODEL;
	} else if (entityType == 3) {
		invalidateColdAnimation();
		m = &PARTNER_MODEL;
	} else {
		return 0;
	}
	/* MOD (partners-npc-c): the partner may have its own file */
	name = (entityType == 3) ? getPartnerModelName(digimonType) : getDigimonModelName(digimonType);
	if ((buffer & 3L) != 0) {
		buffer += 4 - (buffer & 3);
	}
	/* MOD (species): the texture and the model of a new species are in DIGI.DAT */
	getDigimonTextureRef(digimonType, &tim, &sector, &size);
	readFileSectors(tim, (void *)buffer, sector, size);
	modelData->imagePtr = (uint8_t *)buffer;
	modelData->imageSize = 0x4800;
	buffer += modelData->imageSize;
	concatStrings(path, MAIN_D_8011D484, name);
	concatStrings(path, path, MAIN_D_801340E4);
	path[9] = digimonType / 30 + '0';
	if ((buffer & 3L) != 0) {
		buffer += 4 - (buffer & 3);
	}
	getDigimonModelRef(digimonType, &file, &sector, &size);
	if (entityType == 3 && !isPartnerModelFit(digimonType)) {
		/*
		 * MOD (scale): a model bigger than PARTNER_MODEL_BUFFER is not read
		 * (applyMMD does not copy it): the load completes at once and the
		 * partner keeps its old model, instead of overwriting what follows
		 * the buffer.
		 */
		modelData->modelPtr = (uint8_t *)buffer;
		modelData->modelSize = PARTNER_MMD_MAX + 1;
		*readComplete = 1;
		return buffer;
	}
	if (file != NULL) {
		addFileReadRequestSection(file, (uint8_t *)buffer, sector, (size + 0x7FF) >> 11, readComplete, 0, 0);
	} else if (name != getDigimonModelName(digimonType)) {
		/*
		 * MOD (partners-npc-c): a partner-only file is found through
		 * FILE_OFFSET_TABLE, like readFile does: the request by path searches
		 * the ISO directory "CHDAT\MMDn\", and the added files are in the root.
		 */
		addFileReadRequestLookup(path, (uint8_t *)buffer, readComplete, 0, 0);
		size = lookupFileSize(path);
	} else {
		addFileReadRequestPath(path, (uint8_t *)buffer, readComplete, 0, 0);
		size = lookupFileSize(path);
	}
	modelData->modelPtr = (uint8_t *)buffer;
	modelData->modelSize = size;
	buffer += modelData->modelSize;
	return buffer;
}

ModelComponent *applyMMD(int32_t digimonType, int32_t entityType,
                         EvoModelData *modelData)
{
	ModelComponent *m;
	char path[32];
	char *name;
	int32_t i;
	GsIMAGE img;
	RECT rect;
	int32_t k;

	if (!isValidDigimonType(digimonType)) { /* MOD (species) */
		return 0;
	}
	if (entityType == 0) {
		for (m = NPC_MODELS, i = 0; i < 5; m++, i++) {
			if (m->digiType == digimonType) {
				break;
			}
		}
		if (i == 5) {
			return 0;
		}
		k = 0;
		while (NPC_MODEL_TAKEN[k] != 0 && k < 5) {
			++k;
		}
		if (k == 5) {
			return 0;
		}
		NPC_MODEL_TAKEN[k] = 1;
		m->pixelPage = k / 2 + 0x16;
		m->clutPage = ((((k << 4) + 0x20) >> 4) & 0x3F) | 0x7A00;
		m->pixelOffsetX = 0;
		m->pixelOffsetY = (k % 2) << 7;
		m->modelId = k;
		name = getDigimonModelName(digimonType);
		loadDigimonTexture(digimonType, name, m);
		concatStrings(path, MAIN_D_8011D46C, name);
		concatStrings(path, path, MAIN_D_801340EC);
		path[9] = digimonType / 30 + '0';
		m->modelPtr = malloc3(((int32_t)lookupFileSize(path) + 0x7FF) & ~0x7FF);
		readFile(path, m->modelPtr);
		GsMapModelingData((u_long *)&m->modelPtr->flags);
		updateTMDTextureData((char *)m->modelPtr, m->pixelPage, m->pixelOffsetX, m->pixelOffsetY,
		                     m->clutPage - 0x7A00);
		concatStrings(path, MAIN_D_8011D478, name);
		concatStrings(path, path, MAIN_D_801340F4);
		path[9] = digimonType / 30 + '0';
		m->animTablePtr = malloc3(((int32_t)lookupFileSize(path) + 0x7FF) & ~0x7FF);
		readFile(path, m->animTablePtr);
		return m;
	}
	if (entityType == 2) {
	} else if (entityType == 3) {
		m = initializePartnerModel();
		m->useCount = 0;
	} else {
		return 0;
	}
	name = getDigimonModelName(digimonType);
	++m->useCount;
	if (m->useCount != 1) {
		return m;
	}
	if (entityType == 3 && modelData->modelSize > PARTNER_MMD_MAX) {
		return 0; /* MOD (scale): see loadMMDAsync */
	}
	GsGetTimInfo((unsigned long *)modelData->imagePtr + 1, &img);
	img.px = ((m->pixelPage % 16) << 6) + m->pixelOffsetX;
	img.py = ((m->pixelPage / 16) << 8) + m->pixelOffsetY;
	img.cx = (m->clutPage & 0x3f) << 4;
	img.cy = m->clutPage >> 6;
	setRECT(&rect, img.px, img.py, img.pw, img.ph);
	LoadImage(&rect, img.pixel);
	if ((img.pmode >> 3) & 1) {
		setRECT(&rect, img.cx, img.cy, img.cw, img.ch);
		LoadImage(&rect, img.clut);
	}
	loadFlatSprite(modelData->imagePtr, m); /* MOD (flat sprites): evolution and Continue upload here too */
	memcpy(m->mmdPtr, modelData->modelPtr, modelData->modelSize);
	m->modelPtr = (TMDModel *)((char *)m->mmdPtr + ((long *)m->mmdPtr)[0]);
	m->animTablePtr = (long *)((char *)m->mmdPtr + ((long *)m->mmdPtr)[1]);
	GsMapModelingData((u_long *)&m->modelPtr->flags);
	updateTMDTextureData((char *)m->modelPtr, m->pixelPage, m->pixelOffsetX, m->pixelOffsetY,
	                     m->clutPage - 0x7A00);
	return m;
}
