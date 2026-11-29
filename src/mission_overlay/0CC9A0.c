#include "common.h"
#include "PR/ultratypes.h"
#include "main/3F160.h"
#include "main/6C310.h"

struct UnkHmtTex30 {
    f32 pos[3];
    u8 padC[0x24];
};

extern u16 D_main_bss_80139580;
extern char *D_mission_overlay_8010A65C[];
u16 getPlayerField2(s32);
f32 vec3Length(f32 *);
void lookupHmtTextureByName(void *, char *, s32, u8 *, s32, s32);
u16 revalidateNpcSlotIterator(struct findActiveNpcInSlotChain_arg1 *);

u16 findNearestNpcWithinRange(f32 range, f32 *bestDist, struct UnkHmtTex30 *out, s32 *outIdx) {
    f32 *player;
    struct findActiveNpcInSlotChain_arg1 iter;
    struct UnkHmtTex30 tex;
    f32 d[3];
    u16 best;
    s32 i;
    f32 *pos;
    struct D_80130BB8_type *ctx;
    struct D_80130BB8_type *bestCtx;
    u16 idx;
    s32 j;
    s32 k;
    s32 hi;
    f32 len;

    bestCtx = NULL;
    player = getNpcContextField8(getPlayerField2(0));
    best = 0xFFFF;
    *bestDist = 1000000.0f;
    idx = findActiveNpcInSlotChain(D_main_bss_80139580, &iter);
    while (idx != 0xFFFF) {
        pos = getNpcContextField8(idx);
        d[0] = player[0] - pos[0];
        d[1] = player[1] - pos[1];
        d[2] = player[2] - pos[2];
        if (!(range < vec3Length(d))) {
            ctx = getNpcContextByIndex(idx);
            for (i = 0; D_mission_overlay_8010A65C[i] != NULL; i++) {
                lookupHmtTextureByName((void *)ctx->unk0C, D_mission_overlay_8010A65C[i], 0, (u8 *)&tex, 0, 0);
                d[0] = player[0] - tex.pos[0];
                d[1] = player[1] - tex.pos[1];
                d[2] = player[2] - tex.pos[2];
                len = vec3Length(d);
                if (!(*bestDist < len)) {
                    best = idx;
                    *bestDist = len;
                    out[0] = tex;
                    *outIdx = i;
                    bestCtx = ctx;
                }
            }
        }
        idx = revalidateNpcSlotIterator(&iter);
    }
    if (best != 0xFFFF) {
        j = *outIdx;
        hi = (j >= 4) * 4;
        for (k = 1; k < 4; k++) {
            j++;
            if ((j & 3) == 0) {
                j = hi;
            }
            lookupHmtTextureByName((void *)bestCtx->unk0C, D_mission_overlay_8010A65C[j], 0, (u8 *)&out[k], 0, 0);
        }
    }
    return best;
}

struct UnkSpawnTemplate {
    u8 pad00[0x4C];
    s32 unk4C;
    u8 pad50[0x6C - 0x50];
    s32 unk6C;
    u8 pad70[0xA0 - 0x70];
    s32 unkA0;
    u8 padA4[0xB0 - 0xA4];
    s32 unkB0[1];
    s32 unkB4[1];
    f32 unkB8[1];
    s32 unkBC[1];
    f32 unkC0[1];
    f32 unkC4;
    f32 unkC8;
    f32 unkCC;
    f32 unkD0;
    u8 padD4[4];
    f32 unkD8;
};

struct UnkSpawnActor {
    u8 pad00[0x24];
    f32 unk24[3];
    void *unk30;
    struct UnkSpawnTemplate *unk34;
    void *unk38;
    u8 pad3C[0xE6 - 0x3C];
    u8 unkE6;
    u8 padE7[0xF8 - 0xE7];
    f32 unkF8;
};

struct UnkSpawnOwner {
    u8 pad0[4];
    struct UnkSpawnActor *unk4;
};

