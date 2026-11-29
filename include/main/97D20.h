#ifndef MAIN_97D20_H
#define MAIN_97D20_H

#include "PR/ultratypes.h"

void resetSongSubsystemCounter(void);

/* Definitions in main/97D20.c. */
struct SNG_file_header;
struct SongStartOpts;
s32 parseSndFiles(u8 *arg0, u16 id, u8 *arg2, u8 *arg3, u8 *base);
s32 unloadLastSndFileGroup(void);
s32 returnZeroAudioStub(void);
s32 playSongById(u16 id, u16 songId, struct SNG_file_header *file, struct SongStartOpts *opts);
s32 playSongByIdLockCtl(u16 id, u16 songId, struct SNG_file_header *file, struct SongStartOpts *opts, u8 noLock);

#endif
