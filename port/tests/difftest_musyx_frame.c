#define _GNU_SOURCE
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>

#include "recomp_runtime.h"
#include "recomp_funcs.h"
#include "../src/audio/musyx_frame.h"


#define MIRROR_BASE 0x80200000u
#define MIRROR_SIZE 0x100000u

#define VOICE_BASE 0x80200000u
#define SLOT_BASE_A 0x80210000u
#define SLOT_BASE_B 0x80218000u
#define BLOCK_BASE_A 0x80220000u
#define BLOCK_BASE_B 0x80224000u
#define STATE_BASE 0x80228000u
#define ECHO_BASE 0x80228400u
#define DECODE_BASE 0x80229000u
#define STREAM_BASE 0x8022A000u
#define JOB_BASE 0x8022C000u
#define OUT_BASE 0x8022E000u
#define BYTE_BASE 0x8022E100u
#define DECODE_BUF_BASE 0x80230000u
#define STREAM_BUF_BASE 0x80240000u

#define MAX_VOICES 32
#define SLOT_CAP 99
#define FRAME_BLOCKS 3
#define DECODE_COUNT 40
#define STREAM_COUNT 12
#define JOB_CAP 256

#define B_FREQUENCY 0x801496F4u
#define B_VOICES 0x801496F8u
#define B_VOICE_COUNT 0x80149700u
#define B_BUFFER_INDEX 0x80149702u
#define B_SLOTS 0x80149708u
#define B_SLOT_COUNTS 0x80149710u
#define B_JOB_COUNT 0x80149724u
#define B_JOBS 0x80149728u
#define B_FRAME_BLOCKS 0x8014974Eu
#define B_BLOCK 0x80149750u
#define B_BLOCKS 0x80149758u
#define B_BLOCK_INDEX 0x80149760u
#define B_STATE 0x80149764u
#define B_ECHO 0x80149768u
#define B_ECHO_POS 0x8014976Cu
#define B_DECODE_FREE 0x801499ACu
#define B_DECODE_USED 0x801499B0u
#define B_STREAM_FRONT 0x801499B4u
#define B_STREAM_FREE 0x801499CCu
#define B_STREAM_BACK 0x801499E4u

typedef struct Field {
    u32 offset;
    u32 width;
} Field;

typedef struct Layout {
    const Field *fields;
    u32 count;
    u32 stride;
} Layout;

#define SOURCE_FIELD 9

static const Field voice_fields[] = {
    {0x00, 1}, {0x01, 1}, {0x02, 2}, {0x04, 2}, {0x06, 2}, {0x08, 8}, {0x10, 4}, {0x14, 4},
    {0x18, 2}, {0x1A, 2}, {0x1C, 2}, {0x1E, 2}, {0x20, 2}, {0x22, 2}, {0x24, 2}, {0x26, 2},
    {0x28, 2}, {0x2A, 2}, {0x2C, 4}, {0x30, 2}, {0x32, 2}, {0x34, 4}, {0x38, 4}, {0x3C, 4},
    {0x40, 4}, {0x44, 2}, {0x46, 2}, {0x48, 2}, {0x4A, 2}, {0x4C, 4}, {0x50, 4}, {0x54, 4},
    {0x58, 2}, {0x5A, 2}, {0x5C, 4}, {0x60, 4}, {0x64, 4}, {0x68, 4}, {0x6C, 1}, {0x6D, 1},
    {0x6E, 2}, {0x70, 4}, {0x74, 4}, {0x78, 4}, {0x7C, 4}, {0x80, 4}, {0x84, 1}, {0x85, 1},
    {0x86, 2},
};

static const Field slot_fields[] = {
    {0x00, 4}, {0x04, 4}, {0x08, 4}, {0x0C, 4}, {0x10, 4}, {0x14, 4}, {0x18, 4}, {0x1C, 4},
    {0x20, 1}, {0x21, 1}, {0x22, 1}, {0x23, 1}, {0x24, 2}, {0x26, 2}, {0x28, 4}, {0x2C, 4},
    {0x30, 2}, {0x32, 2}, {0x34, 4}, {0x38, 4}, {0x3C, 2}, {0x3E, 2}, {0x40, 4}, {0x44, 2},
    {0x46, 2}, {0x48, 2}, {0x4A, 2}, {0x4C, 4}, {0x50, 8}, {0x58, 4}, {0x5C, 4}, {0x60, 2},
    {0x62, 2}, {0x64, 2}, {0x66, 2}, {0x68, 2}, {0x6A, 2}, {0x6C, 2}, {0x6E, 2}, {0x70, 2},
    {0x72, 2}, {0x74, 2}, {0x76, 2}, {0x78, 4}, {0x7C, 4}, {0x80, 2}, {0x82, 2}, {0x84, 4},
};