extern s32 D_main_bss_80137CE4;
s32 setNpcHealth(void *, s32 *, struct UnkSpawnTemplate *);
void setObjectDetailLevel(void *, s32);
struct UnkActorMotion;
void initActorMotionParams(struct UnkActorMotion *, f32, f32, f32, f32);
void initObjectAnimSubstruct(u8 *, f32, f32, f32, f32, void *, s32, f32, f32, f32);
struct UnkEffectIntensity;
s32 setEffectIntensity(struct UnkEffectIntensity *, f32);
s32 tickActorTexturedSoundEffect(struct UnkSpawnOwner *arg0, s32 arg1);

void initActorFromSpawnTemplate(struct UnkSpawnOwner *arg0) {
    struct UnkSpawnActor *actor = arg0->unk4;
    s32 health;
    struct UnkSpawnTemplate *tmpl;
    s32 i;

    health = setNpcHealth(actor->unk38, &actor->unk34->unk6C, actor->unk34);
    setObjectDetailLevel(actor->unk38, actor->unk34->unkA0);
    if (health > 0) {
        tmpl = actor->unk34;
        if (tmpl->unk4C >= 0) {
            actor->unkE6 = 0;
            i = D_main_bss_80137CE4;
            actor->unkF8 = ((struct UnkSpawnTemplate *)(i + (s32 *)actor->unk34))->unkB8[0] * 3.0f;
            initActorMotionParams(actor->unk38, (i + (f32 *)tmpl)[0x2C], (i + (f32 *)tmpl)[0x2D],
                                  (i + (f32 *)tmpl)[0x2F], (i + (f32 *)tmpl)[0x30]);
            initObjectAnimSubstruct(actor->unk38, tmpl->unkC4, tmpl->unkC8, tmpl->unkCC, tmpl->unkD0,
                                    tickActorTexturedSoundEffect, 0, 10.0f, 15.0f, 0);
            setEffectIntensity(actor->unk38, tmpl->unkD8);
        } else {
            actor->unkE6 = 3;
        }
    } else {
        actor->unkE6 = 4;
    }
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0CC9A0", D_mission_overlay_800A6D60);

extern char D_mission_overlay_800A6D60[];

struct UnkCueEvent {
    s16 unk0;
    s16 unk2;
    u8 pad4[8];
    f32 unkC;
    f32 unk10;
    u8 pad14[0xC];
};

extern f32 D_mission_overlay_8010A624[3];
void setObjectSubstructF10IfReady(void *, f32, s32);
u8 tickProgressChannel(void *, u8 *, s32, s32);
s16 getObjectNpcTypeId(void *);
u16 triggerCueWithSlotEffect(void *, s32, u8 *, f32 *, s32, f32, f32);
struct Unk3DAudioNode;
struct Unk3DVecCopy;
s32 play3DSoundEvent(struct Unk3DAudioNode *, struct Unk3DVecCopy *, struct Unk3DVecCopy *, f32, f32, s32, u16, u8, u8);

s32 tickActorTexturedSoundEffect(struct UnkSpawnOwner *arg0, s32 arg1) {
    struct UnkSpawnActor *actor = arg0->unk4;
    u8 buf[0x30];
    struct UnkCueEvent event;
    u8 hit;

    if (arg1 == 0) {
        lookupHmtTextureByName(actor->unk30, D_mission_overlay_800A6D60, 0, buf, 0, 0);
        setObjectSubstructF10IfReady(actor->unk38, 0.06666667f, 0);
    } else {
        lookupHmtTextureByName(actor->unk30, "b", 0, buf, 0, 0);
    }
    hit = tickProgressChannel(actor->unk38, buf, 0, 0);
    if (hit == 1) {
        event.unk0 = 0;
        event.unk2 = getObjectNpcTypeId(actor->unk38);
        event.unkC = 5.0f;
        event.unk10 = 10.0f;
        slotDispatcherIter(triggerCueWithSlotEffect(actor->unk38, 5, buf, D_mission_overlay_8010A624, hit, 10.0f, -1.0f),
                           0xA, (UNIDENTIFIED_TYPE *)&event);
        play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->unk24, 20.0f, 0.4f, 0, 0xD, 0x78, 0x28);
    }
    return 0;
}

struct AtAtVec3 {
    f32 x, y, z;
};

