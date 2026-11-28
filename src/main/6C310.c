#include "common.h"

#include "player.h"

#include "main/6C310.h"
#include "main/3F160.h"
#include "main/02420.h"
#include "main/1EE30.h"
#include "main/55AF0.h"
#include "main/64EA0.h"
#include "textures.h"
#include "main/04080.h"
#include "main/6B8B0.h"
#include "main/bss_80130BD0.h"

// main/1D000.h cannot be included: main/1EE30.h uses the same MAIN_1D000_H guard
void addVec3At0x24(Mat4x3, f32, f32, f32);
void initVec4TripletFromArgs(Mat4x3, f32, f32, f32);
void composeRotationMatrixSlot0(Mat4x3, f32);
void composeRotationMatrixSlot1(Mat4x3, f32);
void composeRotationMatrixSlot2(Mat4x3, f32);

// Interim BSS externs
extern u16 D_main_bss_8013A528[14];

struct CraftShadowQuad {
    u8 pad0[8];
    s32 tex;  /* 0x08 */
    u8 padC[8];
    s16 u14;  /* 0x14 */
    s16 pad16;
    s16 u18;  /* 0x18 */
    s16 pad1A;
    s16 u1C;  /* 0x1C */
    s16 pad1E;
    s16 u20;  /* 0x20 */
    u8 pad22[5];
    u8 alpha; /* 0x27 */
}; // size 0x28

struct CraftNpcCtx {
    f32 unk0;          /* 0x000 */
    f32 unk4;          /* 0x004 */
    f32 unk8;          /* 0x008 */
    f32 unkC;          /* 0x00C */
    f32 unk10;         /* 0x010 */
    f32 unk14;         /* 0x014 */
    f32 unk18;         /* 0x018 */
    s16 unk1C;         /* 0x01C */
    s16 unk1E;         /* 0x01E */
    s32 unk20;         /* 0x020 */
    s32 unk24;         /* 0x024 */
    s32 unk28;         /* 0x028 */
    s32 unk2C;         /* 0x02C */
    void *unk30;       /* 0x030 */
    s32 unk34;         /* 0x034 */
    u8 pad38[0x60 - 0x38];
    f32 unk60;         /* 0x060 */
    f32 unk64;         /* 0x064 */
    f32 unk68;         /* 0x068 */
    s32 unk6C;         /* 0x06C */
    s32 unk70;         /* 0x070 */
    s32 unk74;         /* 0x074 */
    union {
        u32 w;
        struct {
            u32 hi : 4;
            u32 mode : 3;
            u32 lo : 25;
        } b;
    } unk78;           /* 0x078 */
    s32 unk7C;         /* 0x07C */
    s32 unk80;         /* 0x080 */
    s32 unk84;         /* 0x084 */
    s32 unk88;         /* 0x088 */
    void *unk8C;       /* 0x08C */
    void *unk90;       /* 0x090 */
    s32 unk94;         /* 0x094 */
    u8 pad98[0xC8 - 0x98];
    s32 unkC8;         /* 0x0C8 */
    s32 unkCC;         /* 0x0CC */
    void *unkD0;       /* 0x0D0 */
    s32 unkD4;         /* 0x0D4 */
    struct CraftShadowQuad quads[4]; /* 0x0D8 */
    f32 grid[9][3];    /* 0x178 */
}; // size 0x1E4

struct SplineWalkerState {
    volatile f32 pos[3];      /* 0x00 */
    struct CraftNpcCtx *ctx;  /* 0x0C */
};

struct SplineWalkerArgs {
    void *unk0;
    union {
        f32 f;
        void *p;
    } unk4, unk8;
    u16 unkC;
};

extern f32 D_main_8003C9A0;
extern volatile u16 D_main_bss_80139594;

struct CraftNpcCtx *allocateAndInitCraftNpcContext(f32, f32, u16);
struct CraftNode;
struct BankingBasis;
void advanceNpcOnCurvedPath(struct CraftNode **, void *, struct BankingBasis *, struct CraftNpcCtx *);
s32 isNpcWithinActiveReferenceRange(void *);

