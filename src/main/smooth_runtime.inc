/* Included by model.c. Only draw matrices are temporarily changed: source SRT,
 * momentum, navigation, events, animation timing and texture moves stay native. */
#include "smooth_math.h"
extern int32_t MOD_FPS_TICKS, MOD_RENDER_ALPHA, IS_IN_MENU;
extern int8_t GAME_STATE;

#define SMOOTH_BONES 33 /* the engine takes 34 bones for a partner, the entity included (tools/rigfix.py) */
typedef struct {
    Entity *entity;
    PositionData *positions;
    void *animation;
    int32_t type, map, start, count, floor, lastFloor, lastTick;
    uint8_t fromValid[SMOOTH_BONES], lastValid[SMOOTH_BONES];
    SmoothPose pose[0];           /* source then last displayed, count-1 each */
} SmoothState;
static SmoothState *smoothStates[ENTITY_MAX];
static MATRIX smoothSaved[SMOOTH_BONES+1]; /* draw calls are sequential */
int32_t MOD_SMOOTH_TRANSITIONS = 1;
/* model.c has no vanilla small-BSS region in the decomp linker script. */
int32_t MOD_SMOOTH_STARTS __attribute__((section(".bss.modSmoothStats")));
int32_t MOD_SMOOTH_DRAWS __attribute__((section(".bss.modSmoothStats")));
int32_t MOD_SMOOTH_FLOOR_ADJUSTS __attribute__((section(".bss.modSmoothStats")));

/* Struct assignment, memcpy and memset call the BIOS routines, which run from
 * ROM: at about 30 bones per draw they cost more than the blend itself.
 * (The 63-byte flag copies stay on them: too small to pay for the code.) */
static void smoothWords(void *dst, const void *src, int32_t bytes)
{
    uint32_t *d=dst; const uint32_t *v=src;
    for (bytes>>=2; bytes>0; bytes--) *d++=*v++;
}

static int32_t smoothSlot(Entity *e, int32_t s)
{
    /* Slot1 is the poor-condition field idle, selected by setPartnerIdle. */
    return s==0 || s==1 || s==2 || s==3 || s==4 || s==5 || s==18 ||
        (modShownType(e)==191 && (s==6 || s==20 || s==26 || s==28 ||
                         (s>=29 && s<=32)));
}

void modSmoothForget(int32_t instance)
{
    if (instance>=0 && instance<ENTITY_MAX && smoothStates[instance]) {
        free3(smoothStates[instance]); smoothStates[instance]=NULL;
    }
}

void modSmoothMapReset(void)
{
    int32_t i;
    for (i=0;i<ENTITY_MAX;i++) modSmoothForget(i);
}

static int32_t smoothEligible(Entity *e)
{
    /* All imported species, including future imports; vanilla/tamer untouched (MOD walk form: the drawn model's type). */
    return MOD_SMOOTH_TRANSITIONS && e && modShownType(e)>=180 && e->posData &&
        GAME_STATE==0 && !IS_IN_MENU && e->flatSprite==-1 &&
        DIGI_PARA(modShownType(e)).boneCount>=2 &&
        DIGI_PARA(modShownType(e)).boneCount<=SMOOTH_BONES+1;
}

static int32_t smoothIdentity(SmoothState *s, Entity *e)
{
    return s && s->entity==e && s->positions==e->posData &&
        s->type==modShownType(e) && s->animation==e->animPtr &&
        s->map==MOD_INTERP_MAP_GEN && s->count==DIGI_PARA(modShownType(e)).boneCount;
}

/* Actual transformed mesh, rather than bone origins or an anatomy guess.
 * Y points down in DW1. Return its lowest visible vertex relative to root Y.
 * Called only during the short transition, never during steady locomotion.
 * The GTE works out each vertex: row 1 of the bone's matrix goes in its first
 * rotation row (control registers 0 and 1, kept and given back), and rtv0
 * leaves (row . v) >> 12 in MAC1, the same sum the CPU would make. */
static int32_t smoothFloor(Entity *e, int32_t n)
{
    int32_t b,j,y,bottom=-0x3fffffff;
    uint32_t keep0,keep1;
    PositionData *pd=e->posData;
    MATRIX lw;
    struct TMD_STRUCT *obj;
    SVECTOR *v;
    __asm__ volatile("cfc2 %0,$0; cfc2 %1,$1; nop" : "=r"(keep0), "=r"(keep1));
    for(b=0;b<n;b++) {
        obj=pd[b].obj.tmd;
        if (!obj || (pd[b].obj.attribute & GsDOFF)) continue;
        GsGetLw(pd[b].obj.coord2,&lw);
        /* Collapsed parts have no visible area and must not become support. */
        if ((!lw.m[0][0] && !lw.m[1][0] && !lw.m[2][0]) ||
            (!lw.m[0][1] && !lw.m[1][1] && !lw.m[2][1]) ||
            (!lw.m[0][2] && !lw.m[1][2] && !lw.m[2][2])) continue;
        __asm__ volatile("ctc2 %0,$0; ctc2 %1,$1" : :
            "r"((uint16_t)lw.m[1][0] | ((uint32_t)lw.m[1][1]<<16)),
            "r"((uint16_t)lw.m[1][2] | (keep1 & 0xffff0000u)));
        v=(SVECTOR *)obj->vertop;
        for(j=0;j<(int32_t)obj->vern;j++,v++) {
            __asm__ volatile("lwc2 $0,0(%1); lwc2 $1,4(%1); nop; nop; cop2 0x0486012; mfc2 %0,$25; nop"
                : "=r"(y) : "r"(v));
            y+=lw.t[1];
            if(y>bottom) bottom=y;
        }
    }
    __asm__ volatile("ctc2 %0,$0; ctc2 %1,$1" : : "r"(keep0), "r"(keep1));
    return bottom==-0x3fffffff ? 0 : bottom-pd[0].posMatrix.coord.t[1];
}

