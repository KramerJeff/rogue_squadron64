#include "common.h"
#include "main/main_heap.h"
#include "common_variables.h"

#include "main/overlay_loading.h"
#include "main/asset_dma_manifest.h"
#include "main/pi_dma_worker.h"
#include "main/service_workers.h"
#include "main/string_utils.h"
#include "compiler/gcc/string.h"

OSMesg      D_main_801107A0[8];
OSMesgQueue D_main_801107C0;
u32 bss_pad0_04080;
OSIoMesg    D_main_801107E0[8];
OSMesg      dmaSlotMesgBuffer[8];
OSMesgQueue dmaSlotMesgQueue[8];
OSMesg      gDmaSlotLockMesg;
u32 bss_pad1_04080;
u32 bss_pad2_04080;
OSMesgQueue gDmaSlotLockQueue;
s32         nextOpenDmaSlot;
s32         dmaSlotsAvailable;
u8         *dmaSlotDestAddr[8];
s32         dmaSlotTotalTxSize[8];
u8         *dmaSlotSrcAddr[8];
s32         dmaSlotTxSoFar[8];
s32         dmaSlotTxRemaning[8];
s32         dmaSlotTxThisStep[8];
volatile u8 dmaSlotMutex;
u8 bss_pad3_04080;
u8 bss_pad4_04080;
u8 bss_pad5_04080;
struct data_block_header_entry *D_main_bss_80110A74;
u32 bss_pad6_04080;
u32 bss_pad7_04080;
struct D_80110A80_entry gManifestTable[4];
struct D_80110BC0_type  D_main_80110BC0[16];
s32 D_main_bss_80110D40;
u8 *D_main_bss_80110D44;
s32 D_main_bss_80110D48;
s32 D_main_bss_80110D4C;
u8 *D_main_bss_80110D50;
OSId D_main_bss_80110D54;
u32 bss_pad8_04080;
u32 bss_pad9_04080;
struct D_80110D60_type D_main_bss_80110D60[8];
struct D_80111100_type gServiceWorkerMesgBuf[8];
u32 D_main_bss_80111240;
s32 D_main_bss_80111244;
s32 D_main_bss_80111248;
s32 D_main_bss_8011124C;
s32 D_main_bss_80111250;
u32 dmaSlotMaxTxStepSize;

s32 submitDmaSlot(u8 *arg0, u8 *arg1, s32 arg2) {
    s32 temp_s2;
    s32 temp_v1;
    s32 var_s1;
    s32 var_v0;

    osRecvMesg(&gDmaSlotLockQueue, NULL, 1);
    temp_s2 = nextOpenDmaSlot;
    temp_v1 = temp_s2 + 1;
    var_v0 = temp_v1;
    if (temp_v1 < 0) {
        var_v0 = temp_s2 + 8;
    }
    nextOpenDmaSlot = temp_v1 - ((var_v0 >> 3) * 8);
    dmaSlotDestAddr[temp_s2]    = arg1;
    dmaSlotTotalTxSize[temp_s2] = arg2;
    dmaSlotSrcAddr[temp_s2]     = arg0;
    dmaSlotTxRemaning[temp_s2]  = arg2;
    dmaSlotTxSoFar[temp_s2]     = 0;
    if (dmaSlotMaxTxStepSize >= arg2) {
        var_s1 = arg2;
    } else {
        var_s1 = dmaSlotMaxTxStepSize;
    }
    dmaSlotTxThisStep[temp_s2] = var_s1;
    while (dispatchPendingPiDmaToWorker(0) == 1) {
        yieldThreadRet1(D_main_bss_80110D54);
    }
    dmaSlotMutex = 0;
    osWritebackDCache(arg1, var_s1);
    osPiStartDma(&D_main_801107E0[temp_s2], 0, 0, arg0, arg1, var_s1, &dmaSlotMesgQueue[temp_s2]);
    dmaSlotMutex = 1;
    dmaSlotsAvailable -= 1;
    osSendMesg(&gDmaSlotLockQueue, (void *)1, 1);
    return temp_s2;
}