struct StubMarkerState {
    volatile f32 pos[3];      /* 0x00 */
    struct CraftNpcCtx *ctx;  /* 0x0C */
    f32 timer;                /* 0x10 */
};

union F32OrPtr {
    f32 f;
    void *p;
};

struct StubMarkerArgs {
    union F32OrPtr unk0;
    union F32OrPtr unk4;
    union F32OrPtr unk8;
    union F32OrPtr unkC;
    u16 unk10;
};

struct CurvePathParams {
    f32 v[12];
};

extern volatile u16 D_main_bss_80139574;

extern u8 D_main_800A09C0[];

void zmemcpy(void *, void *, u32);

struct DebrisMeshObj {
    u8 pad0[0x34];
    f32 scale; /* 0x34 */
};

struct DebrisMesh {
    struct DebrisMeshObj *obj; /* 0x00 */
    u8 pad4[0x28 - 0x4];
    Mat4x3 mtx;                /* 0x28 */
};

struct DebrisParams {
    u8 pad0[0x1C];
    f32 rot[3];            /* 0x1C */
    f32 scale[3];          /* 0x28 */
    u8 pad34[0x5C - 0x34];
    char *name;            /* 0x5C */
    u8 pad60[0x90 - 0x60];
    s32 variant;           /* 0x90 */
    f32 scaleOverride[3];  /* 0x94 */
};

struct DebrisState {
    f32 pos[3];                  /* 0x00 */
    u8 padC[0x30 - 0xC];
    struct DebrisMesh *mesh;     /* 0x30 */
    struct DebrisParams *params; /* 0x34 */
};

extern char D_main_8003C9D0[];
extern char D_main_8003C9DC[];
extern char D_main_8003C9E8[];
extern char D_main_8003C9F4[];
void releaseMeshAsset(struct DebrisMesh *);
struct DebrisMesh *walkMeshdef0List(char *);

struct BankingBasis {
    f32 pos[3];  /* 0x00 */
    f32 fwd[3];  /* 0x0C */
    f32 up[3];   /* 0x18 */
};

extern u8 D_main_bss_80138058[];
f32 wrapAngleToCyclicRange(f32, f32, void *, void *);
void applyCentripetalBankingToNpcCorners(f32 *, struct CraftNpcCtx *, struct BankingBasis *, f32, f32);

#define ABS(x) ((x) < 0 ? -(x) : (x))

struct CraftNode {
    struct CraftNode *next;  /* 0x00 */
    struct CraftNode **prev; /* 0x04 */
};

struct CraftPrimList {
    s32 unk0;
    s32 unk4;
    struct CraftShadowQuad *quads; /* 0x08 */
    u32 count;                     /* 0x0C */
};

struct CurvedPathRefA {
    u8 pad0[0x10];
    f32 unk10;
    u8 pad14[4];
    f32 unk18;
};

struct CurvedPathRefB {
    u8 pad0[0x4C];
    f32 pos[3]; /* 0x4C */
};

extern struct CurvedPathRefA *D_main_bss_80136E08;
extern struct CurvedPathRefB *D_main_bss_80138D1C;
extern u32 D_main_bss_8013A524;
extern u16 D_main_bss_8013A520;
extern u32 D_main_bss_8013889C;
u8 transformVec3ToNpcLocalWithScale(void *, s32, void *, f32, f32 *);
s32 sampleTerrainAtNpcPosition(f32 *, f32 *, void *, void *);
void setVec3At0x24(Mat4x3, f32, f32, f32);

extern char D_main_8003C960[];

