#include "common.h"

#include "main/79E80.h"
#include "main/3F160.h"

typedef struct HmNode {
    struct HmNode *next;
    struct HmNode *prev;
    struct HmNode *parent;
    struct HmNode *child;
    u8 pad10[0xC];
    f32 m[12];
} HmNode;

typedef struct { f32 x, y, z; } HmV3;

typedef struct {
    u16 id;
    u16 pad;
    f32 pos[3];
} HmMsg;

extern u16 D_main_bss_80139574;
extern u8 D_main_bss_80138058[];
HmNode *lookupHmtMaterialByName(void *, s32, void *);
void zmemcpy(u8 *, u8 *, u32);
void mat3x4Multiply(f32 *, f32 *, f32 *);
void normalize_vector(f32 *);
f32 wrapAngleToCyclicRange(f32, f32, void *, void *);
f32 vec3NormalizeInto(f32 *, f32 *);
void quatFromAxisAngle(f32 *, f32 *, f32);
void rotateVec3ByQuat(f32 *, f32 *, f32 *);
void orthonormalizeFrame(void *);
void mat34CrossRowsAndCopyPos(void *, void *, f32);
void addVec3At0x24(void *, f32, f32, f32);
u8 transformVec3ToNpcLocalWithScale(void *, s32, void *, f32, f32 *);

// d is the effect state block (npc->unk04); HF reads a float field of it by offset.
#define HF(o) (*(f32 *)(d + (o)))

