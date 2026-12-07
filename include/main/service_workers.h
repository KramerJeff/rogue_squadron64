#ifndef MAIN_SERVICE_WORKERS_H
#define MAIN_SERVICE_WORKERS_H

#include "PR/os.h"

#include "main/asset_dma_manifest.h"

/* One service worker: a thread with its own message queue, allocated in one heap block by registerServiceWorker
 * (record, message buffer, then stack) and linked into gServiceWorkerList. */
struct ServiceWorker {
    OSId threadId;                /* 0x000 also the worker id */
    u8 threadPrio;                /* 0x004 */
    u8 state;                     /* 0x005 1 registered, 2 running, 4 stopped, 0 unregistered */
    u16 mesgCount;                /* 0x006 */
    u32 *stackTop;                /* 0x008 */
    u32 *stackBottom;             /* 0x00C holds the two 0xCDCDCDCD guard words */
    u32 stackSize;                /* 0x010 */
    void (*entry)(void*);         /* 0x014 called with this record (its first word is the worker id) */
    struct ServiceWorker *next;   /* 0x018 */
    OSMesg *mesgBuf;              /* 0x01C the queue's buffer, right after this record */
    OSThread thread;              /* 0x020 */
    OSMesgQueue mq;               /* 0x1D0 */
    OSMesg recvBuf[2];            /* 0x1E8 */
}; // size = 0x1F0

s32    initServiceRegistry(void);
s32    returnTrueServiceStub(void);
OSId   registerServiceWorker(u16, s32, u8, void (*)(OSId*));
s32    startServiceWorker(OSId);
s32    checkServiceWorkerStackGuard(OSId);
s32    peekServiceMessage(OSId);
OSMesg tryRecvServiceMessage(OSId);
OSMesg recvServiceMessage(OSId);
s32    postMessageToServiceWorker(OSId, OSMesg);
s32    unregisterServiceWorker(OSId);
s32    sendServiceMessage(OSId, OSId, struct ServiceMessage*, s32);
s32    setServiceWorkerPriority(OSId, u8);
s32    yieldThreadRet1(OSId);
s32    stopServiceWorker(OSId);
s32    restartServiceWorker(OSId);
u32    getServiceMessagePayload(struct ServiceMessage*);

#endif
