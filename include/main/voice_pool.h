#ifndef MAIN_VOICE_POOL_H
#define MAIN_VOICE_POOL_H

#include "PR/ultratypes.h"
#include "common_types.h"

struct some_voice_playback_thing {
    u8  pad0000[0x1200 - 0x0000]; /* 0x0000 */
    u8  unk1200;                  /* 0x1200 */
    u8  unk1201;                  /* 0x1201 */
    u8  unk1202;                  /* 0x1202 */
    u8  unk1203;                  /* 0x1203 */
    u8  pad1204[0x1214 - 0x1204]; /* 0x1204 */
    u32 pad1214;                  /* 0x1214 */
    u32 pad1218[0x1228 - 0x1218]; /* 0x1218 */
}; // size 0x1228

f32 getVoicePlaybackProgressByKey(s32, f32*);

/* Definitions in main/voice_pool.c. */
struct UnkVoiceStreamFields;
struct UnkSpeechVoiceStream;
s32 findVoiceSlotByAge(u32 arg0);
s32 allocAndConfigureNewVoice(u32 sample, u32 rate, u8 arg2, u8 arg3, u8 arg4, u8 arg5, u8 arg6);
void stopVoiceSlotSynced(s32 slot);
s32 stopVoiceByHandle(s32 arg0);
u8 isVoiceHandleActive(s32 handle);
s32 setVoiceMixByKey(s32 key, u8 vol, u8 pan, u8 arg3, u8 arg4);
void serviceVoicePoolFrame(void);
s32 loadSpeechFile(s32 file, OSId id);
void initMusyXVoiceTable(void);
void findFreeSpeechVoiceSlot(void);
void shutdownMusyXVoices(void);
s32 accumulateVoiceSampleOffset(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
void dmaVoiceSampleAndSignal(u8 *arg0, u8 *arg1, s32 arg2, OSMesgQueue *arg3);
void initMusyXVoiceSlot(struct UnkVoiceStreamFields *v, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
void serviceStreamingVoice(u8 *arg0);
u32 consumeVoiceSamples(struct UnkSpeechVoiceStream *stream, u32 count);
void advanceVoiceStateToPlaying(u8 *arg0);
void stopVoice(u8 *arg0);

#endif