static const Field record_fields[] = {
    {0x00, 4}, {0x04, 4}, {0x08, 4}, {0x0C, 4}, {0x10, 4}, {0x14, 4}, {0x18, 4}, {0x1C, 4},
    {0x20, 2}, {0x22, 2}, {0x24, 4}, {0x28, 4}, {0x2C, 2}, {0x2E, 2}, {0x30, 4}, {0x34, 4},
    {0x38, 2}, {0x3A, 2}, {0x3C, 1}, {0x3D, 1}, {0x3E, 1}, {0x3F, 1}, {0x40, SOURCE_FIELD}, {0x44, 4},
    {0x48, 2}, {0x4A, 2}, {0x4C, 2}, {0x4E, 2},
};

static const Field header_fields[] = {{0x00, 2}, {0x02, 2}, {0x04, 4}, {0x08, 4}, {0x0C, 4}};

static const Field echo_fields[] = {
    {0x00, 4}, {0x04, 4}, {0x08, 2}, {0x0A, 2}, {0x0C, 4}, {0x10, 4}, {0x14, 4}, {0x18, 4},
    {0x1C, 4}, {0x20, 4}, {0x24, 4}, {0x28, 4}, {0x2C, 2}, {0x2E, 2}, {0x30, 2}, {0x32, 2},
    {0x34, 2}, {0x36, 2}, {0x38, 2}, {0x3A, 2}, {0x3C, 2}, {0x3E, 2}, {0x40, 2}, {0x42, 2},
    {0x44, 2}, {0x46, 2},
};

static const Field decode_fields[] = {{0x00, 4}, {0x04, 4}, {0x08, 4}, {0x0C, 4}, {0x10, 2}, {0x12, 2}};
static const Field stream_fields[] = {{0x00, 4}, {0x04, 4}, {0x08, 4}, {0x0C, 4}, {0x10, 4}, {0x14, 4}};
static const Field range_fields[] = {{0x00, 4}, {0x04, 4}, {0x08, 2}, {0x0A, 2}};
static const Field byte_fields[] = {{0x00, 1}};

#define LAYOUT(f, s) {f, sizeof(f) / sizeof(f[0]), s}
static const Layout voice_layout = LAYOUT(voice_fields, 0x88);
static const Layout slot_layout = LAYOUT(slot_fields, 0x88);
static const Layout record_layout = LAYOUT(record_fields, 0x50);
static const Layout header_layout = LAYOUT(header_fields, RS64_TASK_BLOCK_SIZE);
static const Layout echo_layout = LAYOUT(echo_fields, 0x48);
static const Layout decode_layout = LAYOUT(decode_fields, 0x14);
static const Layout stream_layout = LAYOUT(stream_fields, 0x18);
static const Layout range_layout = LAYOUT(range_fields, 0x0C);
static const Layout byte_layout = LAYOUT(byte_fields, 1);

static int failures;
static int checks;
static const char *current;

static u32 rnd32(void) {
    return ((u32)rand() << 16) ^ (u32)rand();
}

static u32 rnd(u32 n) {
    return n == 0 ? 0 : rnd32() % n;
}

static f32 rndf(f32 max) {
    return (f32)rnd(1000001) / 1000000.0f * max;
}

static u8 *host(u32 addr) {
    return (u8 *)(uintptr_t)addr;
}

static u64 native_read(u32 addr, u32 width) {
    u64 x = 0;
    memcpy(&x, host(addr), width);
    return x;
}

static void store_field(u32 addr, u32 width, u64 x) {
    if (width == 1) {
        rs64_recomp_store8(addr, (u8)x);
    } else if (width == 2) {
        rs64_recomp_store16(addr, (u16)x);
    } else if (width == 4) {
        rs64_recomp_store32(addr, (u32)x);
    } else {
        rs64_recomp_store32(addr, (u32)(x >> 32));
        rs64_recomp_store32(addr + 4, (u32)x);
    }
}

static u64 load_field(u32 addr, u32 width) {
    if (width == 1) {
        return rs64_recomp_load8(addr);
    }
    if (width == 2) {
        return rs64_recomp_load16(addr);
    }
    if (width == 4) {
        return rs64_recomp_load32(addr);
    }
    return ((u64)rs64_recomp_load32(addr) << 32) | rs64_recomp_load32(addr + 4);
}