s32 heavyMechSubEffectNpcHandler(struct D_80130BB8_type *npc, u16 msg, void *arg) {
    HmV3 v18;
    // The union reproduces the stack slot shared by the three cases (c3/ce padding places their members).
    union {
        f32 tmp[2][12];
        struct {
            f32 buf[10];
            f32 q[4];
            HmMsg m;
        } c3;
        struct {
            u8 pad[0x38];
            f32 p[3];
        } ce;
    } u;
    f32 mm[12];
    u8 *d = (u8 *)npc->unk04;

    switch (msg) {
    case 1: {
        u8 *mat = d + 0x44;
        s32 k;
        HmNode *node;
        HmNode *nx;
        HmNode *n;
        f32 one;
        f32 z;
        f32 (*tp)[12];
        void *src;
        void *dst;

        k = 0;
        *(HmNode **)(d + 4) = lookupHmtMaterialByName((void *)getNpcContextByIndex(*(u16 *)arg)->unk0C, *(s32 *)(arg + 4), 0);
        *(u16 *)d = findFreeNpcSlotByKey(npc->unk16, *(u16 *)arg);
        node = *(HmNode **)(d + 4);
        nx = node->parent;
        tp = u.tmp;
        if (nx == NULL) {
            zmemcpy(mat, node->m, 0x30);
        } else {
            src = node->m;
            node = nx;
            do {
                dst = mat;
                if (node->parent != NULL) {
                    dst = tp[++k & 1];
                }
                mat3x4Multiply(node->m, src, dst);
                src = dst;
            } while ((node = node->parent) != NULL);
        }
        *(HmV3 *)(d + 0x74) = *(HmV3 *)(arg + 0x20);
        one = 1.0f;
        z = 0.0f;
        HF(0x8) = HF(0x68);
        HF(0xC) = HF(0x6C);
        HF(0x10) = HF(0x70);
        HF(0x68) = -HF(0x74);
        HF(0x6C) = -HF(0x78);
        HF(0x70) = -HF(0x7C);
        *(HmV3 *)(d + 0x2C) = *(HmV3 *)(arg + 8);
        HF(0x1C) = one;
        HF(0x24) = one;
        HF(0x80) = -HF(0x34);
        HF(0x18) = z;
        HF(0x14) = z;
        HF(0x28) = z;
        HF(0x20) = z;
        HF(0x84) = z;
        HF(0x88) = HF(0x2C);
        if (HF(0x80) == z && HF(0x88) == z) {
            HF(0x80) = one;
        }
        normalize_vector(d + 0x80);
        HF(0x8C) = *(f32 *)(arg + 0x2C);
        HF(0x38) = *(f32 *)(arg + 0x14);
        HF(0x40) = *(f32 *)(arg + 0x18);
        HF(0x3C) = *(f32 *)(arg + 0x1C);
        HF(0x90) = 0.0f;
        n = *(HmNode **)(d + 4);
        if (n->prev == NULL) {
            if (n->next != NULL) {
                n->next->prev = NULL;
                (*(HmNode **)(d + 4))->parent->child = (*(HmNode **)(d + 4))->next;
            } else {
                n->parent->child = NULL;
            }
        } else {
            if ((n->prev->next = n->next) != NULL) {
                (*(HmNode **)(d + 4))->next->prev = (*(HmNode **)(d + 4))->prev;
            }
        }
        (*(HmNode **)(d + 4))->parent = NULL;
        n = *(HmNode **)(d + 4);
        n->next = n->prev = NULL;
        // Stored through a plain pointer: the load of D_main_bss_80139574 below must not move above it.
        *(u8 **)((u8 *)npc + 8) = d + 8;
        popNpcSlotFromTail(D_main_bss_80139574, npc);
        slotDispatcherIter(npc->unk16, 0xE, 0);
        break;
    }
    case 2:
        destroyNpcSlotChain(*(u16 *)d);
        break;
    case 3: {
        f32 dt = *(f32 *)arg;
        f32 zero;
        f32 r;
        f32 dot;
        f32 kk;
        f32 dd;
        f32 a40;
        f32 a41;
        f32 z2;
        f32 c2c;
        f32 n80;
        f32 a90;
        f32 tz;
        u16 t;

        if (getNextSlotNpcTypeId(*(u16 *)d) == 0xFFFF) {
            goto destroy;
        }
        if (npc->unk08 == NULL) {
            break;
        }
        if (HF(0x40) >= 0.0f && (HF(0x40) = HF(0x40) - dt) < 0.0f) {
            t = getNextSlotNpcTypeId(*(u16 *)d);
            if (t != 0xFFFF) {
                u.c3.m.id = npc->unk16;
                u.c3.m.pos[0] = HF(0x8) + HF(0x74);
                u.c3.m.pos[1] = HF(0xC) + HF(0x78);
                u.c3.m.pos[2] = HF(0x10) + HF(0x7C);
                slotDispatcherIter(t, 0xF, &u.c3.m);
                if (u.c3.m.id == 0xFFFF) {
                    npc->unk08 = NULL;
                }
            }
            if (npc->unk08 == NULL) {
                break;
            }
        destroy:
            destroyNpcSlotByIndex(npc->unk16);
            break;
        }
        HF(0x90) = HF(0x90) + dt;
        r = wrapAngleToCyclicRange(HF(0x8) + HF(0x74), HF(0x10) + HF(0x7C), D_main_bss_80138058, u.c3.buf);
        zero = 0.0f;
        if (r < HF(0xC) + HF(0x78) + zero) {
            kk = vec3NormalizeInto(&v18, d + 0x2C);
            dot = v18.x * u.c3.buf[3] + v18.y * u.c3.buf[4] + v18.z * u.c3.buf[5];
            dd = dot + dot;
            if (zero < dd) {
                if (HF(0x90) < 0.25f) {
                    if (HF(0x2C) * HF(0x2C) + HF(0x34) * HF(0x34) < 0.040000003f) {
                        kk = zero;
                    }
                }
                kk *= HF(0x3C);
                HF(0x90) = 0.0f;
                if (kk < 0.01f) {
                    HF(0x8C) = HF(0x2C) = HF(0x30) = HF(0x34) = HF(0x90);
                } else {
                    a40 = HF(0x40);
                    a90 = HF(0x90);
                    if (a40 < a90) {
                        a41 = a40 + 1.0f;
                        HF(0x40) = a41;
                        if (a90 <= a41) {
                            HF(0x40) = a90;
                            break;
                        }
                    }
                    HF(0x2C) = (v18.x - dd * u.c3.buf[3]) * kk;
                    HF(0x30) = (v18.y - dd * u.c3.buf[4]) * kk;
                    tz = (v18.z - dd * u.c3.buf[5]) * kk;
                    z2 = 0.0f;
                    c2c = HF(0x2C);
                    HF(0x84) = z2;
                    HF(0x88) = c2c;
                    n80 = -tz;
                    HF(0x80) = n80;
                    HF(0x34) = tz;
                    if (n80 == z2 && c2c == z2) {
                        HF(0x80) = 1.0f;
                    }
                    normalize_vector(d + 0x80);
                    HF(0x8C) = HF(0x8C) * HF(0x3C);
                }
            }
        }
        HF(0x8) += HF(0x2C) * dt;
        HF(0xC) += HF(0x30) * dt;
        HF(0x10) += HF(0x34) * dt;
        HF(0x30) += HF(0x38) * dt;
        quatFromAxisAngle(u.c3.q, d + 0x80, HF(0x8C) * dt);
        v18 = *(HmV3 *)(d + 0x14);
        rotateVec3ByQuat(u.c3.q, &v18, d + 0x14);
        v18 = *(HmV3 *)(d + 0x20);
        rotateVec3ByQuat(u.c3.q, &v18, d + 0x20);
        orthonormalizeFrame(d + 8);
        break;
    }
    case 0xE: {
        HmNode *mesh = *(HmNode **)(d + 4);

        mat34CrossRowsAndCopyPos(mm, d + 8, 1.0f);
        addVec3At0x24(mm, HF(0x74), HF(0x78), HF(0x7C));
        mat3x4Multiply(mm, d + 0x44, mesh->m);
        if (arg != NULL) {
            u.ce.p[0] = HF(0x8) + HF(0x74);
            u.ce.p[1] = HF(0xC) + HF(0x78);
            u.ce.p[2] = HF(0x10) + HF(0x7C);
            if (transformVec3ToNpcLocalWithScale(*(void **)arg, 0, u.ce.p, 5.0f, 0)) {
                if ((mesh->next = **(HmNode ***)arg) != NULL) {
                    mesh->next->prev = mesh;
                }
                **(HmNode ***)arg = mesh;
            }
        }
        break;
    }
    }
    return 1;
}

