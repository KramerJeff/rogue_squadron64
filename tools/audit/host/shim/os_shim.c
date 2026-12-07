/* Single-threaded stand-ins for the libultra and service-worker calls that main/asset_dma_manifest.c makes, so the
 * real processAssetLoadStep / submitDmaSlot / pollDmaSlotStep / find_manifest_entry can run on the host.
 *
 * Compiled as a game-side file (game headers, no libc headers).
 *
 * Message queues only count messages (validCount). PI DMA completes at once: osPiStartDma copies nbytes from the
 * "cartridge address" to vAddr and posts one message to the completion queue. Because the harness is built with
 * -m32, a host pointer fits the u32 devAddr, so the manifest's data pointer can point at a host buffer holding the
 * asset bytes. A blocking receive on an empty queue would deadlock the real game thread; here it is reported and
 * the harness gives up on that input.
 */
#include "common.h"
#include "PR/os.h"

void host_fatal(const char *what);

s32 osRecvMesg(OSMesgQueue *mq, OSMesg *msg, s32 flag) {
    if (mq->validCount == 0) {
        if (flag == OS_MESG_NOBLOCK) {
            return -1;
        }
        host_fatal("osRecvMesg: blocking receive on an empty queue (the game thread would wait forever)");
        return -1;
    }
    mq->validCount--;
    if (msg != NULL) {
        *msg = NULL;
    }
    return 0;
}

s32 osSendMesg(OSMesgQueue *mq, OSMesg msg, s32 flag) {
    mq->validCount++;
    return 0;
}

void osCreateMesgQueue(OSMesgQueue *mq, OSMesg *msg, s32 count) {
    mq->validCount = 0;
    mq->first = 0;
    mq->msgCount = count;
    mq->msg = msg;
}

s32 osPiStartDma(OSIoMesg *mb, s32 pri, s32 dir, u32 devAddr, void *vAddr, u32 nbytes, OSMesgQueue *mq) {
    u8 *src = (u8 *)devAddr;
    u8 *dst = (u8 *)vAddr;
    u32 i;

    for (i = 0; i < nbytes; i++) {
        dst[i] = src[i];
    }
    if (mq != NULL) {
        mq->validCount++;
    }
    return 0;
}

void osWritebackDCache(void *p, s32 n) {
}

void osInvalDCache(void *p, s32 n) {
}

void osYieldThread(void) {
}

u8 dispatchPendingPiDmaToWorker(s32 arg0) {
    return 0;
}

s32 yieldThreadRet1(OSId id) {
    return 1;
}
