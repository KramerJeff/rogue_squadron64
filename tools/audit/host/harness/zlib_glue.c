/* Game-side glue for the zlib harness: sets up the asset loader's globals the way the asset service worker does
 * and drives the real processAssetLoadStep (src/main/asset_dma_manifest.c), or calls the inflate API directly.
 * Compiled with the game headers; no libc headers here. */
#include "common.h"
#include "PR/os.h"
#include "common_types.h"
#include "main/asset_dma_manifest.h"

s32 processAssetLoadStep(u8 *arg0);
s32 inflateInit_(z_stream *, const char *, s32);
s32 inflate(z_stream *, s32);
s32 inflateEnd(z_stream *);
void host_note(const char *what, u32 a, u32 b);

/* The request fields of a D_80111100_type message from its 0x18 field, as processAssetLoadStep views them. */
struct asset_req_view {
    s32 handle;
    u32 offset;
    u32 size;
    u8 *dest;
};

static struct manifest_entry gHostEntry;
static struct D_80111100_type gHostMsg;

static void zero(void *p, u32 n) {
    u8 *b = p;

    while (n--) {
        *b++ = 0;
    }
}

/* Run one load to completion through processAssetLoadStep.
 * Returns the number of steps taken, or -1 if it did not finish within max_steps. */
s32 glue_loader_run(u8 *src, u32 csize, u32 dsize, u8 *dest, u32 offset, u32 size, u32 dma_step, s32 max_steps,
                    u32 *total_in, u32 *total_out) {
    struct asset_req_view *req;
    u8 b;
    s32 steps;

    zero(&gHostEntry, sizeof(gHostEntry));
    zero(&gHostMsg, sizeof(gHostMsg));
    zero(&D_main_bss_80110D60[0], sizeof(D_main_bss_80110D60[0]));
    zero(&D_main_80110BC0[0], sizeof(D_main_80110BC0[0]));
    zero(&gManifestTable[0], sizeof(gManifestTable[0]));
    zero(dmaSlotMesgQueue, sizeof(dmaSlotMesgQueue));
    zero(&gDmaSlotLockQueue, sizeof(gDmaSlotLockQueue));

    gHostEntry.data_offset = 0;
    gHostEntry.decompressed_size = dsize;
    gHostEntry.compressed_size = csize;
    gHostEntry.flags = 0;

    gManifestTable[0].data = src;
    gManifestTable[0].unk4C = 0;
    gManifestTable[0].one = 1;

    D_main_80110BC0[0].unk00 = 1;
    D_main_80110BC0[0].manfiest = &gHostEntry;
    D_main_80110BC0[0].unk10 = 0;
    D_main_80110BC0[0].unk14 = 0;

    D_main_bss_80111240 = 0;
    D_main_bss_80110D60[0].unk04 = &gHostMsg;
    req = (struct asset_req_view *)&gHostMsg.source;
    req->handle = 0;
    req->offset = offset;
    req->size = size;
    req->dest = dest;

    dmaSlotMaxTxStepSize = dma_step;
    dmaSlotsAvailable = 8;
    nextOpenDmaSlot = 0;
    gDmaSlotLockQueue.validCount = 1; /* the lock starts free */

    for (steps = 1; steps <= max_steps; steps++) {
        if (processAssetLoadStep(&b) == 1) {
            *total_in = D_main_bss_80110D60[0].stream.total_in;
            *total_out = D_main_bss_80110D60[0].stream.total_out;
            return steps;
        }
    }
    *total_in = D_main_bss_80110D60[0].stream.total_in;
    *total_out = D_main_bss_80110D60[0].stream.total_out;
    /* The game never calls inflateEnd for a load that does not finish; free the state so LeakSanitizer stays
     * quiet about the harness's own give-up. */
    inflateEnd(&D_main_bss_80110D60[0].stream);
    return -1;
}

/* Inflate through the public API with the game's version string and flush value (Z_PARTIAL_FLUSH, 1).
 * in_piece / out_piece = 0 hands over everything at once; otherwise input and output are given in pieces whose
 * sizes cycle through 1..piece, which exercises every resume point of the inflate state machines.
 * Returns the last inflate() result; *produced gets the output length. */
s32 glue_inflate_api(u8 *in, u32 in_len, u8 *out, u32 out_cap, u32 piece, u32 *produced, s32 *calls) {
    z_stream z;
    s32 r;
    u32 in_pos = 0;
    u32 out_pos = 0;
    u32 k = 0;
    s32 n = 0;

    zero(&z, sizeof(z));
    z.zalloc = NULL;
    z.zfree = NULL;
    z.opaque = NULL;
    if (inflateInit_(&z, "f5", sizeof(z_stream)) != 0) {
        *produced = 0;
        *calls = 0;
        return -999;
    }
    z.next_in = in;
    z.next_out = out;
    do {
        u32 give_in;
        u32 give_out;

        if (piece == 0) {
            give_in = in_len - in_pos;
            give_out = out_cap - out_pos;
        } else {
            k++;
            give_in = 1 + (k * 7) % piece;
            give_out = 1 + (k * 13) % piece;
            if (give_in > in_len - in_pos) {
                give_in = in_len - in_pos;
            }
            if (give_out > out_cap - out_pos) {
                give_out = out_cap - out_pos;
            }
        }
        z.avail_in = give_in;
        z.avail_out = give_out;
        r = inflate(&z, 1);
        n++;
        in_pos += give_in - z.avail_in;
        out_pos += give_out - z.avail_out;
        if (r != 0) {
            break;
        }
        if (in_pos == in_len && z.avail_out != 0) {
            /* input exhausted without the stream end: one more call with nothing to give, as a caller would */
            z.avail_in = 0;
            z.avail_out = out_cap - out_pos;
            r = inflate(&z, 1);
            n++;
            out_pos += (out_cap - out_pos) - z.avail_out;
            break;
        }
    } while (n < 50000000);
    inflateEnd(&z);
    *produced = out_pos;
    *calls = n;
    return r;
}
