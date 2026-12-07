#ifndef MAIN_AUDIO_LISTENER_SND_LOAD_H
#define MAIN_AUDIO_LISTENER_SND_LOAD_H

#include "PR/os.h"
#include "PR/ultratypes.h"

void loadSndFiles(void);
void initAudioListenerFromCamera(void);
s32  loadSongFileById(OSId, s32);
void teardownAudioListenerNode(void);
void silenceAndFreeSndData(void);
s32  pushSndGroup(s32 gid);
void freeLoadedSongFile(s32);

/* Definitions in main/audio_listener_snd_load.c. */
void updateAudioListenerVelocity(f32 frameTime);
struct SNG_file_header;
struct SNG_file_header *findLoadedSongFile(s32 songId);
void resetAudioListenerPosition(void);

#endif
