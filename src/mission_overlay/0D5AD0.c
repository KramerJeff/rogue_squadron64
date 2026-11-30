#include "common.h"

#include "PR/ultratypes.h"

#include "common_variables.h"
#include "main/02420.h"
#include "main/1D000.h"
#include "main/04030.h"
#include "main/3F160.h"
#include "main/47220.h"
#include "main/56F50.h"
#include "main/5A750.h"
#include "main/61290.h"
#include "main/65540.h"
#include "main/700B0.h"
#include "main/738F0.h"
#include "main/98960.h"
#include "main/bss_80139020.h"
#include "mission_overlay/0AB2D0.h"
#include "mission_overlay/0ECD10.h"
#include "mission_overlay/0EDD50.h"
#include "mission_overlay/0F0980.h"
#include "mission_overlay/0F09E0.h"
#include "mission_overlay/0F3E90.h"


static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }

struct NpcDebrisVec3 {
    f32 x, y, z;
};

/* Same layout as in mission_overlay/0F09E0.c. */
struct UnkObjectiveArgs {
    s32 v[6];
};

/* Same layout as in main/700B0.c. */
struct DatNode {
    u8 unk00;
    u8 unk01;
    s16 unk02;
    u8 unk04;
    u8 unk05;
    u8 unk06;
    u8 unk07;
    struct DatNode *unk08;
    void *unk0C;
    s16 unk10;
    s16 unk12;
    s16 unk14;
    u8 pad16[2];
    u16 unk18;
    u16 unk1A;
    u8 pad1C[8];
    f32 unk24;
    f32 unk28;
    f32 unk2C;
    s16 unk30;
    s16 unk32;
    struct UnkColor4b {
        u8 r, g, b, a;
    } unk34;
}; // size = 0x38

/* The level dat item a debris field is placed from. */
struct NpcDebrisTemplate {
    u8 unk00[0x10];
    f32 pos[3];                         /* 0x10 */
    f32 rot[3];                         /* 0x1C */
    f32 scale[3];                       /* 0x28 */
    u16 unk34[0x12];                    /* 0x34 */
    s32 unk58;                          /* 0x58 */
    char *meshName;                     /* 0x5C */
    u8 unk60[0xC];
    s32 unk6C;                          /* 0x6C */
    struct UnkObjectiveArgs objective;  /* 0x70 */
    s32 unk88;                          /* 0x88 */
    s32 nameOffset;                     /* 0x8C */
    f32 unk90;                          /* 0x90 */
    f32 unk94;                          /* 0x94 */
    f32 unk98;                          /* 0x98 */
    f32 unk9C;                          /* 0x9C */
    s32 unkA0;                          /* 0xA0 */
    s32 unkA4;                          /* 0xA4: detail level */
    s32 unkA8;                          /* 0xA8 */
    s32 unkAC;                          /* 0xAC */
    struct UnkObjectiveArgs objective2; /* 0xB0 */
    s32 unkC8[4];                       /* 0xC8: indexed by D_main_bss_80137CE4 as *(i + unkC8) to get addu (idx, base) */
};

/* Rows: position, forward, up, velocity. */
union NpcDebrisFrame {
    Mat4x3 m;
    struct NpcDebrisVec3 row[4];
};

struct NpcDebrisContext {
    union NpcDebrisFrame frame;           /* 0x00 */
    struct D_main_bss_801394E8_type *mesh; /* 0x30 */
    struct NpcDebrisTemplate *tmpl;       /* 0x34 */
    void *object;                         /* 0x38 */
    f32 unk3C;                            /* 0x3C */
    u16 unk40;                            /* 0x40 */
    u16 unk42;                            /* 0x42 */
    u16 unk44;                            /* 0x44 */
    u16 unk46;                            /* 0x46 */
    s32 unk48;                            /* 0x48 */
    s32 unk4C;                            /* 0x4C */
    s32 unk50;                            /* 0x50 */
    s32 unk54;                            /* 0x54 */
    union {
        s32 asInt;
        f32 asFloat;
    } unk58;                              /* 0x58 */
    union {
        s32 asInt;
        f32 asFloat;
    } unk5C;                              /* 0x5C */
    f32 unk60;                            /* 0x60 */
    f32 unk64;                            /* 0x64 */
    f32 unk68;                            /* 0x68 */
    struct NpcDebrisVec3 unk6C;           /* 0x6C */
    struct NpcDebrisVec3 unk78;           /* 0x78 */
    u8 audio[0x44];                       /* 0x84 */
    u8 unkC8;                             /* 0xC8 */
    u8 unkC9;                             /* 0xC9 */
    struct DatNode dat;                   /* 0xCC */
}; // size = 0x104