void loadCraftShadowTextures(s32 idx) {
    struct material_entry mat;
    struct full_image_header *hdr;
    struct texture_entry *tex;
    u8 *asset;
    s32 i;

    if (D_main_bss_8013A528[idx] == 0xFFFF) {
        asset = load_asset(D_main_8003C960);
        while (1) {
            hdr = (struct full_image_header *)asset;
            for (i = 0; i < idx; i++) {
                hdr = (struct full_image_header *)(((u32)hdr + hdr->image_size + 7) & ~3);
            }
            tex = &hdr->ent;
            full_header_image_offset_convert(tex, (u32)tex);
            hdr->ent.flags_type |= 0x2000;
            mat.material_type = 1;
            mat.material_name[0] = 0;
            D_main_bss_8013A528[idx] = registerHmtTextureInTable(&mat, tex, 1);
            if (D_main_bss_8013A528[9] == 0xFFFF) {
                idx = 9;
            } else if (D_main_bss_8013A528[10] == 0xFFFF) {
                idx = 10;
            } else if (D_main_bss_8013A528[11] == 0xFFFF) {
                idx = 11;
            } else if (D_main_bss_8013A528[12] == 0xFFFF) {
                idx = 12;
            } else {
                break;
            }
        }
        rs_free(asset);
    }
}

// TODO: D_main_8003C960 ("pl_crafts/shadows_TM") is only used by C code in this file, through an extern.
// It should become a literal or const there; until then its bytes are emitted here.
__asm__(".section .rodata\n"
        ".align 2\n"
        ".globl D_main_8003C960\n"
        "D_main_8003C960:\n"
        ".word 0x706C5F63\n"
        ".word 0x72616674\n"
        ".word 0x732F7368\n"
        ".word 0x61646F77\n"
        ".word 0x735F544D\n"
        ".word 0x00000000\n"
        ".section .text\n");

INCLUDE_ASM("asm/nonmatchings/main/6C310", applyCentripetalBankingToNpcCorners);

#if 0
// NON_MATCHING: score 2 - rodata-blocked, .text identical (0.5f is D_main_8003C978)
void applyCentripetalBankingToNpcCorners(f32 *pos, struct CraftNpcCtx *ctx, struct BankingBasis *basis, f32 arg3, f32 arg4) {
    f32 side[3];
    f32 w;
    f32 l;
    f32 (*g)[3];

    w = ctx->unk8;
    l = ctx->unkC;
    g = ctx->grid;
    if (basis->up[1] >= 0.0f) {
        side[0] = (basis->up[1] * basis->fwd[2] - basis->up[2] * basis->fwd[1]) * w;
        side[1] = (basis->up[2] * basis->fwd[0] - basis->up[0] * basis->fwd[2]) * w;
        side[2] = (basis->up[0] * basis->fwd[1] - basis->up[1] * basis->fwd[0]) * w;
    } else {
        side[0] = -(basis->up[1] * basis->fwd[2] - basis->up[2] * basis->fwd[1]) * w;
        side[1] = -(basis->up[2] * basis->fwd[0] - basis->up[0] * basis->fwd[2]) * w;
        side[2] = -(basis->up[0] * basis->fwd[1] - basis->up[1] * basis->fwd[0]) * w;
    }
    g[0][0] = basis->fwd[0] * l - side[0];
    g[0][2] = basis->fwd[2] * l - side[2];
    g[2][0] = basis->fwd[0] * l + side[0];
    g[2][2] = basis->fwd[2] * l + side[2];
    g[6][0] = -basis->fwd[0] * l - side[0];
    g[6][2] = -basis->fwd[2] * l - side[2];
    g[8][0] = -basis->fwd[0] * l + side[0];
    g[8][2] = -basis->fwd[2] * l + side[2];
    g[0][1] = wrapAngleToCyclicRange(pos[0] + g[0][0], pos[2] + g[0][2], D_main_bss_80138058, NULL) - pos[1];
    g[2][1] = wrapAngleToCyclicRange(pos[0] + g[2][0], pos[2] + g[2][2], D_main_bss_80138058, NULL) - pos[1];
    g[6][1] = wrapAngleToCyclicRange(pos[0] + g[6][0], pos[2] + g[6][2], D_main_bss_80138058, NULL) - pos[1];
    g[8][1] = wrapAngleToCyclicRange(pos[0] + g[8][0], pos[2] + g[8][2], D_main_bss_80138058, NULL) - pos[1];
    g[1][0] = g[0][0] + (g[2][0] - g[0][0]) * 0.5f;
    g[1][2] = g[0][2] + (g[2][2] - g[0][2]) * 0.5f;
    g[3][0] = g[0][0] + (g[6][0] - g[0][0]) * 0.5f;
    g[3][2] = g[0][2] + (g[6][2] - g[0][2]) * 0.5f;
    g[4][0] = g[0][0] + (g[8][0] - g[0][0]) * 0.5f;
    g[4][2] = g[0][2] + (g[8][2] - g[0][2]) * 0.5f;
    g[5][0] = g[8][0] + (g[2][0] - g[8][0]) * 0.5f;
    g[5][2] = g[8][2] + (g[2][2] - g[8][2]) * 0.5f;
    g[7][0] = g[8][0] + (g[6][0] - g[8][0]) * 0.5f;
    g[7][2] = g[8][2] + (g[6][2] - g[8][2]) * 0.5f;
    g[1][1] = wrapAngleToCyclicRange(pos[0] + g[1][0], pos[2] + g[1][2], D_main_bss_80138058, NULL) - pos[1];
    g[3][1] = wrapAngleToCyclicRange(pos[0] + g[3][0], pos[2] + g[3][2], D_main_bss_80138058, NULL) - pos[1];
    g[4][1] = wrapAngleToCyclicRange(pos[0] + g[4][0], pos[2] + g[4][2], D_main_bss_80138058, NULL) - pos[1];
    g[5][1] = wrapAngleToCyclicRange(pos[0] + g[5][0], pos[2] + g[5][2], D_main_bss_80138058, NULL) - pos[1];
    g[7][1] = wrapAngleToCyclicRange(pos[0] + g[7][0], pos[2] + g[7][2], D_main_bss_80138058, NULL) - pos[1];
}
#endif

