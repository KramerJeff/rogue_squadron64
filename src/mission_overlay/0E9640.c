#include "common.h"
#include "PR/ultratypes.h"
#include "common_types.h"
#include "mission_overlay/0F09E0.h"
#include "main/6C310.h"
#include "mission_overlay/0F3E90.h"

struct PhasedDatItem;
struct PhasedCurveCtx;

struct PhasedCraft {
    struct Struct3f pos;       /* 0x00 */
    struct Struct3f unk0C;     /* 0x0C */
    struct Struct3f unk18;     /* 0x18 */
    struct Struct3f unk24;     /* 0x24 */
    u8 *mesh;                  /* 0x30 */
    struct PhasedDatItem *item; /* 0x34 */
    u8 *actor;                 /* 0x38 */
    s16 phase;                 /* 0x3C */
    s16 state;                 /* 0x3E */
    f32 radius;                /* 0x40 */
    f32 speed;                 /* 0x44 */
    f32 unk48;                 /* 0x48 */
    f32 unk4C;                 /* 0x4C */
    f32 unk50;                 /* 0x50 */
    struct PhasedCurveCtx *curve; /* 0x54 */
    u16 slot58;                /* 0x58 */
    u16 slot5A;                /* 0x5A */
    u16 slot5C;                /* 0x5C */
    u16 slot5E;                /* 0x5E */
    u8 sound[0xA4 - 0x60];     /* 0x60 */
    u8 soundActive;            /* 0xA4 */
    u8 soundId;                /* 0xA5 */
    s16 outOfRangeTicks;       /* 0xA6 */
};

extern s32 rand(void);
extern void transformLimbStrideAnchorsLocal(u16, struct Struct3f *, s32);
extern void transformMeshPartIntoWorld(void *, struct Struct3f *);
extern void spawnByteAnimDebrisDefault(void *);
extern void spawnNpcType0xAFromTemplate(void *, f32);
extern void composeRandomRotationMatrix(struct Struct3f *, struct Struct3f *, f32, s32, s32, s32);
extern void scaleVec3ByRandomRange(struct Struct3f *, f32, f32);
extern void spawnDebris1Npc(struct Struct3f *, struct Struct3f *, f32, f32, f32);
extern void gameStateByteGatedNpcHelper(s32, struct Struct3f *, s32, f32, f32, f32);

static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }

void runDestructionPhaseSequence(struct PhasedCraft *obj) {
    struct Struct3f points[4];
    struct Struct3f limb;
    struct Struct3f part;
    struct Struct3f pos;
    struct Struct3f dir;
    f32 a;
    f32 b;
    s32 i;
    s32 count;

    transformLimbStrideAnchorsLocal(*(u16 *)(obj->actor + 0x198), &limb, 0);
    transformMeshPartIntoWorld(obj->mesh, &part);
    switch (obj->phase) {
    case 0:
        spawnByteAnimDebrisDefault(obj);
        spawnNpcType0xAFromTemplate(obj, obj->radius * 1.2f);
        count = (s16)((s16)rand() % 3) + 5;
        for (i = 0; i < count; i++) {
            composeRandomRotationMatrix(&pos, &dir, obj->radius * 0.25f, 0x46, 0, 0);
            pos.x += obj->pos.x;
            pos.y += obj->pos.y;
            pos.z += obj->pos.z;
            scaleVec3ByRandomRange(&dir, 1.0f, 2.0f);
            a = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 12.8f);
            a += 12.0f;
            b = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 213.33333f);
            b += 0.6f;
            spawnDebris1Npc(&pos, &dir, a, b, fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 320.0f) + 0.2f);
        }
        spawnSplineWalkerCraft(obj, obj->speed, obj->speed * 1.5f, 0xC);
        break;
    case 1:
        points[2] = obj->unk18;
        points[1] = obj->unk0C;
        points[3] = limb;
        points[0] = part;
        gameStateByteGatedNpcHelper(2, points, 0, 0.8f, 1.2f, 0.6f);
        spawnNpcType0xAFromTemplate(obj, obj->radius * 5.0f);
        spawnByteAnimDebrisDefault(obj);
        for (i = 0; i < 15; i++) {
            composeRandomRotationMatrix(&pos, &dir, obj->radius * 0.25f, 0x32, 0, 0);
            pos.x += obj->pos.x;
            pos.y += obj->pos.y;
            pos.z += obj->pos.z;
            scaleVec3ByRandomRange(&dir, 1.5f, 4.0f);
            a = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 12.8f);
            a += 12.0f;
            b = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 25.6f);
            b += 2.5f;
            spawnDebris1Npc(&pos, &dir, a, b, fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 320.0f) + 0.2f);
        }
        spawnSplineWalkerCraft(obj, obj->speed * 6.0f, obj->speed * 10.0f, 0xC);
        break;
    /* three identical bodies: needed for the 5-entry jump table */
    case 2:
        spawnNpcType0xAFromTemplate(obj, obj->radius * 3.0f);
        break;
    case 3:
        spawnNpcType0xAFromTemplate(obj, obj->radius * 3.0f);
        break;
    case 4:
        spawnNpcType0xAFromTemplate(obj, obj->radius * 3.0f);
        break;
    }
}