void waitDmaSlotComplete(s32 arg0) {
    s32 var_s0;
    u8 *temp_s1;
    u8 *temp_s2;

    do {
        osRecvMesg(&dmaSlotMesgQueue[arg0], NULL, 1);
        osYieldThread();
        osInvalDCache(&dmaSlotDestAddr[arg0][dmaSlotTxSoFar[arg0]], dmaSlotTxThisStep[arg0]);
        dmaSlotTxRemaning[arg0] -= dmaSlotTxThisStep[arg0];
        dmaSlotTxSoFar[arg0] += dmaSlotTxThisStep[arg0];
        dmaSlotMutex = 0;
        if (dmaSlotTxRemaning[arg0] == 0) break;
        if (dmaSlotMaxTxStepSize >= dmaSlotTxRemaning[arg0]) {
            var_s0 = dmaSlotTxRemaning[arg0];
        } else {
            var_s0 = dmaSlotMaxTxStepSize;
        }
        dmaSlotTxThisStep[arg0] = var_s0;
        temp_s1 = &dmaSlotDestAddr[arg0][dmaSlotTxSoFar[arg0]];
        temp_s2 = &dmaSlotSrcAddr[arg0][dmaSlotTxSoFar[arg0]];
        while (dispatchPendingPiDmaToWorker(0) == 1) {
            yieldThreadRet1(D_main_bss_80110D54);
        }
        osWritebackDCache(temp_s1, var_s0);
        osPiStartDma(&D_main_801107E0[arg0], 0, 0, temp_s2, temp_s1, var_s0, &dmaSlotMesgQueue[arg0]);
        dmaSlotMutex = 1;
    } while(dmaSlotTxRemaning[arg0] != 0);
    dmaSlotsAvailable += 1;
    dispatchPendingPiDmaToWorker(1);
}

s32 pollDmaSlotStep(s32 arg0) {
    u32 var_s0;
    u8 *temp_s1_2;
    u8 *temp_s2;

    if (osRecvMesg(&dmaSlotMesgQueue[arg0], NULL, 1) != -1) {
        osYieldThread();
        osInvalDCache(&dmaSlotDestAddr[arg0][dmaSlotTxSoFar[arg0]], dmaSlotTxThisStep[arg0]);
        dmaSlotTxRemaning[arg0] -= dmaSlotTxThisStep[arg0];
        dmaSlotTxSoFar[arg0] += dmaSlotTxThisStep[arg0];
        dmaSlotMutex = 0;
        if (dmaSlotTxRemaning[arg0] != 0) {
            if (dmaSlotMaxTxStepSize >= dmaSlotTxRemaning[arg0]) {
                var_s0 = dmaSlotTxRemaning[arg0];
            } else {
                var_s0 = dmaSlotMaxTxStepSize;
            }
            dmaSlotTxThisStep[arg0] = var_s0;
            temp_s1_2 = &dmaSlotDestAddr[arg0][dmaSlotTxSoFar[arg0]];
            temp_s2 = &dmaSlotSrcAddr[arg0][dmaSlotTxSoFar[arg0]];
            while (dispatchPendingPiDmaToWorker(0) == 1) {
                yieldThreadRet1(D_main_bss_80110D54);
            }
            osWritebackDCache(temp_s1_2, var_s0);
            osPiStartDma(&D_main_801107E0[arg0], 0, 0, temp_s2, temp_s1_2, var_s0, &dmaSlotMesgQueue[arg0]);
            dmaSlotMutex = 1;
            return 0;
        } else {
            dmaSlotsAvailable += 1;
            dispatchPendingPiDmaToWorker(1);
            return 1;
        }
    }
    return 0;
}

extern char D_main_80000470[]; // "/"

struct manifest_entry *find_manifest_entry(s32 idx, u8 *entry_name, u32 unused) {
    u8 sp10[0x100];
    u8 sp110[0x18];
    s32 temp_v1;
    s32 var_s4;
    u8 *var_s5;
    u8 *temp_v0_2;
    struct manifest_entry *var_s2;

    // Copy directory to sp10
    rs_strcpy(sp10, gManifestTable[idx].unk20);
    // If its non-null and doesn't end with '/'
    if ((sp10[0] != 0) && (sp10[strlen(sp10) - 1] != '/')) {
        // Append '/' to sp10
        rs_strcat(sp10, D_main_80000470);
    }
    // Append `entry_name` to spp10
    rs_strcat(sp10, entry_name);
    // Append '/' to sp10
    rs_strcat(sp10, D_main_80000470);
    var_s2 = gManifestTable[idx].manifest;
    var_s4 = gManifestTable[idx].entry_count;
    // Get the address of the first '/'
    var_s5 = sp10;
    temp_v0_2 = strchr(var_s5, '/');
    // Copy everything from the start of the string to the first '/' to sp110
    rs_strncpy(sp110, var_s5, temp_v0_2 - var_s5);
    // Append a null-byte to sp110
    sp110[temp_v0_2 - var_s5] = 0;
    // Point var_s5 to the byte immediately after the first '/'
    var_s5 = temp_v0_2 + 1;
    do {
        // If the current entry's name doesn't match sp110
        if (rs_strncmp(sp110, var_s2->name, 0x10) != 0) {
            // If the current entry is a directory
            if ((var_s2->flags & 0x80) != 0) {
                // Skip the entire directory
                temp_v1 = var_s2->directory_size >> 5;
                var_s2 += temp_v1;
                var_s4 -= temp_v1;
            } else {
                // Otherwise, the entry is a file
                var_s2++;
                var_s4--;
            }
        } else { // Name matches sp110
            // Entry is a file
            if (!(var_s2->flags & 0x80)){
                // Success! Return the entry
                return var_s2;
            } else {
                // Entry is a directory
                // Set entry count to the directory's size
                var_s4 = var_s2->directory_size >> 5;
                // Get the address of the first '/' after the top directory
                temp_v0_2 = strchr(var_s5, '/');
                // Copy everything from the start of var_s5 to the first '/' to sp110
                rs_strncpy(sp110, var_s5, temp_v0_2 - var_s5);
                // Append a null-byte to sp110
                sp110[temp_v0_2 - var_s5] = 0;
                // Point var_s5 to the byte immediately after the first '/'
                var_s5 = temp_v0_2 + 1;
                // Skip the directory entry, we only care about its sub-entries
                var_s2++;
                var_s4--;
            }
        }
    } while (var_s4 > 0);
    // Failed to find, return NULL
    return NULL;
}