struct UnkAtAtModel {
    u8 pad00[0x18];
    s32 unk18;
};

struct UnkAtAtObj {
    u8 pad000[0x198];
    u16 unk198;
};

struct UnkAtAtActor {
    u8 pad00[0x24];
    f32 unk24[3];
    struct UnkAtAtModel *unk30;
    void *unk34;
    struct UnkAtAtObj *unk38;
    u8 pad3C[0x50 - 0x3C];
    f32 unk50;
    f32 unk54;
    f32 unk58;
    f32 unk5C;
    u8 pad60[0x6D - 0x60];
    u8 unk6D;
    u8 unk6E;
    u8 unk6F;
    s32 unk70[2];
    s32 unk78;
    s32 unk7C;
    f32 unk80;
    f32 unk84;
    f32 unk88;
    u8 pad8C[4];
    u8 unk90;
    u8 pad91[2];
    u8 unk93;
    u8 unk94[0xE7 - 0x94];
    u8 unkE7;
    u8 padE8[0xF0 - 0xE8];
    f32 unkF0;
    f32 unkF4;
    f32 unkF8;
};

/* A vec3 padded to 16 bytes, for the then-branch vectors of tickAtAtBodyTransform (stack slot reuse, as in
 * updateAtStBodyKinematics in 0CFB20.c) */
typedef struct {
    f32 x, y, z, w;
} AtAtVec3P;

#define AAV(v) ((f32 *)&(v))