void modSmoothBeforeStart(void *entity, int32_t destination)
{
    Entity *e=entity;
    SmoothState *s;
    PositionData *pd;
    int32_t i,b,n,continuing;
    uint8_t valid[SMOOTH_BONES]={0};
    for(i=0;i<ENTITY_MAX;i++) if(ENTITY_TABLE[i]==e) break;
    if(i==ENTITY_MAX) return;
    s=smoothStates[i];
    if(!smoothEligible(e) || !smoothSlot(e, destination) || !smoothSlot(e, e->anim.animId)) {
        modSmoothForget(i); return;
    }
    /* Repeating a start in its first frame is not another motion transition. */
    if(destination==e->anim.animId && e->anim.animFrame<=1) return;
    n=DIGI_PARA(modShownType(e)).boneCount;
    continuing=smoothIdentity(s,e) && MOD_FPS_TICKS-s->lastTick<=1 &&
        MOD_FPS_TICKS>=s->lastTick;
    if(!continuing) {
        modSmoothForget(i);
        s=malloc3(sizeof(*s)+2*(n-1)*sizeof(SmoothPose));
        if(!s) return; /* A tight map keeps its original renderer. */
        smoothStates[i]=s;
    }
    pd=e->posData;
    if(continuing) {
        smoothWords(s->pose,s->pose+n-1,(n-1)*sizeof(SmoothPose));
        memcpy(valid,s->lastValid,sizeof(valid)); s->floor=s->lastFloor;
    } else {
        for(b=1;b<n;b++) {
            int32_t signs[3];
            signs[0]=pd[b].scale.vx; signs[1]=pd[b].scale.vy; signs[2]=pd[b].scale.vz;
            if(smoothRead(pd[b].posMatrix.coord.m,pd[b].posMatrix.coord.t,signs,&s->pose[b-1]))
                valid[b-1]=1;
        }
        modFlagBones(pd,n); s->floor=smoothFloor(e,n);
    }
    s->entity=e; s->positions=pd; s->animation=e->animPtr;
    s->type=modShownType(e); s->map=MOD_INTERP_MAP_GEN; s->count=n;
    s->start=MOD_FPS_TICKS+1; memcpy(s->fromValid,valid,sizeof(valid));
    /* A second start in this same tick must still use the captured pose. */
    smoothWords(s->pose+n-1,s->pose,(n-1)*sizeof(SmoothPose));
    s->lastFloor=s->floor; memcpy(s->lastValid,valid,sizeof(valid)); s->lastTick=MOD_FPS_TICKS;
    MOD_SMOOTH_STARTS++;
}

static int32_t modSmoothDrawBegin(int32_t instance)
{
    Entity *e=ENTITY_TABLE[instance];
    SmoothState *s=smoothStates[instance];
    PositionData *pd;
    int32_t b,n,w,elapsed,targetFloor,actualFloor,expectedFloor;
    if(!s) return 0;
    if(!smoothEligible(e) || !smoothIdentity(s,e) || !smoothSlot(e, e->anim.animId)) {
        modSmoothForget(instance); return 0;
    }
    elapsed=(MOD_FPS_TICKS-s->start)*4096+MOD_RENDER_ALPHA;
    if(elapsed<0 || elapsed>=4*4096) { modSmoothForget(instance); return 0; }
    w=smoothWeight(elapsed); n=s->count; pd=e->posData;
    modFlagBones(pd,n); targetFloor=smoothFloor(e,n);
    memset(s->lastValid,0,sizeof(s->lastValid));
    for(b=0;b<n;b++) smoothWords(&smoothSaved[b],&pd[b].posMatrix.coord,sizeof(MATRIX));
    for(b=1;b<n;b++) {
        int32_t signs[3];
        SmoothPose *p=&s->pose[n+b-2]; /* the target is decoded and blended in its last-displayed slot */
        signs[0]=pd[b].scale.vx; signs[1]=pd[b].scale.vy; signs[2]=pd[b].scale.vz;
        if(!smoothRead(smoothSaved[b].m,smoothSaved[b].t,signs,p)) continue;
        if(s->fromValid[b-1]) {
            smoothBlend(&s->pose[b-1],p,w,p);
            smoothMatrix(p,pd[b].posMatrix.coord.m,pd[b].posMatrix.coord.t);
        }
        s->lastValid[b-1]=1;
    }
    modFlagBones(pd,n); actualFloor=smoothFloor(e,n);
    expectedFloor=smoothLerp(s->floor,targetFloor,w);
    /* Preserve the interpolated native support/flight height. Does not claim IK
     * foot planting: contacts and terrain are still owned by the native model. */
    pd[0].posMatrix.coord.t[1]+=expectedFloor-actualFloor;
    if(expectedFloor!=actualFloor) MOD_SMOOTH_FLOOR_ADJUSTS++;
    s->lastFloor=expectedFloor; s->lastTick=MOD_FPS_TICKS;
    modFlagBones(pd,n); MOD_SMOOTH_DRAWS++;
    return n;
}

static void modSmoothDrawEnd(int32_t instance, int32_t count)
{
    int32_t b;
    PositionData *pd=ENTITY_TABLE[instance]->posData;
    if(!count) return;
    for(b=0;b<count;b++) smoothWords(&pd[b].posMatrix.coord,&smoothSaved[b],sizeof(MATRIX));
    modFlagBones(pd,count);
}