static inline struct manifest_entry *findEntryInSegments(s32 *seg, u8 *name, u32 flag) {
    u32 i;
    struct manifest_entry *e;

    if (*seg == -1) {
        for (i = 0; i < 4; i++) {
            if (gManifestTable[i].one != 0) {
                e = find_manifest_entry(i, name, flag);
                if (e != NULL) {
                    *seg = i;
                    return e;
                }
            }
        }
        return NULL;
    }
    return find_manifest_entry(*seg, name, flag);
}

s32 pushEventToRingBuffer(struct D_80111100_type *arg0) {
    s32 temp_a2;
    s32 temp_v1;
    s32 var_v0;

    temp_a2 = D_main_bss_80111244;
    temp_v1 = temp_a2 + 1;
    var_v0 = temp_v1;
    if (temp_v1 < 0) {
        var_v0 = temp_a2 + 8;
    }
    D_main_bss_80111244 = temp_v1 - ((var_v0 >> 3) * 8);
    D_main_bss_8011124C -= 1;
    D_main_bss_80110D60[temp_a2].unk02 = 0;
    D_main_bss_80110D60[temp_a2].unk04 = arg0;
    D_main_bss_80110D60[temp_a2].unk01 = 1;
    switch (arg0->flagtype.as_struct.type) {
    case 0:
        D_main_bss_80110D60[temp_a2].unk00 = 0;
        break;
    case 1:
        D_main_bss_80110D60[temp_a2].unk00 = arg0->flagtype.as_struct.type;
        break;
    case 2:
        D_main_bss_80110D60[temp_a2].unk00 = arg0->flagtype.as_struct.type;
        D_main_bss_80110D60[temp_a2].unk08 = 0;
        D_main_bss_80110D60[temp_a2].unk48[0] = 0;
    default:
        break;
    }
    return 1;
}

s32 subscribeEventHandler(s32 *arg0) {
    s32 var_a2;

    for (var_a2 = 0; var_a2 < 0x10; var_a2++) {
        if (D_main_80110BC0[var_a2].unk00 == 0) break;
    }
    if (D_main_80110BC0[var_a2].unk00 == 0) {
        D_main_80110BC0[var_a2].unk00 = 1;
        D_main_80110BC0[var_a2].manfiest = (struct manifest_entry *) D_main_bss_80110D60[D_main_bss_80111240].unk04->source;
        D_main_80110BC0[var_a2].unk0C = D_main_bss_80110D60[D_main_bss_80111240].unk04->size;
        D_main_80110BC0[var_a2].unk08 = 0;
        D_main_80110BC0[var_a2].unk10 = D_main_bss_80110D60[D_main_bss_80111240].unk04->offset;
        D_main_80110BC0[var_a2].unk14 = 0;
        *arg0 = var_a2;
    }
    return 1;
}

// The request part of a D_80111100_type message, starting at its 0x18 field
struct asset_req {
    s32 handle; /* 0x00 (msg 0x18) index into D_main_80110BC0 */
    u32 offset; /* 0x04 (msg 0x1C) */
    u32 size;   /* 0x08 (msg 0x20) */
    u8 *dest;   /* 0x0C (msg 0x24) */
};

// D_80110D60_type viewed as an asset load in progress
struct asset_load {
    u8 type;                     /* 0x00 */
    u8 active;                   /* 0x01 */
    u16 pad02;                   /* 0x02 */
    struct D_80111100_type *msg; /* 0x04 */
    u16 flags;                   /* 0x08 */
    u16 pad0A;                   /* 0x0A */
    s32 slot;                    /* 0x0C DMA slot */
    z_stream stream;             /* 0x10 */
    u8 *buf;                     /* 0x48 */
    u32 unk4C;                   /* 0x4C */
    u8 *src;                     /* 0x50 */
    u32 srcOff;                  /* 0x54 */
    u32 srcLeft;                 /* 0x58 */
    u32 chunk;                   /* 0x5C */
    u32 outDone;                 /* 0x60 */
    u32 outChunk;                /* 0x64 */
    u32 lastTotal;               /* 0x68 */
    u32 outLeft;                 /* 0x6C */
    u8 odd;                      /* 0x70 */
};

