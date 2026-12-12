// Menu voice lines: plays a list of up to 8 speech clips one after another, with a pause between them, for the
// hangar and menu screens (struct VoiceLineSequence, heap-allocated). Entry points: mallocVoiceLineStruct (start a line
// from a 0xFFFF-terminated clip list), tickMultiPartVoiceLine (per frame; returns 1 and frees the line when done)
// and requestVoiceLineFadeOut (fade the speech out over one second, then stop).
#include "common.h"
#include "PR/ultratypes.h"
#include "menu_overlay/menu_voice_lines.h"
#include "main/speech_playback.h"

struct VoiceLineSequence {
    f32 gapTime;          /* 0x00 pause after each clip */
    f32 gapTimer;         /* 0x04 */
    u16 clips[8];         /* 0x08 speech clip ids */
    u16 clipCount;        /* 0x18 */
    u8 nextClip;          /* 0x1A */
    u8 volume;            /* 0x1B */
    u8 speechSlot;        /* 0x1C from enqueueSpeechClip, 0 = none */
    u8 busy;              /* 0x1D a clip is playing or its gap is running */
    u8 fadeOutRequested;  /* 0x1E set by requestVoiceLineFadeOut */
    u8 pad1F;
    f32 fadeProgress;     /* 0x20 0..1 over one second */
};

void *rs_malloc(u32, u16);
void rs_free(void *);

/* The gotos (into the free block, and to a shared return 0) are needed to match the block layout. */
u8 tickMultiPartVoiceLine(struct VoiceLineSequence *line, f32 dt) {
    if (line == 0) {
        return 1;
    }
    if (line->fadeOutRequested == 1) {
        if (line->speechSlot == 0) {
            goto done;
        }
        line->fadeProgress += dt;
        if (line->fadeProgress > 1.0f) {
            line->fadeProgress = 1.0f;
        }
        applySpeechVolumeScalar(1.0f - line->fadeProgress);
        if (line->fadeProgress == 1.0f) {
            stopSpeechSlotIfActive(line->speechSlot);
            return 1;
        }
        return 0;
    }
    if (line->busy != 0) {
        if (line->speechSlot != 0) {
            if (isSpeechSlotActive(line->speechSlot)) {
                return 0;
            }
            line->speechSlot = 0;
        } else {
            line->gapTimer += dt;
            if (line->gapTime < line->gapTimer) {
                line->gapTimer = 0;
                line->busy = 0;
            }
        }
        goto ret0;
    }
    if (line->nextClip == line->clipCount) {
    done:
        rs_free(line);
        return 1;
    }
    line->speechSlot = enqueueSpeechClip(line->clips[line->nextClip], line->volume);
    line->busy = 1;
    line->nextClip++;
ret0:
    return 0;
}

struct VoiceLineSequence *mallocVoiceLineStruct(u16 *clips, f32 gapTime, u8 volume) {
    struct VoiceLineSequence *line = rs_malloc(sizeof(struct VoiceLineSequence), 0);
    u16 i;

    line->volume = volume;
    line->gapTimer = 0;
    line->nextClip = 0;
    line->speechSlot = 0;
    line->busy = 0;
    line->fadeOutRequested = 0;
    line->fadeProgress = 0;
    line->gapTime = gapTime;
    applySpeechVolumeScalar(1.0f);
    for (i = 0; clips[i] != 0xFFFF; i++) {
        line->clips[i] = clips[i];
    }
    line->clipCount = i;
    return line;
}

void requestVoiceLineFadeOut(struct VoiceLineSequence *line) {
    line->fadeOutRequested = 1;
}

INCLUDE_ASM("asm/nonmatchings/menu_overlay/menu_voice_lines", fake_func_800CC038);

const u32 D_menu_overlay_800A7BD8[] = { 0x00220821, 0x94223BF8 };
