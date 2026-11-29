#include "common.h"

#include "main/6C310.h"
#include "main/3F160.h"
#include "main/47220.h"
#include "mission_overlay/0C84A0.h"
#include "mission_overlay/0EDD50.h"

static inline f32 sqrtfAsm(f32 x) { f32 r; __asm__ volatile("sqrt.s %0,%1" : "=f"(r) : "f"(x)); return r; }

f32 calculateDatItemDistanceToPlayer(u8 *arg0) {
    f32 d[3];
    f32 *a;
    f32 *b;
    u8 *item;

    item = getLevelDatItemByName((char *)arg0);
    if (item != NULL && *(u16 *)(item + 6) != 0xFFFF) {
        a = getNpcContextField8(*(u16 *)(item + 6));
        b = getNpcContextField8(getPlayerField2(0));
        d[0] = a[0] - b[0];
        d[1] = a[1] - b[1];
        d[2] = a[2] - b[2];
        return sqrtfAsm(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    }
    return 1e7f;
}

f32 getScaledPlayerCraftSpeed(void) {
    return getCraftRecordByIdx(0)[1] * 4.0f;
}

struct UnkNamedDatItem {
    u8 pad0[2];
    u8 unk2;
    u8 pad3[3];
    u16 unk6;
    u8 pad8[0x64];
    s32 unk6C[1];
};

struct UnkSpawnEffectEvent {
    u8 pad00[4];
    f32 unk04;
    s32 unk08;
    f32 unk0C;
    u8 unk10;
    u8 pad11[7];
    u8 unk18;
    u8 pad19[7];
};

void spawnEffectOnNamedDatItem(u8 *arg0, f32 arg1, s32 arg2, f32 arg3) {
    struct UnkSpawnEffectEvent event;
    struct UnkNamedDatItem *item = getLevelDatItemByName((char *)arg0);

    if (item != NULL && item->unk6 != 0xFFFF) {
        event.unk18 = 5;
        event.unk04 = arg1;
        event.unk08 = 0;
        event.unk0C = arg3;
        event.unk10 = arg2;
        slotDispatcherIter(item->unk6, 9, (UNIDENTIFIED_TYPE *)&event);
    }
}

struct UnkTowardActor {
    u8 pad000[0x4C];
    f32 unk4C;
    f32 unk50;
    u8 pad054[0xBE];
    u8 unk112;
};

u8 initActorAsType1(struct UnkTowardActor *, void *, f32, f32, f32, f32, f32);

u8 initActorTowardNamedDatItem(char *arg0, char *arg1) {
    struct UnkNamedDatItem *item = getLevelDatItemByName(arg0);
    void *target;
    struct UnkTowardActor *actor;
    f32 a;
    f32 b;

    if (item != NULL) {
        if (item->unk6 == 0xFFFF) {
            return 0;
        }
        target = getLevelDatItemByName(arg1);
        if (target == NULL) {
            return 0;
        }
        actor = (struct UnkTowardActor *)getNpcContextByIndex(item->unk6)->unk10;
        if (actor != NULL) {
            if (actor->unk112 == 1) {
                a = actor->unk4C;
                b = actor->unk50;
            } else {
                a = b = 0.0f;
            }
            return initActorAsType1(actor, target, b, 0.0f, 0.0f, 0.0f, a);
        }
    }
    return 0;
}

u8 initActorAsType1WithAnchor(struct UnkTowardActor *, void *, f32, f32, f32, f32, f32);

s32 initAnchoredActorTowardNamedDatItem(u8 *arg0, u8 *arg1) {
    struct UnkNamedDatItem *item = getLevelDatItemByName((char *)arg0);
    void *target;
    struct UnkTowardActor *actor;
    f32 a;
    f32 b;

    if (item != NULL) {
        if (item->unk6 == 0xFFFF) {
            return 0;
        }
        target = getLevelDatItemByName((char *)arg1);
        if (target == NULL) {
            return 0;
        }
        actor = (struct UnkTowardActor *)getNpcContextByIndex(item->unk6)->unk10;
        if (actor != NULL) {
            if (actor->unk112 != 1) {
                return 0;
            }
            a = actor->unk4C;
            b = actor->unk50;
            return initActorAsType1WithAnchor(actor, target, b, 0.0f, 0.0f, 0.0f, a);
        }
    }
    return 0;
}

struct UnkHealthQuery {
    u16 unk0;
    s16 unk2;
    s32 unk4;
};

extern s32 D_main_bss_80137CE4;
s32 getNpcCurrentHealth(void *);

s32 getDatItemHealth(u8 *arg0) {
    struct UnkNamedDatItem *item = getLevelDatItemByName((char *)arg0);
    void *npc;
    struct UnkHealthQuery query;

    if (item != NULL) {
        if (item->unk6 != 0xFFFF) {
            npc = getNpcContextByIndex(item->unk6)->unk10;
            if (npc != NULL) {
                return getNpcCurrentHealth(npc);
            }
            query.unk0 = 0xFFFF;
            query.unk2 = -1;
            slotDispatcherIter(item->unk6, 11, (UNIDENTIFIED_TYPE *)&query);
            if (query.unk2 != -1) {
                return query.unk4;
            }
        } else if (item->unk2 == 0) {
            return (D_main_bss_80137CE4 + (s32 *)item)[27];
        }
    }
    return 0x7FFFFFFF;
}

f32 getNpcHealthPercentage(void *);

f32 getDatItemHealthPercentage(u8 *arg0) {
    struct UnkNamedDatItem *item = getLevelDatItemByName((char *)arg0);
    void *npc;

    if (item != NULL && item->unk6 != 0xFFFF) {
        npc = getNpcContextByIndex(item->unk6)->unk10;
        if (npc != NULL) {
            return getNpcHealthPercentage(npc);
        }
    }
    return 100.0f;
}


struct UnkDespawnEvent {
    s32 unk00;
    u8 pad04[0x14];
    u8 unk18;
    u8 pad19[7];
};

void despawnEffectOnNamedDatItem(char *arg0, s32 arg1) {
    struct UnkDespawnEvent event;
    struct UnkNamedDatItem *item = getLevelDatItemByName(arg0);

    if (item != NULL && item->unk6 != 0xFFFF && arg1 >= 0 && arg1 < 3) {
        event.unk18 = 8;
        event.unk00 = arg1;
        slotDispatcherIter(item->unk6, 9, (UNIDENTIFIED_TYPE *)&event);
    }
}

extern f32 D_main_bss_8013973C;

void setLevelObjectTrackingScalar(f32 arg0) {
    D_main_bss_8013973C = arg0;
}

void playSpeechClip(u32, s32, f32, s32);
void initSpeechPlaybackState(void);
void initSoundCueRequest(s32);

void playObjectiveVoiceLine1(u32 arg0) {
    playSpeechClip(arg0, 0x73, 0.0f, 0x43);
}

void playObjectiveVoiceLine2(u32 arg0, f32 arg1) {
    playSpeechClip(arg0, 0x73, arg1, 0x43);
}

void dispatchHudEffectUpdate(void) {
    initSpeechPlaybackState();
}

void delegateToLevelStageTick(u8 *arg0, s32 arg1) {
    triggerStageMusicForNamedDatItem((char *)arg0, arg1);
}

void triggerNamedAssetCue(u8 *arg0, s32 arg1) {
    triggerStageAmbientForNamedDatItem(arg0, arg1);
}

void triggerSoundCueByType(s32 arg0) {
    initSoundCueRequest(arg0);
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0C84A0", fake_func_800C7DB4);

const u32 D_mission_overlay_800A696C[] = { 0x93C20010 };