#define LOAD_REQ(ev) ((struct asset_req *)&(ev)->msg->source)

s32 inflateInit_(z_stream *, const char *, s32);
s32 inflate(z_stream *, s32);
s32 inflateEnd(z_stream *);
void *memcpy(void *, const void *, u32);

// TODO: D_main_80000470 is only used by C code in this file, through an extern.
// It should become a literal or const there; until then its bytes are emitted here.
__asm__(".section .rodata\n"
        ".align 2\n"
        ".globl D_main_80000470\n"
        "D_main_80000470:\n"
        ".word 0x2F000000\n"
        ".section .text\n");

// 0x80000474: "f5" and then the bytes "to create" (no terminator) up to the end of this file's rodata.
static const char zlib_version[12] = "f5\0to create";

s32 processAssetLoadStep(u8 *arg0) {
    u32 n;
    struct D_80110A80_entry *tbl;
    struct asset_load *ev;
    struct asset_req *req;
    struct D_80110BC0_type *sub;
    u8 *dst;
    u32 len;
    u32 r;
    u16 f;

    req = (struct asset_req *)&D_main_bss_80110D60[D_main_bss_80111240].unk04->source;
    ev = (struct asset_load *)&D_main_bss_80110D60[D_main_bss_80111240];
    sub = &D_main_80110BC0[req->handle];
    *arg0 = 0;
    if (sub->unk14 != 0) {
        return 0;
    }
    if ((sub->manfiest->compressed_size == -1U) || (sub->manfiest->flags & 4)) {
        tbl = gManifestTable;
        if (tbl[sub->unk10].unk4C != 0) {
            return 0;
        }
        if (ev->flags & 0x8000) {
            if ((u8)pollDmaSlotStep(ev->slot) != 1) {
                return 0;
            }
            if (ev->odd == 0) {
                return 1;
            }
            if (ev->flags & 0x400) {
                memcpy(req->dest, ev->buf, 1);
                rs_free(ev->buf);
                ev->buf = NULL;
                return 1;
            }
            f = (ev->flags & 0x7FFF) | 0x800;
            goto set_flags;
        }
        if (ev->flags & 0x800) {
            ev->buf = rs_malloc(0x10, 9);
            ev->flags |= 0x8400;
            req->offset += req->size - 1;
            req->dest += req->size - 1;
            ev->slot = submitDmaSlot(tbl[sub->unk10].data + sub->manfiest->data_offset + req->offset, ev->buf, 8);
        } else {
            ev->odd = ((u8 *)req)[0xB] & 1;
            if (req->size == 1) {
                ev->buf = rs_malloc(0x10, 9);
                ev->flags |= 0x8400;
                ev->slot = submitDmaSlot(tbl[sub->unk10].data + sub->manfiest->data_offset + req->offset, ev->buf, 8);
            } else {
                ev->flags |= 0x8000;
                ev->slot = submitDmaSlot(tbl[sub->unk10].data + sub->manfiest->data_offset + req->offset, req->dest, req->size - ev->odd);
            }
        }
        goto done;
    }
    tbl = gManifestTable;
    if (tbl[sub->unk10].unk4C != 0) {
        return 0;
    }
    if (!(ev->flags & 0x4000)) {
        ev->flags |= 0x4000;
        ev->buf = rs_malloc(0x1000, 9);
        ev->src = tbl[sub->unk10].data + sub->manfiest->data_offset;
        ev->srcOff = 0;
        ev->odd = sub->manfiest->compressed_size % 2;
        ev->srcLeft = ((sub->manfiest->compressed_size + 1) >> 1) << 1;
        ev->chunk = 0;
        ev->outDone = 0;
        ev->lastTotal = 0;
        ev->outLeft = LOAD_REQ(ev)->size;
        if (req->offset != 0) {
            ev->flags |= 0x1000;
        } else {
            ev->flags |= 0x200;
        }
        ev->stream.zalloc = NULL;
        ev->stream.zfree = NULL;
        ev->stream.opaque = NULL;
        inflateInit_(&ev->stream, zlib_version, sizeof(z_stream));
    }
    if (ev->flags & 0x2000) {
        u32 skip = LOAD_REQ(ev)->offset;
        u32 size = LOAD_REQ(ev)->size;

        if (ev->outDone < skip) {
            if (!(ev->flags & 0x800)) {
                n = skip - ev->outDone;
                len = n;
                if (size < n) {
                    len = size;
                }
                ev->outChunk = len;
                if (len > 0x1000) {
                    ev->outChunk = 0x1000;
                }
                ev->stream.next_out = LOAD_REQ(ev)->dest;
                ev->stream.avail_out = ev->outChunk;
            } else {
                ev->flags &= ~0x800;
            }
            if (ev->flags & 0x400) {
                ev->flags &= ~0x400;
                ev->stream.next_out = LOAD_REQ(ev)->dest;
                ev->stream.avail_out = ev->outChunk;
            }
            n = inflate(&ev->stream, 1);
            ev->outDone += ev->stream.total_out - ev->lastTotal;
            ev->lastTotal = ev->stream.total_out;
            if (n < 2) {
                if (ev->stream.avail_in == 0) {
                    if (ev->stream.avail_out != 0) {
                        ev->flags |= 0x800;
                    }
                    ev->flags &= ~0x2000;
                }
                if (ev->stream.avail_out == 0) {
                    ev->stream.next_out = LOAD_REQ(ev)->dest;
                    ev->stream.avail_out = ev->outChunk;
                }
                if (ev->outDone < skip) {
                    return 0;
                }
                f = ev->flags | 0x200;
                goto set_flags;
            }
        } else {
            if (ev->flags & 0x200) {
                ev->flags &= ~0x200;
                ev->stream.next_out = LOAD_REQ(ev)->dest;
            }
            if (ev->stream.avail_out == 0) {
                len = ev->outLeft;
                if (len > 0x1000) {
                    len = 0x1000;
                }
                ev->stream.avail_out = len;
            }
            r = inflate(&ev->stream, 1);
            ev->outLeft -= ev->stream.total_out - ev->lastTotal;
            ev->outDone += ev->stream.total_out - ev->lastTotal;
            ev->lastTotal = ev->stream.total_out;
            if (r < 2) {
                if (ev->stream.avail_in == 0) {
                    ev->flags &= ~0x2000;
                }
                if (r == 0) {
                    return 0;
                }
                inflateEnd(&ev->stream);
                return 1;
            }
        }
    }
    if (!(ev->flags & 0x8000)) {
        ev->flags |= 0x8000;
        if (ev->srcLeft >= 0x1000) {
            ev->chunk = 0x1000;
        } else {
            ev->chunk = ev->srcLeft;
        }
        ev->slot = submitDmaSlot(ev->src + ev->srcOff, ev->buf, ev->chunk);
        ev->srcLeft -= ev->chunk;
        if (ev->srcLeft == 0 && ev->odd) {
            ev->chunk--;
        }
        ev->srcOff += ev->chunk;
        ev->stream.next_in = ev->buf;
        ev->stream.avail_in = ev->chunk;
        goto done;
    }
    if ((u8)pollDmaSlotStep(ev->slot) != 1) {
        return 0;
    }
    n = 0x7FFF; /* needed to match: mask through n */
    f = (ev->flags & n) | 0x2000;
set_flags:
    ev->flags = f;
done:
    return 0;
}

