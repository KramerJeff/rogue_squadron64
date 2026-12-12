// The PI DMA worker thread (piDmaWorker): submitDmaRequestBatch queues a batch of cartridge reads plus a marker
// entry in the 256-entry gPiDmaRing, and the worker runs them one at a time, then posts the marker's message queue.
// dispatchPendingPiDmaToWorker wakes the worker when the ring is not empty; the asset DMA slots in
// asset_dma_manifest.c call it before each of their own transfers.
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

extern struct PiDmaRingEntry gPiDmaRing[];
extern OSIoMesg gPiDmaWorkerIoMesg;
extern OSMesg gPiDmaWorkerMesgBuf[];
extern OSMesgQueue gPiDmaWorkerMesgQueue;
extern s32 gPiDmaRingReadIndex;
extern s32 gPiDmaRingWriteIndex;
extern volatile s32 gPiDmaWorkerBusy;
extern OSId gPiDmaWorkerId;

void piDmaWorker(OSId *workerId UNUSED) {
    struct PiDmaRingEntry *req;

    while (1) {
        recvServiceMessage(gPiDmaWorkerId);
        gPiDmaWorkerBusy = 1;
        while (gPiDmaRingReadIndex != gPiDmaRingWriteIndex) {
            req = &gPiDmaRing[gPiDmaRingReadIndex];
            gPiDmaRingReadIndex = (gPiDmaRingReadIndex + 1) % 256;
            if (req->isMarker == 0) {
                osPiStartDma(&gPiDmaWorkerIoMesg, 1, 0, req->devAddr, req->vAddr, req->size, &gPiDmaWorkerMesgQueue);
                osRecvMesg(&gPiDmaWorkerMesgQueue, NULL, 1);
                yieldThreadRet1(gPiDmaWorkerId);
            } else {
                if (gPiDmaRingReadIndex == gPiDmaRingWriteIndex) {
                    gPiDmaWorkerBusy = 0;
                }
                osSendMesg(req->mq, (OSMesg)1, 0);
            }
        }
        gPiDmaWorkerBusy = 0;
    }
}

static inline u8 dispatchPendingPiDmaInline(void) {
    u8 msg[0x18];

    if (gPiDmaRingReadIndex != gPiDmaRingWriteIndex) {
        if (gPiDmaWorkerBusy == 0) {
            sendServiceMessage(gPiDmaWorkerId, gPiDmaWorkerId, (struct ServiceMessage *)msg, 0);
        }
        return 1;
    }
    return 0;
}

s32 submitDmaRequestBatch(struct PiDmaBatchRequest *reqs, s32 count, OSMesgQueue *mq) {
    s32 pending;
    s32 i;

    if (gPiDmaRingReadIndex >= gPiDmaRingWriteIndex) {
        pending = gPiDmaRingReadIndex - gPiDmaRingWriteIndex;
    } else {
        pending = gPiDmaRingWriteIndex - gPiDmaRingReadIndex;
    }
    if (pending + count + 1 >= 0x100) {
        return 0;
    }
    if (getDmaSlotMutex() == 2) {
        return 0;
    }
    for (i = 0; i < count; reqs++, i++) {
        gPiDmaRing[gPiDmaRingWriteIndex].size = reqs->size;
        gPiDmaRing[gPiDmaRingWriteIndex].devAddr = reqs->devAddr;
        gPiDmaRing[gPiDmaRingWriteIndex].vAddr = reqs->vAddr;
        gPiDmaRing[gPiDmaRingWriteIndex].isMarker = 0;
        gPiDmaRingWriteIndex = (gPiDmaRingWriteIndex + 1) % 256;
    }
    gPiDmaRing[gPiDmaRingWriteIndex].isMarker = 1;
    gPiDmaRing[gPiDmaRingWriteIndex].mq = mq;
    gPiDmaRingWriteIndex = (gPiDmaRingWriteIndex + 1) % 256;
    if (getDmaSlotMutex() == 0) {
        dispatchPendingPiDmaInline();
    }
    return 1;
}

s32 initPiDmaWorker(void) {
    osCreateMesgQueue(&gPiDmaWorkerMesgQueue, gPiDmaWorkerMesgBuf, 1);
    gPiDmaRingWriteIndex = 0;
    gPiDmaRingReadIndex = 0;
    gPiDmaWorkerBusy = 0;
    gPiDmaWorkerId = registerServiceWorker(4, 0x200, 0x78, piDmaWorker);
    startServiceWorker(gPiDmaWorkerId);
    return 1;
}

s32 sendServiceMessage(OSId, OSId, struct ServiceMessage *, s32);

u8 dispatchPendingPiDmaToWorker(s32 unused UNUSED) {
    u8 msg[0x18];

    if (gPiDmaRingReadIndex != gPiDmaRingWriteIndex) {
        if (gPiDmaWorkerBusy == 0) {
            sendServiceMessage(gPiDmaWorkerId, gPiDmaWorkerId, (struct ServiceMessage *)msg, 0);
        }
        return 1;
    }
    return 0;
}

u8 *getAssetRomAddress(s32 handle) {
    return resolveAssetRomAddress(handle);
}

s32 setDmaSlotMaxTxStepSize(s32 stepSize) {
    s32 oldStepSize;
    s32 rounded;

    rounded = (stepSize + 0xF) & ~0xF;
    oldStepSize = dmaSlotMaxTxStepSize;
    if (rounded == 0) {
        rounded = 0x10;
    }
    dmaSlotMaxTxStepSize = rounded;
    return oldStepSize;
}

INCLUDE_ASM("asm/nonmatchings/main/pi_dma_worker", fake_func_8000595C);
