#include "common.h"
#include "main/192E0.h"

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
#include "main/47220.h"
#include "main/1D000.h"
#include "main/04030.h"
#include "main/56F50.h"
#include "main/bss_80139020.h"
#include "main/5A750.h"
#include "main/61290.h"
#include "main/65540.h"
#include "main/700B0.h"
#include "main/738F0.h"
#include "main/98960.h"
#include "mission_overlay/0F09E0.h"
#include "common_variables.h"
#include "game_settings.h"
#include "levels.h"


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

struct CraftNode;
struct BankingBasis;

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


extern u8 D_main_800A09C0[];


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

/* The level dat item a destructible structure is placed from (spawned by main/65540.c). */
struct DebrisParams {
    u16 unk00;
    u8 pad02[4];
    u16 unk06;                     /* 0x06: set to 0xFFFF on teardown */
    u8 pad08[8];
    f32 pos[3];                    /* 0x10 */
    f32 rot[3];                    /* 0x1C */
    f32 scale[3];                  /* 0x28 */
    u8 pad34[0x5C - 0x34];
    char *name;                    /* 0x5C */
    u8 pad60[0x6C - 0x60];
    union {
        s32 health[4];             /* 0x6C: per difficulty */
        struct {
            s32 pad;
            struct UnkObjectiveArgs args; /* 0x70: objective on destruction */
        } objective;
    } u6C;
    s32 unk88;                     /* 0x88: detail level */
    s32 unk8C;                     /* 0x8C: wants a fourth slot */
    s32 variant;                   /* 0x90 */
    f32 scaleOverride[3];          /* 0x94 */
    s32 unkA0;                     /* 0xA0: only damaged by others than player 0 */
    s32 unkA4;                     /* 0xA4: no second slot */
};

struct DebrisVec3 {
    f32 v[3];
};

/* Context of updateDestructionDebrisNpc (self->unk04). */
struct DebrisState {
    Mat4x3 frame;                          /* 0x00: rows position, forward, up, velocity */
    struct D_main_bss_801394E8_type *mesh; /* 0x30 */
    struct DebrisParams *params;           /* 0x34 */
    f32 radius;                            /* 0x38 */
    u16 slot3C;                            /* 0x3C */
    u16 slot3E;                            /* 0x3E */
    u16 slot40;                            /* 0x40 */
    u16 slot42;                            /* 0x42 */
    u8 outOfRange;                         /* 0x44 */
    u8 destroyed;                          /* 0x45 */
    u8 visible;                            /* 0x46 */
    struct DatNode dat;                    /* 0x48 */
};

/* The projectile of message 5. */
struct DebrisProjectile {
    struct DebrisVec3 pos; /* 0x00 */
    u8 padC[0x20 - 0xC];
    f32 power;             /* 0x20 */
};

/* Message 5 (hit). */
struct DebrisHitMsg {
    u16 slot;                     /* 0x00: projectile NPC slot */
    u16 owner;                    /* 0x02 */
    u16 kind;                     /* 0x04 */
    u16 damage;                   /* 0x06 */
    struct DebrisProjectile *proj; /* 0x08 */
};

/* Message 9. */
struct DebrisSetMsg {
    s32 level;  /* 0x00: detail level for sub-kind 8 */
    u8 pad4[0x14];
    u8 kind;    /* 0x18 */
};

/* Message 11. */
struct DebrisInfoMsg {
    u16 unk0;
    u16 type;   /* 0x02 */
    s32 health; /* 0x04 */
};

struct D_main_bss_801394E8_type *walkMeshdef0List(char *);

struct BankingBasis {
    f32 pos[3];  /* 0x00 */
    f32 fwd[3];  /* 0x0C */
    f32 up[3];   /* 0x18 */
};

extern u8 D_main_bss_80138058[];
f32 wrapAngleToCyclicRange(f32, f32, void *, void *);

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
s32 sampleTerrainAtNpcPosition(f32 *, f32 *, void *, void *);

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

struct CraftNpcCtx *allocateAndInitCraftNpcContext(f32 a, f32 b, u16 type) {
    struct CraftNpcCtx *ctx;
    u16 *tbl;
    u16 tex;
    s32 zero;

