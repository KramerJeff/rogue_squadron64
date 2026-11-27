#include "common.h"
#include "mission_stats.h"

#include "main/1D000.h"
#include "mission_overlay/0F09E0.h"
#include "main/3F160.h"

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F09E0", func_mission_overlay_800EFDE0);

struct UnkPendingChildState {
    u8 pad00[0x1A];
    u16 unk1A;
    u16 unk1C;
    u16 unk1E;
    u8 unk20;
    u8 unk21;
};

struct UnkPendingChildHolder {
    u8 pad000[0x114];
    struct UnkPendingChildState pending;
};

s32 isPendingChildNpcActive(struct UnkPendingChildHolder *arg0) {
    struct UnkPendingChildState *pending = &arg0->pending;
    u16 idx;
    s32 none;

    if (pending->unk21 == 0) {
        return 0;
    }
    if (pending->unk20 != 0) {
        none = 0xFFFF;
        if (pending->unk1C == 0xFFFF) {
            return 0;
        }
        if (pending->unk1E == none) {
            return 0;
        }
        if (pending->unk1A == none) {
            return 0;
        }
        idx = findActiveNpcInSlotChain(pending->unk1C, NULL);
        if (idx != none) {
            if (!(getNpcContextByIndex(idx)->unk14 & 0x10)) {
                return 1;
            }
        }
        if (pending->unk20 == 1 && pending->unk1A != none) {
            if (findActiveNpcInSlotChain(pending->unk1C, NULL) != none) {
                unregisterAndFreeNpcSlot(pending->unk1E, getNpcContextByIndex(pending->unk1E));
            }
            pending->unk1A = none;
            pending->unk1E = none;
            pending->unk20 = 0;
        }
    }
    return 0;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F09E0", validateActorTargetLOS);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F09E0", computeActorAnchorDeltaAfterLOS);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F09E0", evaluateTargetTrackingVisibility);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F09E0", tickObjectAnimSubstruct);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F09E0", resolveNpcAttachmentPos);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F09E0", quicksortFloatKeysWithValues);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F09E0", gatherAndSortNearbyNpcViewPoints);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F09E0", acquireNpcTargetsInAimCone);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F09E0", tickProgressChannel);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F09E0", raycastTerrainAndNpcs);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F09E0", initActorRenderDescriptorIfUninit);

struct UnkNpcHealth {
    u8 unk000[0x190];
    s32 unk190;
    s32 unk194;
    u8 unk198[0xF];
    u8 unk1A7;
};

struct UnkNpcRenderSource {
    u8 pad000[0x198];
    u16 unk198;
    u8 pad19A[0xD];
    u8 unk1A7;
};

struct UnkRenderVec3Words {
    s32 v[3];
};

struct UnkRenderDescriptor {
    u8 pad00[0x10];
    struct UnkRenderVec3Words unk10;
    struct UnkRenderVec3Words unk1C;
};

struct UnkNpcHealthStats {
    u8 pad00[0x54];
    s32 unk54;
};

extern s32 D_main_bss_80137CE4;
void computeBillboardFacingVector(void *, struct UnkRenderVec3Words *);

void initActorRenderDescriptorWithNpcVelocity(struct UnkNpcRenderSource *arg0, struct UnkRenderDescriptor *arg1) {
    struct UnkRenderVec3Words facing;
    struct UnkRenderVec3Words *pos;

    if (arg0->unk1A7 == 0) {
        pos = getNpcContextField8(arg0->unk198);
        computeBillboardFacingVector(pos, &facing);
        arg1->unk10 = *pos;
        arg1->unk1C = facing;
    }
}

s32 setNpcHealth(struct UnkNpcHealth *arg0, s32 *arg1, struct UnkNpcHealthStats *arg2) {
    struct UnkNpcHealthStats *stats = arg2;

    if (arg0->unk1A7 == 0) {
        arg0->unk190 = (s32)arg1;
        if (arg2->unk54 == 0x80000000) {
            arg2->unk54 = arg1[D_main_bss_80137CE4];
        }
        arg0->unk194 = stats->unk54;
    } else {
        arg0->unk190 = arg1[D_main_bss_80137CE4];
        arg0->unk194 = arg1[D_main_bss_80137CE4];
    }
    return arg1[D_main_bss_80137CE4];
}


s32 getNpcCurrentHealth(struct UnkNpcHealth *arg0) {
    if (arg0->unk1A7 != 0) {
        return arg0->unk190;
    }
    return ((s32 *)arg0->unk190)[D_main_bss_80137CE4];
}