INCLUDE_ASM("asm/nonmatchings/main/6C310", allocateAndInitCraftNpcContext);

#if 0
// NON_MATCHING: score 8 - rodata-blocked (2.0f/1.0f/0.5f = D_main_8003C97C/80/84); also addiu a0,s1,0x6C scheduled 3 insns early
struct CraftNpcCtx *allocateAndInitCraftNpcContext(f32 a, f32 b, u16 type) {
    struct CraftNpcCtx *ctx;
    u16 *tbl;
    u16 tex;

    ctx = rs_malloc(sizeof(struct CraftNpcCtx), 0);
    loadCraftShadowTextures(type & 0xF);
    tbl = D_main_bss_8013A528;
    tex = tbl[type & 0xF];
    ctx->unk80 = 9;
    ctx->unk8C = &ctx->unkC8;
    ctx->unk20 = ctx->unk24 = ctx->unk28 = ctx->unk2C = 0;
    ctx->unk30 = &ctx->unk6C;
    ctx->unk34 = 0;
    ctx->unk6C = ctx->unk70 = 0;
    ctx->unk74 = 0;
    ctx->unk78.w = 0x02960001;
    ctx->unk84 = ctx->unk7C = ctx->unk88 = 0;
    ctx->unk90 = &ctx->quads[4];
    ctx->unk94 = 0;
    clearStructPair2C30((struct meshdef1 *)&ctx->unk6C);
    ctx->unkC8 = ctx->unkCC = 0;
    ctx->unkD0 = ctx->quads;
    ctx->unkD4 = 4;
    zmemcpy(ctx->quads, D_main_800A09C0, sizeof(ctx->quads));
    ctx->quads[0].tex = ctx->quads[1].tex = ctx->quads[2].tex = ctx->quads[3].tex = tex << 16;
    if (tex == tbl[5] || tex == tbl[12]) {
        ctx->quads[0].u1C = ctx->quads[0].u20 = ctx->quads[1].u14 = ctx->quads[1].u18 =
            ctx->quads[2].u1C = ctx->quads[2].u20 = ctx->quads[3].u14 = ctx->quads[3].u18 = 0x800;
        ctx->quads[1].u1C = ctx->quads[1].u20 = ctx->quads[3].u1C = ctx->quads[3].u20 = 0x1000;
    }
    ctx->unk8 = a;
    ctx->unkC = b;
    ctx->unk1C = 0;
    ctx->unk1E = 0xFF;
    ctx->unk0 = ctx->unk4 = 0.0f;
    ctx->unk14 = 2.0f;
    ctx->unk18 = 1.0f;
    ctx->unk10 = 0.5f;
    return ctx;
}
#endif