static int source_is_word(u32 record) {
    return *host(record + 0x3C) != 0;
}

static void push(const Layout *l, u32 base, u32 n) {
    u32 i, j;
    for (i = 0; i < n; i++) {
        u32 at = base + i * l->stride;
        for (j = 0; j < l->count; j++) {
            const Field *f = &l->fields[j];
            u32 a = at + f->offset;
            if (f->width == SOURCE_FIELD) {
                if (source_is_word(at)) {
                    store_field(a, 4, native_read(a, 4));
                } else {
                    store_field(a, 2, native_read(a, 2));
                    store_field(a + 2, 2, native_read(a + 2, 2));
                }
            } else {
                store_field(a, f->width, native_read(a, f->width));
            }
        }
    }
}

static int report(u32 addr, u64 want, u64 got) {
    if (failures < 20) {
        fprintf(stderr, "FAIL %s: 0x%08X original 0x%llX, C 0x%llX\n", current, addr, (unsigned long long)want,
                (unsigned long long)got);
    }
    failures++;
    return 1;
}

static int cmp_field(u32 a, u32 width) {
    u64 want = load_field(a, width);
    u64 got = native_read(a, width);
    return want != got ? report(a, want, got) : 0;
}

static int cmp(const Layout *l, u32 base, u32 n) {
    u32 i, j;
    for (i = 0; i < n; i++) {
        u32 at = base + i * l->stride;
        for (j = 0; j < l->count; j++) {
            const Field *f = &l->fields[j];
            u32 a = at + f->offset;
            if (f->width == SOURCE_FIELD) {
                if (source_is_word(at)) {
                    if (cmp_field(a, 4)) {
                        return 1;
                    }
                } else if (cmp_field(a, 2) || cmp_field(a + 2, 2)) {
                    return 1;
                }
            } else if (cmp_field(a, f->width)) {
                return 1;
            }
        }
    }
    return 0;
}

static void push_blocks(u32 base) {
    u32 b;
    for (b = 0; b < FRAME_BLOCKS; b++) {
        u32 at = base + b * RS64_TASK_BLOCK_SIZE;
        push(&header_layout, at, 1);
        push(&record_layout, at + 0x10, RS64_TASK_BLOCK_RECORDS);
    }
}

static int cmp_blocks(u32 base) {
    u32 b;
    for (b = 0; b < FRAME_BLOCKS; b++) {
        u32 at = base + b * RS64_TASK_BLOCK_SIZE;
        if (cmp(&header_layout, at, 1) || cmp(&record_layout, at + 0x10, RS64_TASK_BLOCK_RECORDS)) {
            return 1;
        }
    }
    return 0;
}

static RS64DmaJob *jobs(void) {
    return (RS64DmaJob *)host(JOB_BASE);
}

static void push_jobs(void) {
    u32 i;
    for (i = 0; i < JOB_CAP; i++) {
        rs64_recomp_store32(JOB_BASE + i * 12, (u32)jobs()[i].size);
        rs64_recomp_store32(JOB_BASE + i * 12 + 4, jobs()[i].devAddr);
        rs64_recomp_store32(JOB_BASE + i * 12 + 8, RS64_ADDR(jobs()[i].vAddr));
    }
}

static int cmp_jobs(void) {
    u32 i;
    for (i = 0; i < JOB_CAP; i++) {
        u32 a = JOB_BASE + i * 12;
        if (rs64_recomp_load32(a) != (u32)jobs()[i].size) {
            return report(a, rs64_recomp_load32(a), (u32)jobs()[i].size);
        }
        if (rs64_recomp_load32(a + 4) != jobs()[i].devAddr) {
            return report(a + 4, rs64_recomp_load32(a + 4), jobs()[i].devAddr);
        }
        if (rs64_recomp_load32(a + 8) != RS64_ADDR(jobs()[i].vAddr)) {
            return report(a + 8, rs64_recomp_load32(a + 8), RS64_ADDR(jobs()[i].vAddr));
        }
    }
    return 0;
}