void dealDamageToNpc(struct UnkNpcHealth *arg0, s32 arg1) {
    if (arg0->unk1A7 == 0) {
        ((s32 *)arg0->unk190)[D_main_bss_80137CE4] -= arg1;
    } else {
        arg0->unk190 -= arg1;
    }
}

s32 getNpcMissingHealth(struct UnkNpcHealth *arg0) {
    if (arg0->unk1A7 != 0) {
        return arg0->unk194 - arg0->unk190;
    }
    return arg0->unk194 - ((s32 *)arg0->unk190)[D_main_bss_80137CE4];
}

f32 getNpcHealthPercentage(struct UnkNpcHealth *arg0) {
    if (arg0->unk1A7 != 0) {
        return ((f32)arg0->unk190 / (f32)arg0->unk194) * 100.0f;
    }
    return ((f32)((s32 *)arg0->unk190)[D_main_bss_80137CE4] / (f32)arg0->unk194) * 100.0f;
}

s32 isVectorWithinConeAndRange(Mat4x3 arg0, f32 arg1, f32 arg2, Vec3f arg3) {
    Vec3f sp10;
    f32 temp_fs1_2;
    f32 temp_fs2;
    s32 var_v0;

    sp10[0] = arg3[0] - arg0[0][0];
    sp10[1] = arg3[1] - arg0[0][1];
    sp10[2] = arg3[2] - arg0[0][2];
    temp_fs2 = ((sp10[0] * sp10[0]) + (sp10[2] * sp10[2]));
    if ((arg1 * arg1) < temp_fs2) {
        return 0;
    }
    temp_fs1_2 = vec3Dot(arg0[1], sp10) / (vec3Length(arg0[1]) * vec3Length(sp10));
    // I hate that this matches :(
    if (!(temp_fs2 < 1.0f) || (var_v0 = 1, !(temp_fs1_2 >= 0.0f))) {
        if (!(temp_fs1_2 < arg2)) {
            var_v0 = 1;
        } else {
            var_v0 = 0;
        }
    }
    return var_v0;
}

s32 isVectorInConeWriteDistance(Mat4x3 arg0, f32 arg1, f32 arg2, Vec3f arg3, f32 *arg4) {
    Vec3f sp10;

    sp10[0] = arg3[0] - arg0[0][0];
    sp10[1] = arg3[1] - arg0[0][1];
    sp10[2] = arg3[2] - arg0[0][2];
    if (!((arg1 * arg1) < ((sp10[0] * sp10[0]) + (sp10[2] * sp10[2])))) {
        if (!((vec3Dot(arg0[1], sp10) / (vec3Length(arg0[1]) * vec3Length(sp10))) < arg2)) {
            *arg4 = vec3Length(sp10);
            return 1;
        }
    }
    return 0;
}

s32 computeTurnAxisTowardTarget(Mat4x3 arg0, f32 arg1, f32 arg2, Vec3f arg3, UNIDENTIFIED_TYPE *arg4, struct Struct3f *arg5) {
    Vec3f sp10;
    struct Struct3f sp20;
    f32 *temp_s1;
    f32 temp_fa0;
    f32 temp_fs0;
    f32 temp_fs1;
    f32 temp_ft0;
    f32 temp_fv0;

    sp10[0] = arg3[0] - arg0[0][0];
    sp10[1] = arg3[1] - arg0[0][1];
    sp10[2] = arg3[2] - arg0[0][2];
    if (((arg1 * arg1) < ((sp10[0] * sp10[0]) + (sp10[2] * sp10[2])))) return 0;

    normalize_vector(sp10);
    temp_fa0 = vec3Dot(arg0[1], sp10) / (vec3Length(arg0[1]) * vec3Length(sp10));
    if (temp_fa0 < arg2) return 0;

    constMinusSinfApprox(temp_fa0);
    vec3Cross(&sp20, arg0[1], sp10);
    if (vec3Length(&sp20) != 0.0f) {
        normalize_vector(&sp20);
    }
    *arg5 = sp20;
    return 1;
}

#if 0
// The register allocation surrounding the struct copy is a little incorrect, which is annoying because
// that works just fine in `computeTurnAxisTowardTarget`
f32 computeTurnVectorTowardTarget(Mat4x3 arg0, Vec3f arg1, struct Struct3f *arg2, f32 *arg3) {
    Vec3f sp10;
    struct Struct3f sp20;
    f32 temp_fs0;

    sp10[0] = arg1[0] - arg0[0][0];
    sp10[1] = arg1[1] - arg0[0][1];
    sp10[2] = arg1[2] - arg0[0][2];
    temp_fs0 = constMinusSinfApprox(vec3Dot(arg0[1], sp10) / (vec3Length(arg0[1]) * vec3Length(sp10))) * 57.29578f;
    vec3Cross(&sp20, arg0[1], sp10);
    if (vec3Length(&sp20) != 0.0f) {
        normalize_vector(&sp20);
    }
    *arg2 = sp20;
    return temp_fs0;
}
#else
INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F09E0", computeTurnVectorTowardTarget);
#endif