struct UnkChildNpcStats {
    u8 pad00[0x6C];
    u8 unk6C[0x28];
    f32 unk94;
    u8 pad98[0x14];
    s32 unkAC;
};

struct UnkChildNpcCtx {
    u8 pad00[0x34];
    struct UnkChildNpcStats *unk34;
    void *unk38;
    u8 pad3C[2];
    s16 unk3E;
    u8 pad40[0x10];
    f32 unk50;
};

struct UnkChildNpcOwner {
    u8 pad0[4];
    struct UnkChildNpcCtx *unk4;
};

void initNpcHealthAndDetailFromChild(struct UnkChildNpcOwner *);

struct PhasedDatItem {
    u8 pad0[0x10];
    f32 pos[3];
    f32 ang[3];
    f32 scale[3];
    u8 pad34[0x5C - 0x34];
    s32 meshName;
    u8 pad60[0x70 - 0x60];
    s32 f70;
    s32 f74;
    s32 f78;
    s32 f7C;
    s32 f80;
    s32 f84;
    s32 f88;
    u8 pad8C[2];
    u16 phase;
    s32 nameOff;
    u8 pad94[0x98 - 0x94];
    f32 f98;
    f32 f9C;
    f32 fA0;
    f32 fA4;
    f32 fA8;
    s32 craft;
    s32 fB0;
};
typedef struct {
    f32 f0;
    f32 f4;
    f32 f8;
    f32 fC;
    f32 f10;
    f32 f14;
    u8 pad18[2];
    u16 h1A;
} PhasedCurveParams;
struct PhasedCurveCtx {
    u8 pad0[4];
    f32 f4;
    u8 pad8[8];
    f32 f10;
    f32 f14;
    f32 f18;
};
typedef struct {
    u8 pad0[4];
    struct PhasedCraft *obj;
    struct PhasedCraft *f8;
    u8 *fC;
    u8 pad10[6];
    u16 h16;
} PhasedNpc;
typedef struct {
    u16 h0;
    u8 pad2[4];
    u16 h6;
} PhasedHitMessage;
typedef struct {
    union {
        s32 i;
        f32 f;
    } f0, f4;
    union {
        struct {
            u8 b8;
            u8 b9;
            u8 bA;
            u8 padB;
        } b;
        f32 f; /* subtype 5 */
    } w8;
    f32 fC;
    u8 b10;
    u8 pad11[7];
    u8 b18;
} PhasedScriptMessage;
extern u16 D_main_bss_80139560[];
void *walkMeshdef0List(s32);
void composeEulerRotationXYZ(f32 (*)[3], f32, f32, f32);
void initVec4TripletFromArgs(void *, f32, f32, f32);
void composeRotationMatrixSlot0(f32 (*)[3], f32);
void composeRotationMatrixSlot1(f32 (*)[3], f32);
void composeRotationMatrixSlot2(f32 (*)[3], f32);
void addVec3At0x24(void *, f32, f32, f32);
u16 popNpcSlotFromTail(u16, void *);
void createAndInitObject(u8 **, s32, void *, void (*)(struct UnkChildNpcOwner *), s32);
void *getLevelDatItemByName(u8 *);
void updateObjectFlags110(void *, s32, s32);
void play3DSoundEventVariant(void *, void *, f32 *, f32, f32, s32, s32, s32, s32, s32);
struct Unk3DAudioNode;
struct Unk3DVecCopy;
s32 play3DSoundEvent(struct Unk3DAudioNode *, struct Unk3DVecCopy *, struct Unk3DVecCopy *, f32, f32, s32, u16, u8, u8);
struct PhasedCurveCtx *allocateAndInitCraftNpcContext(f32, f32, u16);
void factor5RemoveListNode(void *);
void rs_free(void *);
s32 getNpcCurrentHealth(void *);
void initActorRenderDescriptorIfUninit(void *, s32, void *, s32, void *);
void clearPendingAndDestroyChildNpc(u8 **);
void releaseMeshAsset(void *);
void func_mission_overlay_800AA6D0(void *, f32, void *);
void dispatchEffectByActorType(void *, f32);
void mat34CrossRowsAndCopyPos(void *, void *, f32);
f32 sinf(f32);
void transformVec3ByMat34(f32 *, f32 *, f32 *);
void destroyNpcSlotByIndex(u16);
s32 isNpcWithinActiveReferenceRange(f32 *);
void destroyObjectOwnedNpcSlot(void *);
void updateActive3DAudioSource(void *, void *, f32 *, u8);
void addNpcToVisibilityBucket(s32, void *, void *, f32);
void advanceNpcOnCurvedPath(s32, s32, void *, struct PhasedCurveCtx *);
void extrapolateNpcPositionForCurrentMode(void *);
void unregisterAndFreeNpcSlot(u16, void *);
void datItemSetObjectiveBooleanCount(s32, s32, s32, s32, s32, s32);
void tallyMidDetailObject(void *);
void clearPendingChildNpc(void *);
void setObjectFlagBit4(void *);
void dispatchSlotAction5IfActive(void *, void *);
void setObjectDetailLevel(void *, s32);
extern PhasedCurveParams D_mission_overlay_8010B0D0[];