INCLUDE_ASM("asm/nonmatchings/main/6C310", advanceNpcOnCurvedPath);

#if 0
// NON_MATCHING: score 12 - rodata-blocked, .text identical (D_main_8003C988..C99C: 2^31 x4, 1.0f, 0.5f)
void advanceNpcOnCurvedPath(struct CraftNode **head, void *ref, struct BankingBasis *path, struct CraftNpcCtx *ctx) {
    f32 pos[3];
    f32 delta[3];
    f32 t;
    u8 alpha;
    u32 i;
    struct CraftPrimList *list;
    struct CraftShadowQuad *q;
    struct CraftNode *next;

    if (path != NULL) {
        pos[0] = path->pos[0] + path->fwd[0] * ctx->unk4 + (path->up[1] * path->fwd[2] - path->up[2] * path->fwd[1]) * ctx->unk0;
        pos[2] = path->pos[2] + path->fwd[2] * ctx->unk4 + (path->up[0] * path->fwd[1] - path->up[1] * path->fwd[0]) * ctx->unk0;
        pos[1] = wrapAngleToCyclicRange(pos[0], pos[2], D_main_bss_80138058, NULL);
        t = (pos[1] - path->pos[1]) * ctx->unk10;
        pos[0] += D_main_bss_80136E08->unk10 * t;
        pos[2] += D_main_bss_80136E08->unk18 * t;
        pos[1] = wrapAngleToCyclicRange(pos[0], pos[2], D_main_bss_80138058, NULL);
    } else {
        pos[0] = ctx->unk60;
        pos[1] = ctx->unk64;
        pos[2] = ctx->unk68;
    }
    if (head != NULL && !transformVec3ToNpcLocalWithScale(ref, 0, pos, 1.0f, NULL)) {
        return;
    }
    if (--ctx->unk1C <= 0) {
        if (D_main_bss_8013A524 != D_main_bss_8013889C) {
            D_main_bss_8013A524 = D_main_bss_8013889C;
            D_main_bss_8013A520 = 0;
        }
        if (D_main_bss_8013A520 < 3) {
            delta[0] = D_main_bss_80138D1C->pos[0] - pos[0];
            delta[1] = D_main_bss_80138D1C->pos[1] - pos[1];
            delta[2] = D_main_bss_80138D1C->pos[2] - pos[2];
            D_main_bss_8013A520++;
            if (sampleTerrainAtNpcPosition(pos, delta, D_main_bss_80138058, NULL)) {
                ctx->unk1E = -ABS(ctx->unk1E);
            } else if (ctx->unk1E <= 0) {
                if (ctx->unk1E != 0) {
                    ctx->unk1E = -ctx->unk1E;
                } else {
                    ctx->unk1E = 1;
                }
            }
            ctx->unk1C = (rand() & 7) + 4;
        } else {
            ctx->unk1C = rand() & 7;
        }
    }
    if (ctx->unk1E == 0) {
        return;
    }
    if (ctx->unk1E < 0) {
        ctx->unk1E += 0x20;
        if (ctx->unk1E >= 0) {
            ctx->unk1E = 0;
        }
    } else {
        ctx->unk1E += 0x20;
        if (ctx->unk1E >= 0x100) {
            ctx->unk1E = 0xFF;
        }
    }
    if (path == NULL) {
        alpha = (u32)(ctx->unk18 * ABS(ctx->unk1E));
        list = (struct CraftPrimList *)&ctx->unkC8;
        q = list->quads;
        for (i = 0; i < list->count; i++) {
            q->alpha = alpha;
            q++;
        }
    } else {
        t = 1.0f - (pos[1] - path->pos[1]) / ctx->unk14;
        if (t < 0.0f) {
            return;
        }
        if (1.0f < t) {
            t = 1.0f;
        }
        t *= ctx->unk18;
        alpha = (u32)(t * ABS(ctx->unk1E));
        list = (struct CraftPrimList *)&ctx->unkC8;
        q = list->quads;
        for (i = 0; i < list->count; i++) {
            q->alpha = alpha;
            q++;
        }
        applyCentripetalBankingToNpcCorners(pos, ctx, path, 0.5f, 0.5f);
        setVec3At0x24((f32 (*)[3])((u8 *)ctx + 0x3C), pos[0], pos[1], pos[2]);
    }
    if (head != NULL) {
        next = *head;
        ((struct CraftNode *)&ctx->unk20)->next = next;
        if (next != NULL) {
            next->prev = &((struct CraftNode *)&ctx->unk20)->next;
        }
        *head = (struct CraftNode *)&ctx->unk20;
        ((struct CraftNode *)&ctx->unk20)->prev = NULL;
    }
}
#endif

