#ifndef PLAYER_H
#define PLAYER_H

#include "PR/ultratypes.h"
#include "common_types.h"

#include "crafts.h"
#include "factor5_list.h"
#include "hob.h"

struct D_main_bss_801394E8_type;

// A 4x3 transform: rows 0-2 are the basis, row 3 the position.
struct PlayerMtx {
    f32 m[4][3];
};

/* The craft's frame, 0x30 bytes: its position, forward and up axes and velocity. Functions that take a Mat4x3
 * (orthonormalizeFrame, mat34CrossRowsAndCopyPos, addNpcToVisibilityBucket...) read it as four rows through m;
 * the HUD aim functions and the frame pointer that weapon NPCs keep read it as 12 floats through f. */
union PlayerFrame {
    struct PlayerFrameRows {
        Vec3f pos; /* 0x00 */
        Vec3f fwd; /* 0x0C */
        Vec3f up;  /* 0x18 */
        Vec3f vel; /* 0x24 */
    } v;
    Mat4x3 m;
    f32 f[12];
};

struct inner_player_struct {
    struct D_main_bss_801394E8_type *object; /* 0x000 the craft's mesh instance */
    union PlayerFrame frame;          /* 0x004 */
    u16 unk034[0x40];                 /* 0x034 */
    u16 unk0B4;                       /* 0x0B4 */
    u16 unk0B6;                       /* 0x0B6 */
    s32 unk0B8;                       /* 0x0B8 */
    void *unk0BC;                     /* 0x0BC */
    f32 currentHealth;                /* 0x0C0 */
    f32 maxHealth;                    /* 0x0C4 */
    f32 advancedShieldTimer;          /* 0x0C8 */
    f32 unk0CC[0x23];                 /* 0x0CC */
    u16 blaster_to_fire;              /* 0x158 */
    u16 pad15A;                       /* 0x15A */
    u32 fire_mode;                    /* 0x15C */
    f32 unk160[0x03];                 /* 0x160 */
    f32 blasterDamageMultiplier;      /* 0x16C */
    f32 unk170[0x02];                 /* 0x170 */
    u32 unk178;                       /* 0x178: secondary weapon */
    u32 unk17C;                       /* 0x17C */
    union PlayerFlagWord {            /* 0x180 */
        u32 word;
        u16 flags;                    /* upper half of word */
    } unk180;
    f32 unk184;                       /* 0x184: timer */
    u32 unk188;                       /* 0x188 */
    f32 unk18C;                       /* 0x18C */
    u32 unk190;                       /* 0x190 */
    u32 unk194;                       /* 0x194 */
    f32 unk198[3];                    /* 0x198: pushback velocity */
    u32 unk1A4[(0x1BC - 0x1A4) / 4];  /* 0x1A4 */
    u8  unk1BC;                       /* 0x1BC */
    u8  unk1BD[3];                    /* 0x1BD */
    s32 unk1C0;                       /* 0x1C0 */
    s32 unk1C4;                       /* 0x1C4 */
    s32 unk1C8;                       /* 0x1C8 */
    u16 unk1CC;                       /* 0x1CC */
    u16 unk1CE;                       /* 0x1CE */
    u32 unk1D0[(0x208 - 0x1D0) / 4];  /* 0x1D0 */
    struct factor5_list_node unk208;  /* 0x208 */
    u32 unk248;                       /* 0x248 */
    u8  unk24C;                       /* 0x24C */
    u8  unk24D;                       /* 0x24D */
    u8  unk24E;                       /* 0x24E */
    u8  unk24F;                       /* 0x24F */
    struct PlayerMtx unk250;          /* 0x250 */
    struct Struct3f unk280;           /* 0x280 */
    u16 unk28C;                       /* 0x28C */
    u16 unk28A;                       /* 0x28A */
    enum PlayerCraft vehicleId;       /* 0x290 */
    u32 unk294;                       /* 0x294 */
    u32 unk298;                       /* 0x298 */
}; // size 0x29C

struct player_struct {
    u8 unk000;                        /* 0x000 */
    u8 unk001;                        /* 0x001 */
    u16 unk002;                       /* 0x002 */
    struct inner_player_struct inner; /* 0x004 */
}; // size 0x2A0

extern struct player_struct gPlayers[]; // 0x80137DB8

/* gPlayers[0].inner.unk180, which the symbol files also name separately. */
extern union PlayerFlagWord D_main_bss_80137F3C;

#endif
