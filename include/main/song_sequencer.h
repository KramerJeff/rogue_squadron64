#ifndef MAIN_SONG_SEQUENCER_H
#define MAIN_SONG_SEQUENCER_H

#include "sng.h"

s32  tickScheduledSongEvents(void);
void tickSongSequence(s32);
void tickActiveSongs(void);
void initSongSequencerPools(void);
u8   isSongHandleActive(u32);
u8   isSongHandleFree(s32 *);

/* Definitions in main/song_sequencer.c. */
struct SongCmd;
void stepSongPitchBendLanes(void);
void stepSongModulationLanes(void);
s32 advanceSongRegion(void);
void updateSongTempoTickRate(u32 arg0);
u16 getSongParamByHandle(u32 arg0);
void stopSongByHandle(s32 arg0);
void stopSongByHandleLocked(s32 arg0);
void tickSongSequenceLocked(s32 arg0);
s32 setSongPauseStateByHandle(u32 arg0, u8 arg1);
void applySongU16ParamCmd(s32 arg0, u16 arg1);
void applySongU16ParamCmdLocked(s32 arg0, u16 arg1);
void quiesceSongSlotCmd(s32 arg0);
void quiesceSongSlotCmdLocked(s32 arg0);
void setSongParamPairCmd(s32 arg0, s32 arg1, s32 arg2);
void setSongParamPairCmdLocked(s32 arg0, s32 arg1, s32 arg2);
void queueAudioVoiceCmdLocked(u8 arg0, u16 arg1, s32 arg2, u8 arg3);
void queueAudioVoiceCmd(u8 arg0, u16 arg1, s32 arg2, u8 arg3);
u8 getSongStateByteByHandle(u32 arg0);
void setSongChannelParamByHandle(u32 arg0, u8 arg1, u8 arg2);
void processSongByHandle(struct SongCmd *cmd, s32 *out, s32 arg2);
void playSongIfMusyXActive(struct SongCmd *cmd, s32 *out);
void tickAllActiveSongs(void);

#endif
