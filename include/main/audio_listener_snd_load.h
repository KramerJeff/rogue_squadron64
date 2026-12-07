#ifndef MAIN_AUDIO_LISTENER_SND_LOAD_H
#define MAIN_AUDIO_LISTENER_SND_LOAD_H

#include "PR/os.h"
#include "PR/ultratypes.h"

void loadSndFiles(void);
void initAudioListenerFromCamera(void);
s32  loadSongAssetByName(OSId, s32);
void teardownAudioListenerNode(void);
void waitForAnyAudioSlot(void);
s32  parseLoadedSndSection(u16);
void freeAudioCacheEntry(s32);

/* Definitions in main/audio_listener_snd_load.c. */
void updateAudioListenerVelocity(f32 arg0);
struct SNG_file_header;
struct SNG_file_header *findAudioChannelById(s32 arg0);
void updateAudioListenerPosFromPlayer(void);

#endif