    ctx = rs_malloc(sizeof(struct CraftNpcCtx), 0);
    loadCraftShadowTextures(type & 0xF);
    tbl = D_main_bss_8013A528;
    tex = tbl[type & 0xF];
    zero = ctx->unk24 = ctx->unk28 = ctx->unk2C = 0; /* needed to match: chain stored before unk80 */
    ctx->unk80 = 9;
    ctx->unk8C = &ctx->unkC8;
    ctx->unk20 = zero;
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
    zmemcpy((u8 *)ctx->quads, (u8 *)D_main_800A09C0, sizeof(ctx->quads));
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
            if (!isNpcWithinActiveReferenceRange((f32 *)state)) {
                destroyNpcSlotByIndex(self->unk16);
                return 1;
            }
            advanceNpcOnCurvedPath(args->unk8.p, args->unk0, NULL, state->ctx);
            break;
    }
    return 1;
}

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
            popNpcSlotFromTail(D_main_bss_80139560[10], self);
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

void clearTrackedNpcSlots(void) {
    s32 i;
    u16 v = 0xFFFF;

    for (i = 13; i >= 0; i--) {
        D_main_bss_8013A528[i] = v;
    }
}

struct UnkSplineWalkerTemplate {
    void *unk0;
    f32 unk4;
    f32 unk8;
    s16 unkC;
};


void spawnSplineWalkerCraft(void *arg0, f32 arg1, f32 arg2, s16 arg3) {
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
    f32 unk8;
    f32 unkC;
    s16 unk10;
    u8 pad12[6];
};


u16 spawnStubMarkerNpc(f32 arg0, f32 arg1, f32 arg2, f32 arg3, s16 arg4) {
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

f32 *getCraftRecordByIdx(s32 arg0) {
    return &gPlayers[arg0].inner.posX;
}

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

s32 attachDebrisModelVariant(struct D_80130BB8_type *self, struct DebrisState *state) {
    f32 scale;
    char *name;
    f32 sx, sy, sz;
    struct D_main_bss_801394E8_type *mesh;
    f32 (*mtx)[3];

    scale = state->mesh->object_entry->afloat;
    releaseMeshAsset(state->mesh);
    switch (state->params->variant) {
        default:
            name = state->params->name;
            break;
        case 1:
            name = "bld_a_dst";
            break;
        case 2:
            name = "bld_b_dst";
            break;
        case 3:
            name = "bld_c_dst";
            break;
        case 4:
            name = "fueltnk_dst";
            break;
        case 5:
            state->mesh = NULL;
            return 0;
    }
    self->unk0C = 0;
    mesh = walkMeshdef0List(name);
    state->mesh = mesh;
    mtx = mesh->meshdef0[0].mtx;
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
    composeRotationMatrixSlot0(state->mesh->meshdef0[0].mtx, state->params->rot[0]);
    composeRotationMatrixSlot1(state->mesh->meshdef0[0].mtx, state->params->rot[1]);
    composeRotationMatrixSlot2(state->mesh->meshdef0[0].mtx, state->params->rot[2]);
    addVec3At0x24(state->mesh->meshdef0[0].mtx, state->frame[0][0], state->frame[0][1], state->frame[0][2]);
    popNpcSlotFromTail(D_main_bss_80139560[10], self);
    return 1;
}
static inline f32 sqrtfAsm(f32 x) { f32 r; __asm__ volatile("sqrt.s %0,%1" : "=f"(r) : "f"(x)); return r; }
static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }

extern u16 D_main_bss_8013957C;
extern s32 D_main_bss_80137CE4;
extern s32 D_main_bss_80130B50;
extern s32 D_8010CA20;
s32 applyNamedEffectParameterDefault(char *, char *, s32, u8);
void transformMeshPartIntoWorld(u8 *, void *);

/* The message argument of updateDestructionDebrisNpc. */
union DebrisMsg {
    struct DebrisParams tmpl;  /* 1: spawn */
    f32 dt;                    /* 3: tick */
    void *render;              /* 4: draw */
    struct DebrisHitMsg hit;   /* 5: hit */
    struct DebrisSetMsg set;   /* 9: set */
    struct DebrisInfoMsg info; /* 11: report type and health */
};

