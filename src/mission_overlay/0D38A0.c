#include "common.h"
#include "main/98960.h"
#include "main/192E0.h"

#include "PR/ultratypes.h"
#include "mission_overlay/0F09E0.h"

typedef struct ShuttleNpc {
    /* 0x00 */ u8 pad0[0x24];
    /* 0x24 */ u8 pos[0xC];
    /* 0x30 */ void *meshInstance;
    /* 0x34 */ u8 *datItem;
    /* 0x38 */ u8 *object;
    /* 0x3C */ u8 pad3C[0x20];
    /* 0x5C */ s16 lampFrame;
    /* 0x5E */ s16 unk5E;
    /* 0x60 */ f32 unk60;
    /* 0x64 */ u8 pad64[0x61];
    /* 0xC5 */ u8 type;
} ShuttleNpc;

typedef struct {
    /* 0x00 */ u8 pad0[4];
    /* 0x04 */ ShuttleNpc *npc;
} ShuttleActorRef;

typedef struct {
    /* 0x00 */ s16 unk00;
    /* 0x02 */ s16 npcTypeId;
    /* 0x04 */ f32 x;
    /* 0x08 */ f32 y;
    /* 0x0C */ f32 z;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ u8 flag;
    /* 0x15 */ u8 pad15[0xB];
} ShuttleSlotEvent; // size 0x20

extern s32 D_main_bss_80137CE4;
extern u8 D_mission_overlay_8010A850[];
extern u8 D_mission_overlay_8010A85C[];
extern u8 D_mission_overlay_8010A868[];

void setNpcHealth(u8 *, u8 *, u8 *);
void setObjectDetailLevel(u8 *, s32);
void lookupHmtTextureByName(void *, char *, s32, void *, void *, s32);
void setObjectSubstructF10IfReady(u8 *, f32, s32);
void resolveNpcAttachmentPos(u8 *, void *, f32, f32);
u8 tickProgressChannel(u8 *, void *, s32, f32 *);
u16 triggerCueWithSlotEffect(u8 *, s32, void *, void *, u8, f32, f32);

s32 npcTickEffectChannelA(ShuttleActorRef *arg0, s32 arg1);
s32 npcTickEffectChannelB(ShuttleActorRef *arg0, s32 arg1);
s32 npcTickEffectChannelWithSlotDispatch(ShuttleActorRef *arg0);

void npcInitWithMotionParams(ShuttleActorRef *arg0) {
    ShuttleNpc *npc = arg0->npc;
    u8 *dat = npc->datItem;
    u8 *byDifficulty;

    npc->unk5E = 0;
    npc->lampFrame = 0;
    setNpcHealth(npc->object, dat + 0x6C, dat);
    setObjectDetailLevel(npc->object, *(s32 *)(npc->datItem + 0xBC));
    // matching artifact in each case: the scaled index is added first, as an integer, to the data pointer
    switch (npc->type) {
    case 0:
        byDifficulty = (u8 *)(D_main_bss_80137CE4 * 4) + (s32)dat;
        initActorMotionParams((struct UnkActorMotion *)npc->object, *(f32 *)(byDifficulty + 0xC8), *(f32 *)(byDifficulty + 0xCC), *(f32 *)(byDifficulty + 0xC8), *(f32 *)(byDifficulty + 0xCC));
        initObjectAnimSubstruct(npc->object, *(f32 *)(dat + 0xD0), *(f32 *)(dat + 0xD4), *(f32 *)(dat + 0xD8), *(f32 *)(dat + 0xDC), npcTickEffectChannelA, 0, 10.0f, 15.0f, 0);
        break;
    case 1:
        byDifficulty = (u8 *)(D_main_bss_80137CE4 * 4) + (s32)dat;
        initActorMotionParams((struct UnkActorMotion *)npc->object, *(f32 *)(byDifficulty + 0xC8), *(f32 *)(byDifficulty + 0xCC), *(f32 *)(byDifficulty + 0xC8), *(f32 *)(byDifficulty + 0xCC));
        initObjectAnimSubstruct(npc->object, *(f32 *)(dat + 0xD0), *(f32 *)(dat + 0xD4), *(f32 *)(dat + 0xD8), *(f32 *)(dat + 0xDC), npcTickEffectChannelB, 0, 10.0f, 15.0f, 0);
        break;
    case 2:
        byDifficulty = (u8 *)(D_main_bss_80137CE4 * 4) + (s32)dat;
        initActorMotionParams((struct UnkActorMotion *)npc->object, *(f32 *)(byDifficulty + 0xCC), *(f32 *)(byDifficulty + 0xD0), *(f32 *)(byDifficulty + 0xCC), *(f32 *)(byDifficulty + 0xD0));
        initObjectAnimSubstruct(npc->object, *(f32 *)(dat + 0xD4), *(f32 *)(dat + 0xD8), *(f32 *)(dat + 0xDC), *(f32 *)(dat + 0xE0), npcTickEffectChannelB, 0, 10.0f, 15.0f, 0);
        initObjectAnimSubstruct(npc->object, *(f32 *)(dat + 0xF0), *(f32 *)(dat + 0xF4), *(f32 *)(dat + 0xF8), *(f32 *)(dat + 0xFC), npcTickEffectChannelWithSlotDispatch, 1, 5.0f, 50.0f, 0);
        break;
    }
}

