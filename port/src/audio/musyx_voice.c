#include "musyx_voice.h"
#include "pitch.h"

RS64MusyxVoice *rs64_musyx_voices;

static void start_release(RS64MusyxVoice *v) {
    v->envState = 3;
    v->envTarget = 0.0f;
    v->envDelta = 0;
    v->envStart = v->envLevel;
    v->envTime = v->adsrRelease;
}

void musyxInitVoiceFromSample(s32 voice, RS64SampleInfo *sample, u8 flags) {
    RS64MusyxVoice *v = &rs64_musyx_voices[(u16)voice];
    int i;
    v->pitch = 0x1000;
    v->active = 0;
    v->flags = 0;
    v->keyOn = 1;
    for (i = 0; i < 8; i++) {
        v->unk18[i] = 0;
    }
    v->volRight = 0;
    v->volLeft = 0;
    v->volSpan = 0;
    v->volAux = 0;
    v = &rs64_musyx_voices[voice];
    if (flags) {
        v->adsrAttack = 0;
        v->adsrDecay = 0;
        v->adsrSustain = 1.0f;
        v->adsrRelease = 0x14;
    }
    v->sampleAddr = sample->addr;
    v->position = (f64)sample->offset;
    v->playPos = sample->offset;
    v->unk10 = sample->offset;
    v->sampleLength = sample->length;
    v->sampleLoop = sample->loop;
    v->sampleLoopLength = sample->loopLength;
    v->compType = sample->compType;
    if ((sample->addr & 0xF0000000u) != 0x80000000u) {
        v->flags |= 1;
    }
}

void musyxStartVoiceRelease(u8 voice, s32 mode) {
    RS64MusyxVoice *v = &rs64_musyx_voices[voice];
    v->adsrRelease = 0x14;
    if ((u8)mode) {
        start_release(v);
    }
}

void musyxStoreVoiceAdsrParams(u8 voice, u16 *adsr) {
    RS64MusyxVoice *v = &rs64_musyx_voices[voice];
    v->adsrAttack = adsr[0];
    v->adsrDecay = adsr[1];
    v->adsrSustain = (f32)((f64)adsr[2] / 4096.0);
    v->adsrRelease = adsr[3];
}

void musyxTriggerVoiceAttack(s32 voice) {
    RS64MusyxVoice *v = &rs64_musyx_voices[(u16)voice];
    v->envState = 0;
    v->envDelta = 0;
    v->envStart = 0.0f;
    v->envLevel = 0.0f;
    v->envTarget = 1.0f;
    v->active = 1;
    v->envTime = v->adsrAttack;
}

void musyxStopVoice(s32 voice) {
    rs64_musyx_voices[voice].keyOn = 0;
}

void noopHandler_80092388(s32 voice) {
}

void musyxSetVoicePitchBend(s32 voice, u16 pitch) {
    rs64_musyx_voices[voice].pitch = pitch < 0x2001 ? pitch : 0x2000;
}

void setVoiceModulationParams(s32 voice, s32 vol, s32 pan, s32 span, s32 aux) {
    RS64MusyxVoice *v = &rs64_musyx_voices[voice];
    computeVoiceVolumePanCoefficients(&v->volLeft, &v->volRight, vol, pan, span, &v->volSpan, aux, &v->volAux);
}

void hwBreak(s32 voice) {
    RS64MusyxVoice *v = &rs64_musyx_voices[voice];
    if (v->active != 0) {
        v->active = 0;
        v->stopped = 1;
    }
}

void beginVoiceFadeRelease(s32 voice) {
    RS64MusyxVoice *v = &rs64_musyx_voices[voice];
    if (v->active != 0) {
        v->adsrRelease = 0x14;
        if (v->keyOn != 0) {
            v->keyOn = 0;
            return;
        }
        start_release(v);
    }
}

void deactivateVoice(s32 voice) {
    rs64_musyx_voices[voice].active = 0;
}

u8 hwIsActive(s32 voice) {
    return rs64_musyx_voices[voice].active != 0;
}

s32 hwGlobalActivity(void) {
    return 0;
}

u32 hwGetPos(s32 voice) {
    return rs64_musyx_voices[voice].playPos;
}

void writebackDCacheHalfwords(u16 *data, u32 count) {
}

void copyFourHalfwordsWriteback(u16 *data, u32 index) {
    u16 *dst = data + index;
    dst[0] = data[0];
    dst[1] = data[1];
    dst[2] = data[2];
    dst[3] = data[3];
}

void rs64_musyx_voice_in_ram(int voice) {
    rs64_musyx_voices[voice].flags &= ~1;
}
