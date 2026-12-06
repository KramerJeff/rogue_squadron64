#ifndef MISSION_SONG_SLOTS_CUES_H
#define MISSION_SONG_SLOTS_CUES_H

#include "PR/ultratypes.h"

u8   shouldSwitchToPendingSong(void);
u8   selectAndStageNextSong(void);
void processPendingSoundCueRequest(void);
void tickSongFadeTimer(f32);
void pushActiveSoundDescriptor(void);
void popActiveSoundDescriptor(void);
void preloadSceneReferencedSongs(void);
void resetMusicSubsystemState(u8);
s32  initLevelMusicBank(void);
void stopAllMusicWithFade(f32);
void startLevelBackgroundMusic(f32);
void triggerStageMusicForNamedDatItem(char*, s32);
void triggerStageAmbientForNamedDatItem(u8*, s32);
s32  stopMusicAndResetAudio(void);
s32  preloadSceneSongsWrapper(void);
s32  commitStagedSongAndPlay(void);

/* Definitions in mission_overlay/song_slots_cues.c. */
struct SongRequest;
void tickActiveSongSlots(void);
void stopSongAndRebuildActiveCueList(s32 arg0);
void stageSongFromRequestDescriptor(struct SongRequest *req);
s32 tickObjectSoundCueState(struct SongRequest *obj);
void stageSoundCueRequestByIdAndParam(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* arg2, arg3 unused */
void initSoundCueRequest(u32 arg0);
u8 getSoundCueSubsystemFlag(void);
void func_mission_overlay_800EFD64(s32, s32); /* empty; arguments unused */
void func_mission_overlay_800EFD6C(s32); /* empty; argument unused */

#endif