s32 processAssetLoadStep(u8 *);

void mainEventQueueWorker(OSId *arg0) {
    s32 sp10;
    u8 sp14;
    s32 i;
    s32 ret;
    u8 busy;
    struct D_80110D60_type *ev;
    struct D_80111100_type *msg;

    for (i = 7; i >= 0; i--) {
        D_main_bss_80110D60[i].unk01 = 0;
    }
    busy = 0;
    D_main_bss_80111244 = 0;
    D_main_bss_80111248 = 0;
    D_main_bss_80111250 = 8;
    D_main_bss_8011124C = 8;
    D_main_bss_80111240 = 0;
    while (1) {
        if (!busy) {
            busy = 1;
            pushEventToRingBuffer(recvServiceMessage(*arg0));
            continue;
        }
        msg = tryRecvServiceMessage(*arg0);
        if (msg != NULL) {
            pushEventToRingBuffer(msg);
            busy = 1;
        }
        ev = &D_main_bss_80110D60[D_main_bss_80111240];
        if (ev->unk01 == 1) {
            switch (ev->unk00) {
            case 0:
                ret = subscribeEventHandler(&sp10);
                if ((u8)ret == 1) {
                    ev->unk04->next->unk0C = sp10;
                }
                break;
            case 1:
                ret = 1;
                D_main_80110BC0[(s32)ev->unk04->source].unk00 = 0;
                break;
            case 2:
                ret = processAssetLoadStep(&sp14);
                if ((u8)ret == 1) {
                    rs_free((void *)ev->unk48[0]);
                    ev->unk04->next->unk0C = sp14;
                }
                break;
            }
            if ((u8)ret == 1) {
                sendServiceMessage(D_main_bss_80110D54, ev->unk04->unk14, ev->unk04->next, 1);
                D_main_bss_80110D60[D_main_bss_80111240].unk01 = 0;
                D_main_bss_80111240 = ((s32)D_main_bss_80111240 + 1) % 8;
                D_main_bss_80111250 += 1;
                D_main_bss_8011124C += 1;
            }
            if (D_main_bss_80110D60[D_main_bss_80111240].unk01 == 0) {
                busy = 0;
            }
        }
        yieldThreadRet1(D_main_bss_80110D54);
    }
}