static void push_globals(void) {
    RS64Synth *s = &rs64_synth;
    rs64_recomp_store32(B_FREQUENCY, s->frequency);
    rs64_recomp_store32(B_VOICES, RS64_ADDR(s->voices));
    rs64_recomp_store16(B_VOICE_COUNT, s->voiceCount);
    rs64_recomp_store8(B_BUFFER_INDEX, s->bufferIndex);
    rs64_recomp_store32(B_SLOTS, RS64_ADDR(s->slots[0]));
    rs64_recomp_store32(B_SLOTS + 4, RS64_ADDR(s->slots[1]));
    rs64_recomp_store16(B_SLOT_COUNTS, s->slotCounts[0]);
    rs64_recomp_store16(B_SLOT_COUNTS + 2, s->slotCounts[1]);
    rs64_recomp_store16(B_JOB_COUNT, s->dmaJobCount);
    rs64_recomp_store32(B_JOBS, RS64_ADDR(s->dmaJobs));
    rs64_recomp_store16(B_FRAME_BLOCKS, s->frameBlocks);
    rs64_recomp_store32(B_BLOCK, RS64_ADDR(s->block));
    rs64_recomp_store32(B_BLOCKS, RS64_ADDR(s->blocks[0]));
    rs64_recomp_store32(B_BLOCKS + 4, RS64_ADDR(s->blocks[1]));
    rs64_recomp_store16(B_BLOCK_INDEX, s->blockIndex);
    rs64_recomp_store32(B_STATE, RS64_ADDR(s->renderState));
    rs64_recomp_store32(B_ECHO, RS64_ADDR(s->echo));
    rs64_recomp_store32(B_ECHO_POS, s->echoPos);
    rs64_recomp_store32(B_DECODE_FREE, RS64_ADDR(s->decodeFree));
    rs64_recomp_store32(B_DECODE_USED, RS64_ADDR(s->decodeUsed));
    rs64_recomp_store32(B_STREAM_FRONT, RS64_ADDR(s->streamFront));
    rs64_recomp_store32(B_STREAM_FREE, RS64_ADDR(s->streamFree));
    rs64_recomp_store32(B_STREAM_BACK, RS64_ADDR(s->streamBack));
}

static int cmp_global(u32 addr, u32 width, u32 got) {
    u64 want = load_field(addr, width);
    return want != got ? report(addr, want, got) : 0;
}

static int cmp_globals(void) {
    RS64Synth *s = &rs64_synth;
    return cmp_global(B_FREQUENCY, 4, s->frequency) || cmp_global(B_VOICES, 4, RS64_ADDR(s->voices)) ||
           cmp_global(B_VOICE_COUNT, 2, s->voiceCount) || cmp_global(B_BUFFER_INDEX, 1, s->bufferIndex) ||
           cmp_global(B_SLOT_COUNTS, 2, s->slotCounts[0]) || cmp_global(B_SLOT_COUNTS + 2, 2, s->slotCounts[1]) ||
           cmp_global(B_JOB_COUNT, 2, s->dmaJobCount) || cmp_global(B_BLOCK, 4, RS64_ADDR(s->block)) ||
           cmp_global(B_BLOCK_INDEX, 2, s->blockIndex) || cmp_global(B_ECHO_POS, 4, s->echoPos) ||
           cmp_global(B_DECODE_FREE, 4, RS64_ADDR(s->decodeFree)) ||
           cmp_global(B_DECODE_USED, 4, RS64_ADDR(s->decodeUsed)) ||
           cmp_global(B_STREAM_FRONT, 4, RS64_ADDR(s->streamFront)) ||
           cmp_global(B_STREAM_FREE, 4, RS64_ADDR(s->streamFree)) ||
           cmp_global(B_STREAM_BACK, 4, RS64_ADDR(s->streamBack));
}

static void push_all(void) {
    push_globals();
    push(&voice_layout, VOICE_BASE, MAX_VOICES);
    push(&slot_layout, SLOT_BASE_A, SLOT_CAP);
    push(&slot_layout, SLOT_BASE_B, SLOT_CAP);
    push_blocks(BLOCK_BASE_A);
    push_blocks(BLOCK_BASE_B);
    push(&echo_layout, ECHO_BASE, 1);
    push(&decode_layout, DECODE_BASE, DECODE_COUNT);
    push(&stream_layout, STREAM_BASE, STREAM_COUNT);
    push(&range_layout, OUT_BASE, 1);
    push(&byte_layout, BYTE_BASE, 1);
    push_jobs();
}

static void cmp_all(const char *name) {
    current = name;
    checks++;
    if (cmp_globals() || cmp(&voice_layout, VOICE_BASE, MAX_VOICES) || cmp(&slot_layout, SLOT_BASE_A, SLOT_CAP) ||
        cmp(&slot_layout, SLOT_BASE_B, SLOT_CAP) || cmp_blocks(BLOCK_BASE_A) || cmp_blocks(BLOCK_BASE_B) ||
        cmp(&echo_layout, ECHO_BASE, 1) || cmp(&decode_layout, DECODE_BASE, DECODE_COUNT) ||
        cmp(&stream_layout, STREAM_BASE, STREAM_COUNT) || cmp(&range_layout, OUT_BASE, 1) ||
        cmp(&byte_layout, BYTE_BASE, 1) || cmp_jobs()) {
    }
}

