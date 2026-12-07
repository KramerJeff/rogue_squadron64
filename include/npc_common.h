#ifndef NPC_COMMON_H
#define NPC_COMMON_H

#include "PR/ultratypes.h"

/* Structs shared by the NPC message handlers (each file used to carry its own copy). */

/* The argument block of the level-objective calls. */
struct UnkObjectiveArgs {
    s32 v[6];
};

struct UnkColor4b {
    u8 r, g, b, a;
};

/* A mesh glow node: glow type, blink phase / progress, the matrix slot it follows and its colour. */
struct GlowNode {
    u8 glowType;
    u8 blinkPhase;
    s16 blinkProgress;
    u8 unk04;
    u8 unk05;
    u8 matrixSlot;
    u8 unk07;
    struct GlowNode *unk08;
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
    struct UnkColor4b color;
};

/* Position and the forward / up axes a banking craft is placed from. */
struct BankingBasis {
    f32 pos[3];  /* 0x00 */
    f32 fwd[3];  /* 0x0C */
    f32 up[3];   /* 0x18 */
};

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

/* The craft context main/craft_npc_spawning allocates for a flying or ground craft NPC. */
/* It is the craft's shadow render object (allocateCraftShadow, updateCraftShadow). */
struct CraftNpcCtx {
    f32 sideOffset;    /* 0x000 */
    f32 forwardOffset; /* 0x004 */
    f32 halfWidth;     /* 0x008 */
    f32 halfLength;    /* 0x00C */
    f32 lightShift;    /* 0x010 */
    f32 fadeHeight;    /* 0x014 */
    f32 alphaScale;    /* 0x018 */
    s16 occlusionTestDelay; /* 0x01C */
    s16 fadeAlpha;     /* 0x01E */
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

#endif