extern u8 *D_main_bss_8010FCB0;
// Size of the data block header table (0x40). In the original this was an absolute
// (linker) symbol: the target loads it with lui 0 / addiu 0x40 and no relocation.
asm(".set dataBlockHeaderSize, 0x40");
extern u8 dataBlockHeaderSize;
extern u8 D_B0144340[];
extern u8 D_B0144380[];
s32 initRsMallocHeap(void *, s32);
void mainEventQueueWorker(OSId *);

u8 initDmaSlots(s32 arg0, s32 (*arg1)(void)) {
    s32 i;

    dmaSlotMaxTxStepSize = 0x4000;
    for (i = 0; i < 8; i++) {
        osCreateMesgQueue(&dmaSlotMesgQueue[i], &dmaSlotMesgBuffer[i], 1);
    }
    osCreateMesgQueue(&gDmaSlotLockQueue, &gDmaSlotLockMesg, 1);
    osSendMesg(&gDmaSlotLockQueue, (OSMesg)1, 0);
    osCreatePiManager(0x96, &D_main_801107C0, D_main_801107A0, 8);
    for (i = 3; i >= 0; i--) {
        gManifestTable[i].one = 0;
    }
    for (i = 0xF; i >= 0; i--) {
        D_main_80110BC0[i].unk00 = 0;
    }
    if (D_main_bss_8010FCB0[0x31] != 0) {
        D_main_bss_80110D4C = arg0;
        D_main_bss_80110D48 = arg0;
        if (arg0 != 0) {
            D_main_bss_80110D50 = rs_malloc(arg0, 0x81);
        }
    } else {
        D_main_bss_80110D4C = 0;
        D_main_bss_80110D48 = 0;
        D_main_bss_80110D50 = NULL;
    }
    initRsMallocHeap(D_main_bss_80110D50, D_main_bss_80110D48);
    i = (s32)&dataBlockHeaderSize;
    nextOpenDmaSlot = 0;
    dmaSlotsAvailable = 8;
    dmaSlotMutex = 0;
    D_main_bss_80110D40 = (u32)i >> 5;
    D_main_bss_80110A74 = rs_malloc(i, 0x81);
    waitDmaSlotComplete(submitDmaSlot(D_B0144340, (u8 *)D_main_bss_80110A74, i));
    D_main_bss_80110D44 = D_B0144380;
    initPiDmaWorker();
    D_main_bss_80110D54 = registerServiceWorker(8, 0x2000, 0x20, mainEventQueueWorker);
    return startServiceWorker(D_main_bss_80110D54);
}

struct tyler {
    u32 unk0;
    u32 unk4;
};

s32 findManifestEntryByName(char *arg0) {
    u32 temp_s0;
    s32 temp_s2_2;
    s32 var_s0;
    s32 var_s4;
    struct D_80110A80_entry *temp_s3;
    struct D_80110A80_entry *var_a0;
    struct manifest_entry *temp_v0;
    u32 temp_s5;
    struct tyler *temp_s2;

    for (var_s0 = 0; var_s0 < D_main_bss_80110D40; var_s0++) {
        if (rs_strcmp(D_main_bss_80110A74[var_s0].name, arg0) == 0) break;
    }
    temp_s5 = D_main_bss_80110A74[var_s0].data_offset;
    for (var_s4 = 0; var_s4 < 4; var_s4++) {
        if (gManifestTable[var_s4].one == 0) break;
    }
    temp_s2 = (struct tyler *)rs_malloc(8, 9U);
    temp_s3 = &gManifestTable[var_s4];
    if (D_main_bss_80110A74[var_s0].unk18 == 0) {
        waitDmaSlotComplete(submitDmaSlot(&D_main_bss_80110D44[temp_s5], (u8 *)temp_s2, 8));
        temp_s2_2 = temp_s2->unk0;
        temp_s0 = temp_s2->unk4 & 0x7FFFFFFF;
        rs_free(temp_s2);
        temp_s3->manifest = (struct manifest_entry *)rs_malloc(temp_s0, 9U);
        temp_s3->one = 1;
        temp_s3->data = &D_main_bss_80110D44[temp_s5];
        temp_s3->unk00[0] = 0;
        temp_s3->unk20[0] = 0;
        temp_s3->entry_count = temp_s0 >> 5;
        temp_s3->unk4C = 0;
        waitDmaSlotComplete(submitDmaSlot(D_main_bss_80110D44 + temp_s5 + temp_s2_2, (u8 *)temp_s3->manifest, temp_s0));
    }
    return var_s4;
}