static const u32 sample_pool[] = {0xB0400000u, 0xB0410000u, 0xB0423000u, 0x80300000u, 0x80310000u};
#define POOL (sizeof(sample_pool) / sizeof(sample_pool[0]))

static void random_bytes(u32 addr, u32 size) {
    u32 i;
    for (i = 0; i < size; i++) {
        host(addr)[i] = (u8)rand();
    }
}

static void random_voice(RS64MusyxVoice *v) {
    u32 length;
    u32 sel = rnd(POOL);
    random_bytes(RS64_ADDR(v), sizeof(*v));
    v->active = (u8)rnd(3);
    v->keyOn = (u8)rnd(2);
    v->sampleAddr = sample_pool[sel];
    v->flags = (u16)((rnd32() & ~1u) | ((v->sampleAddr & 0xF0000000u) != 0x80000000u));
    v->compType = (u8)(rnd(5) == 0 ? rnd(5) : (rnd(2) ? 3 : 0));
    v->pitch = (u16)rnd(v->compType == 3 ? 0x2001 : 0x1001);
    length = 0x100 + rnd(0x20000);
    v->sampleLength = length;
    v->sampleLoop = rnd(length);
    v->sampleLoopLength = rnd(3) == 0 ? 0 : rnd(length - v->sampleLoop + 1);
    v->position = (f64)rnd(length) + (f64)rnd(65536) / 65536.0;
    v->envState = (u8)rnd(5);
    v->envTime = (u16)(rnd(4) == 0 ? 0 : rnd32());
    v->envDelta = rnd32();
    v->envLevel = rndf(1.2f);
    v->envTarget = rndf(1.2f);
    v->envStart = rndf(1.2f);
    v->adsrSustain = rndf(1.0f);
    v->unk84 = (u8)rnd(40);
    v->stopped = (u8)rnd(2);
}

static void random_slot(RS64RenderSlot *s) {
    random_bytes(RS64_ADDR(s), sizeof(*s));
    s->position = (f64)rnd(0x20000) + (f64)rnd(65536) / 65536.0;
    s->compType = (u8)(rnd(5) == 0 ? rnd(5) : (rnd(2) ? 3 : 0));
    s->samples = (u16)(rnd(8) == 0 ? 1 + rnd(0x200) : 0xC0);
    s->end = (u8)(rnd(4) == 0);
    s->lenA = (u16)(1 + rnd(0x200));
    s->lenB = (u16)(1 + rnd(0x200));
    s->offA = (u16)rnd(0x40);
    s->offB = (u16)rnd(0x40);
    if (rnd(3) == 0) {
        s->rangeB.addr0 = 0;
    }
}

static void random_block_records(u32 base) {
    u32 b, r;
    random_bytes(base, FRAME_BLOCKS * RS64_TASK_BLOCK_SIZE);
    for (b = 0; b < FRAME_BLOCKS; b++) {
        RS64TaskBlock *blk = (RS64TaskBlock *)host(base + b * RS64_TASK_BLOCK_SIZE);
        blk->count = (u16)rnd(RS64_TASK_BLOCK_RECORDS - 1);
        for (r = 0; r < RS64_TASK_BLOCK_RECORDS; r++) {
            if (rnd(2)) {
                blk->records[r].blocksA = 0;
            }
        }
    }
}

static u32 stream_key(u32 sel, int adpcm) {
    return sample_pool[sel] + (adpcm ? 0x100 : 0);
}

