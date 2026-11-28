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

struct UnkLosPending {
    f32 unk00;
    f32 unk04;
    f32 unk08;
    f32 unk0C;
    u8 pad10[0xA];
    u16 unk1A;
    u16 unk1C;
    u16 unk1E;
    u8 unk20;
    u8 unk21;
};

struct UnkLosActor {
    u8 pad000[0x114];
    struct UnkLosPending pending;
    u8 pad138[0x60];
    u16 unk198;
};

static inline s32 isVectorWithinConeAndRangeInline(Mat4x3 arg0, f32 arg1, f32 arg2, Vec3f arg3) {
    Vec3f sp10;
    f32 temp_fs1_2;
    f32 temp_fs2;

    sp10[0] = arg3[0] - arg0[0][0];
    sp10[1] = arg3[1] - arg0[0][1];
    sp10[2] = arg3[2] - arg0[0][2];
    temp_fs2 = ((sp10[0] * sp10[0]) + (sp10[2] * sp10[2]));
    if ((arg1 * arg1) < temp_fs2) {
        return 0;
    }
    temp_fs1_2 = vec3Dot(arg0[1], sp10) / (vec3Length(arg0[1]) * vec3Length(sp10));
    if (temp_fs2 < 1.0f && temp_fs1_2 >= 0.0f) {
        return 1;
    }
    if (temp_fs1_2 < arg2) {
        return 0;
    }
    return 1;
}

s32 validateActorTargetLOS(struct UnkLosActor *arg0) {
    struct UnkLosPending *pending = &arg0->pending;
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
        if (idx == none || (getNpcContextByIndex(idx)->unk14 & 0x10)) {
            if (pending->unk20 == 1 && pending->unk1A != none) {
                if (findActiveNpcInSlotChain(pending->unk1C, NULL) != none) {
                    unregisterAndFreeNpcSlot(pending->unk1E, getNpcContextByIndex(pending->unk1E));
                }
                pending->unk1A = none;
                pending->unk1E = none;
                pending->unk20 = 0;
            }
            return 0;
        }
        return isVectorWithinConeAndRangeInline(getNpcContextField8(arg0->unk198), pending->unk0C, pending->unk08, getNpcContextField8(idx));
    }
    return 0;
}

s32 computeActorAnchorDeltaAfterLOS(struct UnkLosActor *arg0) {
    struct UnkLosPending *pending = &arg0->pending;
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
        if (idx == none || (getNpcContextByIndex(idx)->unk14 & 0x10)) {
            if (pending->unk20 == 1 && pending->unk1A != none) {
                if (findActiveNpcInSlotChain(pending->unk1C, NULL) != none) {
                    unregisterAndFreeNpcSlot(pending->unk1E, getNpcContextByIndex(pending->unk1E));
                }
                pending->unk1A = none;
                pending->unk1E = none;
                pending->unk20 = 0;
            }
            return 0;
        }
        return isVectorWithinConeAndRangeInline(getNpcContextField8(arg0->unk198), pending->unk04, arg0->pending.unk00, getNpcContextField8(idx));
    }
    return 0;
}

f32 cosf(f32);

s32 evaluateTargetTrackingVisibility(struct UnkLosActor *arg0, f32 arg1, f32 arg2) {
    struct UnkLosPending *pending = &arg0->pending;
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
        if (idx == none || (getNpcContextByIndex(idx)->unk14 & 0x10)) {
            if (pending->unk20 == 1 && pending->unk1A != none) {
                if (findActiveNpcInSlotChain(pending->unk1C, NULL) != none) {
                    unregisterAndFreeNpcSlot(pending->unk1E, getNpcContextByIndex(pending->unk1E));
                }
                pending->unk1A = none;
                pending->unk1E = none;
                pending->unk20 = 0;
            }
            return 0;
        }
        return isVectorWithinConeAndRangeInline(getNpcContextField8(arg0->unk198), arg1 * 0.25f, cosf(arg2 * 0.017453292f), getNpcContextField8(idx));
    }
    return 0;
}

struct UnkAnimTick {
    f32 unk00;
    f32 unk04;
    f32 unk08;
    f32 unk0C;
    f32 unk10;
    f32 unk14;
    s32 (*unk18)(struct D_80130BB8_type *, s32);
    s16 unk1C;
    s16 unk1E;
    f32 unk20;
    s16 unk24;
    s16 unk26;
    s8 unk28;
    u8 unk29;
    s8 unk2A;
    u8 unk2B;
};

struct UnkAnimTickOwner {
    u8 pad000[0x198];
    u16 unk198;
};