s32 freeManifestSegmentAssets(s32 arg0) {
    u32 var_a1;
    u32 var_s1;
    struct D_80110A80_entry *var_s0;

    if (arg0 == -1) {
        for (var_s1 = 0; var_s1 < 4; var_s1++) {
            if (gManifestTable[var_s1].one != 1) continue;

            for (var_a1 = 0; var_a1 < 0x10; var_a1++) {
                if ((D_main_80110BC0[var_a1].unk00 == 1) && (D_main_80110BC0[var_a1].unk10 == var_s1)) {
                    D_main_80110BC0[var_a1].unk00 = 0;
                }
            }
            rs_free(gManifestTable[var_s1].manifest);
            gManifestTable[var_s1].one = 0;
        }
    } else {
        var_s0 = &gManifestTable[arg0];
        for (var_a1 = 0; var_a1 < 0x10; var_a1++) {
            if ((D_main_80110BC0[var_a1].unk00 == 1) && (D_main_80110BC0[var_a1].unk10 == arg0)) {
                D_main_80110BC0[var_a1].unk00 = 0;
            }
        }
        rs_free(var_s0->manifest);
        var_s0->one = 0;
    }
    return 1;
}

struct svc_reply {
    u16 flag;
    u8 pad[0x16];
};

struct svc_request {
    u16 flag;                     /* 0x00 */
    u8 pad02[0x0E];               /* 0x02 */
    struct D_80111100_type *next; /* 0x10 */
    OSId id;                      /* 0x14 */
    void *source;                 /* 0x18 */
    u32 offset;                   /* 0x1C */
    u32 size;                     /* 0x20 */
    void *destination;            /* 0x24 */
};

// gServiceWorkerMesgBuf viewed with a u32 size at 0x20
#define SVC_REQ(i) (((struct svc_request *)gServiceWorkerMesgBuf)[i])

s32 findAssetAcrossSegments(OSId arg0, struct D_80111100_type *arg1, s32 arg2, char *name, u16 arg4) {
    struct manifest_entry *entry;
    s32 temp_a1;
    struct D_80111100_type *temp_v0;
    struct svc_reply sp10;

    entry = findEntryInSegments(&arg2, name, 0);
    if (entry == NULL) {
        return 0;
    }
    temp_a1 = D_main_bss_80111248;
    D_main_bss_80111248 = (D_main_bss_80111248 + 1) % 8;
    D_main_bss_80111250 -= 1;
    gServiceWorkerMesgBuf[temp_a1].flagtype.as_short = 0x8000;
    gServiceWorkerMesgBuf[temp_a1].unk14 = arg0;
    gServiceWorkerMesgBuf[temp_a1].source = entry;
    gServiceWorkerMesgBuf[temp_a1].size = arg4;
    gServiceWorkerMesgBuf[temp_a1].offset = arg2;
    if (arg1 == NULL) {
        gServiceWorkerMesgBuf[temp_a1].next = (struct D_80111100_type *)&sp10;
        sp10.flag = 0x80FF;
        sendServiceMessage(arg0, D_main_bss_80110D54, &gServiceWorkerMesgBuf[temp_a1], 1);
        do {
            temp_v0 = recvServiceMessage(arg0);
            if (temp_v0->flagtype.as_short == 0x80FF) break;
            postMessageToServiceWorker(arg0, temp_v0);
        } while (temp_v0->flagtype.as_short != 0x80FF);
        return temp_v0->unk0C;
    }
    arg1->flagtype.as_short = 0xFFFF;
    gServiceWorkerMesgBuf[temp_a1].next = arg1;
    sendServiceMessage(arg0, D_main_bss_80110D54, &gServiceWorkerMesgBuf[temp_a1], 1);
    return -1;
}

s32 teardownAssetDma(OSId arg0, void *arg1) {
    s32 temp_a3;
    struct D_80111100_type *temp_v0;
    struct svc_reply sp10;

    temp_a3 = D_main_bss_80111248;
    D_main_bss_80111248 = (D_main_bss_80111248 + 1) % 8;
    D_main_bss_80111250 -= 1;
    gServiceWorkerMesgBuf[temp_a3].flagtype.as_short = 0x8001;
    gServiceWorkerMesgBuf[temp_a3].next = (struct D_80111100_type *)&sp10;
    gServiceWorkerMesgBuf[temp_a3].unk14 = arg0;
    gServiceWorkerMesgBuf[temp_a3].source = arg1;
    sp10.flag = 0x80FF;
    sendServiceMessage(arg0, D_main_bss_80110D54, &gServiceWorkerMesgBuf[temp_a3], 1);
    do {
        temp_v0 = recvServiceMessage(arg0);
        if (temp_v0->flagtype.as_short == 0x80FF) break;
        postMessageToServiceWorker(arg0, temp_v0);
    } while (temp_v0->flagtype.as_short != 0x80FF);
    return 1;
}

s32 get_asset_size_extra(s32 arg0, char *name) {
    struct manifest_entry *entry;
    s32 extra;

    entry = findEntryInSegments(&arg0, name, 0);
    if (entry == NULL) {
        return 0;
    }
    extra = 0;
    if ((gManifestTable[arg0].unk4C != 0) && (entry->compressed_size != -1U)) {
        extra = ((entry->flags & 0x44) == 0) << 6;
    }
    if (!(entry->flags & 4)) {
        return entry->decompressed_size + extra;
    } else {
        return entry->compressed_size + extra;
    }
}

