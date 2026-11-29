#include "common.h"

#include "main/04080.h"
#include "main/06170.h"

INCLUDE_ASM("asm/nonmatchings/main/06170", piDmaWorker);

INCLUDE_ASM("asm/nonmatchings/main/06170", submitDmaRequestBatch);

extern OSMesg D_main_80111288[];
extern OSMesgQueue D_main_80111290;
extern s32 D_main_bss_801126B0;
extern s32 D_main_bss_801126B4;
extern volatile s32 D_main_bss_801126B8;
extern OSId D_main_bss_801126BC;
void piDmaWorker(void *);
s32 initPiDmaWorker(void) {
    osCreateMesgQueue(&D_main_80111290, D_main_80111288, 1);
    D_main_bss_801126B4 = 0;
    D_main_bss_801126B0 = 0;
    D_main_bss_801126B8 = 0;
    D_main_bss_801126BC = registerServiceWorker(4, 0x200, 0x78, piDmaWorker);
    startServiceWorker(D_main_bss_801126BC);
    return 1;
}

s32 sendServiceMessage(OSId, OSId, struct D_80111100_type *, s32);

u8 dispatchPendingPiDmaToWorker(s32 arg0) {
    u8 msg[0x18];

    if (D_main_bss_801126B0 != D_main_bss_801126B4) {
        if (D_main_bss_801126B8 == 0) {
            sendServiceMessage(D_main_bss_801126BC, D_main_bss_801126BC, (struct D_80111100_type *)msg, 0);
        }
        return 1;
    }
    return 0;
}

u8 *getAssetRamAddress(s32 arg0) {
    return resolveAssetRamAddress(arg0);
}

s32 setDmaSlotMaxTxStepSize(s32 arg0) {
    s32 temp_v0;
    s32 var_a0;

    var_a0 = (arg0 + 0xF) & ~0xF;
    temp_v0 = dmaSlotMaxTxStepSize;
    if (var_a0 == 0) {
        var_a0 = 0x10;
    }
    dmaSlotMaxTxStepSize = var_a0;
    return temp_v0;
}

INCLUDE_ASM("asm/nonmatchings/main/06170", fake_func_8000595C);