#if 0
// The register allocation surrounding the struct copy is a little incorrect, which is annoying because
// that works just fine in `computeTurnAxisTowardTarget`
// https://decomp.me/scratch/D6Lx1
f32 computeTurnVectorAndDistanceToTarget(Mat4x3 arg0, Vec3f arg1, struct Struct3f *arg2, f32 *arg3) {
    Vec3f sp10;
    struct Struct3f sp20;
    f32 temp_fs0;

    sp10[0] = arg1[0] - arg0[0][0];
    sp10[1] = arg1[1] - arg0[0][1];
    sp10[2] = arg1[2] - arg0[0][2];
    *arg3 = vec3Length(sp10);
    temp_fs0 = constMinusSinfApprox(vec3Dot(arg0[1], sp10) / (vec3Length(arg0[1]) * vec3Length(sp10))) * 57.29578f;
    vec3Cross(&sp20, arg0[1], sp10);
    if (vec3Length(&sp20) != 0.0f) {
        normalize_vector(&sp20);
    }
    *arg2 = sp20;
    return temp_fs0;
}
#else
INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F09E0", computeTurnVectorAndDistanceToTarget);
#endif

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F09E0", isPointInsideTriggerVolume);

struct UnkNpcDetail {
    u8 unk000[0x198];
    u16 unk198;
    s16 unk19A;
};

s32 getNpcDetailLevelByIndex(u16 arg0) {
    struct D_80130BB8_type *ctx = getNpcContextByIndex(arg0);
    struct UnkNpcDetail *obj = (struct UnkNpcDetail *)ctx->unk10;

    if (obj != NULL) {
        return obj->unk19A;
    }
    return 3 - ((ctx->unk14 & 0xFF) >> 6);
}

void setObjectDetailLevel(struct UnkNpcDetail *arg0, s32 arg1) {
    struct D_80130BB8_type *ctx;

    arg0->unk19A = arg1;
    ctx = getNpcContextByIndex(arg0->unk198);
    ctx->unk14 = (ctx->unk14 & 0xFF3F) | ((3 - arg1) << 6);
}