static void random_caches(void) {
    RS64DecodeBlock *d = (RS64DecodeBlock *)host(DECODE_BASE);
    RS64StreamBlock *st = (RS64StreamBlock *)host(STREAM_BASE);
    u32 order[STREAM_COUNT];
    u32 used = 0;
    u32 i, nfree, nlist;
    random_bytes(DECODE_BASE, DECODE_COUNT * sizeof(RS64DecodeBlock));
    random_bytes(STREAM_BASE, STREAM_COUNT * sizeof(RS64StreamBlock));
    rs64_synth.decodeFree = NULL;
    rs64_synth.decodeUsed = NULL;
    nfree = rnd(DECODE_COUNT + 1);
    for (i = 0; i < DECODE_COUNT; i++) {
        d[i].buf = DECODE_BUF_BASE + i * RS64_DECODE_BLOCK_BYTES;
        d[i].framesLeft = (u16)rnd(3);
        d[i].sampleAddr = sample_pool[rnd(POOL)] + (rnd(4) == 0 ? 0x10 : 0);
        if (i < nfree) {
            d[i].next = RS64_ADDR(rs64_synth.decodeFree);
            if (rs64_synth.decodeFree != NULL) {
                rs64_synth.decodeFree->prev = RS64_ADDR(&d[i]);
            }
            d[i].prev = 0;
            rs64_synth.decodeFree = &d[i];
        } else {
            d[i].next = RS64_ADDR(rs64_synth.decodeUsed);
            if (rs64_synth.decodeUsed != NULL) {
                rs64_synth.decodeUsed->prev = RS64_ADDR(&d[i]);
            }
            d[i].prev = 0;
            rs64_synth.decodeUsed = &d[i];
        }
    }
    if (nfree == 0) {
        d[rnd(DECODE_COUNT)].framesLeft = 0;
    }
    for (i = 0; i < STREAM_COUNT; i++) {
        u32 j = rnd(i + 1);
        order[i] = order[j];
        order[j] = i;
    }
    nfree = rnd(4);
    nlist = STREAM_COUNT - nfree;
    rs64_synth.streamFree = NULL;
    rs64_synth.streamFront = NULL;
    rs64_synth.streamBack = NULL;
    for (i = 0; i < STREAM_COUNT; i++) {
        RS64StreamBlock *b = &st[order[i]];
        b->buf = STREAM_BUF_BASE + order[i] * RS64_STREAM_BLOCK_BYTES;
        if (i < nlist) {
            u32 sel, cell, k;
            int clash;
            do {
                sel = rnd(POOL);
                cell = rnd(6);
                b->sampleAddr = stream_key(sel, rnd(2));
                b->start = b->sampleAddr + cell * RS64_STREAM_BLOCK_BYTES;
                clash = 0;
                for (k = 0; k < i; k++) {
                    if (st[order[k]].sampleAddr == b->sampleAddr && st[order[k]].start == b->start) {
                        clash = 1;
                    }
                }
            } while (clash);
            b->filled = 0x100 * (1 + rnd(6));
            b->next = 0;
            b->prev = RS64_ADDR(rs64_synth.streamFront);
            if (rs64_synth.streamFront != NULL) {
                rs64_synth.streamFront->next = RS64_ADDR(b);
            } else {
                rs64_synth.streamBack = b;
            }
            rs64_synth.streamFront = b;
            used++;
        } else {
            b->next = RS64_ADDR(rs64_synth.streamFree);
            b->prev = 0;
            if (rs64_synth.streamFree != NULL) {
                rs64_synth.streamFree->prev = RS64_ADDR(b);
            }
            rs64_synth.streamFree = b;
        }
    }
}

static void random_state(void) {
    static const u32 rates[] = {22050, 32000, 44100, 11025};
    u32 i;
    RS64Echo *echo = (RS64Echo *)host(ECHO_BASE);
    memset(host(MIRROR_BASE), 0, MIRROR_SIZE);
    rs64_synth.frequency = rnd(4) == 0 ? 8000 + rnd(40001) : rates[rnd(4)];
    rs64_synth.voices = (RS64MusyxVoice *)host(VOICE_BASE);
    rs64_synth.voiceCount = (u16)(1 + rnd(MAX_VOICES));
    rs64_synth.bufferIndex = (u8)rnd(2);
    rs64_synth.slots[0] = (RS64RenderSlot *)host(SLOT_BASE_A);
    rs64_synth.slots[1] = (RS64RenderSlot *)host(SLOT_BASE_B);
    rs64_synth.slotCounts[0] = (u16)rnd(SLOT_CAP - MAX_VOICES - 1);
    rs64_synth.slotCounts[1] = (u16)rnd(SLOT_CAP - MAX_VOICES - 1);
    rs64_synth.dmaJobCount = (u16)rnd(4);
    rs64_synth.dmaJobs = jobs();
    rs64_synth.frameBlocks = FRAME_BLOCKS;
    rs64_synth.blocks[0] = (RS64TaskBlock *)host(BLOCK_BASE_A);
    rs64_synth.blocks[1] = (RS64TaskBlock *)host(BLOCK_BASE_B);
    rs64_synth.blockIndex = (u16)rnd(FRAME_BLOCKS);
    rs64_synth.block = rs64_synth.blocks[rs64_synth.bufferIndex];
    rs64_synth.renderState = host(STATE_BASE);
    random_bytes(ECHO_BASE, sizeof(RS64Echo));
    echo->size = 0xC0 * (1 + rnd(40));
    rs64_synth.echo = rnd(3) == 0 ? NULL : echo;
    rs64_synth.echoPos = rnd(4) == 0 ? rnd32() : 0xC0 * rnd(echo->size / 0xC0);
    for (i = 0; i < MAX_VOICES; i++) {
        random_voice(&rs64_synth.voices[i]);
    }
    for (i = 0; i < SLOT_CAP; i++) {
        random_slot(&rs64_synth.slots[0][i]);
        random_slot(&rs64_synth.slots[1][i]);
    }
    random_block_records(BLOCK_BASE_A);
    random_block_records(BLOCK_BASE_B);
    random_bytes(JOB_BASE, JOB_CAP * sizeof(RS64DmaJob));
    random_bytes(OUT_BASE, 0x10);
    random_caches();
}

