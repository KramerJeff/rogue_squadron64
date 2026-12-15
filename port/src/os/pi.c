#include <execinfo.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "os_internal.h"
#include <PR/os_pi.h>

void osCreatePiManager(OSPri pri, OSMesgQueue *cmdQ, OSMesg *cmdBuf, s32 cmdMsgCnt) {
}

s32 osPiStartDma(OSIoMesg *mb, s32 priority, s32 direction, u32 devAddr, void *vAddr, u32 nbytes,
                 OSMesgQueue *mq) {
    rs64_os_mark_progress();
    size_t len;
    const u8 *rom = rs64_rom_data(&len);
    u32 offset = devAddr & 0x0FFFFFFF;
    if (direction != OS_READ) {
        rs64_unimplemented("osPiStartDma write");
    }
    if (rom == NULL || (size_t)offset + nbytes > len) {
        void *frames[32];
        fprintf(stderr, "rs64: DMA past the ROM end: offset 0x%X size 0x%X\n", (unsigned)offset, (unsigned)nbytes);
        backtrace_symbols_fd(frames, backtrace(frames, 32), 2);
        abort();
    }
    memcpy(vAddr, rom + offset, nbytes);
    mb->hdr.retQueue = mq;
    mb->devAddr = devAddr;
    mb->dramAddr = vAddr;
    mb->size = nbytes;
    rs64_os_post_mesg(mq, (OSMesg)mb, priority == OS_MESG_PRI_HIGH);
    return 0;
}