s16 rand(void);

f32 fabsf(f32);
void tickObjectAnimSubstruct(struct UnkAnimTickOwner *, struct UnkAnimTick *, f32, f32);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F09E0", tickObjectAnimSubstruct);

#if 0
// NON_MATCHING: score 2 - scheduling: lwc1 of unk0C is hoisted above abs.s in the final jitter add
void tickObjectAnimSubstruct(struct UnkAnimTickOwner *owner, struct UnkAnimTick *sub, f32 arg2, f32 arg3) {
    f32 t;

    if (sub->unk18 == NULL) {
        return;
    }
    sub->unk0C -= arg2;
    if (!(sub->unk0C <= 0.0f) && !(sub->unk10 > 0.0f)) {
        return;
    }
    if (sub->unk10 > 0.0f) {
        sub->unk10 -= arg2;
        if (sub->unk10 <= 0.0f && sub->unk2B != 0) {
            sub->unk10 = 0.0f;
            sub->unk28++;
            if (sub->unk18(getNpcContextByIndex(owner->unk198), sub->unk28) != 0) {
                sub->unk18 = NULL;
            }
        }
    } else if (sub->unk2B != 0) {
        sub->unk10 = 0.0f;
        sub->unk28 = 0;
        if (sub->unk18(getNpcContextByIndex(owner->unk198), 0) != 0) {
            sub->unk18 = NULL;
        }
        if (++sub->unk1E >= sub->unk1C) {
            if (sub->unk04 != 0.0f) {
                sub->unk2B = 0;
                sub->unk0C = sub->unk04;
                return;
            }
            sub->unk1E = 0;
        }
        sub->unk0C = sub->unk00 / sub->unk1C;
        if (sub->unk08 != 0.0f) {
            t = fabsf(((rand() & 0x7F) - 64.0f) / (64.0f / sub->unk08));
            sub->unk0C = t + sub->unk0C;
        }
    } else {
        sub->unk0C = 0.0f;
        sub->unk2B = 1;
        sub->unk1E = 0;
        sub->unk10 = 0.0f;
        sub->unk28 = 0;
    }
}
#endif

void zmemcpy(u8 *, u8 *, u32);
void transformMeshPartIntoWorld(void *, u8 *);
void computeAnchorRelativePositionByDistanceRatio(Vec3f, Mat4x3, f32, Vec3f);

static inline void *getObjectMeshTransformOrLocalInline(void *arg0, u8 *arg1) {
    struct D_80130BB8_type *ctx = getNpcContextByIndex(findActiveNpcInSlotChain(((u16 *)arg0)[0x98], NULL));

    if (arg1 == NULL || ctx->unk0C == NULL) {
        return ctx->unk08;
    }
    zmemcpy(arg1, (u8 *)ctx->unk08, 0x30);
    transformMeshPartIntoWorld(ctx->unk0C, arg1);
    return arg1;
}