struct UnkChainNode {
    u8 pad00[8];
    struct UnkChainNode *next;
    u8 pad0C[0x10];
    f32 mtx[12];
};
void zmemcpy(u8 *, u8 *, u32);
void mat3x4Multiply(f32 *, f32 *, f32 *);

void concatChildTransformAlongChain(struct UnkChainNode *arg0, f32 *arg1) {
    f32 tmp[2][12];
    f32 *base;
    s32 n = 0;
    f32 *src;
    f32 *dst;
    f32 *prev;

    if (arg0->next == NULL) {
        zmemcpy((u8 *)arg1, (u8 *)arg0->mtx, 0x30);
        return;
    }
    src = arg0->mtx;
    for (arg0 = arg0->next; arg0 != NULL; arg0 = arg0->next) {
        base = tmp[0];
        dst = arg1;
        prev = src;
        if (arg0->next != NULL) {
            n++;
            src = base + ((n & 1) * 12);
            dst = src;
        }
        mat3x4Multiply(arg0->mtx, prev, dst);
        src = dst;
    }
}

void loadSfxAsset(void);
void initWaterSprayParticles(void);

void initWaterSprayEffectAndSfx(void) {
    loadSfxAsset();
    initWaterSprayParticles();
}

void buildRotationMatrixSlot0(f32 (*)[3], f32);
void composeRotationMatrixSlot1(f32 (*)[3], f32);
s16 rand(void);

// Same body as setRandomFacingDirection below, which is defined too late to be inlined here.
static inline void setRandomFacingDirectionInline(f32 *arg0, s16 arg1) {
    f32 m[4][3];

    buildRotationMatrixSlot0(m, rand() % arg1);
    composeRotationMatrixSlot1(m, rand());
    arg0[0] = -m[0][1];
    arg0[1] = -m[1][1];
    arg0[2] = -m[2][1];
}

void spawnNpcWithRandomRotation(f32 *arg0) {
    setRandomFacingDirectionInline(arg0 + 2, 45);
    arg0[2] *= 4.0f;
    arg0[5] = 8.0f;
    arg0[11] = 360.0f;
    arg0[8] = 0;
    arg0[7] = 0.5f;
    arg0[6] = -2.0f;
    arg0[3] *= 4.0f;
    arg0[9] = -0.05f;
    arg0[4] *= 4.0f;
    arg0[10] = 0;
}

struct UnkHeavyMechTemplate {
    u16 unk0;
    u8 pad2[2];
    s32 unk4;
};

struct UnkHeavyMechSource {
    u8 pad00[0x16];
    u16 unk16;
    u8 pad18;
    u8 unk19;
};

s32 heavyMechSubEffectNpcHandler(struct D_80130BB8_type *, u16, void *);

u16 spawnHeavyMechSubEffect(struct UnkHeavyMechTemplate *arg0, struct UnkHeavyMechSource *arg1, s32 arg2) {
    arg0->unk0 = arg1->unk16;
    arg0->unk4 = arg2;
    return spawnNpcOfType(heavyMechSubEffectNpcHandler, arg0, 2, arg1->unk19 + 1);
}

void buildRotationMatrixSlot0(f32 (*)[3], f32);
void composeRotationMatrixSlot1(f32 (*)[3], f32);
s16 rand(void);

void setRandomFacingDirection(f32 *arg0, s16 arg1) {
    f32 m[4][3];

    buildRotationMatrixSlot0(m, rand() % arg1);
    composeRotationMatrixSlot1(m, rand());
    arg0[0] = -m[0][1];
    arg0[1] = -m[1][1];
    arg0[2] = -m[2][1];
}

INCLUDE_ASM("asm/nonmatchings/main/79E80", fake_func_80079CD8);
