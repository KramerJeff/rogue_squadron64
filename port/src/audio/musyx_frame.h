#ifndef RS64_AUDIO_MUSYX_FRAME_H
#define RS64_AUDIO_MUSYX_FRAME_H

#include <stdint.h>

#include "PR/ultratypes.h"
#include "musyx_voice.h"

#define RS64_ADDR(p) ((u32)(uintptr_t)(p))
#define RS64_PTR(type, a) ((type *)(uintptr_t)(a))

#define RS64_TASK_BLOCK_SIZE 0xA10
#define RS64_TASK_BLOCK_RECORDS 32
#define RS64_STREAM_BLOCK_BYTES 0x600
#define RS64_DECODE_BLOCK_BYTES 0x100

typedef struct RS64DecodeBlock {
    u32 next;
    u32 prev;
    u32 buf;
    u32 sampleAddr;
    u16 framesLeft;
    u16 pad12;
} RS64DecodeBlock;

typedef struct RS64StreamBlock {
    u32 next;
    u32 prev;
    u32 start;
    u32 sampleAddr;
    u32 filled;
    u32 buf;
} RS64StreamBlock;

typedef struct RS64DmaJob {
    s32 size;
    u32 devAddr;
    void *vAddr;
} RS64DmaJob;

typedef struct RS64StreamRange {
    u32 addr0;
    u32 addr1;
    u16 len0;
    u16 len1;
} RS64StreamRange;

typedef struct RS64RenderSlot {
    u8 pad00[0x20];
    u8 active;
    u8 compType;
    u8 end;
    u8 pad23;
    u16 pitch;
    u16 prevPitch;
    RS64StreamRange rangeA;
    RS64StreamRange rangeB;
    u32 blockAddr;
    u16 lenA;
    u16 lenB;
    u16 offA;
    u16 offB;
    u32 outAddr;
    f64 position;
    u32 loopPoint;
    u32 loopJump;
    u16 samples;
    u16 needed;
    u16 skip;
    u16 volNew[4];
    u16 volOld[4];
    u16 pad76;
    u32 voiceState;
    u32 aiBuffer;
    u16 aiSamples;
    u16 pad82;
    u32 mask;
} RS64RenderSlot;

typedef union RS64RecordSource {
    u32 addr;
    u16 len[2];
} RS64RecordSource;

typedef struct RS64VoiceRecord {
    s32 vol[4];
    s32 volStep[4];
    u16 frac;
    u16 pitch;
    RS64StreamRange rangeA;
    RS64StreamRange rangeB;
    u8 blocksA;
    u8 blocksB;
    u8 offA;
    u8 offB;
    RS64RecordSource source;
    u32 out;
    u16 loopPoint;
    u16 loopJump;
    u16 phase;
    u16 skip;
} RS64VoiceRecord;

typedef struct RS64TaskBlock {
    u16 count;
    s16 echoPos;
    u32 mask;
    u32 state;
    u32 echo;
    RS64VoiceRecord records[RS64_TASK_BLOCK_RECORDS];
} RS64TaskBlock;

typedef struct RS64Echo {
    u32 buf;
    u32 size;
    u16 taps;
    u16 feedback;
    u32 delay[8];
    u16 gain[8];
    u16 pad3C[2];
    u16 filter[4];
} RS64Echo;

typedef struct RS64Synth {
    u32 frequency;
    RS64MusyxVoice *voices;
    u16 voiceCount;
    u8 bufferIndex;
    RS64RenderSlot *slots[2];
    u16 slotCounts[2];
    u32 framesLeft;
    u32 framesPerTick;
    u16 dmaJobCount;
    RS64DmaJob *dmaJobs;
    u8 dmaBusy;
    u8 taskRunning;
    u16 frameBlocks;
    RS64TaskBlock *block;
    RS64TaskBlock *blocks[2];
    u16 blockIndex;
    u8 *renderState;
    RS64Echo *echo;
    u32 echoPos;
    u16 lastAiSlot;
    s16 blocksOwed;
    RS64DecodeBlock *decodeFree;
    RS64DecodeBlock *decodeUsed;
    RS64StreamBlock *streamFront;
    RS64StreamBlock *streamFree;
    RS64StreamBlock *streamBack;
} RS64Synth;

extern RS64Synth rs64_synth;

u32 musyx_position_word(f64 x);
f64 truncDouble(f64 x);
f64 ceilDouble(f64 x);
void advanceVolumeFadeEnvelope(RS64MusyxVoice *v, u16 samples, u8 *active);
u32 acquireSampleStreamBlock(u32 sampleAddr);
void moveSampleBlockToFront(RS64StreamBlock *b);
RS64StreamBlock *recycleSampleStreamBlock(void);
void fillSampleStreamRange(RS64StreamRange *out, u32 start, u32 length, u32 sampleAddr);
void musyxRenderVoiceSamples(RS64MusyxVoice *v, u16 offset, u16 samples, RS64RenderSlot *s, u8 index);
void musyxKeyOnVoice(RS64RenderSlot *s);
void musyxMixActiveVoices(u8 *aiBuffer, u16 offset, u16 samples);
void musyxBuildVoiceCommandList(RS64RenderSlot *slots, u16 count);

#endif