extern struct AtAtVec3 D_mission_overlay_8010A618;
u8 isPendingChildNpcActive(void *);
u8 computeActorAnchorDeltaAfterLOS(void *);
f32 *getObjectMeshTransformOrLocal(void *, f32 *);
void computeAnchorRelativePositionByDistanceRatio(void *, f32 *, f32, f32 *);
void mat34CrossRowsAndCopyPos(void *, void *, f32);
void mat3x3InverseInto(f32 *, f32 *);
void transformVec3ByMat34(f32 *, f32 *, f32 *);
void vec3NormalizeInto(f32 *, f32 *);
void buildRotationMatrixSlot0(f32 *, f32);
void composeRotationMatrixSlot1(f32 (*)[3], f32);
void buildRotationMatrixSlot1(f32 *, f32);
f32 vec3Dot(f32 *, f32 *);
f32 constMinusSinfApprox(f32);
void vec3Cross(f32 *, f32 *, f32 *);
f32 normalize_vector(f32 *);
void quatFromAxisAngle(f32 *, f32 *, f32);
void rotateVec3ByQuat(f32 *, f32 *, f32 *);
s32 factor5RemoveListNode(void *);
void play3DSoundEventVariant(void *, void *, f32 *, f32, f32, s32, s32, s32, s32, s32);
void tickAtAtBodyTransform(struct UnkAtAtActor *a, f32 dt) {
    f32 mtx[12];
    f32 inv[12];
    struct AtAtVec3 to;
    struct AtAtVec3 from;
    struct AtAtVec3 rel;
    f32 tf[12];
    f32 *p;
    f32 ang;
    f32 lim;
    f32 yaw;
    f32 pitch;
    u8 r;
    s32 r2;

    r = isPendingChildNpcActive(a->unk38);
    if (r == 1 && (r2 = computeActorAnchorDeltaAfterLOS(a->unk38)) == r) {
        AtAtVec3P axis;
        f32 q[4];
        AtAtVec3P cr;
        AtAtVec3P kf;
        AtAtVec3P af;

        p = getObjectMeshTransformOrLocal(a->unk38, tf);
        computeAnchorRelativePositionByDistanceRatio(a, p, 10.0f, AAV(rel));
        mat34CrossRowsAndCopyPos(mtx, a, 1.0f);
        mat3x3InverseInto(inv, mtx);
        transformVec3ByMat34(inv, AAV(rel), AAV(from));
        from.x += a->unk54 * -0.851765f;
        from.y += a->unk54 * 55.2586f;
        from.z += a->unk54 * -33.5938f;
        vec3NormalizeInto(AAV(to), AAV(from));
        buildRotationMatrixSlot0(mtx, a->unk5C);
        composeRotationMatrixSlot1((f32 (*)[3])mtx, a->unk58);
        transformVec3ByMat34(mtx, AAV(D_mission_overlay_8010A618), AAV(from));
        ang = constMinusSinfApprox(vec3Dot(AAV(from), AAV(to))) * 57.29578f;
        if (ang > 0.001f) {
            if (ang > 5.0f) {
                if (a->unk93 == 0) {
                    a->unk93 = r2;
                    play3DSoundEventVariant(a->unk94, a, a->unk24, 9.0f, 0.1f, 7, 0x49, r2, 0x6E, 0x28);
                }
            } else if (a->unk93 == r2) {
                a->unk93 = 0;
                factor5RemoveListNode(a->unk94);
            }
            lim = a->unkF8 * dt;
            if (lim < ang) {
                ang = lim;
            }
            vec3Cross(AAV(axis), AAV(from), AAV(to));
            normalize_vector(AAV(axis));
            quatFromAxisAngle(q, AAV(axis), ang);
            rotateVec3ByQuat(q, AAV(from), AAV(to));
            axis.x = to.x;
            axis.y = 0.0f;
            axis.z = to.z;
            yaw = constMinusSinfApprox(vec3Dot(AAV(D_mission_overlay_8010A618), AAV(axis)) / (vec3Length(AAV(D_mission_overlay_8010A618)) * vec3Length(AAV(axis)))) * 57.29578f;
            *(struct AtAtVec3 *)&kf = D_mission_overlay_8010A618;
            kf.y = 0.0f;
            *(struct AtAtVec3 *)&af = *(struct AtAtVec3 *)&axis;
            af.y = 0.0f;
            vec3Cross(AAV(cr), AAV(kf), AAV(af));
            if (!(cr.y >= 0.0f)) {
                yaw = -yaw;
            }
            buildRotationMatrixSlot1(mtx, -yaw);
            transformVec3ByMat34(mtx, AAV(to), AAV(axis));
            axis.x = 0.0f;
            a->unk58 = yaw;
            pitch = constMinusSinfApprox(vec3Dot(AAV(D_mission_overlay_8010A618), AAV(axis)) / (vec3Length(AAV(D_mission_overlay_8010A618)) * vec3Length(AAV(axis)))) * 57.29578f;
            if (!(axis.y <= 0.0f)) {
                pitch = -pitch;
            }
            a->unk5C = pitch;
            if (a->unk58 > 22.0f) {
                a->unk58 = 22.0f;
            } else if (a->unk58 < -22.0f) {
                a->unk58 = -22.0f;
            }
            if (a->unk5C > 30.0f) {
                a->unk5C = 30.0f;
            } else if (a->unk5C < -30.0f) {
                a->unk5C = -30.0f;
            }
        } else if (a->unk93 == r2) {
            a->unk93 = 0;
            factor5RemoveListNode(a->unk94);
        }
    } else {
        f32 m2[12];
        struct AtAtVec3 out;
        struct AtAtVec3 from2;
        struct AtAtVec3 axis;
        f32 q[4];
        struct AtAtVec3 cr;
        struct AtAtVec3 kf;
        struct AtAtVec3 af;

        buildRotationMatrixSlot0(m2, a->unk5C);
        composeRotationMatrixSlot1((f32 (*)[3])m2, a->unk58);
        transformVec3ByMat34(m2, AAV(D_mission_overlay_8010A618), AAV(from2));
        ang = constMinusSinfApprox(vec3Dot(AAV(D_mission_overlay_8010A618), AAV(from2))) * 57.29578f;
        if (ang > 0.001f) {
            if (ang > 5.0f) {
                if (a->unk93 == 0) {
                    a->unk93 = 1;
                    play3DSoundEventVariant(a->unk94, a, a->unk24, 9.0f, 0.1f, 7, 0x49, 1, 0x6E, 0x28);
                }
            } else if (a->unk93 == 1) {
                a->unk93 = 0;
                factor5RemoveListNode(a->unk94);
            }
            lim = a->unkF8 * dt;
            if (lim < ang) {
                ang = lim;
            }
            vec3Cross(AAV(axis), AAV(from2), AAV(D_mission_overlay_8010A618));
            normalize_vector(AAV(axis));
            quatFromAxisAngle(q, AAV(axis), ang);
            rotateVec3ByQuat(q, AAV(from2), AAV(out));
            axis.x = out.x;
            axis.y = 0.0f;
            axis.z = out.z;
            yaw = constMinusSinfApprox(vec3Dot(AAV(D_mission_overlay_8010A618), AAV(axis)) / (vec3Length(AAV(D_mission_overlay_8010A618)) * vec3Length(AAV(axis)))) * 57.29578f;
            kf = D_mission_overlay_8010A618;
            kf.y = 0.0f;
            af = axis;
            af.y = 0.0f;
            vec3Cross(AAV(cr), AAV(kf), AAV(af));
            if (!(cr.y >= 0.0f)) {
                yaw = -yaw;
            }
            buildRotationMatrixSlot1(m2, -yaw);
            transformVec3ByMat34(m2, AAV(out), AAV(axis));
            axis.x = 0.0f;
            a->unk58 = yaw;
            pitch = constMinusSinfApprox(vec3Dot(AAV(D_mission_overlay_8010A618), AAV(axis)) / (vec3Length(AAV(D_mission_overlay_8010A618)) * vec3Length(AAV(axis)))) * 57.29578f;
            if (!(axis.y <= 0.0f)) {
                pitch = -pitch;
            }
            a->unk5C = pitch;
        } else if (a->unk93 == 1) {
            a->unk93 = 0;
            factor5RemoveListNode(a->unk94);
        }
    }
}

