#include "common.h"

#include "player.h"

#include "main/6C310.h"
#include "main/3F160.h"

// Interim BSS externs
extern u16 D_main_bss_8013A528[14];

INCLUDE_ASM("asm/nonmatchings/main/6C310", loadCraftShadowTextures);

INCLUDE_ASM("asm/nonmatchings/main/6C310", applyCentripetalBankingToNpcCorners);

INCLUDE_ASM("asm/nonmatchings/main/6C310", allocateAndInitCraftNpcContext);

INCLUDE_ASM("asm/nonmatchings/main/6C310", advanceNpcOnCurvedPath);

INCLUDE_ASM("asm/nonmatchings/main/6C310", splineWalkerCraftNpcHandler);

INCLUDE_ASM("asm/nonmatchings/main/6C310", stubNpcHandler);

INCLUDE_ASM("asm/nonmatchings/main/6C310", clearTrackedNpcSlots);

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

INCLUDE_ASM("asm/nonmatchings/main/6C310", load_naboo_starfighter);

#if 0
void *getCraftRecordByIdx(s32 arg0) {
    return &gPlayers[arg0].inner.posX; // While this matches its obviously wrong, there's another struct inside player.inner (most likely)
}
#else
INCLUDE_ASM("asm/nonmatchings/main/6C310", getCraftRecordByIdx);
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

INCLUDE_ASM("asm/nonmatchings/main/6C310", attachDebrisModelVariant);

INCLUDE_ASM("asm/nonmatchings/main/6C310", updateDestructionDebrisNpc);

INCLUDE_ASM("asm/nonmatchings/main/6C310", fake_func_8006D8FC);