s32 getObjectDetailLevel(struct UnkNpcDetail *arg0) {
    return arg0->unk19A;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F09E0", initActorMotionParams);

void zmemcpy(u8 *, u8 *, u32);
void transformMeshPartIntoWorld(void *, u8 *);

void *getObjectMeshTransformOrLocal(struct UnkNpcRenderSource *arg0, u8 *arg1) {
    struct D_80130BB8_type *ctx = getNpcContextByIndex(findActiveNpcInSlotChain(((u16 *)arg0)[0x98], NULL));

    if (arg1 == NULL || ctx->unk0C == NULL) {
        return ctx->unk08;
    }
    zmemcpy(arg1, (u8 *)ctx->unk08, 0x30);
    transformMeshPartIntoWorld(ctx->unk0C, arg1);
    return arg1;
}

struct UnkObjectNpcOwner {
    u8 unk000[0x130];
    u16 unk130;
};

u16 getObjectNpcTypeId(struct UnkObjectNpcOwner *arg0) {
    return findActiveNpcInSlotChain(arg0->unk130, NULL);
}

struct UnkPendingChild {
    u8 pad00[0x1A];
    u16 unk1A;
    u16 unk1C;
    u16 unk1E;
    u8 unk20;
};

struct UnkPendingChildOwner {
    u8 pad000[0x114];
    struct UnkPendingChild pending;
};

void clearPendingChildNpc(struct UnkPendingChildOwner *arg0) {
    struct UnkPendingChild *pending = &arg0->pending;

    if (pending->unk20 == 1 && pending->unk1A != 0xFFFF) {
        if (findActiveNpcInSlotChain(pending->unk1C, NULL) != 0xFFFF) {
            unregisterAndFreeNpcSlot(pending->unk1E, getNpcContextByIndex(pending->unk1E));
        }
        pending->unk1A = 0xFFFF;
        pending->unk1E = 0xFFFF;
        pending->unk20 = 0;
    }
}

struct UnkObjectFlags14 {
    u8 pad00[0x14];
    u16 unk14;
};

void setObjectFlagBit4(struct UnkObjectFlags14 *arg0) {
    arg0->unk14 |= 0x10;
}

void clearObjectFlagBit4(struct UnkObjectFlags14 *arg0) {
    arg0->unk14 &= ~0x10;
}

void computeAnchorRelativePositionByDistanceRatio(Vec3f arg0, Mat4x3 arg1, f32 arg2, Vec3f arg3) {
    Vec3f sp10;
    f32 temp_fv0;
    f32 var_ft0;

    sp10[0] = arg1[0][0] - arg0[0];
    sp10[1] = arg1[0][1] - arg0[1];
    sp10[2] = arg1[0][2] - arg0[2];
    temp_fv0 = vec3Length(sp10);
    if (arg2 > 0.0f) {
        var_ft0 = temp_fv0 / arg2;
    } else {
        var_ft0 = 0.0f;
    }
    arg3[0] = (f32) (arg1[0][0] + (arg1[3][0] * var_ft0));
    arg3[1] = (f32) (arg1[0][1] + (arg1[3][1] * var_ft0));
    arg3[2] = (f32) (arg1[0][2] + (arg1[3][2] * var_ft0));
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F09E0", initObjectAnimSubstruct);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F09E0", initAnimSubstructFromParams);

void tickObjectAnimSubstruct(u8 *, u8 *, f32, f32);

void applyToObjectSubstructByFlag(u8 *arg0, f32 arg1, f32 arg2, s32 arg3) {
    u8 *sub;

    if (arg3 == 0) {
        sub = arg0 + 0x138;
    } else {
        sub = arg0 + 0x164;
    }
    tickObjectAnimSubstruct(arg0, sub, arg1, arg2);
}

struct UnkAnimSubstruct {
    u8 pad00[0x10];
    f32 unk10;
    u8 pad14[4];
    s32 unk18;
    u8 pad1C[0xF];
    u8 unk2B;
};

void setObjectSubstructF10IfReady(u8 *arg0, f32 arg1, s32 arg2) {
    struct UnkAnimSubstruct *sub;

    if (arg2 == 0) {
        sub = (struct UnkAnimSubstruct *)(arg0 + 0x138);
    } else {
        sub = (struct UnkAnimSubstruct *)(arg0 + 0x164);
    }
    if (sub->unk18 != 0 && sub->unk2B != 0) {
        sub->unk10 = arg1;
    }
}

void setAnimSubstructValueIfActive(struct UnkAnimSubstruct *arg0, f32 arg1) {
    if (arg0->unk18 != 0 && arg0->unk2B != 0) {
        arg0->unk10 = arg1;
    }
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F09E0", generatePerpEmitDirectionWithJitter);

u8 tickProgressChannel(void *, f32 *, s32, s32);

u8 stepAndTickProgressChannel(void *arg0, u8 *arg1, f32 arg2, s32 arg3, s32 arg4) {
    f32 m[4][3];

    zmemcpy((u8 *)m, arg1, 0x30);
    m[0][0] += m[1][0] * arg2;
    m[0][1] += m[1][1] * arg2;
    m[0][2] += m[1][2] * arg2;
    return tickProgressChannel(arg0, m[0], arg3, arg4);
}

struct UnkEffectIntensity {
    u8 pad000[0x14C];
    f32 unk14C;
};

f32 getEffectIntensity(struct UnkEffectIntensity *arg0) {
    return arg0->unk14C;
}

s32 setEffectIntensity(struct UnkEffectIntensity *arg0, s32 arg1) {
    *(s32 *)&arg0->unk14C = arg1;
    return 1;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F09E0", triggerCueWithSlotEffect);

s32 copyPipeDelimitedField(char *arg0, s32 arg1, char *arg2) {
    s32 count = 0;

    arg0++;
    while (*arg0 != 0) {
        if (*arg0 == '|') {
            arg0++;
            count++;
        } else if (arg0[1] == 0) {
            count++;
        }
        if (count == arg1) {
            while (*arg0 != 0 && *arg0 != '|') {
                *arg2++ = *arg0++;
            }
            *arg2 = 0;
            if (*arg0 != 0) {
                return arg1 + 1;
            }
            return 0;
        }
        arg0++;
    }
    return 0;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F09E0", copyRandomPipeDelimitedField);

s32 returnZero_800F3258(void) {
    return 0;
}

void tallyMidDetailObject(struct D_80130BB8_type *arg0) {
    if (((arg0->unk14 & 0xFF) >> 6) == 2) {
        missionStats.enemies_destroyed++;
    }
}