static void run(void (*f)(uint8_t *, recomp_context *), u32 a0, u32 a1, u32 a2, u32 a3, u32 stack0, u32 *ret) {
    recomp_context ctx;
    rs64_recomp_init(&ctx);
    ctx.r4 = rs64_recomp_addr(a0);
    ctx.r5 = rs64_recomp_addr(a1);
    ctx.r6 = rs64_recomp_addr(a2);
    ctx.r7 = rs64_recomp_addr(a3);
    rs64_recomp_store32(0x807F0010u, stack0);
    f(rs64_recomp_rdram, &ctx);
    if (ret != NULL) {
        *ret = (u32)ctx.r2;
    }
}

static void check_ret(u32 want, u32 got) {
    if (want != got) {
        report(0, want, got);
    }
}

static void check_envelope(void) {
    u32 v = rnd(MAX_VOICES);
    u16 samples = (u16)(rnd(4) == 0 ? rnd32() : 0xC0);
    random_state();
    *host(BYTE_BASE) = (u8)rnd(3);
    push_all();
    run(recomp_advanceVolumeFadeEnvelope, VOICE_BASE + v * 0x88, samples, BYTE_BASE, 0, 0, NULL);
    advanceVolumeFadeEnvelope(&rs64_synth.voices[v], samples, host(BYTE_BASE));
    cmp_all("advanceVolumeFadeEnvelope");
}

static void check_acquire(void) {
    u32 key;
    u32 want, got;
    random_state();
    key = rnd(3) == 0 ? 0xB0500000u + rnd32() % 0x1000 : ((RS64DecodeBlock *)host(DECODE_BASE))[rnd(DECODE_COUNT)].sampleAddr;
    push_all();
    run(recomp_acquireSampleStreamBlock, key, 0, 0, 0, 0, &want);
    got = acquireSampleStreamBlock(key);
    cmp_all("acquireSampleStreamBlock");
    check_ret(want, got);
}

static void check_move(void) {
    RS64StreamBlock *b;
    random_state();
    b = rs64_synth.streamFront;
    while (b != NULL && rnd(3) != 0) {
        b = RS64_PTR(RS64StreamBlock, b->prev);
    }
    if (b == NULL) {
        b = rs64_synth.streamBack;
    }
    push_all();
    run(recomp_moveSampleBlockToFront, RS64_ADDR(b), 0, 0, 0, 0, NULL);
    moveSampleBlockToFront(b);
    cmp_all("moveSampleBlockToFront");
}

static void check_recycle(void) {
    u32 want;
    RS64StreamBlock *got;
    random_state();
    push_all();
    run(recomp_recycleSampleStreamBlock, 0, 0, 0, 0, 0, &want);
    got = recycleSampleStreamBlock();
    cmp_all("recycleSampleStreamBlock");
    check_ret(want, RS64_ADDR(got));
}

static void check_fill(void) {
    u32 sel = rnd(POOL);
    u32 key;
    u32 start;
    u32 length;
    random_state();
    key = stream_key(sel, rnd(2));
    start = key + rnd(7 * RS64_STREAM_BLOCK_BYTES);
    length = 1 + rnd(RS64_STREAM_BLOCK_BYTES);
    push_all();
    run(recomp_fillSampleStreamRange, OUT_BASE, start, length, key, 0, NULL);
    fillSampleStreamRange((RS64StreamRange *)host(OUT_BASE), start, length, key);
    cmp_all("fillSampleStreamRange");
}