s32 npcTickEffectChannelA(ShuttleActorRef *arg0, s32 arg1) {
    u8 buf[0x30];
    f32 progress;
    ShuttleNpc *npc = arg0->npc;
    f32 offset;
    u8 result;

    if (npc->unk60 < 90.0f) {
        return 0;
    }
    if (npc->lampFrame == 0) {
        if (arg1 == 0) {
            lookupHmtTextureByName(npc->meshInstance, "a_c", 0, buf, 0, 0);
            setObjectSubstructF10IfReady(npc->object, 0.16666667f, 0);
        } else {
            lookupHmtTextureByName(npc->meshInstance, "a_c", 1, buf, 0, 0);
            npc->lampFrame ^= 1;
        }
    } else {
        if (arg1 == 0) {
            lookupHmtTextureByName(npc->meshInstance, "b_d", 0, buf, 0, 0);
            setObjectSubstructF10IfReady(npc->object, 0.16666667f, 0);
        } else {
            lookupHmtTextureByName(npc->meshInstance, "b_d", 1, buf, 0, 0);
            npc->lampFrame ^= 1;
        }
    }
    offset = *(f32 *)(npc->datItem + D_main_bss_80137CE4 * 4 + 0xE0);
    if (offset != 0.0f) {
        resolveNpcAttachmentPos(npc->object, buf, 10.0f, offset);
    }
    result = tickProgressChannel(npc->object, buf, 0, &progress);
    if (result != 1) {
        return 0;
    }
    triggerCueWithSlotEffect(npc->object, 2, buf, D_mission_overlay_8010A850, result, 10.0f, progress);
    play3DSoundEvent(0, (struct Unk3DVecCopy *)npc, (struct Unk3DVecCopy *)npc->pos, 18.0f, 0.3f, 0, 0x48, 0x6E, 0x28);
    return 0;
}