static inline f32 computeTurnVectorTowardTargetInline(Mat4x3 arg0, Vec3f arg1, struct Struct3f *arg2) {
    Vec3f sp10;
    struct Struct3f sp20;
    f32 temp_fs0;

    sp10[0] = arg1[0] - arg0[0][0];
    sp10[1] = arg1[1] - arg0[0][1];
    sp10[2] = arg1[2] - arg0[0][2];
    temp_fs0 = constMinusSinfApprox(vec3Dot(arg0[1], sp10) / (vec3Length(arg0[1]) * vec3Length(sp10))) * 57.29578f;
    vec3Cross((f32 *)&sp20, arg0[1], sp10);
    if (vec3Length((f32 *)&sp20) != 0.0f) {
        normalize_vector((f32 *)&sp20);
    }
    *arg2 = sp20;
    return temp_fs0;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F09E0", resolveNpcAttachmentPos);

#if 0
// NON_MATCHING: score 8 - scheduling: the 0.1f literal load is hoisted above the axis struct copy, so the mov.s misses the bc1t delay slot
void resolveNpcAttachmentPos(void *arg0, Mat4x3 arg1, f32 arg2, f32 arg3) {
    Mat4x3 m;
    struct Struct3f v;
    f32 angle;

    computeAnchorRelativePositionByDistanceRatio(arg1[0], getObjectMeshTransformOrLocalInline(arg0, (u8 *)m), arg2, (f32 *)&v);
    *(struct Struct3f *)m[0] = v;
    angle = computeTurnVectorTowardTargetInline(arg1, m[0], &v);
    if (fabsf(angle) > 0.1f) {
        Vec4f q;

        if (angle > arg3) {
            angle = arg3;
        } else if (angle < -arg3) {
            angle = -arg3;
        }
        quatFromAxisAngleSafe(q, (f32 *)&v, angle);
        rotateVec3ByQuat(q, arg1[1], arg1[1]);
        rotateVec3ByQuat(q, arg1[2], arg1[2]);
    }
}
#endif

static inline void swapFloatKeyWithValue(f32 *keys, u16 *vals, s32 i, s32 j) {
    f32 tk;
    u16 tv;

    tk = keys[i];
    keys[i] = keys[j];
    keys[j] = tk;
    tv = vals[i];
    vals[i] = vals[j];
    vals[j] = tv;
}

void quicksortFloatKeysWithValues(f32 *keys, u16 *vals, s32 left, s32 right) {
    s32 i;
    s32 last;

    if (left < right) {
        swapFloatKeyWithValue(keys, vals, left, (left + right) / 2);
        last = left;
        for (i = left + 1; i <= right; i++) {
            if (keys[i] < keys[left]) {
                swapFloatKeyWithValue(keys, vals, ++last, i);
            }
        }
        swapFloatKeyWithValue(keys, vals, left, last);
        quicksortFloatKeysWithValues(keys, vals, left, last - 1);
        quicksortFloatKeysWithValues(keys, vals, last + 1, right);
    }
}

struct UnkARVec3 {
    s32 v[3];
};

struct UnkViewPointSet {
    s16 count;
    u16 ids[8];
    f32 unk14;
    s16 done;
    f32 curDist;
    f32 dists[8];
    struct findActiveNpcInSlotChain_arg1 iter;
    f32 dir[3];
    struct UnkARVec3 origin;
};

struct UnkViewHit {
    f32 pos[3];
    u8 pad0C[0xC];
    f32 dist;
    f32 scale;
    u8 pad20[8];
};

extern u8 D_main_bss_80138058[];
s32 sampleTerrainAtNpcPosition(void *, f32 *, void *, struct UnkViewHit *);
s32 findSegmentObjectSphereHit(void *, void *, f32 *, struct UnkViewHit *);
u16 revalidateNpcSlotIterator(struct findActiveNpcInSlotChain_arg1 *);

static inline s32 findNextViewPointHit(struct UnkViewPointSet *set, u16 idx) {
    struct UnkViewHit hit;

    while (idx != 0xFFFF) {
        if (findSegmentObjectSphereHit((void *)getNpcContextByIndex(idx)->unk0C, &set->origin, set->dir, &hit)) {
            set->curDist = hit.dist;
            return idx;
        }
        idx = revalidateNpcSlotIterator(&set->iter);
    }
    set->done = 1;
    return 0xFFFF;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F09E0", gatherAndSortNearbyNpcViewPoints);

#if 0
// NON_MATCHING: score 3 - regalloc: the lhu of set->count kept across the loop head lands in a1 instead of v1
s32 gatherAndSortNearbyNpcViewPoints(f32 *arg0, u16 arg1, struct UnkViewPointSet *set) {
    s32 idx;

    set->done = 0;
    set->origin = *(struct UnkARVec3 *)arg0;
    set->curDist = 0;
    set->count = 0;
    set->dir[0] = arg0[3] * set->unk14;
    set->dir[1] = arg0[4] * set->unk14;
    set->dir[2] = arg0[5] * set->unk14;
    {
        struct UnkViewHit hit;

        if (sampleTerrainAtNpcPosition(&set->origin, set->dir, D_main_bss_80138058, &hit)) {
        set->dir[0] = hit.pos[0] - ((f32 *)&set->origin)[0];
        set->dir[1] = hit.pos[1] - ((f32 *)&set->origin)[1];
        set->dir[2] = hit.pos[2] - ((f32 *)&set->origin)[2];
        set->unk14 = hit.scale;
        }
    }
    idx = findNextViewPointHit(set, findActiveNpcInSlotChain(arg1, &set->iter));
    while (set->count < 8 && idx != 0xFFFF) {
        set->dists[set->count] = set->curDist;
        set->ids[set->count] = idx;
        set->count++;
        if (set->done == 0) {
            struct UnkViewHit hit;
            u16 j;

            j = revalidateNpcSlotIterator(&set->iter);
            while (j != 0xFFFF) {
                if (findSegmentObjectSphereHit((void *)getNpcContextByIndex(j)->unk0C, &set->origin, set->dir, &hit)) {
                    set->curDist = hit.dist;
                    idx = j;
                    goto next;
                }
                j = revalidateNpcSlotIterator(&set->iter);
            }
            set->done = 1;
        }
        idx = 0xFFFF;
    next:;
    }
    if (set->count >= 3) {
        quicksortFloatKeysWithValues(set->dists, set->ids, 0, set->count - 1);
    } else if (set->count == 2) {
        f32 a = set->dists[0];
        f32 b = set->dists[1];

        if (b < a) {
            u16 t = set->ids[0];

            set->dists[0] = b;
            set->dists[1] = a;
            set->ids[0] = set->ids[1];
            set->ids[1] = t;
        }
    }
    return set->count;
}
#endif

struct UnkAimCone {
    f32 pos[3];
    f32 dir[3];
    f32 unk18;
    f32 unk1C;
    f32 unk20;
    u8 *unk24;
    u16 unk28;
    u8 unk2A;
    u8 pad2B;
    u16 ids[32];
};

extern u16 D_main_bss_80139560[0x20];
static inline f32 sqrtfAsm(f32 x) {
    f32 r;

    __asm__ volatile("sqrt.s %0,%1" : "=f"(r) : "f"(x));
    return r;
}

s32 acquireNpcTargetsInAimCone(struct UnkAimCone *c) {
    struct findActiveNpcInSlotChain_arg1 iter;
    f32 diff[4];
    f32 dists[32];
    struct D_80130BB8_type *ctx;
    f32 *p;
    f32 cosA;
    f32 d2;
    f32 dot;
    s32 n;
    s32 i;
    u16 idx;

    n = 0;
    i = n;
    cosA = cosf(c->unk18 * 0.017453292f);
    c->ids[0] = 0xFFFF;
    for (; c->unk24[i] != 0xFF; i++) {
        for (idx = findActiveNpcInSlotChain(D_main_bss_80139560[c->unk24[i]], &iter); idx != 0xFFFF; idx = revalidateNpcSlotIterator(&iter)) {
            if (idx == c->unk28) {
                continue;
            }
            ctx = getNpcContextByIndex(idx);
            if (c->unk2A != 0 && (ctx->unk14 & 0x100)) {
                continue;
            }
            if (ctx->unk0C != 0) {
                transformMeshPartIntoWorld((void *)ctx->unk0C, (u8 *)diff);
                p = diff;
            } else {
                p = (f32 *)ctx->unk08;
                if (p == NULL) {
                    continue;
                }
            }
            diff[0] = p[0] - c->pos[0];
            diff[1] = p[1] - c->pos[1];
            diff[2] = p[2] - c->pos[2];
            d2 = diff[0] * diff[0] + diff[1] * diff[1] + diff[2] * diff[2];
            if (!(d2 <= c->unk1C * c->unk1C)) {
                continue;
            }
            if (!(c->unk20 * c->unk20 <= d2)) {
                continue;
            }
            dot = vec3Dot(c->dir, diff) / vec3Length(diff);
            if (!(cosA <= dot)) {
                continue;
            }
            c->ids[n] = idx;
            d2 = sqrtfAsm(d2);
            dists[n] = (1.0f - dot) * 100.0f + d2;
            n++;
            if (n == 32) {
                goto done;
            }
        }
    }
done:
    if (n >= 3) {
        quicksortFloatKeysWithValues(dists, c->ids, 0, n - 1);
    } else if (n == 2) {
        f32 a = dists[0];
        f32 b = dists[1];

        if (b < a) {
            u16 t = c->ids[0];

            dists[0] = b;
            c->ids[0] = c->ids[1];
            dists[1] = a;
            c->ids[1] = t;
        }
    }
    return n;
}

struct UnkProgressOwner {
    u8 pad000[0x136];
    u8 unk136;
    u8 pad137;
    struct UnkAnimTick sub0;
    struct UnkAnimTick sub1;
    u8 pad190[8];
    u16 unk198;
    s16 unk19A;
};

struct UnkDetailObj {
    u8 pad000[0x19A];
    s16 unk19A;
};

extern u16 D_main_bss_8013957C;
s32 gatherAndSortNearbyNpcViewPoints(f32 *, u16, struct UnkViewPointSet *);

static inline s32 getNpcDetailLevelByIndexInline(u16 arg0) {
    struct D_80130BB8_type *ctx = getNpcContextByIndex(arg0);
    struct UnkDetailObj *obj = (struct UnkDetailObj *)ctx->unk10;

    if (obj != NULL) {
        return obj->unk19A;
    }
    return 3 - ((ctx->unk14 & 0xFF) >> 6);
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F09E0", tickProgressChannel);

#if 0
// NON_MATCHING: score 28 - delay slots: r = 0 gets copied into the first switch's j delay slots (target has nops and sets s0 after the div.s); rest matches
u8 tickProgressChannel(struct UnkProgressOwner *arg0, f32 *arg1, s32 arg2, f32 *arg3) {
    struct UnkViewPointSet set;
    f32 range;
    s32 v;
    s32 n;
    s32 i;
    u8 r;

    switch (arg2) {
        case 0:
            v = arg0->sub0.unk24;
            break;
        case 1:
            v = arg0->sub1.unk24;
            break;
        default:
            v = ((struct UnkAnimTick *)arg2)->unk24;
            break;
    }
    range = v / 100.0f;
    set.unk14 = range;
    r = 0;
    n = gatherAndSortNearbyNpcViewPoints(arg1, D_main_bss_8013957C, &set);
    if (set.unk14 != range) {
        r = 1;
        if (arg3 != NULL) {
            *arg3 = set.unk14;
        }
    } else if (arg3 != NULL) {
        *arg3 = 0.0f;
    }
    switch (arg2) {
        case 0:
            arg0->sub0.unk29 = r;
            arg0->sub0.unk20 = set.unk14;
            break;
        case 1:
            arg0->sub1.unk29 = r;
            arg0->sub1.unk20 = set.unk14;
            break;
        default:
            ((struct UnkAnimTick *)arg2)->unk29 = r;
            ((struct UnkAnimTick *)arg2)->unk20 = set.unk14;
            break;
    }
    if (n == 0) {
        return 1;
    }
    if (arg0->unk19A == 1) {
        if (arg0->unk136 == 0) {
            for (i = 0; i < n; i++) {
                if (set.ids[i] == arg0->unk198) {
                    if (i + 1 == n) {
                        return 1;
                    }
                    continue;
                }
                if (getNpcDetailLevelByIndexInline(set.ids[i]) == 1) {
                    break;
                }
                return 1;
            }
        } else {
            for (i = 0; i < n; i++) {
                if (set.ids[i] == arg0->unk198) {
                    if (i + 1 == n) {
                        return 1;
                    }
                    continue;
                }
                if (getNpcDetailLevelByIndexInline(set.ids[i]) != 0) {
                    break;
                }
                return 1;
            }
        }
    } else {
        for (i = 0; i < n; i++) {
            if (set.ids[i] == arg0->unk198) {
                if (i + 1 == n) {
                    return 1;
                }
                continue;
            }
            if (getNpcDetailLevelByIndexInline(set.ids[i]) != 1) {
                break;
            }
            return 1;
        }
    }
    return 0;
}
#endif

struct UnkRayHit {
    f32 pos[3];
    struct UnkARVec3 normal;
    u8 pad18[4];
    f32 dist;
    u8 pad20[8];
};

extern u8 D_mission_overlay_8010B340[];
void sampleTerrainSurfaceAtWorldXz(f32, f32, void *, struct UnkRayHit *);
f32 projectPointOntoObjectSphereHit(void *, f32 *, f32 *);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F09E0", raycastTerrainAndNpcs);

#if 0
// NON_MATCHING: score 18 - regalloc: flags is loaded straight into s1 (target: v0 then copied to s1), group-table pointer set up earlier, first inner loop bottom test inverted
f32 raycastTerrainAndNpcs(f32 *origin, f32 *dir, u16 self, u16 *outIdx, f32 len, f32 minDist, f32 *outDist,
                          struct UnkARVec3 *outNormal, u32 flags, u8 *outFlags) {
    struct UnkRayHit hit;
    struct findActiveNpcInSlotChain_arg1 iter;
    u32 f = flags;
    f32 ray[3];
    struct D_80130BB8_type *ctx;
    u8 *grp;
    u16 idx;
    f32 d;

    *outIdx = self;
    *outFlags = 0;
    if (len == 0.0f) {
        return 0.0f;
    }
    ray[0] = dir[0] * len;
    ray[1] = dir[1] * len;
    ray[2] = dir[2] * len;
    if ((f & 1) && sampleTerrainAtNpcPosition(origin, ray, D_main_bss_80138058, (struct UnkViewHit *)&hit)) {
        ray[0] = hit.pos[0] - origin[0];
        ray[1] = hit.pos[1] - origin[1];
        ray[2] = hit.pos[2] - origin[2];
        *outIdx = 0xFFFF;
        sampleTerrainSurfaceAtWorldXz(hit.pos[0], hit.pos[2], D_main_bss_80138058, &hit);
        *outNormal = hit.normal;
        *outFlags |= 1;
        if (outDist != NULL) {
            *outDist = hit.dist;
        }
        len = hit.dist;
        if (len <= minDist) {
            return len;
        }
    }
    if (f & 2) {
        for (grp = D_mission_overlay_8010B340; grp[0] != 0xFF; grp += 2) {
            if (grp[1] == 0) {
                for (idx = findActiveNpcInSlotChain(D_main_bss_80139560[grp[0]], &iter); idx != 0xFFFF; idx = revalidateNpcSlotIterator(&iter)) {
                    if (idx == self) {
                        break;
                    }
                    ctx = getNpcContextByIndex(idx);
                    if (ctx->unk0C != 0 && findSegmentObjectSphereHit((void *)ctx->unk0C, origin, ray, (struct UnkViewHit *)&hit) && hit.dist < len) {
                        len = hit.dist;
                        *outIdx = idx;
                        *outFlags |= 2;
                        if (len <= minDist) {
                            return len;
                        }
                    }
                }
            } else {
                for (idx = findActiveNpcInSlotChain(D_main_bss_80139560[grp[0]], &iter); idx != 0xFFFF; idx = revalidateNpcSlotIterator(&iter)) {
                    if (idx == self) {
                        break;
                    }
                    ctx = getNpcContextByIndex(idx);
                    if (ctx->unk0C != 0) {
                        d = projectPointOntoObjectSphereHit((void *)ctx->unk0C, origin, ray);
                        if (0.0f < d && d < len) {
                            len = d;
                            *outIdx = idx;
                            *outFlags |= 2;
                            if (len <= minDist) {
                                return len;
                            }
                        }
                    }
                }
            }
        }
    }
    return len;
}
#endif

struct UnkActorRenderOwner {
    u8 pad000[0x198];
    u16 unk198;
    u8 pad19A[2];
    s32 *unk19C;
    s32 *unk1A0;
    union {
        s32 word;
        u8 b[4];
    } unk1A4;
};

struct UnkActorRenderDesc {
    u8 pad00[6];
    u16 unk06;
    u8 pad08[8];
    struct UnkARVec3 unk10;
};

struct UnkObjectiveArgs {
    s32 v[6];
};

void parseDatItemCommon(void *, void *);
void datItemSetObjectiveBooleanCount(s32, s32, s32, s32, s32, s32);

s32 initActorRenderDescriptorIfUninit(struct UnkActorRenderOwner *arg0, u8 arg1, struct UnkActorRenderDesc *arg2, u8 arg3, struct UnkObjectiveArgs *arg4) {
    struct UnkObjectiveArgs *args = arg4;

    if (arg0->unk1A4.b[3] == 0) {
        arg2->unk06 = 0xFFFF;
        if (arg1 == 0 && !(arg0->unk1A4.word & 0xFF00FF00)) {
            if (arg3 == 1) {
                arg2->unk10 = *(struct UnkARVec3 *)getNpcContextField8(arg0->unk198);
            }
            parseDatItemCommon(arg2, &arg2->unk10);
        }
    } else {
        if (arg2->unk06 == arg0->unk198) {
            arg2->unk06 = 0xFFFF;
        }
        if (arg1 == 0 && !(arg0->unk1A4.word & 0xFF00FF00)) {
            if (arg0->unk19C != NULL) {
                (*arg0->unk19C)--;
            }
        } else {
            if (arg0->unk19C != NULL) {
                (*arg0->unk19C)--;
            }
            if (arg0->unk1A0 != NULL) {
                (*arg0->unk1A0)++;
            }
        }
    }
    if (arg0->unk1A4.b[1] != 0 && arg4 != NULL) {
        datItemSetObjectiveBooleanCount(args->v[0], args->v[1], args->v[2], args->v[3], args->v[4], args->v[5]);
    }
    return 1;
}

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

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F09E0", computeTurnVectorTowardTarget);

#if 0
// NON_MATCHING: score 6 - regalloc: the *arg2 = sp20 struct copy uses v1/a3/t0 instead of v0/v1/a3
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
#endif

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F09E0", computeTurnVectorAndDistanceToTarget);

#if 0
// NON_MATCHING: score 6 - regalloc: the *arg2 = sp20 struct copy uses v1/t0/t1 instead of v0/v1/t0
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
#endif

struct UnkTriggerVolume {
    u8 active;
    u8 pad01[7];
    u8 unk08[0x13C];
};

extern struct UnkTriggerVolume D_main_bss_80138D18[];
u8 transformVec3ToNpcLocalWithScale(void *, s32, void *, f32, f32 *);

s32 isPointInsideTriggerVolume(void *arg0, f32 arg1) {
    f32 local[2];
    s32 i;
    struct UnkTriggerVolume *vol;
    f32 *out;

    i = 0;
    out = local;
    vol = D_main_bss_80138D18;
    for (; i < 1; i++) {
        if (vol->active != 0) {
            if (transformVec3ToNpcLocalWithScale(vol->unk08, 0, arg0, arg1, out) != 0) {
                return 1;
            }
        }
        vol++;
    }
    return 0;
}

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

struct UnkActorMotion {
    u8 pad000[0x114];
    f32 unk114;
    f32 unk118;
    f32 unk11C;
    f32 unk120;
    f32 unk124;
    u8 pad128[0xD];
    u8 unk135;
    u8 unk136;
    u8 unk137;
};

f32 cosf(f32);
s16 rand(void);

void initActorMotionParams(struct UnkActorMotion *arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4) {
    f32 t;

    arg0->unk114 = cosf(arg1 * 0.017453292f);
    arg0->unk118 = arg2 * 0.25f;
    arg0->unk11C = cosf(arg3 * 0.017453292f);
    arg0->unk120 = arg4 * 0.25f;
    t = (s16)(rand() % 30) * 0.033333335f;
    arg0->unk136 = 0;
    arg0->unk137 = 0;
    arg0->unk135 = 1;
    arg0->unk124 = t;
}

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

struct UnkAnimSubFull {
    f32 unk00;
    f32 unk04;
    f32 unk08;
    f32 unk0C;
    f32 unk10;
    f32 unk14;
    s32 unk18;
    s16 unk1C;
    s16 unk1E;
    s32 unk20;
    s16 unk24;
    s16 unk26;
    u8 unk28;
    u8 unk29;
    s8 unk2A;
    u8 unk2B;
};

static inline void animSubInit(struct UnkAnimSubFull *sub, f32 arg1, f32 arg2, f32 arg3, f32 arg4, s32 arg5, f32 arg7, f32 arg8, f32 arg9) {
    s16 t;

    sub->unk00 = arg1;
    sub->unk04 = arg2;
    t = arg3;
    sub->unk1C = t;
    if (t == 0) {
        sub->unk1C = t + 1;
    }
    sub->unk08 = arg4;
    sub->unk18 = arg5;
    sub->unk0C = 0.0f;
    sub->unk2B = 1;
    sub->unk1E = 0;
    sub->unk10 = 0;
    sub->unk28 = 0;
    sub->unk14 = 1.0f;
    sub->unk24 = arg8 * 100.0f;
    sub->unk26 = arg7 * 100.0f;
    if (arg9 > 45.0f) {
        arg9 = 45.0f;
    }
    sub->unk29 = 0;
    sub->unk20 = 0;
    sub->unk2A = arg9 * 2.8222222f;
}

void initObjectAnimSubstruct(u8 *arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, s32 arg5, s32 arg6, f32 arg7, f32 arg8, f32 arg9) {
    struct UnkAnimSubFull *sub;

    if (arg6 == 0) {
        sub = (struct UnkAnimSubFull *)(arg0 + 0x138);
    } else {
        sub = (struct UnkAnimSubFull *)(arg0 + 0x164);
    }
    animSubInit(sub, arg1, arg2, arg3, arg4, arg5, arg7, arg8, arg9);
}


void initAnimSubstructFromParams(struct UnkAnimSubFull *sub, f32 arg1, f32 arg2, f32 arg3, f32 arg4, s32 arg5, f32 arg7, f32 arg8, f32 arg9) {
    s16 t;

    sub->unk00 = arg1;
    sub->unk04 = arg2;
    t = arg3;
    sub->unk1C = t;
    if (t == 0) {
        sub->unk1C = t + 1;
    }
    sub->unk08 = arg4;
    sub->unk18 = arg5;
    sub->unk0C = 0.0f;
    sub->unk2B = 1;
    sub->unk1E = 0;
    sub->unk10 = 0;
    sub->unk28 = 0;
    sub->unk14 = 1.0f;
    sub->unk24 = arg8 * 100.0f;
    sub->unk26 = arg7 * 100.0f;
    if (arg9 > 45.0f) {
        arg9 = 45.0f;
    }
    sub->unk29 = 0;
    sub->unk20 = 0;
    sub->unk2A = arg9 * 2.8222222f;
}

void applyToObjectSubstructByFlag(u8 *arg0, f32 arg1, f32 arg2, s32 arg3) {
    u8 *sub;

    if (arg3 == 0) {
        sub = arg0 + 0x138;
    } else {
        sub = arg0 + 0x164;
    }
    tickObjectAnimSubstruct((struct UnkAnimTickOwner *)arg0, (struct UnkAnimTick *)sub, arg1, arg2);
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

struct UnkEmitter {
    u8 pad000[0x162];
    s8 unk162;
};

extern f32 D_mission_overlay_8010C470;
extern f32 D_mission_overlay_8010C474;

void generatePerpEmitDirectionWithJitter(struct UnkEmitter *arg0, f32 *arg1, u8 arg2) {
    Vec3f axis;
    Vec4f q;
    Vec4f qa;
    Vec4f qb;
    f32 *up;
    f32 *fwd;
    f32 scale;

    if (arg0->unk162 != 0) {
        up = arg1 + 6;
        fwd = arg1 + 3;
        vec3Cross(axis, up, fwd);
        if (arg2 == 0) {
            scale = arg0->unk162 * 0.35433072f;
            D_mission_overlay_8010C470 = ((rand() & 0x7F) - 64.0f) / (64.0f / scale);
            D_mission_overlay_8010C474 = ((rand() & 0x7F) - 64.0f) / (64.0f / scale);
        }
        quatFromAxisAngle(qa, axis, D_mission_overlay_8010C470);
        quatFromAxisAngle(qb, up, D_mission_overlay_8010C474);
        quatMultiply(qb, qa, q);
        rotateVec3ByQuat(q, fwd, fwd);
        rotateVec3ByQuat(q, up, up);
    }
}

u8 tickProgressChannel(struct UnkProgressOwner *, f32 *, s32, f32 *);

u8 stepAndTickProgressChannel(void *arg0, u8 *arg1, f32 arg2, s32 arg3, s32 arg4) {
    f32 m[4][3];

    zmemcpy((u8 *)m, arg1, 0x30);
    m[0][0] += m[1][0] * arg2;
    m[0][1] += m[1][1] * arg2;
    m[0][2] += m[1][2] * arg2;
    return tickProgressChannel(arg0, m[0], arg3, (f32 *)arg4);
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

struct UnkCueMsg {
    s16 unk00;
    u8 pad02[0x16];
    f32 unk18;
    s8 unk1C;
    u8 pad1D[3];
};

u16 dispatchCueByCategory(s32, u16, s32, s32, u8, f32, f32);

u16 triggerCueWithSlotEffect(struct UnkNpcRenderSource *arg0, s32 arg1, s32 arg2, s32 arg3, u8 arg4, f32 arg5, f32 arg6) {
    struct UnkCueMsg msg;
    u16 cue;

    cue = dispatchCueByCategory(arg1, arg0->unk198, arg2, arg3, arg4, arg5, getEffectIntensity((struct UnkEffectIntensity *)arg0));
    if (arg6 >= 0.0f) {
        msg.unk18 = arg6;
        if (arg6 == 0.0f) {
            msg.unk1C = 2;
        } else {
            msg.unk1C = 1;
        }
        msg.unk00 = 2;
        slotDispatcherIter(cue, 10, (UNIDENTIFIED_TYPE *)&msg);
    }
    return cue;
}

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

s16 rand(void);

static inline s32 copyPipeFieldInline(char *src, char *dst, s32 n) {
    s32 count = 0;
    char c;

    src++;
    for (c = *src; c != 0; c = *src) {
        if (c == '|') {
            src++;
            count++;
        } else if (src[1] == 0) {
            count++;
        }
        if (count == n) {
            while (*src != 0 && *src != '|') {
                *dst++ = *src++;
            }
            *dst = 0;
            if (*src != 0) {
                return n + 1;
            }
            return 0;
        }
        src++;
    }
    return 0;
}

s32 copyRandomPipeDelimitedField(char *arg0, char *arg1) {
    if (*arg0 != 0) {
        s32 n = (s16)rand() % *arg0;
        return copyPipeFieldInline(arg0, arg1, n);
    }
    *arg1 = 0;
    return 0;
}

s32 returnZero_800F3258(void) {
    return 0;
}

void tallyMidDetailObject(struct D_80130BB8_type *arg0) {
    if (((arg0->unk14 & 0xFF) >> 6) == 2) {
        missionStats.enemies_destroyed++;
    }
}