INCLUDE_ASM("asm/nonmatchings/main/6C310", splineWalkerCraftNpcHandler);

#if 0
// NON_MATCHING: score 2 - rodata-blocked, .text identical (100.0f is D_main_8003C9A0); volatiles needed for scheduling
s32 splineWalkerCraftNpcHandler(struct D_80130BB8_type *self, u16 msg, void *arg) {
    struct SplineWalkerState *state = (struct SplineWalkerState *)self->unk04;
    struct SplineWalkerArgs *args = arg;
    struct CraftNpcCtx *ctx;

    switch (msg) {
        case 1:
            ctx = allocateAndInitCraftNpcContext(args->unk4.f, args->unk8.f, args->unkC);
            state->ctx = ctx;
            if (ctx == NULL) {
                destroyNpcSlotByIndex(self->unk16);
                return 1;
            }
            ctx->unk10 = 0.0f;
            ctx->unk14 = 100.0f;
            advanceNpcOnCurvedPath(NULL, NULL, args->unk0, ctx);
            ctx->unk78.b.mode = 4;
            state->pos[0] = ctx->unk60;
            state->pos[1] = ctx->unk64;
            state->pos[2] = ctx->unk68;
            popNpcSlotFromTail(D_main_bss_80139594, self);
            return 1;
        case 2:
            rs_free(state->ctx);
            return 1;
        case 4:
            if (!isNpcWithinActiveReferenceRange(state)) {
                destroyNpcSlotByIndex(self->unk16);
                return 1;
            }
            advanceNpcOnCurvedPath(args->unk8.p, args->unk0, NULL, state->ctx);
            break;
    }
    return 1;
}
#endif

INCLUDE_ASM("asm/nonmatchings/main/6C310", stubNpcHandler);

#if 0
// NON_MATCHING: score 6 - rodata-blocked, .text identical (1.0f/100.0f/0.5f are D_main_8003C9A4/A8/AC)
s32 stubNpcHandler(struct D_80130BB8_type *self, u16 msg, void *arg) {
    struct StubMarkerState *state = (struct StubMarkerState *)self->unk04;
    struct StubMarkerArgs *args = arg;
    struct CraftNpcCtx *ctx;
    struct CurvePathParams params;
    f32 t;

    switch (msg) {
        case 1:
            state->timer = 1.0f;
            ctx = allocateAndInitCraftNpcContext(args->unk8.f, args->unkC.f, args->unk10);
            state->ctx = ctx;
            if (ctx == NULL) {
                destroyNpcSlotByIndex(self->unk16);
                return 1;
            }
            ctx->unk18 = state->timer;
            ctx->unk10 = 0.0f;
            ctx->unk14 = 100.0f;
            params.v[0] = args->unk0.f;
            params.v[1] = 0.0f;
            params.v[2] = args->unk4.f;
            params.v[3] = 0.0f;
            params.v[4] = 0.0f;
            params.v[5] = 1.0f;
            params.v[6] = 0.0f;
            params.v[7] = 1.0f;
            params.v[8] = 0.0f;
            advanceNpcOnCurvedPath(NULL, NULL, &params, ctx);
            ctx->unk78.b.mode = 4;
            state->pos[0] = ctx->unk60;
            state->pos[1] = ctx->unk64;
            state->pos[2] = ctx->unk68;
            popNpcSlotFromTail(D_main_bss_80139574, self);
            return 1;
        case 2:
            rs_free(state->ctx);
            return 1;
        case 3:
            t = state->timer - args->unk0.f * 0.5f;
            state->timer = t;
            if (t <= 0.0f) {
                destroyNpcSlotByIndex(self->unk16);
                return 1;
            }
            state->ctx->unk18 = t;
            break;
        case 4:
            advanceNpcOnCurvedPath(args->unk8.p, args->unk0.p, NULL, state->ctx);
            break;
    }
    return 1;
}
#endif

