#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <PR/os_thread.h>
#include <PR/os_message.h>
#include <PR/os_ai.h>
#include <PR/os_cache.h>
#include "musyx_voice.h"

void *rs_malloc(u32 size, u16 flags);
void rs_free(void *ptr);
void rs_memset(void *dest, u8 value, u32 size);
void submitAudioTask(s32 task);
s32 submitDmaRequestBatch(void *reqs, s32 count, OSMesgQueue *mq);
s32 registerSiCallback(void (*callback)());
void unregisterSiCallback(void (*callback)(void));
u8 *getAssetRomAddress(s32 handle);

extern s32 synthInfoNumSamples;
extern u8 gMusyXActiveFlag;
extern u8 synthInfoPbInfo[];

typedef struct RS64DecodeRing {
    struct RS64DecodeRing *next;
    struct RS64DecodeRing *prev;
    u8 *buf;
    u32 unkC;
    u32 unk10;
} RS64DecodeRing;

typedef struct RS64StreamBlock {
    struct RS64StreamBlock *next;
    struct RS64StreamBlock *prev;
    u32 unk8;
    u32 unkC;
    u32 unk10;
    u8 *buf;
} RS64StreamBlock;

typedef struct RS64Echo {
    s16 *buf;
    u32 size;
    u16 taps;
    u16 feedback;
    u32 delay[8];
    u16 gain[8];
    u16 pad3C[2];
    u16 filter[4];
} RS64Echo;

static const char mixer_version[0x14] = "N64 RSP mixer V1.0";
static const u16 stream_blocks_per_voice[8] = {3, 4, 8, 12, 16, 0, 0, 0};

static OSThread ai_thread;
static void *ai_stack;
static OSMesgQueue ai_queue;
static OSMesg ai_msgs[4];
static u8 ai_event_byte;
static u8 *ai_buffers[16];
static u8 ai_index;
static u32 ai_frequency;

static RS64MusyxVoice *voice_base;
static u16 voice_count;
static u8 voice_unk702;
static u16 voice_unk710;
static u16 voice_unk712;
static u16 slot_count;
static u8 *slot_table_a;
static u8 *slot_table_b;
static u16 frame_blocks;
static u8 *render_a;
static u8 *render_b;
static u8 *render_state;

static u32 frames_per_task_a;
static u32 frames_per_task_b;
static u16 decode_count;
static u32 decode_size;
static u8 *decode_jobs;
static OSMesgQueue decode_queue;
static OSMesg decode_msg;
static volatile u8 synth_busy;
static u8 synth_unk74D;

static RS64Echo *volatile echo_state;
static u32 echo_unk76C;
static s16 *echo_buffer;
static u32 echo_size;

static u16 synth_unk988;
static volatile s16 synth_shutdown;

static OSMesgQueue f5_mutex;
static OSMesg f5_mutex_msg;
static s32 irq_depth;

static RS64DecodeRing *ring_entries;
static u8 *ring_buffers;
static RS64DecodeRing *ring_head;
static u32 ring_unk9B0;
static u32 ring_unk9B8;
static RS64StreamBlock *stream_entries;
static u8 *stream_buffers;
static RS64StreamBlock *stream_head;
static u32 stream_unk9B4;
static u32 stream_unk9E4;

static void (*cb_submit_audio)(s32);
static s32 (*cb_dma_batch)(void *, s32, OSMesgQueue *);
static s32 (*cb_register)(void (*)());
static void (*cb_unregister)(void (*)(void));
static u8 *(*cb_trans_addr)(s32);

static void print_audio_stats(void) {
    fprintf(stderr, "audio: musyx active %u, %u voices, %u Hz, %d samples per frame\n", gMusyXActiveFlag, voice_count,
            ai_frequency, synthInfoNumSamples);
}

static void musyxSynthFrame(void) {
    synth_shutdown = 0;
    synth_busy = 0;
}

void initFactor5Mutex(void) {
    osCreateMesgQueue(&f5_mutex, &f5_mutex_msg, 1);
    osSendMesg(&f5_mutex, NULL, OS_MESG_NOBLOCK);
}

