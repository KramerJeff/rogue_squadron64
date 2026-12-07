#ifndef MAIN_SONG_SEQUENCER_H
#define MAIN_SONG_SEQUENCER_H

#include "sng.h"

s32  HandleNotes(void);
void seqStop(s32);
void seqKillAllInstances(void);
void seqInit(void);
u8   sndSeqGetValid(u32);
u8   sndSeqCrossFadeDone(s32 *);

/* Definitions in main/song_sequencer.c. */
struct SongCmd;
void stepSongPitchBendLanes(void);
void stepSongModulationLanes(void);
s32 handleTrackEvents(void);
void updateSongTempoTickRate(u32 time);
u16 sndSeqGetLoopCnt(u32 seqId);
void seqPause(s32 seqId);
void sndSeqPause(s32 seqId);
void sndSeqStop(s32 seqId);
s32 sndSeqLoop(u32 seqId, u8 on);
void seqSpeed(s32 seqId, u16 speed);
void sndSeqSpeed(s32 seqId, u16 speed);
void seqContinue(s32 seqId);
void sndSeqContinue(s32 seqId);
void seqMute(s32 seqId, s32 mask1, s32 mask2);
void sndSeqMute(s32 seqId, s32 mask1, s32 mask2);
void seqVolume(u8 volume, u16 time, s32 seqId, u8 mode);
void sndSeqVolume(u8 volume, u16 time, s32 seqId, u8 mode);
u8 sndSeqGetVolGroup(u32 seqId);
void sndSeqAssignVolGroup2Track(u32 seqId, u8 track, u8 vGroup);
void seqCrossFade(struct SongCmd *ci, s32 *newSeqId, s32 irqCall);
void sndSeqCrossFade(struct SongCmd *ci, s32 *newSeqId);
void seqHandle(void);

#endif