void clearTrackedNpcSlots(void) {
    s32 i;
    u16 v = 0xFFFF;

    for (i = 13; i >= 0; i--) {
        D_main_bss_8013A528[i] = v;
    }
}

struct UnkSplineWalkerTemplate {
    s32 unk0;
    s32 unk4;
    s32 unk8;
    s16 unkC;
};

s32 splineWalkerCraftNpcHandler(struct D_80130BB8_type *, u16, void *);

void spawnSplineWalkerCraft(s32 arg0, s32 arg1, s32 arg2, s16 arg3) {
    struct UnkSplineWalkerTemplate tmpl;

    tmpl.unk0 = arg0;
    tmpl.unk4 = arg1;
    tmpl.unk8 = arg2;
    tmpl.unkC = arg3;
    spawnNpcOfType(splineWalkerCraftNpcHandler, &tmpl, 1, 10);
}

struct UnkStubMarkerTemplate {
    f32 unk0;
    f32 unk4;
    s32 unk8;
    s32 unkC;
    s16 unk10;
    u8 pad12[6];
};

s32 stubNpcHandler(struct D_80130BB8_type *, u16, void *);

u16 spawnStubMarkerNpc(f32 arg0, f32 arg1, s32 arg2, s32 arg3, s16 arg4) {
    struct UnkStubMarkerTemplate tmpl;

    tmpl.unk0 = arg0;
    tmpl.unk4 = arg1;
    tmpl.unk8 = arg2;
    tmpl.unkC = arg3;
    tmpl.unk10 = arg4;
    return spawnNpcOfType(stubNpcHandler, &tmpl, 1, 10);
}

extern char D_main_8003C9B0[];

u32 load_naboo_starfighter(u32 key) {
    u32 size;
    u8 *buf;
    s32 handle;
    u32 ret;
    u32 off;
    u16 count;
    u16 i;
    struct texture_entry *tex;

    size = get_asset_size_extra(D_main_bss_80137CFC, D_main_8003C9B0);
    buf = rs_malloc(size, 0);
    handle = findAssetAcrossSegments(D_main_bss_80138920, NULL, D_main_bss_80137CFC, D_main_8003C9B0, 0);
    setupAssetDma(D_main_bss_80138920, NULL, (void *)handle, 0, size, buf);
    teardownAssetDma(D_main_bss_80138920, (void *)handle);
    decrypt_ns_hmt(buf, size, key);
    off = *(u32 *)(buf + 4);
    ret = 0;
    if (off <= size && !(off & 3)) {
        count = *(u16 *)(buf + off);
        if (count <= 40) {
            for (i = 0; i < count; i++, off += 0x34) {
                if (off >= size) {
                    break;
                }
                tex = &((struct full_image_header *)(off + (u32)buf))->ent;
                if (tex->pixel_offsets[0] == NULL || ((u32)tex->pixel_offsets[0] & 3) || (u32)tex->pixel_offsets[0] > size) {
                    break;
                }
                if (tex->texture_name_offset == NULL || ((u32)tex->texture_name_offset & 3) || (u32)tex->texture_name_offset > size) {
                    break;
                }
            }
            if (i == count) {
                ret = key;
            }
        }
    }
    rs_free(buf);
    return ret;
}

INCLUDE_ASM("asm/nonmatchings/main/6C310", getCraftRecordByIdx);