void hwDisableIrq(void) {
    if (irq_depth == 0) {
        osRecvMesg(&f5_mutex, NULL, OS_MESG_BLOCK);
    }
    irq_depth++;
}

void hwEnableIrq(void) {
    if (irq_depth > 0) {
        irq_depth--;
        if (irq_depth == 0) {
            osSendMesg(&f5_mutex, NULL, OS_MESG_NOBLOCK);
        }
    }
}

void factor5QueueBlock(void) {
    osRecvMesg(&f5_mutex, NULL, OS_MESG_BLOCK);
}

void factor5QueueSignal(void) {
    osSendMesg(&f5_mutex, NULL, OS_MESG_NOBLOCK);
}

static void runAiAudioStreamPlaybackLoop(void *arg) {
    u8 *buf = rs_malloc(0x3000, 0x80);
    u8 quit = 0;
    int i;
    for (i = 0; i < 16; i++) {
        ai_buffers[i] = buf + i * 0x300;
    }
    rs_memset(ai_buffers[0], 0, 0x3000);
    osWritebackDCache(ai_buffers[0], 0x3000);
    ai_index = 0;
    osAiSetNextBuffer(ai_buffers[0], 0x300);
    while (!quit) {
        OSMesg msg;
        osRecvMesg(&ai_queue, &msg, OS_MESG_BLOCK);
        switch (*(u8 *)msg) {
        case 1:
            ai_index = (u8)((ai_index + 1) & 0xF);
            osAiSetNextBuffer(ai_buffers[ai_index], 0x300);
            break;
        case 0xFF:
            quit = 1;
            break;
        }
    }
}

static void configureEchoDelayLine(u8 *config) {
    u16 *config16 = (u16 *)config;
    RS64Echo *echo;
    u32 size;
    u32 i;
    if (echo_buffer == NULL) {
        return;
    }
    size = (((config16[0] * ai_frequency) / 1000) / 192) * 192 + 0xC0;
    echo = rs_malloc(sizeof(RS64Echo), 0);
    echo->buf = echo_buffer;
    rs_memset(echo_buffer, 0, size * 2);
    osWritebackDCache(echo->buf, size * 2);
    echo->size = size;
    echo->feedback = (u16)(config[0x1B] << 8);
    echo->taps = config[0x1A];
    for (i = 0; i < config[0x1A]; i++) {
        echo->delay[i] = ((config16[1 + i] * ai_frequency) / 1000 + 3) & 0xFFFC;
        echo->gain[i] = (u16)(config[0x12 + i] << 8);
    }
    if (config[0x1C] == 1) {
        for (i = 0; i < 4; i++) {
            echo->filter[i] = config16[0xF + i];
        }
    } else {
        echo->filter[0] = 0;
        echo->filter[1] = 0;
        echo->filter[2] = 0;
        echo->filter[3] = 0x7FFF;
    }
    osWritebackDCache(echo, sizeof(RS64Echo));
    hwDisableIrq();
    echo_unk76C = 0;
    echo_state = echo;
    hwEnableIrq();
}

static void allocateSongChannelArray(u16 voices, u32 mixFrq) {
    f32 f;
    u16 i;
    voice_count = voices;
    voice_base = rs_malloc(voices * sizeof(RS64MusyxVoice), 0);
    rs64_musyx_voices = voice_base;
    voice_unk702 = 0;
    voice_unk710 = 0;
    voice_unk712 = 0;
    for (i = 0; i < voice_count; i++) {
        voice_base[i].active = 0;
        voice_base[i].stopped = 0;
        voice_base[i].unk84 = 0xFF;
    }
    f = (f32)(f64)mixFrq;
    f = f / 50.0f;
    f = f / 192.0f;
    f = f * 1.2f;
    frame_blocks = (u16)((s32)f + 1);
    render_a = rs_malloc(frame_blocks * 0xA10, 0);
    render_b = rs_malloc(frame_blocks * 0xA10, 0);
    slot_count = (u16)(frame_blocks * (voices + 1));
    slot_table_a = rs_malloc(slot_count * 0x88, 0);
    slot_table_b = rs_malloc(slot_count * 0x88, 0);
    render_state = rs_malloc(0x298, 0);
    rs_memset(render_state, 0, 0x298);
    osWritebackDCache(render_state, 0x298);
}

