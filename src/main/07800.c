#include "common.h"

#include "main/01720.h"
#include "main/07800.h"
#include "main/02420.h"

struct D_801128D0_type *D_main_801128D0;
u32 gServiceWorkerNextId;
u16 D_main_801128D8;

s32 initServiceRegistry(void) {
    D_main_801128D0 = NULL;
    gServiceWorkerNextId = 0;
    D_main_801128D8 = 0;
    return 1;
}

s32 returnTrueServiceStub(void) {
    return 1;
}

INCLUDE_ASM("asm/nonmatchings/main/07800", registerServiceWorker);

#if 0
// NON_MATCHING: score 1 - code is complete; the target .s has an unpaired %lo (raw 0x28D0 at rom 0x7950), see reports/07800.md
OSId registerServiceWorker(u16 arg0, s32 arg1, u8 arg2, void (*arg3)(OSId *)) {
    s32 size;
    struct D_801128D0_type *w;
    struct D_801128D0_type *p;
    u32 *e;

    /* size is built in two steps through t: needed for the target's instruction order */
    {
        s32 t = ((u32)(arg1 + 0x20) >> 3) * 8;
        size = arg0 * 4;
        t += 0x1F0;
        size += t;
    }
    w = rs_malloc(size, 0x81);
    w->unk005 = 1;
    w->threadStackSize = ((u32)(arg1 + 7) >> 3) * 8;
    w->threadStackPointer = (u32 *)(((u32)((u8 *)w + size - 8) >> 3) * 8);
    w->mesg = (OSMesg *)((u8 *)w + 0x1F0);
    w->next = NULL;
    w->entry = (void (*)(void *))arg3;
    w->mesgCount = arg0;
    w->theadId = ++gServiceWorkerNextId;
    w->threadStackEnd = e = (u32 *)((u8 *)w->threadStackPointer - w->threadStackSize);
    w->threadPrio = arg2;
    *e = 0xCDCDCDCD;
    w->threadStackEnd[1] = 0xCDCDCDCD;
    if (w->mesgCount != 0) {
        osCreateMesgQueue(&w->mq, w->mesg, w->mesgCount);
    }
    osCreateThread(&w->thread, w->theadId, w->entry, w, w->threadStackPointer, w->threadPrio);
    if (D_main_801128D0 == NULL) {
        D_main_801128D0 = w;
    } else {
        p = D_main_801128D0;
        while (p->next != NULL) {
            p = p->next;
        }
        p->next = w;
    }
    return w->theadId;
}
#endif

s32 startServiceWorker(OSId arg0) {
    struct D_801128D0_type *var_a0;

    var_a0 = D_main_801128D0;
    while (var_a0 != NULL) {
        if (var_a0->theadId == arg0) break;
        var_a0 = var_a0->next;
    }
    var_a0->unk005 = 2;
    osStartThread(&var_a0->thread);
    return 1;
}

s32 checkServiceWorkerStackGuard(OSId arg0) {
    struct D_801128D0_type *var_a0;

    var_a0 = D_main_801128D0;
    while (var_a0 != NULL) {
        if (var_a0->theadId == arg0) break;
        var_a0 = var_a0->next;
    }
    if ((var_a0->threadStackEnd[0] != 0xCDCDCDCD) || (var_a0->threadStackEnd[1] != 0xCDCDCDCD)) {
        return 0;
    } else {
        return 1;
    }
}

s32 peekServiceMessage(OSId arg0) {
    struct D_801128D0_type *var_a0;

    var_a0 = D_main_801128D0;
    while (var_a0 != NULL) {
        if (var_a0->theadId == arg0) break;
        var_a0 = var_a0->next;
    }
    if (osRecvMesg(&var_a0->mq, var_a0->mesg2, 0) == 0) {
        osJamMesg(&var_a0->mq, var_a0->mesg2, 0);
        return 1;
    } else {
        return 0;
    }
}

OSMesg tryRecvServiceMessage(OSId arg0) {
    struct D_801128D0_type *var_s0;

    var_s0 = D_main_801128D0;
    while (var_s0 != NULL) {
        if (var_s0->theadId == arg0) break;
        var_s0 = var_s0->next;
    }
    if (osRecvMesg(&var_s0->mq, var_s0->mesg2, 0) != -1) {
        return var_s0->mesg2[0];
    } else {
        return NULL;
    }
}

OSMesg recvServiceMessage(OSId arg0) {
    struct D_801128D0_type *var_s0;

    var_s0 = D_main_801128D0;
    while (var_s0 != NULL) {
        if (var_s0->theadId == arg0) break;
        var_s0 = var_s0->next;
    }
    osRecvMesg(&var_s0->mq, var_s0->mesg2, 1);
    return var_s0->mesg2[0];
}