extern f32 D_mission_overlay_8010A630[];
void clearModelAnimChannelEntry(s32);
void releaseModelAnimSlot(s32);
void initActorRenderDescriptorWithNpcVelocity(void *, void *);
s32 flattenAnimTreeAndAllocateSlot(s32, s32);
s32 markModelAnimChannelEntryActive(s32, s32);
void setModelAnimSlotCycleDuration(s32, f32);

void tickAtAtAudioAndWeaponState(struct UnkAtAtActor *actor) {
    f32 u;
    f32 ten;
    f32 t;
    clearModelAnimChannelEntry(actor->unk7C);
    releaseModelAnimSlot(actor->unk78);
    actor->unk6F = 1;
    t = actor->unk84 * actor->unk88;
    actor->unk88 = 0.1012200043f / actor->unk54;
    actor->unk84 = 1.0f / t;
    play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->unk24, 24.0f, 0.8f, 0, 0x60, 0x7F, 0x7F);
    actor->unk6D = 0;
    initActorRenderDescriptorWithNpcVelocity(actor->unk38, actor->unk34);
    ten = 10.0f;
    actor->unk84 = 1.0f / (actor->unk84 * actor->unk88);
    actor->unk78 = flattenAnimTreeAndAllocateSlot(actor->unk30->unk18, actor->unk70[actor->unk6F]);
    actor->unk7C = markModelAnimChannelEntryActive(actor->unk78, 0);
    setModelAnimSlotCycleDuration(actor->unk78, actor->unk84);
    if (actor->unk6F == 0) {
        actor->unkF0 += ten / actor->unk84;
        if (actor->unkF0 > 1.0f) {
            actor->unkE7 = 0;
            actor->unkF0 = actor->unk80;
            actor->unkF4 = D_mission_overlay_8010A630[0];
        }
    }
    actor->unk90 = 0;
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0CC9A0", D_mission_overlay_800A6DCC);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0CC9A0", D_mission_overlay_800A6DD0);

struct UnkHmtTexInfo {
    f32 pos[3];
    u8 padC[0x24];
};

struct UnkSlotEvent9 {
    u8 pad0[0x18];
    u8 unk18;
};

extern u16 D_main_bss_80139582;