struct NpcDebrisSlot {
    u8 unk00[4];
    struct NpcDebrisContext *ctx;     /* 0x04 */
    u8 unk08[0xC];
    u16 unk14;                        /* 0x14 */
};

/* Spawn record when the field is a child of another NPC (slot flag 0x20). */
struct NpcDebrisParentKind {
    u8 unk00[2];
    u8 unk02;
};

struct NpcDebrisParent {
    char *name;                          /* 0x00 */
    struct NpcDebrisParentKind *kind;    /* 0x04 */
    struct NpcDebrisVec3 *pos;           /* 0x08 */
    struct NpcDebrisTemplate *tmpl;      /* 0x0C */
};

/* Message 5 (hit). */
struct NpcDebrisHitMsg {
    u16 unk00;      /* 0x00 */
    u16 unk02;
    u16 unk04;      /* 0x04 */
    u16 unk06;      /* 0x06: damage */
    f32 *unk08;     /* 0x08 */
};

/* Message 9. */
struct NpcDebrisSetMsg {
    union {
        s32 asInt;
        f32 asFloat;
    } unk00;        /* 0x00 */
    s32 unk04;      /* 0x04 */
    u8 unk08;       /* 0x08 */
    u8 unk09;       /* 0x09 */
    u8 unk0A;       /* 0x0A */
    u8 unk0B[0xD];
    u8 unk18;       /* 0x18 */
};

extern s32 D_main_bss_80137CE4;
f32 sinf(f32);
struct D_main_bss_801394E8_type *walkMeshdef0List(char *);

void npcInitChildLinkedToParent(struct NpcDebrisSlot *npc, s32 arg1, struct NpcDebrisParent *parent) {
    struct NpcDebrisContext *ctx;
    struct NpcDebrisTemplate *tmpl;

    ctx = npc->ctx;
    tmpl = ctx->tmpl;
    setNpcHealth(ctx->object, &tmpl->unk6C, tmpl);
    setObjectDetailLevel(ctx->object, ctx->tmpl->unkA4);
    if (!(npc->unk14 & 0x20)) {
        if ((ctx->unk50 = tmpl->unk58) == 0) {
            if ((ctx->unk50 = *(D_main_bss_80137CE4 + tmpl->unkC8)) == 0) {
                ctx->unk50 = 1;
            }
        }
        ctx->unk54 = *(D_main_bss_80137CE4 + tmpl->unkC8);
    } else {
        tmpl = parent->tmpl;
        if ((ctx->unk50 = *(D_main_bss_80137CE4 + tmpl->unkC8)) == 0) {
            ctx->unk50 = 1;
        }
        ctx->unk54 = ctx->unk50;
    }
    if (ctx->unk54 > 0) {
        ctx->unkC9 = 0;
    } else {
        ctx->unkC9 = 2;
    }
    ctx->unk58.asInt = 0;
    ctx->unk60 = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 320.0f);
    ctx->unk5C.asInt = 0;
    ctx->unk64 = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 320.0f);
    ctx->unk68 = 0.0f;
    ctx->unk6C = ctx->frame.row[1];
    ctx->unk78 = ctx->frame.row[2];
    ctx->unkC8 = 0;
}

