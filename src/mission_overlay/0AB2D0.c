#include "common.h"
#include "PR/ultratypes.h"
#include "main/65540.h"

typedef struct {
    u16 unk0;
    u8 pad2[0xE];
    f32 unk10;
    f32 unk14;
    f32 unk18;
    f32 unk1C;
} DatObjective;
typedef struct MovingPoint {
    f32 x;
    f32 y;
    f32 z;
    u8 pad0C[0x18];
    f32 vx;
    f32 vy;
    f32 vz;
} MovingPoint;
typedef struct {
    u8 pad[0x3C];
    DatObjective **objs;
} DatObjectList;
extern DatObjectList *D_main_bss_801375D8;

/* The reuse of d and s as temporaries fixes the FP register allocation. */
s32 func_mission_overlay_800AA6D0(MovingPoint *arg0, f32 dt, u16 *arg2) {
    u16 *p;
    u16 v;
    f32 x;
    f32 y;
    f32 z;
    f32 d;
    f32 dy;
    f32 dz;
    f32 r2;
    f32 s;
    DatObjective **objs;
    DatObjective *o;
    s32 t;

    p = arg2;
    v = *p;
    if (v == 0xFFFF) {
        return 0;
    }
    x = arg0->x + arg0->vx * dt;
    y = arg0->y + arg0->vy * dt;
    z = arg0->z + arg0->vz * dt;
    objs = D_main_bss_801375D8->objs;
    do {
        o = objs[v & 0xFFF];
        if (v & 0x4000) {
            d = x - o->unk10;
            s = d * d;
            dz = z - o->unk18;
            dz = dz * dz;
            d = s + dz;
        } else {
            d = x - o->unk10;
            s = d * d;
            dy = y - o->unk14;
            d = dy * dy;
            s = s + d;
            dz = z - o->unk18;
            dz = dz * dz;
            d = s + dz;
        }
        r2 = o->unk1C * o->unk1C;
        if (v & 0x8000) {
            if ((f32)(r2 + 0.0100000000000000019) < d) {
                *p = v & 0x7FFF;
                t = o->unk0;
                if (t < 0x1A) {
                    if (t >= 0x18) {
                        applyDatObjectiveTriggerEffect(o, 0);
                    }
                }
            }
        } else if (d < r2) {
            *p = v | 0x8000;
            t = o->unk0;
            if (t < 0x1A) {
                if (t >= 0x18) {
                    applyDatObjectiveTriggerEffect(o, 1);
                }
            }
        }
        p++;
        v = *p;
    } while (v != 0xFFFF);
    return 0;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0AB2D0", parseDatEventTriggers);

#if 0
// NON_MATCHING: score 54 - instructions identical; obj/list pointer registers are swapped (target keeps the object in s1, the list cursor in s0). parseDatSpawnPositions is called with a second argument (D_main_bss_80137CE4) that the header omits, hence the cast.
typedef struct DatItem {
    u8 pad0[0x34];
    u16 list[11];
    u8 pad4A[2];
    u32 flags;
} DatItem;

extern DatItem *getLevelDatItemByName(u8 *);
extern u16 *getPlayerRecordTargetBuffer(s32);
extern void registerObjectAndResolveDatItem(u8 *);
extern void resetCraftSelectionCounter(void);
extern s32 D_main_bss_80137CE4;

void parseDatEventTriggers(u8 **arg0, s32 arg1) {
    u8 *s0;
    u8 *obj;
    s32 s2;
    u16 s3;
    u16 *buf;
    s32 i;
    s32 type;
    DatItem *item;
    u8 v;

    resetCraftSelectionCounter();
    buf = getPlayerRecordTargetBuffer(0);
    buf[0] = 0xFFFF;
    if (arg1 > 0) {
        do {
            obj = *arg0;
            type = *(u16 *)obj;
            s2 = 0;
            switch (type) {
            case 0x18:
                s2 = *(s32 *)(obj + 0x34);
                s0 = &obj[*(s32 *)(obj + 0x58)];
                break;
            case 0x19:
                s2 = *(s32 *)(obj + 0x44);
                s0 = &obj[*(s32 *)(obj + 0x68)];
                item = getLevelDatItemByName(&obj[*(s32 *)(obj + 0x80)]);
                if (item != NULL) {
                    item->flags |= 4;
                }
                break;
            case 0x3A:
                registerObjectAndResolveDatItem(obj);
                s0 = NULL;
                break;
            default:
                s0 = NULL;
                break;
            }
            if (s0 != NULL && ((s32 (*)(u8 *, s32))parseDatSpawnPositions)(obj, D_main_bss_80137CE4) == 1) {
                s3 = *(u16 *)(obj + 4);
                if (s2 != 0) {
                    s3 |= 0x4000;
                }
                if (s0[0] != 0) {
                    s0++;
                    if (s0[0] != 0) {
                        do {
                            obj = s0;
                            if (obj[0] != 0) {
                                while (obj[0] != 0) {
                                    if (obj[0] == 0x7C) {
                                        break;
                                    }
                                    obj++;
                                }
                                if (obj[0] != 0) {
                                    obj[0] = 0;
                                } else {
                                    obj--;
                                }
                            } else {
                                obj--;
                            }
                            if (s0[0] == 0x70 && s0[1] == 0x6C && s0[2] == 0x79 && s0[3] == 0) {
                                for (i = 0; i < 0x3F; i++) {
                                    if (buf[i] == 0xFFFF) {
                                        buf[i] = s3;
                                        i++;
                                        buf[i] = 0xFFFF;
                                        break;
                                    }
                                }
                            } else {
                                item = getLevelDatItemByName(s0);
                                if (item != NULL) {
                                    u16 w;
                                    for (i = 0; i < 0xB; i++) {
                                        w = item->list[i];
                                        if (w == 0xFFFF) {
                                            item->list[i] = s3;
                                            i++;
                                            item->list[i] = w;
                                            break;
                                        }
                                    }
                                }
                            }
                            s0 = obj + 1;
                        } while (obj[1] != 0);
                    }
                }
            }
            arg1--;
            arg0++;
        } while (arg1 > 0);
    }
}
#endif

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0AB2D0", fake_func_800AAADC);

const u32 D_mission_overlay_800A51E8[] = { 0x3484FE00, 0x00641024 };