void processAtAtSubFeatureSlot(struct UnkAtAtActor *actor) {
    struct UnkHmtTexInfo tex;
    struct findActiveNpcInSlotChain_arg1 iter;
    f32 d[3];
    char name[4];
    struct UnkSlotEvent9 event;
    f32 *pos;
    f32 r;
    u16 idx;

    name[0] = 's';
    name[1] = 'f';
    name[2] = actor->unk6E + '1';
    name[3] = 0;
    lookupHmtTextureByName(actor->unk30, name, 0, (u8 *)&tex, 0, 0);
    idx = findActiveNpcInSlotChain(D_main_bss_80139582, &iter);
    while (idx != 0xFFFF) {
        pos = getNpcContextField8(idx);
        d[1] = pos[1] - tex.pos[1];
        if (d[1] < 0.05f) {
            d[0] = pos[0] - tex.pos[0];
            d[2] = pos[2] - tex.pos[2];
            r = (actor->unk54 / 0.042175f) * 0.3239f;
            if (d[0] * d[0] + d[2] * d[2] <= r * r) {
                event.unk18 = 9;
                slotDispatcherIter(idx, 9, (UNIDENTIFIED_TYPE *)&event);
            }
        }
        idx = revalidateNpcSlotIterator(&iter);
    }
    actor->unk6E = (actor->unk6E + 1) & 3;
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0CC9A0", D_mission_overlay_800A6DE0);

typedef struct {
    u8 c[4];
} AtAtColor;

struct AtAtTmplFlags {
    u8 pad00[0x4C];
    s32 unk4C;
};

static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }

extern AtAtColor D_mission_overlay_800A6DE0;
extern char D_mission_overlay_800A6DD0[];
extern char D_mission_overlay_800A6DCC[];
extern u8 D_main_bss_80130B63;
extern s32 gCurrentLevel;
u16 rand(void);
void spawnEffectNpcWithRampedScale(struct AtAtVec3 *, s32, f32, f32, f32);
void spawnNpcType0xAFromTemplate(struct AtAtVec3 *, f32);
void spawnByteAnimDebrisDefault(struct UnkAtAtActor *);
void spawnOrientedNpc(s32, struct AtAtVec3 *, struct AtAtVec3 *, AtAtColor *, f32, f32, f32, f32);
void spawnDestructionEffectBurst(void *, s32, f32, f32, f32, f32);
void composeRandomRotationMatrix(struct AtAtVec3 *, struct AtAtVec3 *, f32, s32, s32, s32);
void scaleVec3ByRandomRange(struct AtAtVec3 *, f32, f32);
void spawnDebris1Npc(struct AtAtVec3 *, struct AtAtVec3 *, f32, f32, f32);
void npcAtAtHandleDestruction(struct UnkAtAtActor *actor, s32 mode) {
    struct AtAtVec3 at;
    struct AtAtVec3 dir;
    struct AtAtVec3 pos;
    AtAtColor color = D_mission_overlay_800A6DE0;
    struct UnkHmtTexInfo tex;
    f32 s;
    f32 a;
    f32 b;
    s32 n;
    s32 i;

    switch (mode) {
    case 0:
        lookupHmtTextureByName(actor->unk30, D_mission_overlay_800A6DCC, 0, (u8 *)&tex, 0, 0);
        pos = *(struct AtAtVec3 *)tex.pos;
        s = actor->unk54 * 23.7107296f;
        spawnEffectNpcWithRampedScale(&pos, 0xFFFF, s * 10.0f, s * 30.0f, 0.5f);
        spawnNpcType0xAFromTemplate(&pos, actor->unk50 * 4.0f);
        spawnByteAnimDebrisDefault(actor);
        play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->unk24, 24.0f, 0.6f, 0, 0x21, 0x7D, 0x50);
        if (D_main_bss_80130B63 != 0) {
            n = 80;
        spawn:
            spawnOrientedNpc(0x8002, &pos, NULL, NULL, s * 2.2f, s * 3.5f, 1.0f, 1.0f);
            spawnOrientedNpc(0x8003, &pos, NULL, NULL, s + s, s * 3.3f, 1.0f, 0.9f);
            spawnOrientedNpc(1, &pos, NULL, &color, s, s * 4.9f, 1.5f, 2.0f);
        } else {
            switch (gCurrentLevel) {
            case 3:
            case 6:
            case 9:
            case 13:
                n = 15;
                break;
            default:
                n = 40;
                goto spawn;
            }
        }
        for (i = 0; i < n; i++) {
            composeRandomRotationMatrix(&at, &dir, actor->unk50 * 0.5f, 0xA0, 0, 0);
            at.x += pos.x;
            at.y += pos.y;
            at.z += pos.z;
            scaleVec3ByRandomRange(&dir, 1.5f, 3.0f);
            a = fabsfAsm(((rand() & 0x7F) - 64.0f) * 0.125f);
            a += 15.0f;
            b = fabsfAsm(((rand() & 0x7F) - 64.0f) / 25.6f);
            b += 2.0f;
            spawnDebris1Npc(&at, &dir, a, b, fabsfAsm(((rand() & 0x7F) - 64.0f) / 213.33333f) + 0.3f);
        }
        spawnSplineWalkerCraft(&tex, actor->unk54 * 38.4f, actor->unk54 * 64.0f, 12);
        lookupHmtTextureByName(actor->unk30, D_mission_overlay_800A6DD0, 0, (u8 *)&tex, 0, 0);
        spawnSplineWalkerCraft(&tex, actor->unk54 * 30.0f, actor->unk54 * 35.0f, 12);
        break;
    case 1:
        lookupHmtTextureByName(actor->unk30, D_mission_overlay_800A6DD0, 0, (u8 *)&tex, 0, 0);
        pos = *(struct AtAtVec3 *)tex.pos;
        s = actor->unk54 * 23.7107296f;
        play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->unk24, 24.0f, 0.6f, 0, 0x21, 0x7D, 0x50);
        i = 0;
        pos.y -= 0.5f;
        spawnNpcType0xAFromTemplate(&pos, s * 3.0f);
        spawnOrientedNpc(2, &pos, NULL, NULL, s * 0.4f, s * 0.7f, 1.0f, 1.0f);
        spawnDestructionEffectBurst(&tex, 0xFFFF, 2.0f, s, 0.8f, 0.6f);
        for (; i < 12; i++) {
            composeRandomRotationMatrix(&at, &dir, actor->unk50 * 0.125f, 0xA0, 0, 0);
            at.x += pos.x;
            at.y += pos.y;
            at.z += pos.z;
            scaleVec3ByRandomRange(&dir, 1.5f, 3.0f);
            a = fabsfAsm(((rand() & 0x7F) - 64.0f) / 12.8f);
            a += 12.0f;
            b = fabsfAsm(((rand() & 0x7F) - 64.0f) / 42.666668f);
            b += 1.0f;
            spawnDebris1Npc(&at, &dir, a, b, fabsfAsm(((rand() & 0x7F) - 64.0f) / 320.0f) + 0.3f);
        }
        spawnByteAnimDebrisDefault(actor);
        spawnSplineWalkerCraft(&tex, actor->unk54 * 30.0f, actor->unk54 * 35.0f, 12);
        ((struct AtAtTmplFlags *)actor->unk34)->unk4C |= 0x40000000;
        break;
    }
}

struct UnkVec3 {
    f32 x, y, z;
};

struct UnkBurstParams {
    f32 unk00;
    struct UnkVec3 pos;
    s32 unk10;
    f32 unk14;
    s32 unk18;
    s32 unk1C;
    s32 unk20;
    s32 unk24;
    f32 unk28;
    f32 unk2C;
    s32 unk30;
    s32 unk34;
    f32 unk38;
    s16 unk3C;
    s16 unk3E;
    f32 unk40;
    s32 unk44;
    s32 unk48;
    f32 unk4C;
    s32 unk50;
    f32 unk54;
    f32 unk58;
    s32 unk5C;
    u8 pad60[4];
    void *unk64;
    void *unk68;
    u8 unk6C;
    u8 unk6D;
    u8 pad6E[2];
    u16 unk70;
    u16 unk72;
    s16 unk74;
    s32 unk78;
    s16 unk7C;
};