s32 npcTickEffectChannelB(ShuttleActorRef *arg0, s32 arg1) {
    u8 buf[0x30];
    f32 progress;
    ShuttleNpc *npc = arg0->npc;
    f32 offset;
    u8 result;

    if (npc->unk60 < 70.0f) {
        return 0;
    }
    if (npc->lampFrame == 0) {
        if (arg1 == 0) {
            lookupHmtTextureByName(npc->meshInstance, "a_b", 0, buf, 0, 0);
            setObjectSubstructF10IfReady(npc->object, 0.16666667f, 0);
        } else {
            lookupHmtTextureByName(npc->meshInstance, "a_b", 1, buf, 0, 0);
            npc->lampFrame ^= 1;
        }
    } else {
        if (arg1 == 0) {
            lookupHmtTextureByName(npc->meshInstance, "c_d", 0, buf, 0, 0);
            setObjectSubstructF10IfReady(npc->object, 0.16666667f, 0);
        } else {
            lookupHmtTextureByName(npc->meshInstance, "c_d", 1, buf, 0, 0);
            npc->lampFrame ^= 1;
        }
    }
    if (npc->type == 1) {
        offset = *(f32 *)(npc->datItem + D_main_bss_80137CE4 * 4 + 0xE0);
    } else {
        offset = *(f32 *)(npc->datItem + D_main_bss_80137CE4 * 4 + 0x100);
    }
    if (offset != 0.0f) {
        resolveNpcAttachmentPos(npc->object, buf, 10.0f, offset);
    }
    result = tickProgressChannel(npc->object, buf, 0, &progress);
    if (result != 1) {
        return 0;
    }
    triggerCueWithSlotEffect(npc->object, 2, buf, D_mission_overlay_8010A85C, result, 10.0f, progress);
    play3DSoundEvent(0, (struct Unk3DVecCopy *)npc, (struct Unk3DVecCopy *)npc->pos, 18.0f, 0.3f, 0, 0x48, 0x6E, 0x28);
    return 0;
}

u16 getObjectNpcTypeId(u8 *);
s32 slotDispatcherIter(u16, s32, ShuttleSlotEvent *);

s32 npcTickEffectChannelWithSlotDispatch(ShuttleActorRef *arg0) {
    u8 buf[0x30];
    ShuttleSlotEvent event;
    f32 progress;
    ShuttleNpc *npc = arg0->npc;
    f32 offset;
    s32 result;
    u16 cue;

    if (npc->unk60 < 70.0f) {
        return 0;
    }
    lookupHmtTextureByName(npc->meshInstance, "scnd", npc->lampFrame, buf, 0, 0);
    npc->lampFrame ^= 1;
    offset = *(f32 *)(npc->datItem + D_main_bss_80137CE4 * 4 + 0x100);
    if (offset != 0.0f) {
        resolveNpcAttachmentPos(npc->object, buf, 5.0f, offset);
    }
    result = tickProgressChannel(npc->object, buf, 1, &progress);
    if (result != 1) {
        return 0;
    }
    cue = triggerCueWithSlotEffect(npc->object, 0xB, buf, D_mission_overlay_8010A868, 0, 5.0f, progress);
    event.unk00 = 0;
    event.x = 0.0f;
    event.y = 0.0f;
    event.z = 0.0f;
    event.flag = result;
    event.unk10 = -1.0f;
    event.npcTypeId = getObjectNpcTypeId(npc->object);
    slotDispatcherIter(cue, 0xA, &event);
    play3DSoundEvent(0, (struct Unk3DVecCopy *)npc, (struct Unk3DVecCopy *)npc->pos, 18.0f, 0.3f, 0, 0x30, 0x78, 0x50);
    return 0;
}

u16 rand(void);
void spawnNpcType0xAFromTemplate(void *, f32);
void gameStateByteGatedNpcHelper(s32, void *, s32, f32, f32, f32);
void spawnDestructionEffectBurst(void *, u16, f32, f32, f32, f32);
void composeRandomRotationMatrix(f32 *, f32 *, f32, s32, s32, s32);
void scaleVec3ByRandomRange(f32 *, f32, f32);
void spawnDebris1Npc(f32 *, f32 *, f32, f32, f32);
void spawnDestructionDebris(u16, void *, f32, f32, f32);
void spawnDirectionalDebrisBurst(void *, u16, f32, f32, f32, f32);
f32 vec3Length(void *);
f32 normalize_vector(f32 *);

