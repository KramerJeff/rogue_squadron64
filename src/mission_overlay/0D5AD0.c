#include "common.h"

#include "PR/ultratypes.h"

#include "main/1D000.h"

int rand(void);

static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }

struct NpcDebrisTemplate {
    u8 unk00[0x58];
    s32 unk58;      /* 0x58 */
    u8 unk5C[0x10];
    u8 unk6C[0x38]; /* 0x6C */
    s32 unkA4;      /* 0xA4 */
    u8 unkA8[0x20];
    s32 unkC8[4];   /* 0xC8 */
};

struct NpcDebrisContext {
    u8 unk00[0xC];
    Vec3f unk0C;                      /* 0x0C */
    Vec3f unk18;                      /* 0x18 */
    u8 unk24[0x10];
    struct NpcDebrisTemplate *tmpl;   /* 0x34 */
    void *object;                     /* 0x38 */
    u8 unk3C[0x14];
    s32 unk50;                        /* 0x50 */
    s32 unk54;                        /* 0x54 */
    union {
        s32 asInt;
        f32 asFloat;
    } unk58;                          /* 0x58 */
    union {
        s32 asInt;
        f32 asFloat;
    } unk5C;                          /* 0x5C */
    f32 unk60;                        /* 0x60 */
    f32 unk64;                        /* 0x64 */
    f32 unk68;                        /* 0x68 */
    Vec3f unk6C;                      /* 0x6C */
    Vec3f unk78;                      /* 0x78 */
    u8 unk84[0x44];
    u8 unkC8;                         /* 0xC8 */
    u8 unkC9;                         /* 0xC9 */
};

struct NpcDebrisSlot {
    u8 unk00[4];
    struct NpcDebrisContext *ctx;     /* 0x04 */
    u8 unk08[0xC];
    u16 unk14;                        /* 0x14 */
};

struct NpcDebrisParent {
    u8 unk00[0xC];
    struct NpcDebrisTemplate *tmpl;   /* 0x0C */
};

struct NpcDebrisVec3 {
    f32 x, y, z;
};

extern s32 D_main_bss_80137CE4;
void setNpcHealth(void *, u8 *, struct NpcDebrisTemplate *);
void setObjectDetailLevel(void *, s32);
f32 sinf(f32);

void npcInitChildLinkedToParent(struct NpcDebrisSlot *npc, s32 arg1, struct NpcDebrisParent *parent) {
    struct NpcDebrisContext *ctx;
    struct NpcDebrisTemplate *tmpl;

    ctx = npc->ctx;
    tmpl = ctx->tmpl;
    setNpcHealth(ctx->object, tmpl->unk6C, tmpl);
    setObjectDetailLevel(ctx->object, ctx->tmpl->unkA4);
    if (!(npc->unk14 & 0x20)) {
        if ((ctx->unk50 = tmpl->unk58) == 0) {
            if ((ctx->unk50 = (D_main_bss_80137CE4 + (s32 *)tmpl)[0x32]) == 0) {
                ctx->unk50 = 1;
            }
        }
        ctx->unk54 = (D_main_bss_80137CE4 + (s32 *)tmpl)[0x32];
    } else {
        tmpl = parent->tmpl;
        if ((ctx->unk50 = (D_main_bss_80137CE4 + (s32 *)tmpl)[0x32]) == 0) {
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
    *(struct NpcDebrisVec3 *)ctx->unk6C = *(struct NpcDebrisVec3 *)ctx->unk0C;
    *(struct NpcDebrisVec3 *)ctx->unk78 = *(struct NpcDebrisVec3 *)ctx->unk18;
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
    rotateVec3ByQuat(q3, ctx->unk6C, (f32 *)&out);
    *(struct NpcDebrisVec3 *)ctx->unk0C = out;
    rotateVec3ByQuat(q3, ctx->unk78, (f32 *)&out);
    *(struct NpcDebrisVec3 *)ctx->unk18 = out;
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D5AD0", D_mission_overlay_800A760C);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0D5AD0", npcDebrisFieldUpdate);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D5AD0", D_mission_overlay_800A7680);