#if 0
// NON_MATCHING: score 2 - .text identical; target reloc is D_main_bss_80137DBC+0 (splat name for gPlayers+4), C gives gPlayers+4
f32 *getCraftRecordByIdx(s32 arg0) {
    return &gPlayers[arg0].inner.posX;
}
#endif

f32 *getPlayerCraftRecordByIdx(s32 arg0) {
    return &gPlayers[arg0].inner.posX;
}

enum PlayerCraft getPlayerVehicleId(s32 playerId) {
    return gPlayers[playerId].inner.vehicleId;
}

u16 *getPlayerRecordTargetBuffer(s32 arg0) {
    return gPlayers[arg0].inner.unk034;
}

u16 getPlayerField2(s32 arg0) {
    return gPlayers[arg0].unk002;
}

// TODO: D_main_8003C9B0 is only used by C code in this file, through an extern.
// It should become a literal or const there; until then its bytes are emitted here.
__asm__(".section .rodata\n"
        ".align 2\n"
        ".globl D_main_8003C9B0\n"
        "D_main_8003C9B0:\n"
        ".word 0x706C5F63\n"
        ".word 0x72616674\n"
        ".word 0x732F6B6F\n"
        ".word 0x656C7363\n"
        ".word 0x685F484D\n"
        ".word 0x54008005\n"
        ".word 0x45010004\n"
        ".word 0x00000000\n"
        ".section .text\n");

INCLUDE_ASM("asm/nonmatchings/main/6C310", attachDebrisModelVariant);

#if 0
// NON_MATCHING: score 8 - rodata-blocked, .text identical (jtbl_main_8003CA00 + 0.25f D_main_8003CA14/18/1C live in 3D5D0 rodata)
s32 attachDebrisModelVariant(struct D_80130BB8_type *self, struct DebrisState *state) {
    f32 scale;
    char *name;
    f32 sx, sy, sz;
    struct DebrisMesh *mesh;
    f32 (*mtx)[3];

    scale = state->mesh->obj->scale;
    releaseMeshAsset(state->mesh);
    switch (state->params->variant) {
        default:
            name = state->params->name;
            break;
        case 1:
            name = D_main_8003C9D0;
            break;
        case 2:
            name = D_main_8003C9DC;
            break;
        case 3:
            name = D_main_8003C9E8;
            break;
        case 4:
            name = D_main_8003C9F4;
            break;
        case 5:
            state->mesh = NULL;
            return 0;
    }
    self->unk0C = 0;
    mesh = walkMeshdef0List(name);
    state->mesh = mesh;
    mtx = mesh->mtx;
    if (state->params->scaleOverride[0] != 0.0f) {
        sx = state->params->scaleOverride[0] * 0.25f;
    } else {
        sx = state->params->scale[0] * scale;
    }
    if (state->params->scaleOverride[1] != 0.0f) {
        sy = state->params->scaleOverride[1] * 0.25f;
    } else {
        sy = state->params->scale[1] * scale;
    }
    if (state->params->scaleOverride[2] != 0.0f) {
        sz = state->params->scaleOverride[2] * 0.25f;
    } else {
        sz = state->params->scale[2] * scale;
    }
    initVec4TripletFromArgs(mtx, sx, sy, sz);
    composeRotationMatrixSlot0(state->mesh->mtx, state->params->rot[0]);
    composeRotationMatrixSlot1(state->mesh->mtx, state->params->rot[1]);
    composeRotationMatrixSlot2(state->mesh->mtx, state->params->rot[2]);
    addVec3At0x24(state->mesh->mtx, state->pos[0], state->pos[1], state->pos[2]);
    popNpcSlotFromTail(D_main_bss_80139574, self);
    return 1;
}
#endif

INCLUDE_ASM("asm/nonmatchings/main/6C310", updateDestructionDebrisNpc);

INCLUDE_RODATA("asm/nonmatchings/main/6C310", D_main_8003CAE4);

INCLUDE_ASM("asm/nonmatchings/main/6C310", fake_func_8006D8FC);