static void check_render(void) {
    u32 v = rnd(MAX_VOICES);
    u32 slot = rnd(SLOT_CAP);
    u16 offset = (u16)(0xC0 * rnd(4));
    u16 samples = (u16)(rnd(8) == 0 ? 1 + rnd(0xC0) : 0xC0);
    u8 index = (u8)rnd(32);
    random_state();
    push_all();
    run(recomp_musyxRenderVoiceSamples, VOICE_BASE + v * 0x88, offset, samples, SLOT_BASE_A + slot * 0x88, index,
        NULL);
    musyxRenderVoiceSamples(&rs64_synth.voices[v], offset, samples, &rs64_synth.slots[0][slot], index);
    cmp_all("musyxRenderVoiceSamples");
}

static void check_keyon(void) {
    u32 slot = rnd(SLOT_CAP);
    random_state();
    push_all();
    run(recomp_musyxKeyOnVoice, SLOT_BASE_B + slot * 0x88, 0, 0, 0, 0, NULL);
    musyxKeyOnVoice(&rs64_synth.slots[1][slot]);
    cmp_all("musyxKeyOnVoice");
}

static void check_mix(void) {
    u32 ai = 0x80250000u + 0x300 * rnd(16);
    u16 offset = (u16)(0xC0 * rnd(3));
    u16 samples = 0xC0;
    u32 i;
    random_state();
    for (i = 0; i < DECODE_COUNT; i++) {
        ((RS64DecodeBlock *)host(DECODE_BASE))[i].framesLeft = 0;
    }
    push_all();
    run(recomp_musyxMixActiveVoices, ai, offset, samples, 0, 0, NULL);
    musyxMixActiveVoices(host(ai), offset, samples);
    cmp_all("musyxMixActiveVoices");
}

static void check_build(void) {
    u32 i;
    u32 count = rnd(SLOT_CAP);
    u32 ends = 0;
    u32 run_len = 0;
    RS64RenderSlot *slots;
    random_state();
    slots = rs64_synth.slots[rs64_synth.bufferIndex ^ 1];
    for (i = 0; i < count; i++) {
        int end = slots[i].end;
        if (run_len >= RS64_TASK_BLOCK_RECORDS - 1) {
            end = 1;
        }
        if (ends >= FRAME_BLOCKS) {
            count = i;
            break;
        }
        slots[i].end = (u8)end;
        if (end) {
            ends++;
            run_len = 0;
        } else {
            run_len++;
        }
    }
    push_all();
    run(recomp_musyxBuildVoiceCommandList, RS64_ADDR(slots), count, 0, 0, 0, NULL);
    musyxBuildVoiceCommandList(slots, (u16)count);
    cmp_all("musyxBuildVoiceCommandList");
}

static void check_trunc(void) {
    recomp_context ctx;
    f64 x = ((f64)(s32)rnd32() + (f64)rnd(1000000) / 1000000.0) * (rnd(2) ? 1.0 : 0.001);
    f64 want, got;
    rs64_recomp_init(&ctx);
    ctx.f12.d = x;
    recomp_truncDouble(rs64_recomp_rdram, &ctx);
    want = ctx.f0.d;
    got = truncDouble(x);
    current = "truncDouble";
    checks++;
    if (want != got) {
        report(0, (u64)(s64)want, (u64)(s64)got);
    }
    x = x / 2.0;
    rs64_recomp_init(&ctx);
    ctx.f12.d = x;
    recomp_ceilDouble(rs64_recomp_rdram, &ctx);
    want = ctx.f0.d;
    got = ceilDouble(x);
    current = "ceilDouble";
    checks++;
    if (want != got) {
        report(0, (u64)(s64)want, (u64)(s64)got);
    }
}

int main(int argc, char **argv) {
    int i;
    int rounds = argc > 1 ? atoi(argv[1]) : 1000;
    u32 rodata[0x24];
    void *p = mmap((void *)(uintptr_t)MIRROR_BASE, MIRROR_SIZE, PROT_READ | PROT_WRITE,
                   MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    if (p != (void *)(uintptr_t)MIRROR_BASE) {
        fprintf(stderr, "SKIP: cannot map the native mirror at 0x%08X\n", MIRROR_BASE);
        return 77;
    }
    if (rs64_recomp_rom_words(0x8003DD90u, 0x90, rodata) != 0) {
        fprintf(stderr, "SKIP: cannot read the matching ROM\n");
        return 77;
    }
    srand(0x91034);
    for (i = 0; i < rounds; i++) {
        check_trunc();
        check_envelope();
        check_acquire();
        check_move();
        check_recycle();
        check_fill();
        check_render();
        check_keyon();
        check_mix();
        check_build();
    }
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
