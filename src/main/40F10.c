#include "common.h"

#include "main/3F160.h"
#include "main/40F10.h"

INCLUDE_ASM("asm/nonmatchings/main/40F10", allocAndInitParticlePool);

INCLUDE_ASM("asm/nonmatchings/main/40F10", randomBurstNpcHandlerVariant);

INCLUDE_ASM("asm/nonmatchings/main/40F10", spawnNpcFormationWithRandomOrientation);

INCLUDE_ASM("asm/nonmatchings/main/40F10", computeNpcGroupCentroidAndCull);

INCLUDE_ASM("asm/nonmatchings/main/40F10", spawnRandomBurstNpc);

extern void *D_main_bss_80130BD0;
extern void *D_main_bss_80130C04;
extern void *D_main_bss_80130C08;
void rs_free(void *);

void freeNpcBurstSpawnerTables(void) {
    rs_free(D_main_bss_80130BD0);
    rs_free(D_main_bss_80130C08);
    rs_free(D_main_bss_80130C04);
}

INCLUDE_ASM("asm/nonmatchings/main/40F10", initNpcContextFromTransform);

s32 randomBurstNpcHandlerVariant(struct D_80130BB8_type *, u16, void *);

u16 spawnRandomBurstNpcVariantWrapper(void *arg0) {
    return spawnNpcOfType(randomBurstNpcHandlerVariant, arg0, 4, 15);
}

void destroyNpcSlotByIndexU16(u16 arg0) {
    destroyNpcSlotByIndex(arg0);
}

struct UnkChildAttachCtx {
    u8 pad000[0x134];
    void *children[3];
};

void attachChildNpcByIndex(u16 arg0, void *arg1) {
    struct UnkChildAttachCtx *ctx = NULL;
    s32 i;

    if (arg0 != 0xFFFF) {
        slotDispatcherIter(arg0, 0x1000, (UNIDENTIFIED_TYPE *)&ctx);
        if (ctx != NULL) {
            for (i = 0; i < 2; i++) {
                if (ctx->children[i] == NULL) {
                    ctx->children[i] = arg1;
                    ctx->children[i + 1] = NULL;
                    return;
                }
            }
        }
    }
}

struct UnkTargetVec3Words {
    s32 v[3];
};

struct UnkNpcTargetCtx {
    u8 pad000[0x140];
    u16 unk140;
    u8 pad142[2];
    struct UnkTargetVec3Words unk144;
    u8 pad150[0xC];
    f32 unk15C;
};

void assignNpcTargetAndPosition(u16 arg0, u16 arg1, struct UnkTargetVec3Words *arg2, f32 arg3) {
    struct UnkNpcTargetCtx *ctx = NULL;

    if (arg0 != 0xFFFF && arg1 != 0xFFFF) {
        slotDispatcherIter(arg0, 0x1000, (UNIDENTIFIED_TYPE *)&ctx);
        if (ctx != NULL) {
            if (ctx->unk140 == 0xFFFF) {
                ctx->unk140 = findFreeNpcSlotByKey(arg0, arg1);
            }
            if (arg2 != NULL) {
                ctx->unk144 = *arg2;
            }
            ctx->unk15C = arg3;
        }
    }
}

struct UnkNpcVec3Words {
    s32 v[3];
};

struct UnkNpcForwardCtx {
    u8 pad0[4];
    struct UnkNpcVec3Words unk4;
};

void setNpcForwardVectorByIndex(u16 arg0, Vec3f arg1) {
    struct UnkNpcForwardCtx *ctx = NULL;

    if (arg0 != 0xFFFF) {
        slotDispatcherIter(arg0, 0x1000, (UNIDENTIFIED_TYPE *)&ctx);
        if (ctx != NULL) {
            ctx->unk4 = *(struct UnkNpcVec3Words *)arg1;
        }
    }
}

void *resolveNpcContextByIndex(u16 arg0) {
    void *ctx = NULL;

    if (arg0 != 0xFFFF) {
        slotDispatcherIter(arg0, 0x1000, (UNIDENTIFIED_TYPE *)&ctx);
        if (ctx != NULL) {
            return ctx;
        }
    }
    return NULL;
}

INCLUDE_RODATA("asm/nonmatchings/main/40F10", D_main_8003A4C4);

INCLUDE_ASM("asm/nonmatchings/main/40F10", fake_func_80041EEC);