static void buildSongDecodeBufferRing(s32 count) {
    s32 i;
    ring_entries = rs_malloc(count * sizeof(RS64DecodeRing), 0);
    ring_buffers = rs_malloc(count << 8, 0);
    osInvalDCache(ring_buffers, count << 8);
    ring_unk9B0 = 0;
    ring_head = ring_entries;
    ring_entries[0].buf = ring_buffers;
    ring_entries[0].prev = NULL;
    for (i = 1; i < count; i++) {
        ring_entries[i].buf = ring_buffers + i * 0x100;
        ring_entries[i].prev = &ring_entries[i - 1];
        ring_entries[i - 1].next = &ring_entries[i];
    }
    ring_unk9B8 = 0;
    ring_entries[(i > 1 ? i : 1) - 1].next = NULL;
}

static void initSampleStreamBlockCache(u16 count) {
    s32 i;
    stream_buffers = rs_malloc(count * 0x600, 0);
    osInvalDCache(stream_buffers, count * 0x600);
    stream_entries = rs_malloc(count * sizeof(RS64StreamBlock), 0);
    stream_unk9E4 = 0;
    stream_unk9B4 = 0;
    stream_head = stream_entries;
    stream_entries[0].prev = NULL;
    stream_entries[0].buf = stream_buffers;
    for (i = 1; i < count; i++) {
        stream_entries[i].buf = stream_buffers + i * 0x600;
        stream_entries[i - 1].next = &stream_entries[i];
        stream_entries[i].prev = &stream_entries[i - 1];
    }
    stream_entries[(i > 1 ? i : 1) - 1].next = NULL;
}

static void setupSongRenderBuffers(u16 voices, u32 mixFrq, u8 mode) {
    f32 f;
    u16 k;
    u32 bytes;
    f = (f32)(f64)mixFrq;
    f = f / 50.0f;
    f = f * 1.2f;
    f = f / 192.0f;
    k = (u16)(s32)f;
    decode_count = (u16)(voices * (k + 1));
    bytes = decode_count * 0x310;
    f = (f32)(f64)bytes;
    f = f * 0.9f;
    decode_size = (((((u32)(s32)f) + 0x3F) >> 6) * 40 + 0xF) & 0xFFF0;
    decode_jobs = rs_malloc(decode_count * 24, 0);
    osCreateMesgQueue(&decode_queue, &decode_msg, 1);
    synth_busy = 0;
    buildSongDecodeBufferRing(decode_count);
    initSampleStreamBlockCache((u16)(stream_blocks_per_voice[mode] * voices));
}

static void initN64RspMixer(s32 *mixFrq, u16 voices, u16 echoMs, u8 mode) {
    f32 f;
    u32 frames;
    if (voices > 0x20) {
        voices = 0x20;
    }
    cb_submit_audio = submitAudioTask;
    cb_dma_batch = submitDmaRequestBatch;
    cb_register = registerSiCallback;
    cb_unregister = unregisterSiCallback;
    cb_trans_addr = getAssetRomAddress;
    synth_unk74D = 0;
    allocateSongChannelArray(voices, (u32)*mixFrq);
    setupSongRenderBuffers(voices, (u32)*mixFrq, mode);
    if (echoMs != 0) {
        echo_state = NULL;
        echo_size = ((((u32)*mixFrq * echoMs) / 1000) / 192) * 192 + 0xC0;
        echo_buffer = rs_malloc(echo_size * 2, 0);
    } else {
        echo_buffer = NULL;
    }
    synth_unk988 = 0xFFFF;
    cb_register(musyxSynthFrame);
    f = (f32)(f64)(u32)*mixFrq;
    f = f / 60.0f;
    f = f / 192.0f;
    f = f + 0.5f;
    frames = (u32)(s32)f;
    frames_per_task_a = frames;
    frames_per_task_b = frames;
    synthInfoNumSamples = (s32)((frames * 2 + frames) << 6);
    synthInfoPbInfo[5] = 0x10;
    synthInfoPbInfo[4] = 1;
    memcpy(synthInfoPbInfo, mixFrq, 4);
    memcpy(synthInfoPbInfo + 0x106, mixer_version, 0x13);
}

