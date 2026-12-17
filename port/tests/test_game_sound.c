#include "main/song_sequencer.c"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#include "main/streamed_voices_3d_audio.h"
#include "factor5_list.h"

static int failures;

static void check(int ok, const char *what) {
    if (!ok) {
        fprintf(stderr, "FAIL %s\n", what);
        failures++;
    }
}

static s32 ctrlCalls;
static u8 ctrlSeq[4];
static u8 ctrlValue[4];
static u8 ctrlId[4];

void inpSetMidiCtrl(u8 ctrl, u8 midi, u8 seq, u8 value) {
    if (ctrlCalls < 4) {
        ctrlId[ctrlCalls] = ctrl;
        ctrlSeq[ctrlCalls] = seq;
        ctrlValue[ctrlCalls] = value;
    }
    ctrlCalls++;
}

u8 enqueueSpeechClip(u32 clip, u8 vol);

extern s16 gSpeechRingIndex;
u8 gMusyXActiveFlag;

void hwDisableIrq(void) {
}

void hwEnableIrq(void) {
}

u8 isVoiceHandleActive(s32 handle) {
    return 0;
}

s32 stopVoiceByHandle(s32 handle) {
    return 0;
}

s32 allocAndConfigureNewVoice(u32 sample, u32 rate, u8 prio, u8 vol, u8 pan, u8 span, u8 fxVol) {
    return 7;
}

static void modulation_lane_sends_the_sequence_and_low_bits(void) {
    static u8 lane[] = {0x05, 0x03, 0x80, 0x00};
    gCurrentSong = calloc(1, sizeof(*gCurrentSong));
    gCurrentSong->pattern[0].modulationAddr = lane;
    gCurrentSong->pattern[0].modulationTime = 0;
    gCurrentSong->pattern[0].timeHigh = 100;
    gCurrentSong->pattern[0].modulationValue = 0x100;
    gCurrentSong->pattern[0].midi = 4;
    curSeqId = 2;
    ctrlCalls = 0;
    stepSongModulationLanes();
    check(ctrlCalls == 2, "two controller messages");
    check(ctrlId[0] == 0x01 && ctrlValue[0] == 2, "modulation high bits");
    check(ctrlId[1] == 0x21 && ctrlValue[1] == 3, "modulation low bits are the value's low byte");
    check(ctrlSeq[0] == 2 && ctrlSeq[1] == 2, "messages name the current sequence");
}

static void speech_clip_handle_is_the_ring_slot(void) {
    gSpeechRingIndex = 2;
    check(enqueueSpeechClip(0, 0x40) == 4, "speech handle is ring slot + 1");
}

static void emitter_voice_id_reads_the_emitter(void) {
    struct SndEmitter em;
    __builtin_memset(&em, 0, sizeof(em));
    em.flags = 0x10000;
    em.vid = 0x1234;
    gMusyXActiveFlag = 1;
    check(sndEmitterVoiceID((struct SndEmitterVoiceView *)&em) == 0x1234, "emitter voice id");
}

void rs64t_music_zone_fields(const u8 *item, u32 *out);

static void music_zone_reads_its_song_words(void) {
    static u32 item[0x30];
    static const u32 want[8] = {2, 3, 4, 5, 6, 7, 8, 9};
    u32 got[8];
    int i;
    item[0x3C / 4] = 2;
    item[0x40 / 4] = 3;
    item[0x44 / 4] = 4;
    item[0x48 / 4] = 5;
    item[0x74 / 4] = 6;
    item[0x94 / 4] = 7;
    item[0x98 / 4] = 8;
    item[0x9C / 4] = 9;
    rs64t_music_zone_fields((const u8 *)item, got);
    for (i = 0; i < 8; i++) {
        check(got[i] == want[i], "music zone field from its converted word");
    }
}

int main(void) {
    music_zone_reads_its_song_words();
    modulation_lane_sends_the_sequence_and_low_bits();
    speech_clip_handle_is_the_ring_slot();
    emitter_voice_id_reads_the_emitter();
    if (failures != 0) {
        return 1;
    }
    printf("test_game_sound: ok\n");
    return 0;
}
