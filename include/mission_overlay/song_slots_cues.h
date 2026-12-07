#ifndef MISSION_SONG_SLOTS_CUES_H
#define MISSION_SONG_SLOTS_CUES_H

#include "PR/ultratypes.h"

u8   isMusicConditionMet(void);
u8   selectAndStageNextSong(void);
void chooseRequestedSong(void);
void updateMusicSwitches(f32);
void pushMusicZoneStack(void);
void popMusicZoneStack(void);
void preloadSceneReferencedSongs(void);
void resetMusicSubsystemState(u8);
s32  initLevelMusicBank(void);
void stopAllMusicWithFade(f32);
void startLevelBackgroundMusic(f32);
void triggerStageMusicForNamedDatItem(char*, s32);
void switchStageMusicForNamedDatItem(u8*, s32);
s32  stopMusicAndResetAudio(void);
s32  preloadSceneSongsWrapper(void);
s32  commitStagedSongAndPlay(void);

/* Definitions in mission_overlay/song_slots_cues.c. */
struct SongRequest;
void switchToPendingSong(void);
void applyQueuedLevelSong(s32 requestChange);
void stageSongFromRequestDescriptor(struct SongRequest *req);
s32 applyMusicZoneRequest(struct SongRequest *req);
void stageSoundCueRequestByIdAndParam(s32 groupId, s32 songId, s32 arg2, s32 arg3); /* arg2, arg3 unused */
void initSoundCueRequest(u32 cueType);
u8 getCurrentMusicVolume(void);
void func_mission_overlay_800EFD64(s32, s32); /* empty; arguments unused */
void func_mission_overlay_800EFD6C(s32); /* empty; argument unused */

#endif