void advanceNpcSpinOrientation(struct NpcDebrisContext *ctx, f32 dt) {
    Vec4f q1;
    Vec4f q2;
    Vec4f q3;
    struct NpcDebrisVec3 out;

    ctx->unk58.asFloat = ctx->unk58.asFloat + dt * ctx->unk60;
    if (ctx->unk58.asFloat > 1.0f) {
        ctx->unk58.asFloat = ctx->unk58.asFloat - 2.0f;
    }
    ctx->unk5C.asFloat = ctx->unk5C.asFloat + dt * ctx->unk60;
    if (ctx->unk5C.asFloat > 1.0f) {
        ctx->unk5C.asFloat = ctx->unk5C.asFloat - 2.0f;
    }
    ctx->unk68 = ctx->unk68 + dt * 0.5f;
    if (ctx->unk68 > 1.0f) {
        ctx->unk68 = 1.0f;
    }
    quatFromCardinalAxis(q1, 0, sinf(ctx->unk58.asFloat * 3.1415927f) * ctx->unk68);
    quatFromCardinalAxis(q2, 2, sinf(ctx->unk5C.asFloat * 3.1415927f) * ctx->unk68);
    quatMultiply(q2, q1, q3);
    rotateVec3ByQuat(q3, &ctx->unk6C.x, &out.x);
    ctx->frame.row[1] = out;
    rotateVec3ByQuat(q3, &ctx->unk78.x, &out.x);
    ctx->frame.row[2] = out;
}