s32 updateDestructionDebrisNpc(struct D_80130BB8_type *self, u16 msg, union DebrisMsg *arg) {
    struct DebrisState *ctx;
    struct DebrisVec3 hitpos;
    struct DebrisVec3 at;
    struct DebrisVec3 dir;
    struct DebrisVec3 pos;
    Mat4x3 m;
    s32 i;

    ctx = self->unk04;
    switch (msg) {
    case 1:
        {
            f32 s;
            u8 r;

            self->unk08 = ctx;
            ctx->params = &arg->tmpl;
            ctx->frame[0][0] = arg->tmpl.pos[0];
            ctx->frame[0][1] = arg->tmpl.pos[1];
            ctx->frame[0][2] = arg->tmpl.pos[2];
            composeEulerRotationXYZ(ctx->frame, arg->tmpl.rot[0], arg->tmpl.rot[1], arg->tmpl.rot[2]);
            ctx->outOfRange = 0;
            ctx->destroyed = 0;
            ctx->frame[3][0] = ctx->frame[3][1] = ctx->frame[3][2] = 0.0f;
            ctx->mesh = walkMeshdef0List(arg->tmpl.name);
            if (ctx->params->scale[1] > ctx->params->scale[0]) {
                if (ctx->params->scale[2] < ctx->params->scale[1]) {
                    ctx->mesh->unk08 |= 0x400;
                    s = ctx->params->scale[1];
                } else {
                    ctx->mesh->unk08 |= 0x800;
                    s = ctx->params->scale[2];
                }
            } else if (ctx->params->scale[0] < ctx->params->scale[2]) {
                ctx->mesh->unk08 |= 0x800;
                s = ctx->params->scale[2];
            } else {
                s = ctx->params->scale[0];
            }
            ctx->radius = ctx->mesh->object_entry->afloat_list[2] * s;
            if (D_main_bss_80130B39 != 0) {
                r = applyNamedEffectParameterDefault(arg->tmpl.name, NULL, (s32)arg->tmpl.pos, ctx->params->variant);
            } else {
                r = *(D_main_bss_80137CE4 + ctx->params->u6C.health) <= 0;
            }
            if (r == 0) {
                mat34CrossRowsAndCopyPosPtr(ctx->mesh->meshdef0[0].mtx, ctx->frame, arg->tmpl.scale);
                ctx->slot40 = popNpcSlotFromTail(D_main_bss_80139560[arg->tmpl.unk88 == 1 ? 6 : 8], self);
                if (arg->tmpl.unkA4 == 0) {
                    ctx->slot3E = popNpcSlotFromTail(
                        D_main_bss_80139560[arg->tmpl.unk88 == 1 ? 0x13 : arg->tmpl.unk88 == 0 ? 0x14 : 0x15], self);
                } else {
                    ctx->slot3E = 0xFFFF;
                    self->unk14 |= 0x100;
                }
                if (arg->tmpl.unk8C != 0) {
                    ctx->slot42 = popNpcSlotFromTail(D_main_bss_80139560[arg->tmpl.unk88 == 1 ? 0xD : 0xC], self);
                } else {
                    ctx->slot42 = 0xFFFF;
                }
                ctx->slot3C = popNpcSlotFromTail(D_main_bss_8013957C, self);
                self->unk0C = (u32)ctx->mesh;
                ctx->mesh->unk08 |= 0x20;
            } else {
                attachDebrisModelVariant(self, ctx);
            }
            dispatchDatSubtypeByRandomIndex(&ctx->dat, (void *)ctx->mesh);
            ctx->visible = 1;
        }
        break;
    case 2:
        ctx->params->unk06 = 0xFFFF;
        if (ctx->destroyed == 0) {
            parseDatItemCommon(ctx->params, ctx->params->pos);
        }
        walkDatTreeAndCollectSubtypes(&ctx->dat, ctx->mesh);
        if (ctx->mesh != NULL) {
            releaseMeshAsset(ctx->mesh);
        }
        return 1;
    case 3:
        if (isNpcWithinActiveReferenceRange(ctx->frame[0]) != 0) {
            ctx->outOfRange = 0;
        } else if (++ctx->outOfRange >= 0x15) {
            destroyNpcSlotByIndex(self->unk16);
            return 1;
        }
        if (ctx->visible != 0 && ctx->dat.unk00 != 0xFF) {
            walkDatTreeAndScaleLeafByFloat(&ctx->dat, (s32)ctx->mesh, arg->dt);
        }
        return 1;
    case 4:
        ctx->visible = addNpcToVisibilityBucket(arg->render, ctx->mesh, ctx->frame, ctx->radius);
        if (ctx->visible != 0 && ctx->dat.unk00 != 0xFF) {
            walkDatTreeAndVisitChildren(&ctx->dat, (void *)ctx->mesh, (void *)arg);
        }
        return 1;
    case 5:
        {
            struct DebrisHitMsg *hit = &arg->hit;
            s32 *health = ctx->params->u6C.health;

            if (*(D_main_bss_80137CE4 + health) > 0) {
                if (ctx->params->unkA0 == 0 || hit->owner != getPlayerField2(0)) {
                    *(D_main_bss_80137CE4 + health) -= hit->damage;
                }
                if (hit->proj != NULL) {
                    struct DebrisProjectile *proj = hit->proj;
                    u8 spawned = 0;

                    if (D_main_bss_80130B39 == 0 && D_8010CA20 == 0) {
                        vec3ExtrapolateFirstOrder(proj->pos.v, 0, hitpos.v, 0.2f);
                    } else {
                        hitpos = proj->pos;
                    }
                    switch (hit->kind) {
                    case 12:
                        spawnRandomParticleWithParent((s32)hitpos.v, 0xFFFF, 0.4f, 0);
                        break;
                    case 10:
                    case 11:
                    case 13:
                    case 14:
                        spawnNpcType0xAFromTemplate((s32)hitpos.v, 0.6f);
                        spawned = 1;
                        break;
                    default:
                        spawnNpcType0xAFromTemplate((s32)hitpos.v, 0.2f);
                        spawned = 1;
                        distanceAndDopplerNpcHelper(hitpos.v, 0.05f, 0.2f);
                    case 8:
                    case 9:
                        break;
                    }
                    if (spawned != 0 && (s16)((s16)rand() % 100) < 5) {
                        f32 a;
                        f32 b;

                        buildRandomCameraFacingOrientation(NULL, dir.v, 0.0f, 0x14, 5, 1);
                        scaleVec3ByRandomRange(dir.v, -0.7f, -1.5f);
                        a = fabsfAsm(((rand() & 0x7F) - 64.0f) / 12.8f);
                        a += 12.0f;
                        b = fabsfAsm(((rand() & 0x7F) - 64.0f) * 0.0078125f);
                        b += 0.6f;
                        spawnDebris1Npc((s32)hitpos.v, (s32)dir.v, a, b,
                                        fabsfAsm(((rand() & 0x7F) - 64.0f) / 320.0f) + 0.2f);
                    }
                }
                play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame[3], 24.0f, 0.8f, 0, 0xC, 0x7F, 0x50);
                if (*(D_main_bss_80137CE4 + health) <= 0) {
                    f32 rad;
                    f32 f;
                    f32 c;
                    f32 h;
                    f32 e;
                    f32 k;
                    s32 n;

                    rad = sqrtfAsm(ctx->mesh->object_entry->afloat_list[3]);
                    transformMeshPartIntoWorld((u8 *)ctx->mesh, pos.v);
                    spawnNpcType0xAFromTemplate((s32)pos.v, rad);
                    f = 1.0f;
                    if (hit->proj != NULL) {
                        f = hit->proj->power;
                    }
                    if (f > 3.0f) {
                        zmemcpy((u8 *)m, (u8 *)ctx->frame, sizeof(Mat4x3));
                        transformLimbStrideAnchorsLocal(self->unk16, m[3], NULL);
                        gameStateByteGatedNpcHelper(2, (s32)m, 0, 0.8f, 1.0f, 0.4f);
                    }
                    if (f > 6.0f) {
                        f = 6.0f;
                    }
                    c = f > 3.0f ? 3.0f : f < 1.0f ? 1.0f : f;
                    h = f * 0.5f;
                    if (f < 1.0f) {
                        f = 1.0f;
                    }
                    /* needed to match: the do-while (0) loop notes raise the register priority of n and of the
                       loop's hoisted 64.0f above c (the weight of a reference grows with loop depth) */
                    do {
                        n = (s16)((s16)rand() % 3) + 4;
                        n *= f;
                        if ((gCurrentLevel == 3 || gCurrentLevel == 6 || gCurrentLevel == 9 || gCurrentLevel == 13) &&
                            gGameSettings.unk23 == 0 && n > 12) {
                            n = 12;
                        }
                        for (i = 0; i < n; i++) {
                            f32 a;
                            f32 b;

                            composeRandomRotationMatrix(at.v, dir.v, ctx->radius * 0.5f, 0x3C, 0, 0);
                            at.v[0] += ctx->frame[0][0];
                            at.v[1] += ctx->frame[0][1];
                            at.v[2] += ctx->frame[0][2];
                            scaleVec3ByRandomRange(dir.v, 2.0f, 3.5f);
                            a = fabsfAsm(((rand() & 0x7F) - 64.0f) / 12.8f);
                            a += 12.0f;
                            b = fabsfAsm(((rand() & 0x7F) - 64.0f) * 0.0078125f) * c + c;
                            spawnDebris1Npc((s32)at.v, (s32)dir.v, a, b,
                                            (fabsfAsm(((rand() & 0x7F) - 64.0f) / 320.0f) + 0.2f) * h);
                        }
                    } while (0);
                    e = h * 2.5f;
                    if (e < 1.0f) {
                        e = 1.0f;
                    }
                    if (e > 3.0f) {
                        e = 3.0f;
                    }
                    transformMeshPartIntoWorld((u8 *)ctx->mesh, pos.v);
                    pos.v[1] = wrapAngleToCyclicRange(pos.v[0], pos.v[2], D_main_bss_80138058, NULL);
                    k = fabsfAsm(((rand() & 0x7F) - 64.0f) * 0.015625f) + 1.5f;
                    spawnDestructionEffectBurst(pos.v, 0xFFFF, (D_main_bss_80130B50 & 1) ? e / 1.5f : e, c * 0.8f,
                                                c * 0.8f, k);
                    play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame[3], 24.0f, 0.8f, 0, 0x22, 0x7F, 0x50);
                    unregisterAndFreeNpcSlot(ctx->slot3C, self);
                    unregisterAndFreeNpcSlot(ctx->slot40, self);
                    if (ctx->slot42 != 0xFFFF) {
                        unregisterAndFreeNpcSlot(ctx->slot42, self);
                    }
                    if (ctx->slot3E != 0xFFFF) {
                        unregisterAndFreeNpcSlot(ctx->slot3E, self);
                    }
                    if (D_main_bss_80130B39 == 0) {
                        struct DebrisParams *t = ctx->params;

                        datItemSetObjectiveBooleanCount(t->u6C.objective.args.v[2], t->u6C.objective.args.v[3],
                                                        t->u6C.objective.args.v[0], t->u6C.objective.args.v[1],
                                                        t->u6C.objective.args.v[4],
                                                        ctx->params->u6C.objective.args.v[5]);
                        tallyMidDetailObject(self);
                        setObjectFlagBit4((void *)self);
                    }
                    /* The header declares an s32 return; the target truncates it to u8. */
                    if ((u8)attachDebrisModelVariant(self, ctx) == 0) {
                        ctx->destroyed = 1;
                        if (hit->slot != 0xFFFF) {
                            destroyNpcSlotByIndex(hit->slot);
                        }
                        destroyNpcSlotByIndex(self->unk16);
                        return 1;
                    }
                    walkDatTreeAndCollectSubtypes(&ctx->dat, ctx->mesh);
                }
            }
            if (hit->slot != 0xFFFF) {
                destroyNpcSlotByIndex(hit->slot);
            }
        }
        return 1;
    case 9:
        {
            struct DebrisSetMsg *set = &arg->set;

            if (set->kind == 8 && *(D_main_bss_80137CE4 + ctx->params->u6C.health) > 0) {
                if (ctx->slot3E != 0xFFFF) {
                    unregisterAndFreeNpcSlot(ctx->slot3E, self);
                }
                if (ctx->params->unkA4 == 0) {
                    ctx->slot3E = popNpcSlotFromTail(D_main_bss_80139560[set->level == 1 ? 0x17 : 0x16], self);
                }
                unregisterAndFreeNpcSlot(ctx->slot40, self);
                ctx->slot40 = popNpcSlotFromTail(D_main_bss_80139560[set->level == 1 ? 7 : 9], self);
                if (ctx->slot42 != 0xFFFF) {
                    unregisterAndFreeNpcSlot(ctx->slot42, self);
                    if (ctx->params->unk8C != 0) {
                        ctx->slot42 = popNpcSlotFromTail(D_main_bss_80139560[set->level == 1 ? 0xD : 0xC], self);
                    }
                }
                self->unk14 |= (3 - set->level) << 6;
            }
        }
    case 11:
        arg->info.type = 0x14;
        arg->info.health = *(D_main_bss_80137CE4 + ctx->params->u6C.health);
        return 1;
    }
    return 1;
}

/* Garbage words in the alignment padding after the last literal. */
__asm__(".section .rodata\n"
        ".word 0x3C01003F\n"
        ".word 0x01415824\n"
        ".section .text\n");

INCLUDE_ASM("asm/nonmatchings/main/6C310", fake_func_8006D8FC);