s32 sendServiceMessage(OSId arg0, OSId arg1, struct D_80111100_type *arg2, s32 arg3) {
    OSMesgQueue *var_a0;
    s32 var_v0;
    struct D_801128D0_type *var_a1;
    struct D_801128D0_type *var_s0;
    u16 temp_a0;

    var_s0 = D_main_801128D0;
    while (var_s0 != NULL) {
        if (var_s0->theadId == arg1) break;
        var_s0 = var_s0->next;
    }
    var_a1 = D_main_801128D0;
    while (var_a1 != NULL) {
        if (var_a1->theadId == arg0) break;
        var_a1 = var_a1->next;
    }
    arg2->unk04 = 0;
    arg2->unk08 = &var_a1->mq;
    arg2->unk02 = D_main_801128D8++;
    while (1) {
        if (osSendMesg(&var_s0->mq, arg2, 0) != -1) break;
        if (!(arg3 & 1)) return 0;
    }
    return 1;
}

struct blah {
    u32 unk0;
    u8  unk4;
    OSMesgQueue * unk8;
};

// This function appears to be unused, so for matching purposes the argument type
// is mostly immaterial
// Howerver, I would assume its type is whatever `gServiceWorkerMesgBuf` is
s32 signalServiceWorkerStop(struct blah *arg0) {
    arg0->unk4 |= 0x40;
    osJamMesg(arg0->unk8, arg0, 1);
    return 1;
}

s32 postMessageToServiceWorker(OSId arg0, OSMesg arg1) {
    struct D_801128D0_type *var_a0;

    var_a0 = D_main_801128D0;
    while (var_a0 != NULL) {
        if (var_a0->theadId == arg0) break;
        var_a0 = var_a0->next;
    }
    osSendMesg(&var_a0->mq, arg1, 1);
    return 1;
}

s32 unregisterServiceWorker(OSId arg0) {
    struct D_801128D0_type *var_s0;
    struct D_801128D0_type *var_s1;

    var_s0 = D_main_801128D0;
    var_s1 = var_s0;
    while (var_s0 != NULL) {
        if (var_s0->theadId == arg0) break;
        var_s1 = var_s0;
        var_s0 = var_s0->next;
    }
    var_s0->unk005 = 0;
    osDestroyThread(&var_s0->thread);
    if (var_s0 == D_main_801128D0) {
        D_main_801128D0 = var_s0->next;
    } else {
        var_s1->next = var_s0->next;
    }
    rs_free(var_s0);
    return 1;
}

s32 sendServiceMessageAwaitReply(OSId from, OSId to, struct D_80111100_type *msg, s32 block) {
    struct D_801128D0_type *dst;
    struct D_801128D0_type *src;

    dst = D_main_801128D0;
    while (dst != NULL) {
        if (dst->theadId == to) break;
        dst = dst->next;
    }
    src = D_main_801128D0;
    while (src != NULL) {
        if (src->theadId == from) break;
        src = src->next;
    }
    msg->unk04 = 0x80;
    msg->unk08 = &src->mq;
    msg->unk02 = D_main_801128D8++;
loop_send:
    if (osSendMesg(&dst->mq, msg, 0) == -1) {
        if (block & 1) {
            goto loop_send;
        }
        return 0;
    }
    while (1) {
        osRecvMesg(&src->mq, src->mesg2, 1);
        if (((struct D_80111100_type *)src->mesg2[0])->unk02 == msg->unk02) break;
        osSendMesg(&src->mq, src->mesg2, 1);
    }
    return 1;
}

s32 setServiceWorkerPriority(OSId arg0, u8 arg1) {
    struct D_801128D0_type *var_a0;

    var_a0 = D_main_801128D0;
    while (var_a0 != NULL) {
        if (var_a0->theadId == arg0) break;
        var_a0 = var_a0->next;
    }
    var_a0->threadPrio = arg1;
    osSetThreadPri(&var_a0->thread, arg1);
    return 1;
}

s32 yieldThreadRet1(OSId unused) {
    osYieldThread();
    return 1;
}

s32 stopServiceWorker(OSId arg0) {
    struct D_801128D0_type *var_a0;

    var_a0 = D_main_801128D0;
    while (var_a0 != NULL) {
        if (var_a0->theadId == arg0) break;
        var_a0 = var_a0->next;
    }
    var_a0->unk005 = 4;
    osStopThread(&var_a0->thread);
    return 1;
}

s32 restartServiceWorker(OSId arg0) {
    struct D_801128D0_type *var_a0;

    var_a0 = D_main_801128D0;
    while (var_a0 != NULL) {
        if (var_a0->theadId == arg0) break;
        var_a0 = var_a0->next;
    }
    var_a0->unk005 = 2;
    osStartThread(&var_a0->thread);
    return 1;
}

u32 getServiceMessagePayload(struct D_80111100_type *arg0) {
    return arg0->unk0C;
}

INCLUDE_ASM("asm/nonmatchings/main/07800", fake_func_80007378);