static u8 mixer_mode(s32 flags) {
    if (flags & 0x10000) {
        return 2;
    }
    if (flags & 0x20000) {
        return 3;
    }
    if (flags & 0x40000) {
        return 4;
    }
    return (flags & 0x80000) == 0;
}

s32 initAudioSubsystem(s32 *mixFrq, u8 voices, u16 mixerParam, s32 flags) {
    const char *stats = getenv("RS64_AUDIO_STATS");
    if (stats != NULL && stats[0] == '1') {
        atexit(print_audio_stats);
    }
    initFactor5Mutex();
    ai_event_byte = 1;
    osCreateMesgQueue(&ai_queue, ai_msgs, 4);
    osSetEventMesg(OS_EVENT_AI, &ai_queue, (OSMesg)&ai_event_byte);
    ai_frequency = (u32)osAiSetFrequency((u32)*mixFrq);
    *mixFrq = (s32)ai_frequency;
    ai_stack = rs_malloc(0x400, 0x80);
    osCreateThread(&ai_thread, 0, runAiAudioStreamPlaybackLoop, NULL, (u8 *)ai_stack + 0x400, 0x7A);
    osStartThread(&ai_thread);
    initN64RspMixer(mixFrq, voices, mixerParam, mixer_mode(flags));
    return 0;
}

s32 reapplyAudioConfig(s32 *mixFrq, u8 voices, u16 mixerParam, s32 flags) {
    initFactor5Mutex();
    ai_frequency = (u32)osAiSetFrequency((u32)*mixFrq);
    *mixFrq = (s32)ai_frequency;
    initN64RspMixer(mixFrq, voices, mixerParam, mixer_mode(flags));
    return 0;
}

static void stop_synth(void) {
    synth_shutdown = 0x10;
    while (synth_shutdown > 0) {
        osYieldThread();
    }
    cb_unregister(musyxSynthFrame);
    if (echo_state != NULL) {
        echo_state = NULL;
        rs_free(NULL);
    }
    if (echo_buffer != NULL) {
        rs_free(echo_buffer);
    }
    while (synth_busy != 0) {
        osYieldThread();
    }
    rs_free(decode_jobs);
    rs_free(ring_buffers);
    rs_free(ring_entries);
}

void shutdownAudioEngine(void) {
    static u8 quit = 0xFF;
    if (gMusyXActiveFlag == 0) {
        return;
    }
    stop_synth();
    rs_free(stream_entries);
    rs_free(stream_buffers);
    rs_free(render_a);
    rs_free(render_b);
    rs_free(voice_base);
    rs_free(render_state);
    osSendMesg(&ai_queue, (OSMesg)&quit, OS_MESG_BLOCK);
    rs_free(ai_buffers[0]);
    rs_free(ai_stack);
}

void waitForMusyXAudioTaskDone(void) {
    if (gMusyXActiveFlag == 0) {
        return;
    }
    stop_synth();
    rs_free(render_a);
    rs_free(render_b);
    rs_free(voice_base);
    rs_free(render_state);
}

void setEchoConfig(void *config) {
    configureEchoDelayLine(config);
}

void freeAudioScratchBuffer(void) {
    if (echo_state != NULL) {
        echo_state = NULL;
        rs_free(NULL);
    }
}

u8 *hwTransAddr(u8 *addr) {
    uintptr_t a = (uintptr_t)addr;
    u32 top = (u32)a & 0xFF000000u;
    if ((a >> 32) == 0 && top != 0x80000000u && top != 0xB0000000u) {
        return cb_trans_addr((s32)a);
    }
    return addr;
}
