#include "common.h"

#include "main/04030.h"
#include "main/3F160.h"
#include "main/700B0.h"

INCLUDE_ASM("asm/nonmatchings/main/700B0", spawnDestructionDebris);

INCLUDE_ASM("asm/nonmatchings/main/700B0", npcDebris1Update);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strShockSph);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strShockBig);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strShockSml);

INCLUDE_ASM("asm/nonmatchings/main/700B0", orientedNpcHandler);

INCLUDE_ASM("asm/nonmatchings/main/700B0", multiEventTemplateNpcHandler);

INCLUDE_ASM("asm/nonmatchings/main/700B0", walkDatTreeAndAllocSubtypeBuffers);

INCLUDE_ASM("asm/nonmatchings/main/700B0", dispatchDatSubtypeByRandomIndex);

INCLUDE_ASM("asm/nonmatchings/main/700B0", walkDatTreeAndVisitChildren);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strVYa4Hi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strVYa2Hi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strProbeDroid);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strVCrsHi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strRTrPillar);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBThcapHi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strRBlkHi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBTspHi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBTrpHi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strRaptor);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strRebTransport);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strWrldDvstr);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strVHlsHi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strWaveskimmer);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBPwrtranHi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBMedHi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBMe5Hi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strIRfcHi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBGs2Hi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBGs1Hi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strITrd2Hi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBKm7Hi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBKm6Hi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBKm5newHi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBKm4Hi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBKm3Hi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBKm2Hi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBKm1Hi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBTecHi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strB20sbHi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBCr8Hi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBCr7Hi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBCr6Hi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBCr5Hi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBCr4Hi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBCr2Hi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBLrsp);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strImpShuttle);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strILndHi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strILtsrcHi);

INCLUDE_ASM("asm/nonmatchings/main/700B0", loadSfxAsset);

INCLUDE_ASM("asm/nonmatchings/main/700B0", composeRandomRotationMatrix);

INCLUDE_ASM("asm/nonmatchings/main/700B0", composeRandomRotationMatrixVariant);

void scaleVec3ByRandomRange(Vec3f arg0, f32 arg1, f32 arg2) {
    f32 temp_fv0;

    temp_fv0 = (((rand() % 4096) * (arg2 - arg1)) / 4095.0f) + arg1;
    arg0[0] *= temp_fv0;
    arg0[1] *= temp_fv0;
    arg0[2] *= temp_fv0;
}

struct UnkDebris1Template {
    s32 unk00;
    s32 unk04;
    f32 unk08;
    f32 unk0C;
    f32 unk10;
    u8 pad14[4];
};

extern u8 D_main_bss_80130B63;
u32 findLargestFreeHeapChunk(void);
s32 npcDebris1Update(struct D_80130BB8_type *, u16, void *);

void spawnDebris1Npc(s32 arg0, s32 arg1, f32 arg2, f32 arg3, f32 arg4) {
    struct UnkDebris1Template tmpl;

    if (D_main_bss_80130B63 != 0 || findLargestFreeHeapChunk() >= 15000) {
        tmpl.unk00 = arg0;
        tmpl.unk04 = arg1;
        tmpl.unk10 = arg3;
        tmpl.unk0C = arg2;
        tmpl.unk08 = arg4;
        spawnNpcOfType(npcDebris1Update, &tmpl, 1, 15);
    }
}

INCLUDE_ASM("asm/nonmatchings/main/700B0", spawnOrientedEffectIfBudgetOk);

INCLUDE_ASM("asm/nonmatchings/main/700B0", spawnOrientedEffectIfBudgetOkAlt);

INCLUDE_ASM("asm/nonmatchings/main/700B0", spawnOrientedNpc);

struct UnkOrientedNpcTemplate {
    s32 unk00;
    s32 unk04;
    s32 unk08;
    f32 unk0C;
    f32 unk10;
    f32 unk14;
};

s32 countDisplayListChunks(void);
s32 orientedNpcHandler(struct D_80130BB8_type *, u16, void *);

void gameStateByteGatedNpcHelper(s32 arg0, s32 arg1, s32 arg2, f32 arg3, f32 arg4, f32 arg5) {
    struct UnkOrientedNpcTemplate tmpl;

    if (D_main_bss_80130B63 != 0 || (findLargestFreeHeapChunk() >= 15000 && countDisplayListChunks() >= 20000)) {
        tmpl.unk10 = arg4;
        tmpl.unk00 = arg1;
        tmpl.unk04 = arg2;
        tmpl.unk08 = arg0;
        tmpl.unk0C = arg3;
        tmpl.unk14 = arg5;
        spawnNpcOfType(orientedNpcHandler, &tmpl, 1, 15);
    }
}

INCLUDE_ASM("asm/nonmatchings/main/700B0", spawnMultiEventNpcWrapper);

INCLUDE_ASM("asm/nonmatchings/main/700B0", spawnNpcChildForActivePlayerCell);

void sendSlotActionTwelve(u16 arg0) {
    if (arg0 != 0xFFFF) {
        slotDispatcherIter(arg0, 0xC, NULL);
    }
}

INCLUDE_ASM("asm/nonmatchings/main/700B0", walkDatTreeAndCollectSubtypes);

INCLUDE_ASM("asm/nonmatchings/main/700B0", walkDatTreeAndScaleLeafByFloat);

INCLUDE_ASM("asm/nonmatchings/main/700B0", fake_func_80072CE8);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", D_main_8003CEE0);