static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }

void npcShuttleHandleDestruction(u8 *npc, s32 arg1, s32 arg2, s32 damageType) {
    f32 velocity[4];
    f32 position[3];
    f32 transform[12];
    f32 speed;
    f32 size;
    f32 scale;
    s32 count;
    s32 i;

    // the switch value shares the loop counter; with a separate variable the target's registers do not match
    i = (damageType == 0xC) * 2;
    switch (i) {
    case 0:
        spawnNpcType0xAFromTemplate(npc, *(f32 *)(npc + 0x4C) * 4.0f);
        *(s16 *)(npc + 0x5E) = 4;
        zmemcpy((u8 *)transform, (u8 *)npc, 0x30);
        if (npc[0xC5] == 0) {
            transform[9] = *(f32 *)(npc + 0x4C);
            transform[10] = *(f32 *)(npc + 0x4C);
            transform[11] = *(f32 *)(npc + 0x4C);
        } else {
            transform[9] = *(f32 *)(npc + 0x4C) * 0.6f;
            transform[10] = *(f32 *)(npc + 0x4C) * 0.6f;
            transform[11] = *(f32 *)(npc + 0x4C) * 0.6f;
        }
        scale = *(f32 *)(npc + 0x4C);
        gameStateByteGatedNpcHelper(2, transform, 0, scale * 0.8f, scale * 1.2f, 0.5f);
        spawnDestructionEffectBurst(npc, 0xFFFF, 1.0f, 0.7f, 1.2f, 0.5f);
        count = (s16)((s16)rand() % 5) + 5;
        for (i = 0; i < count; i++) {
            composeRandomRotationMatrix(position, velocity, *(f32 *)(npc + 0x4C) * 0.5f, 0x87, 0, 0);
            position[0] += *(f32 *)(npc + 0);
            position[1] += *(f32 *)(npc + 4);
            position[2] += *(f32 *)(npc + 8);
            scaleVec3ByRandomRange(velocity, 3.0f, 4.0f);
            speed = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) * 0.03125f * 5.0f) + 40.0f;
            size = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) * 0.0078125f) + 1.0f;
            spawnDebris1Npc(position, velocity, speed, size, fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 213.33333f) + 0.3f);
        }
        break;
    case 1:
        *(s16 *)(npc + 0x5E) = 2;
        switch ((s16)rand() % 3) {
        case 0:
            spawnDestructionEffectBurst(npc, *(u16 *)(*(u8 **)(npc + 0x38) + 0x198), 2.0f, 0.7f, 1.2f, 1.5f);
            break;
        case 1:
            spawnDestructionDebris(*(u16 *)(*(u8 **)(npc + 0x38) + 0x198), npc, 0.6f, 20.0f, 3.0f);
            break;
        case 2:
            spawnDirectionalDebrisBurst(npc, *(u16 *)(*(u8 **)(npc + 0x38) + 0x198), 1.0f, 0.5f, 0.0f, 5.0f);
            break;
        }
        break;
    case 2:
    default:
        *(s16 *)(npc + 0x5E) = 2;
        break;
    }
    do {
        *(f32 *)(npc + 0x70) = ((f32)(rand() & 0x7F) - 64.0f) * 0.015625f;
        *(f32 *)(npc + 0x74) = ((f32)(rand() & 0x7F) - 64.0f) * 0.015625f;
        *(f32 *)(npc + 0x78) = ((f32)(rand() & 0x7F) - 64.0f) * 0.015625f;
    } while (vec3Length(npc + 0x70) == 0.0f);
    normalize_vector((f32 *)(npc + 0x70));
    *(f32 *)(npc + 0x7C) = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) * 0.0625f) + 4.0f;
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D38A0", D_mission_overlay_800A747C);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0D38A0", npcShuttleUpdate);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0D38A0", fake_func_800D4EC4);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D38A0", D_mission_overlay_800A75E4);