u8 setupAssetDma(OSId arg0, struct D_80111100_type *arg1, void *arg2, u32 arg3, u32 arg4, void *arg5) {
    s32 temp_a1;
    struct D_80111100_type *temp_v0;
    struct svc_reply sp10;

    temp_a1 = D_main_bss_80111248;
    D_main_bss_80111248 = (D_main_bss_80111248 + 1) % 8;
    D_main_bss_80111250 -= 1;
    SVC_REQ(temp_a1).flag = 0x8002;
    SVC_REQ(temp_a1).id = arg0;
    SVC_REQ(temp_a1).source = arg2;
    SVC_REQ(temp_a1).offset = arg3;
    SVC_REQ(temp_a1).size = arg4;
    SVC_REQ(temp_a1).destination = arg5;
    if (arg1 == NULL) {
        SVC_REQ(temp_a1).next = (struct D_80111100_type *)&sp10;
        sp10.flag = 0x80FF;
        sendServiceMessage(arg0, D_main_bss_80110D54, &gServiceWorkerMesgBuf[temp_a1], 1);
        do {
            temp_v0 = recvServiceMessage(arg0);
            if (temp_v0->flagtype.as_short == 0x80FF) break;
            postMessageToServiceWorker(arg0, temp_v0);
        } while (temp_v0->flagtype.as_short != 0x80FF);
        yieldThreadRet1(arg0);
        return getServiceMessagePayload(temp_v0);
    }
    arg1->flagtype.as_short = 0xFFFF;
    SVC_REQ(temp_a1).next = arg1;
    sendServiceMessage(arg0, D_main_bss_80110D54, &gServiceWorkerMesgBuf[temp_a1], 1);
    return 0;
}

void spillArgsNoopHandler(char *arg0, ...) {
}

void noopHandler_80004FC8(void) {
}

void noopHandler_80004FD0(void) {
}

s32 teardownAssetManifestService(void) {
    unregisterServiceWorker(D_main_bss_80110D54);
    if (D_main_bss_80110D50 != NULL) {
        rs_free(D_main_bss_80110D50);
    }
    return 1;
}

s32 setManifestEntryName(s32 arg0, u8 *arg1) {
    if (arg0 == -1) {
        return 0;
    }
    if (arg1 != NULL) {
        rs_strcpy(gManifestTable[arg0].unk20, arg1);
    } else {
        gManifestTable[arg0].unk20[0] = '\0';
    }
    return 1;
}

s32 get_manifest_entry_type(u32 arg0, u8 *entry_name) {
    struct manifest_entry *entry;

    entry = findEntryInSegments((s32 *)&arg0, entry_name, 1);
    if (entry == NULL) {
        return 0;
    }
    if ((entry->flags & 0x80) != 0) {
        return 2;
    } else {
        return 1;
    }
}

s32 get_asset_size_simple(s32 arg0, char *name) {
    struct manifest_entry *entry;

    entry = findEntryInSegments(&arg0, name, 0);
    if (entry == NULL) {
        return 0;
    }
    if (!(entry->flags & 4)) {
        return entry->decompressed_size;
    } else {
        return entry->compressed_size;
    }
}

s32 zlibReturnZeroStub(void) {
    return 0;
}

void synchronousDmaTransfer(u8 *arg0, u8 *arg1, s32 arg2) {
    waitDmaSlotComplete(submitDmaSlot(arg0, arg1, arg2));
}

void *mallocWithFallbackStrategy(s32 arg0) {
    void *ret = rs_malloc(arg0, 4U);
    if (ret == NULL) {
        ret = rs_malloc(arg0, 8U);
    }
    return ret;
}

void rs_zcfree(void *arg0) {
    if (arg0 != NULL) {
        rs_free(arg0);
    }
}

void *rs_zcalloc(u32 arg0, u32 arg1) {
    s32 why;
    void *var_s0;

    var_s0 = rs_malloc(arg0 * arg1, 4);
    if (var_s0 == NULL) {
        var_s0 = rs_malloc(arg0 * arg1, 8);
    }
    why = var_s0 != NULL;
    if (why) {
        rs_memset(var_s0, 0, arg0 * arg1);
    }
    return var_s0;
}

s32 returnNegativeOneStub(void) {
    return -1;
}

s32 returnZeroStubZlib(void) {
    return 0;
}

u8 *resolveAssetRamAddress(s32 arg0) {
    return &gManifestTable[D_main_80110BC0[arg0].unk10].data[D_main_80110BC0[arg0].manfiest->data_offset];
}

u8 getDmaSlotMutex(void) {
    return dmaSlotMutex;
}

void setDmaWorkerPriority(s32 arg0) {
    if (arg0 <= 0) {
        arg0 = 0x20;
    }
    setServiceWorkerPriority(D_main_bss_80110D54, arg0);
}

INCLUDE_ASM("asm/nonmatchings/main/asset_dma_manifest", fake_func_8000537C);
