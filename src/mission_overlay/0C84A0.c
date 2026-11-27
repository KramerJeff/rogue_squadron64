#include "common.h"

#include "main/6C310.h"
#include "main/3F160.h"
#include "main/47220.h"
#include "mission_overlay/0C84A0.h"
#include "mission_overlay/0EDD50.h"

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0C84A0", calculateDatItemDistanceToPlayer);

f32 getScaledPlayerCraftSpeed(void) {
    return getCraftRecordByIdx(0)[1] * 4.0f;
}

struct UnkNamedDatItem {
    u8 pad0[6];
    u16 unk6;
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

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0C84A0", initActorTowardNamedDatItem);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0C84A0", initAnchoredActorTowardNamedDatItem);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0C84A0", getDatItemHealth);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0C84A0", getDatItemHealthPercentage);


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

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C84A0", D_mission_overlay_800A6968);
