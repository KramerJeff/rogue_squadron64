#include "PR/ultratypes.h"

s32 initAudioSubsystem(s32 *mixFrq, u8 voices, u16 mixerParam, s32 flags) {
    return -1;
}

void hwDisableIrq(void) {
}

void hwEnableIrq(void) {
}

void beginVoiceFadeRelease(s32 voice) {
}

void musyxStartVoiceRelease(u8 voice, s32 mode) {
}

void musyxStoreVoiceAdsrParams(u8 voice, u16 *adsr) {
}

void musyxTriggerVoiceAttack(s32 voice) {
}

void musyxStopVoice(s32 voice) {
}

void noopHandler_80092388(s32 voice) {
}

void musyxSetVoicePitchBend(s32 voice, u16 pitch) {
}

void setVoiceModulationParams(s32 voice, s32 vol, s32 pan, s32 span, s32 fx) {
}

void musyxInitVoiceFromSample(s32 voice, void *sample, u8 flags) {
}

void hwBreak(s32 voice) {
}

u8 hwIsActive(s32 voice) {
    return 0;
}

s32 hwGlobalActivity(void) {
    return 0;
}

void waitForMusyXAudioTaskDone(void) {
}

void shutdownAudioEngine(void) {
}

void freeAudioScratchBuffer(void) {
}

void setEchoConfig(void *config) {
}

s32 reapplyAudioConfig(s32 *mixFrq, u8 voices, u16 mixerParam, s32 flags) {
    return -1;
}