s32 tickCraftWithPhasedDestruction(PhasedNpc *npc, u16 action, void *arg) {
    struct PhasedCraft *o;
    struct PhasedDatItem *it;
    PhasedHitMessage *hit;
    PhasedScriptMessage *msg;
    PhasedCurveParams *tbl;
    u8 *name;
    f32 dt;
    f32 m[12];
    f32 v[3];
    f32 out[3];

    o = npc->obj;
    switch (action) {
    case 1:
        o->item = arg;
        it = arg;
        o->mesh = walkMeshdef0List(it->meshName);
        o->phase = it->phase;
        o->pos.x = it->pos[0];
        o->pos.y = it->pos[1];
        o->pos.z = it->pos[2];
        composeEulerRotationXYZ((f32 (*)[3])o, it->ang[0], it->ang[1], it->ang[2]);
        o->unk24.x = o->unk24.y = o->unk24.z = 0.0f;
        o->speed = it->scale[0];
        initVec4TripletFromArgs(o->mesh + 0x28, it->scale[0], it->scale[1], it->scale[2]);
        composeRotationMatrixSlot0((f32 (*)[3])(o->mesh + 0x28), it->ang[0]);
        composeRotationMatrixSlot1((f32 (*)[3])(o->mesh + 0x28), it->ang[1]);
        composeRotationMatrixSlot2((f32 (*)[3])(o->mesh + 0x28), it->ang[2]);
        addVec3At0x24(o->mesh + 0x28, o->pos.x, o->pos.y, o->pos.z);
        o->radius = *(f32 *)(*(u8 **)o->mesh + 0x44) * o->speed;
        npc->f8 = o;
        npc->fC = o->mesh;
        o->outOfRangeTicks = 0;
        o->unk48 = ((f32)(rand() & 0x7F) - 64.0f) / 64.064064f;
        o->unk4C = 1.0f;
        o->slot58 = popNpcSlotFromTail(D_main_bss_80139560[14], npc);
        o->slot5A = popNpcSlotFromTail(D_main_bss_80139560[it->craft == 1 ? 0x17 : it->craft == 0 ? 0x16 : 0x15], npc);
        o->slot5C = popNpcSlotFromTail(D_main_bss_80139560[it->craft == 1 ? 7 : 9], npc);
        if (it->fB0 != 0) {
            o->slot5E = popNpcSlotFromTail(D_main_bss_80139560[it->craft == 1 ? 13 : 12], npc);
        } else {
            o->slot5E = 0xFFFF;
        }
        createAndInitObject(&o->actor, 0, npc, initNpcHealthAndDetailFromChild, 0);
        o->soundActive = 0;
        name = (u8 *)(it->nameOff + (s32)it);
        if (*name != '-') {
            initActorAsType1((struct UnkType1Actor *)o->actor, getLevelDatItemByName(name), o->unk50, o->item->fA0, o->item->f98, o->item->f9C, 0);
            switch (o->phase) {
            case 0:
            case 1:
            case 3:
            case 4:
                updateObjectFlags110(o->actor, 0x14, 0);
                setType1ActorField40((struct UnkType1Actor *)o->actor, o->item->fA4);
                break;
            }
            switch (o->phase) {
            case 0:
                o->soundId = 0x78;
                o->soundActive = 1;
                play3DSoundEventVariant(o->sound, o, (f32 *)&o->unk24, 9.0f, 0.6f, 0xF, 0x52, 1, 0x78, 0);
                break;
            case 1:
                o->soundId = 0x7D;
                o->soundActive = 1;
                play3DSoundEventVariant(o->sound, o, (f32 *)&o->unk24, 18.0f, 0.8f, 0xF, 0x3D, 1, 0x7D, 0);
                break;
            case 2:
                o->soundId = 0x78;
                o->soundActive = 1;
                play3DSoundEventVariant(o->sound, o, (f32 *)&o->unk24, 15.0f, 0.6f, 0xF, 0x6B, 1, 0x78, 0);
                break;
            case 3:
                o->soundId = 0x7C;
                o->soundActive = 1;
                play3DSoundEventVariant(o->sound, o, (f32 *)&o->unk24, 15.0f, 0.6f, 0xF, 0x6C, 1, 0x7C, 0);
                break;
            }
        }
        tbl = D_mission_overlay_8010B0D0;
        if (tbl[o->phase].f0 != 0.0f) {
            o->curve = allocateAndInitCraftNpcContext(tbl[o->phase].fC * o->speed, tbl[o->phase].f8 * o->speed, tbl[o->phase].h1A);
            o->curve->f14 = tbl[o->phase].f0;
            o->curve->f4 = tbl[o->phase].f10 * o->speed;
            o->curve->f10 = tbl[o->phase].f4;
            o->curve->f18 = tbl[o->phase].f14;
        } else {
            o->curve = NULL;
        }
        break;
    case 2:
        if (o->soundActive == 1) {
            o->soundActive = 0;
            factor5RemoveListNode(o->sound);
        }
        if (o->curve != NULL) {
            rs_free(o->curve);
        }
        initActorRenderDescriptorIfUninit(o->actor, getNpcCurrentHealth(o->actor) < 1, o->item, 0, (u8 *)o->item + 0x70);
        clearPendingAndDestroyChildNpc(&o->actor);
        releaseMeshAsset(o->mesh);
        return 1;
    case 3:
        dt = *(f32 *)arg;
        switch (o->state) {
        case 0:
            o->state = 1;
            /* fall through */
        case 1:
            func_mission_overlay_800AA6D0(o, dt, (u8 *)o->item + 0x34);
            dispatchEffectByActorType(o->actor, dt);
            mat34CrossRowsAndCopyPos(o->mesh + 0x28, o, o->speed);
            o->unk48 += dt * o->unk4C;
            if (o->unk48 > 1.0f) {
                o->unk48 -= 2.0f;
            }
            mat34CrossRowsAndCopyPos(m, o, 1.0f);
            m[11] = 0.0f;
            m[10] = 0.0f;
            m[9] = 0.0f;
            v[2] = 0.0f;
            v[0] = 0.0f;
            v[1] = sinf(o->unk48 * 3.1415927f) * o->item->fA8 * 0.25f;
            transformVec3ByMat34(m, v, out);
            o->pos.x += out[0];
            o->pos.y += out[1];
            o->pos.z += out[2];
            break;
        case 2:
            runDestructionPhaseSequence(o);
            switch (o->phase) {
            case 0:
                play3DSoundEvent(0, (struct Unk3DVecCopy *)o, (struct Unk3DVecCopy *)&o->unk24, 20.0f, 0.8f, 0, 0x21, 0x7F, 0x50);
                break;
            case 1:
                play3DSoundEvent(0, (struct Unk3DVecCopy *)o, (struct Unk3DVecCopy *)&o->unk24, 24.0f, 0.8f, 0, 0x23, 0x7F, 0x50);
                break;
            case 2:
                play3DSoundEvent(0, (struct Unk3DVecCopy *)o, (struct Unk3DVecCopy *)&o->unk24, 24.0f, 0.8f, 0, 0x22, 0x7F, 0x50);
                break;
            case 3:
                play3DSoundEvent(0, (struct Unk3DVecCopy *)o, (struct Unk3DVecCopy *)&o->unk24, 24.0f, 0.8f, 0, 0x21, 0x7F, 0x50);
                break;
            case 4:
                play3DSoundEvent(0, (struct Unk3DVecCopy *)o, (struct Unk3DVecCopy *)&o->unk24, 24.0f, 0.8f, 0, 0x24, 0x7F, 0x50);
                break;
            }
            destroyNpcSlotByIndex(npc->h16);
            return 1;
        }
        if (o->item->f88 == 0 || isNpcWithinActiveReferenceRange((f32 *)o)) {
            o->outOfRangeTicks = 0;
        } else if (++o->outOfRangeTicks > 0x14) {
            destroyNpcSlotByIndex(npc->h16);
            return 1;
        }
        destroyObjectOwnedNpcSlot(o->actor);
        return 1;
    case 4:
        if (o->soundActive != 0) {
            updateActive3DAudioSource(o->sound, o, (f32 *)&o->unk24, o->soundId);
        }
        addNpcToVisibilityBucket(((s32 *)arg)[0], o->mesh, o, o->radius);
        if (o->curve != NULL) {
            advanceNpcOnCurvedPath(((s32 *)arg)[2], ((s32 *)arg)[0], o, o->curve);
        }
        return 1;
    case 5:
        hit = arg;
        if (getNpcCurrentHealth(o->actor) > 0) {
            extrapolateNpcPositionForCurrentMode(hit);
            switch (o->phase) {
            case 1:
                play3DSoundEvent(0, (struct Unk3DVecCopy *)o, (struct Unk3DVecCopy *)&o->unk24, 24.0f, 0.5f, 0, 0x2A, 0x7D, 0x50);
                break;
            case 3:
                play3DSoundEvent(0, (struct Unk3DVecCopy *)o, (struct Unk3DVecCopy *)&o->unk24, 12.0f, 0.5f, 0, 0x2A, 0x6E, 0x50);
                break;
            case 0:
            case 2:
            case 4:
                play3DSoundEvent(0, (struct Unk3DVecCopy *)o, (struct Unk3DVecCopy *)&o->unk24, 24.0f, 0.5f, 0, 0x2A, 0x6E, 0x50);
                break;
            }
            if (dealDamageToNpc((struct UnkNpcHealth *)o->actor, hit->h6) <= 0) {
                o->state = 2;
                unregisterAndFreeNpcSlot(o->slot58, npc);
                if (o->slot5E != 0xFFFF) {
                    unregisterAndFreeNpcSlot(o->slot5E, npc);
                }
                datItemSetObjectiveBooleanCount(o->item->f78, o->item->f7C, o->item->f70, o->item->f74, o->item->f80, o->item->f84);
                tallyMidDetailObject(npc);
                clearPendingChildNpc(o->actor);
                setObjectFlagBit4(npc);
                if (o->soundActive == 1) {
                    o->soundActive = 0;
                    factor5RemoveListNode(o->sound);
                }
            }
        }
        if (hit->h0 != 0xFFFF) {
            destroyNpcSlotByIndex(hit->h0);
        }
        return 1;
    case 9:
        msg = arg;
        switch (msg->b18) {
        case 1:
            setType1ActorParams((struct UnkType1Actor *)o->actor, msg->f0.f, msg->w8.b.b9, msg->w8.b.bA, msg->w8.b.b8, msg->f4.i);
            return 1;
        case 5:
            updateType1AnimRamp((struct UnkType1Actor *)o->actor, msg->f4.f, msg->w8.f, msg->fC, msg->b10);
            return 1;
        case 8:
            if (getNpcCurrentHealth(o->actor) > 0) {
                unregisterAndFreeNpcSlot(o->slot5A, npc);
                o->slot5A = popNpcSlotFromTail(D_main_bss_80139560[msg->f0.i == 1 ? 0x17 : 0x16], npc);
                unregisterAndFreeNpcSlot(o->slot5C, npc);
                o->slot5C = popNpcSlotFromTail(D_main_bss_80139560[msg->f0.i == 1 ? 7 : 9], npc);
                if (o->slot5E != 0xFFFF) {
                    unregisterAndFreeNpcSlot(o->slot5E, npc);
                    if (o->item->fB0 != 0) {
                        o->slot5E = popNpcSlotFromTail(D_main_bss_80139560[msg->f0.i == 1 ? 13 : 12], npc);
                    }
                }
                setObjectDetailLevel(o->actor, msg->f0.i);
            }
            return 1;
        }
        break;
    case 7:
        dispatchSlotAction5IfActive(npc, arg);
        break;
    }
    return 1;
}

void setNpcHealth(void *, u8 *, struct UnkChildNpcStats *);

void initNpcHealthAndDetailFromChild(struct UnkChildNpcOwner *arg0) {
    struct UnkChildNpcCtx *ctx = arg0->unk4;

    ctx->unk3E = 0;
    ctx->unk50 = ctx->unk34->unk94;
    setNpcHealth(ctx->unk38, ctx->unk34->unk6C, ctx->unk34);
    setObjectDetailLevel(ctx->unk38, ctx->unk34->unkAC);
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0E9640", fake_func_800E9AD8);

const u32 D_mission_overlay_800A86CC = 0x14610004;