s32 npcDebrisFieldUpdate(struct D_80130BB8_type *self, u16 msg, void *arg2) {
    struct NpcDebrisContext *ctx;
    struct NpcDebrisTemplate *tmpl;
    struct NpcDebrisParent *parent;
    char *name;
    f32 vec[3];
    f32 vel[3];
    f32 dt;
    s32 i;

    ctx = self->unk04;
    switch (msg) {
    case 1:
    case 8:
        tmpl = arg2;
        parent = arg2;
        ctx = rs_malloc(0x104, 0);
        self->unk04 = ctx;
        if (!(self->unk14 & 0x20)) {
            ctx->tmpl = arg2;
            ctx->frame.m[0][0] = tmpl->pos[0];
            ctx->frame.m[0][1] = tmpl->pos[1];
            ctx->frame.m[0][2] = tmpl->pos[2];
            /* Integer add: a char * add puts the operands of the addu the other way round. */
            name = (char *)(tmpl->nameOffset + (s32)tmpl);
        } else {
            tmpl = parent->tmpl;
            ctx->tmpl = tmpl;
            if (parent->kind->unk02 == 3) {
                ctx->frame.row[0] = *parent->pos;
                name = parent->name;
            } else {
                name = "-";
                ctx->frame.m[0][0] = 0.0f;
                ctx->frame.m[0][1] = 0.0f;
                ctx->frame.m[0][2] = 0.0f;
            }
        }
        ctx->mesh = walkMeshdef0List(tmpl->meshName);
        composeEulerRotationXYZ(ctx->frame.m, tmpl->rot[0], tmpl->rot[1], tmpl->rot[2]);
        ctx->frame.m[3][0] = ctx->frame.m[3][1] = ctx->frame.m[3][2] = 0.0f;
        initVec4TripletFromArgs(ctx->mesh->meshdef0[0].mtx, tmpl->scale[0], tmpl->scale[1], tmpl->scale[2]);
        composeRotationMatrixSlot0(ctx->mesh->meshdef0[0].mtx, tmpl->rot[0]);
        composeRotationMatrixSlot1(ctx->mesh->meshdef0[0].mtx, tmpl->rot[1]);
        composeRotationMatrixSlot2(ctx->mesh->meshdef0[0].mtx, tmpl->rot[2]);
        addVec3At0x24(ctx->mesh->meshdef0[0].mtx, ctx->frame.m[0][0], ctx->frame.m[0][1], ctx->frame.m[0][2]);
        self->unk08 = ctx;
        self->unk0C = (u32)ctx->mesh;
        ctx->unk40 = popNpcSlotFromTail(D_main_bss_80139560[14], self);
        ctx->unk42 = popNpcSlotFromTail(D_main_bss_80139560[tmpl->unkA4 == 1 ? 0x17 : tmpl->unkA4 == 0 ? 0x16 : 0x15], self);
        ctx->unk44 = popNpcSlotFromTail(D_main_bss_80139560[tmpl->unkA4 == 1 ? 5 : 0], self);
        if (tmpl->unkA8 != 0) {
            ctx->unk46 = popNpcSlotFromTail(D_main_bss_80139560[tmpl->unkA4 == 1 ? 0xD : 0xC], self);
        } else {
            ctx->unk46 = 0xFFFF;
        }
        ctx->unk3C = ctx->mesh->object_entry->afloat_list[2] * ctx->tmpl->scale[0] * 1.25f;
        createAndInitObject((struct UnkPooledObject **)&ctx->object, 0, self, (void *)npcInitChildLinkedToParent,
                            msg == 1 ? NULL : (void *)parent);
        if (ctx->unkC9 != 2 && *name != '-') {
            void *item = getLevelDatItemByName(name);
            initActorAsType1(ctx->object, item, ctx->tmpl->unk90, ctx->tmpl->unk9C, ctx->tmpl->unk94, ctx->tmpl->unk98, 0.5f);
            updateObjectFlags110(ctx->object, 1, 0);
            updateType1AnimRamp(ctx->object, (f32)ctx->unk54 / (f32)ctx->unk50, 0.0f, 0.0f, 1);
            ctx->unkC9 = 1;
            if (tmpl->unkA0 != 0) {
                resetType1FxFields(ctx->object);
            }
            ctx->unkC8 = 1;
            play3DSoundEventVariant((void *)ctx->audio, (void *)ctx, (void *)ctx->frame.m[3], 10.0f, 0.1f, 0xF, 0x36, 1, 0x6E, 0x28);
        }
        ctx->unk48 = ctx->unk4C = 0;
        if (ctx->unk54 <= 0) {
            for (i = 0; i < 6; i++) {
                spawnRandomParticleWithParent(0, self->unk16, 0.6f, 1);
            }
        }
        dispatchDatSubtypeByRandomIndex(&ctx->dat, (void *)ctx->mesh);
        return 1;
    case 2:
        if (ctx->unkC8 == 1) {
            factor5RemoveListNode((void *)ctx->audio);
        }
        initActorRenderDescriptorIfUninit(ctx->object, getNpcCurrentHealth(ctx->object) < 1, (void *)ctx->tmpl, 0, &ctx->tmpl->objective);
        clearPendingAndDestroyChildNpc(&ctx->object);
        walkDatTreeAndCollectSubtypes(&ctx->dat, ctx->mesh);
        releaseMeshAsset(ctx->mesh);
        return 1;
    case 3:
        dt = *(f32 *)arg2;
        func_mission_overlay_800AA6D0((void *)ctx, dt, ctx->tmpl->unk34);
        switch (ctx->unkC9) {
        case 0:
            break;
        case 1:
            dispatchEffectByActorType(ctx->object, dt);
            break;
        case 3:
            {
                s32 cnt;
                f32 a, b;

                cnt = (s16)((s16)rand() % 5) + 5;
                for (i = 0; i < cnt; i++) {
                    composeRandomRotationMatrix(vec, vel, ctx->unk3C * 0.5f, 0x5A, 0, 0);
                    vec[0] += ctx->frame.m[0][0];
                    vec[1] += ctx->frame.m[0][1];
                    vec[2] += ctx->frame.m[0][2];
                    scaleVec3ByRandomRange(vel, 2.0f, 4.0f);
                    a = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 32.0f * 5.0f) + 20.0f;
                    b = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 25.6f) + 2.0f;
                    spawnDebris1Npc((s32)vec, (s32)vel, a, b, fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 213.33333f) + 0.3f);
                }
                spawnOrientedEffectIfBudgetOk((void *)ctx, NULL, 0, 2.5f, 1.0f);
                spawnNpcType0xAFromTemplate((s32)ctx, ctx->unk3C * 3.0f);
                play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame.m[3], 24.0f, 0.8f, 0, 0x23, 0x7D, 0x50);
            }
            destroyNpcSlotByIndex(self->unk16);
            return 1;
        case 2:
            advanceNpcSpinOrientation(ctx, dt);
            break;
        }
        if (ctx->tmpl->unk88 == 0 || isNpcWithinActiveReferenceRange(ctx->frame.m[0]) != 0) {
            ctx->unk4C = 0;
        } else if (++ctx->unk4C >= 0x15) {
            destroyNpcSlotByIndex(self->unk16);
            return 1;
        }
        if (ctx->dat.unk00 != 0xFF) {
            walkDatTreeAndScaleLeafByFloat(&ctx->dat, (s32)ctx->mesh, *(f32 *)arg2);
        }
        destroyObjectOwnedNpcSlot(ctx->object);
        return 1;
    case 4:
        mat34CrossRowsAndCopyPosPtr(ctx->mesh->meshdef0[0].mtx, ctx->frame.m, ctx->tmpl->scale);
        if (addNpcToVisibilityBucket(*(void **)arg2, ctx->mesh, ctx->frame.m, ctx->unk3C) != 0 && ctx->dat.unk00 != 0xFF) {
            walkDatTreeAndVisitChildren(&ctx->dat, (void *)ctx->mesh, arg2);
        }
        if (ctx->unkC8 == 1) {
            updateActive3DAudioSource((void *)ctx->audio, (void *)ctx, (void *)ctx->frame.m[3], 0x6E);
        }
        return 1;
    case 6:
        if (*(u16 *)arg2 != 0xFFFF) {
            f32 *p = getNpcContextField8(*(u16 *)arg2);
            f32 len;

            vec[0] = ctx->frame.m[0][0] - p[0];
            vec[1] = ctx->frame.m[0][1] - p[1];
            vec[2] = ctx->frame.m[0][2] - p[2];
            len = vec3Length(vec);
            if (len > 0.0f) {
                vec[0] = vec[0] / len * 0.2f;
                vec[1] = vec[1] / len * 0.2f;
                vec[2] = vec[2] / len * 0.2f;
                syncType1ActorFrameToAnchorIfZeroGate(ctx->object, vec);
            }
        }
        return 1;
    case 5:
        {
            struct NpcDebrisHitMsg *hit = arg2;

            if (hit->unk04 == 0xC && ctx->tmpl->unkAC == 0) {
                if (hit->unk08 != NULL) {
                    vec3ExtrapolateFirstOrder(hit->unk08, 0, vec, 0.2f);
                    spawnRandomScaleColoredEffectAltVariant((s32)vec, 0.4f);
                }
                if (ctx->unk54 > 0) {
                    play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame.m[3], 20.0f, 0.3f, 0, 0x35, 0x7D, 0x50);
                    if (getObjectDetailLevel(ctx->object) == 1 && D_main_bss_80130B39 == 0) {
                        func_mission_overlay_800EFD6C(500);
                    }
                    if ((ctx->unk54 -= hit->unk06) <= 0) {
                        ctx->unk54 = 0;
                        if (!(self->unk14 & 0x20)) {
                            *(D_main_bss_80137CE4 + ctx->tmpl->unkC8) = 0;
                            initActorRenderDescriptorWithNpcVelocity(ctx->object, (void *)ctx->tmpl);
                        }
                        play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame.m[3], 24.0f, 0.8f, 0, 0x44, 0x7E, 0x5A);
                        {
                            struct NpcDebrisTemplate *t = ctx->tmpl;
                            datItemSetObjectiveBooleanCount(t->objective2.v[2], t->objective2.v[3], t->objective2.v[0],
                                                            t->objective2.v[1], t->objective2.v[4], ctx->tmpl->objective2.v[5]);
                        }
                        for (i = 0; i < 6; i++) {
                            spawnRandomParticleWithParent(0, self->unk16, 0.6f, 1);
                        }
                    }
                    updateType1AnimRamp(ctx->object, (f32)ctx->unk54 / (f32)ctx->unk50, ctx->unk54 > 0 ? 0.1f : 0.0f, 4.0f, 1);
                }
            } else if (getNpcCurrentHealth(ctx->object) > 0) {
                extrapolateNpcPositionForCurrentMode((void *)hit);
                play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame.m[3], 18.0f, 0.3f, 0, 0x4F, 0x78, 0x28);
                if (getObjectDetailLevel(ctx->object) == 1 && D_main_bss_80130B39 == 0) {
                    func_mission_overlay_800EFD6C(500);
                }
                if (dealDamageToNpc(ctx->object, hit->unk06) <= 0) {
                    ctx->unkC9 = 3;
                    unregisterAndFreeNpcSlot(ctx->unk40, self);
                    unregisterAndFreeNpcSlot(ctx->unk42, self);
                    unregisterAndFreeNpcSlot(ctx->unk44, self);
                    if (ctx->unk46 != 0xFFFF) {
                        unregisterAndFreeNpcSlot(ctx->unk46, self);
                    }
                    popNpcSlotFromTail(D_main_bss_80139560[10], self);
                    {
                        struct NpcDebrisTemplate *t = ctx->tmpl;
                        datItemSetObjectiveBooleanCount(t->objective.v[2], t->objective.v[3], t->objective.v[0],
                                                        t->objective.v[1], t->objective.v[4], ctx->tmpl->objective.v[5]);
                    }
                    tallyMidDetailObject(self);
                    setObjectFlagBit4((void *)self);
                }
            }
            if (hit->unk00 != 0xFFFF) {
                destroyNpcSlotByIndex(hit->unk00);
            }
        }
        return 1;
    case 9:
        {
            struct NpcDebrisSetMsg *set = arg2;
            s32 kind = set->unk18; /* s32, not u8: a u8 local adds an andi before the compares */

            switch (kind) {
            case 1:
                setType1ActorParams(ctx->object, set->unk00.asFloat, set->unk09, set->unk0A, set->unk08, set->unk04);
                return 1;
            case 2:
                if (set->unk00.asFloat == 0.0f) {
                    clearObjectField112(ctx->object);
                    ctx->unkC9 = kind;
                    ctx->unk6C = ctx->frame.row[1];
                    ctx->unk78 = ctx->frame.row[2];
                }
                return 1;
            case 8:
                if (getNpcCurrentHealth(ctx->object) > 0) {
                    unregisterAndFreeNpcSlot(ctx->unk42, self);
                    ctx->unk42 = popNpcSlotFromTail(D_main_bss_80139560[set->unk00.asInt == 1 ? 0x17 : 0x16], self);
                    unregisterAndFreeNpcSlot(ctx->unk44, self);
                    ctx->unk44 = popNpcSlotFromTail(D_main_bss_80139560[set->unk00.asInt == 1 ? 7 : 9], self);
                    if (ctx->unk46 != 0xFFFF) {
                        unregisterAndFreeNpcSlot(ctx->unk46, self);
                        if (ctx->tmpl->unkA8 != 0) {
                            ctx->unk46 = popNpcSlotFromTail(D_main_bss_80139560[set->unk00.asInt == 1 ? 0xD : 0xC], self);
                        }
                    }
                    setObjectDetailLevel(ctx->object, set->unk00.asInt);
                }
                return 1;
            }
        }
        break;
    case 7:
        dispatchSlotAction5IfActive((s32)self, arg2);
        break;
    }
    return 1;
}

/* Garbage words in the alignment padding after the last literal. */
__asm__(".section .rodata\n"
        ".word 0x00000000\n"
        ".word 0x2404004B\n"
        ".word 0x0C01E9C9\n"
        ".section .text\n");