extern u8 *D_main_bss_80130C08;
extern u8 D_main_bss_80138058[];
extern u8 D_main_bss_801398C0[];
extern u8 D_main_bss_80139920[];
s32 isTerrainCellBlockedAtWorldXz(f32, f32, void *);
u16 spawnRandomBurstNpcVariantWrapper(void *);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0CC9A0", spawnAtAtFootstepDustBurst);
#if 0
// NON_MATCHING: score 35 - FPU regalloc/sched of the constant loads: target keeps 1.0f in f0 (loaded 4th) and 5.0f in f2; ours reuses f0 for 5.0f then 1.0f, which also reorders the li.s rodata (1.0f lands last)
void spawnAtAtFootstepDustBurst(f32 *pos) {
    struct UnkBurstParams params;
    f32 sx;
    f32 sy;

    params.unk00 = 5.0f;
    sx = 1.5f;
    params.pos = *(struct UnkVec3 *)pos;
    params.unk64 = D_main_bss_80130C08 + 0x1C;
    params.unk10 = 0;
    params.unk14 = -2.0f;
    params.unk18 = 0;
    params.unk1C = 0;
    params.unk20 = 0;
    params.unk24 = 0;
    params.unk28 = 1.0f;
    params.unk2C = 1.0f;
    params.unk30 = 0;
    params.unk34 = 0;
    params.unk38 = 0.1f;
    params.unk3C = 0;
    params.unk3E = 0;
    params.unk40 = 16.0f;
    params.unk44 = 0;
    params.unk48 = 0;
    params.unk4C = sx;
    params.unk50 = 0;
    params.unk54 = 0.8f;
    params.unk58 = params.unk28;
    params.unk5C = 0;
    params.unk6C = 1;
    if (isTerrainCellBlockedAtWorldXz(pos[0], pos[2], D_main_bss_80138058) == 0) {
        params.unk68 = D_main_bss_80139920;
    } else {
        params.unk68 = D_main_bss_801398C0;
    }
    params.unk6D = 0x10;
    sy = 2.25f;
    params.unk70 = (u32)(sx * 256.0f);
    params.unk72 = (u32)(sy * 256.0f);
    params.unk74 = 8;
    params.unk78 = 0x09000000;
    params.unk7C = 1;
    spawnRandomBurstNpcVariantWrapper(&params);
}
#endif

extern char D_mission_overlay_800A6DCC[];
void computeWalkerLimbStrideTargets(u16, f32 *, f32 *, f32 *, f32);
f32 wrapAngleToCyclicRange(f32, f32, void *, s32);
void spawnAtAtFootstepDustBurst(f32 *);

void updateAtAtLegArticulation(struct UnkAtAtActor *actor) {
    f32 base[3];
    f32 a[3];
    f32 b[3];
    f32 p[3];
    struct UnkHmtTexInfo tex;
    s32 i;
    f32 fi;

    lookupHmtTextureByName(actor->unk30, D_mission_overlay_800A6DCC, 0, (u8 *)&tex, 0, 0);
    computeWalkerLimbStrideTargets(actor->unk38->unk198, base, a, b, 0.7f);
    base[0] = tex.pos[0] - a[0] * 0.5f - b[0] * 0.5f;
    base[1] = tex.pos[1] - a[1] * 0.5f - b[1] * 0.5f;
    base[2] = tex.pos[2] - a[2] * 0.5f - b[2] * 0.5f;
    for (i = 0; i < 3; i++) {
        fi = i;
        p[0] = base[0] + b[0] * 0.5f * fi;
        p[2] = base[2] + b[2] * 0.5f * fi;
        p[1] = wrapAngleToCyclicRange(p[0], p[2], D_main_bss_80138058, 0);
        spawnAtAtFootstepDustBurst(p);
        p[0] = base[0] + a[0] + b[0] * 0.5f * fi;
        p[2] = base[2] + a[2] + b[2] * 0.5f * fi;
        p[1] = wrapAngleToCyclicRange(p[0], p[2], D_main_bss_80138058, 0);
        spawnAtAtFootstepDustBurst(p);
    }
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0CC9A0", D_mission_overlay_800A6ECC);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0CC9A0", npcAtAtUpdate);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0CC9A0", fake_func_800CEF1C);
