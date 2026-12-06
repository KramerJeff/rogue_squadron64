#include "common.h"

#include "main/asset_dma_manifest.h"
#include "main/pi_dma_worker.h"
#include "main/service_workers.h"

struct PiDmaRingEntry {
    u32 size;
    u32 devAddr;
    void *vAddr;
    OSMesgQueue *mq;
    u8 isMarker;
    u8 pad11[3];
}; // size = 0x14

struct PiDmaBatchRequest {
    s32 size;
    u32 devAddr;
    void *vAddr;
}; // size = 0xC

extern struct PiDmaRingEntry D_main_801112B0[];
extern OSIoMesg D_main_bss_80111270;
extern OSMesg D_main_80111288[];
extern OSMesgQueue D_main_80111290;
extern s32 D_main_bss_801126B0;
extern s32 D_main_bss_801126B4;
extern volatile s32 D_main_bss_801126B8;
extern OSId D_main_bss_801126BC;

void piDmaWorker(void *arg0) {
    struct PiDmaRingEntry *req;

    while (1) {
        recvServiceMessage(D_main_bss_801126BC);
        D_main_bss_801126B8 = 1;
        while (D_main_bss_801126B0 != D_main_bss_801126B4) {
            req = &D_main_801112B0[D_main_bss_801126B0];
            D_main_bss_801126B0 = (D_main_bss_801126B0 + 1) % 256;
            if (req->isMarker == 0) {
                osPiStartDma(&D_main_bss_80111270, 1, 0, req->devAddr, req->vAddr, req->size, &D_main_80111290);
                osRecvMesg(&D_main_80111290, NULL, 1);
                yieldThreadRet1(D_main_bss_801126BC);
            } else {
                if (D_main_bss_801126B0 == D_main_bss_801126B4) {
                    D_main_bss_801126B8 = 0;
                }
                osSendMesg(req->mq, (OSMesg)1, 0);
            }
        }
        D_main_bss_801126B8 = 0;
    }
}

static inline u8 dispatchPendingPiDmaInline(void) {
    u8 msg[0x18];

    if (D_main_bss_801126B0 != D_main_bss_801126B4) {
        if (D_main_bss_801126B8 == 0) {
            sendServiceMessage(D_main_bss_801126BC, D_main_bss_801126BC, (struct D_80111100_type *)msg, 0);
        }
        return 1;
    }
    return 0;
}

s32 submitDmaRequestBatch(struct PiDmaBatchRequest *reqs, s32 count, OSMesgQueue *mq) {
    s32 d;
    s32 i;

    if (D_main_bss_801126B0 >= D_main_bss_801126B4) {
        d = D_main_bss_801126B0 - D_main_bss_801126B4;
    } else {
        d = D_main_bss_801126B4 - D_main_bss_801126B0;
    }
    if (d + count + 1 >= 0x100) {
        return 0;
    }
    if (getDmaSlotMutex() == 2) {
        return 0;
    }
    for (i = 0; i < count; reqs++, i++) {
        D_main_801112B0[D_main_bss_801126B4].size = reqs->size;
        D_main_801112B0[D_main_bss_801126B4].devAddr = reqs->devAddr;
        D_main_801112B0[D_main_bss_801126B4].vAddr = reqs->vAddr;
        D_main_801112B0[D_main_bss_801126B4].isMarker = 0;
        D_main_bss_801126B4 = (D_main_bss_801126B4 + 1) % 256;
    }
    D_main_801112B0[D_main_bss_801126B4].isMarker = 1;
    D_main_801112B0[D_main_bss_801126B4].mq = mq;
    D_main_bss_801126B4 = (D_main_bss_801126B4 + 1) % 256;
    if (getDmaSlotMutex() == 0) {
        dispatchPendingPiDmaInline();
    }
    return 1;
}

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

INCLUDE_ASM("asm/nonmatchings/main/pi_dma_worker", fake_func_8000595C);
