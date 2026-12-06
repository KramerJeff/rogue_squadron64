#ifndef MAIN_SND_FILE_PARSING_H
#define MAIN_SND_FILE_PARSING_H

#include "PR/ultratypes.h"

void resetSongSubsystemCounter(void);

/* Definitions in main/snd_file_parsing.c. */
struct SNG_file_header;
struct SongStartOpts;
s32 parseSndFiles(u8 *arg0, u16 id, u8 *arg2, u8 *arg3, u8 *base);
s32 unloadLastSndFileGroup(void);
s32 returnZeroAudioStub(void);
s32 playSongById(u16 id, u16 songId, struct SNG_file_header *file, struct SongStartOpts *opts);
s32 playSongByIdLockCtl(u16 id, u16 songId, struct SNG_file_header *file, struct SongStartOpts *opts, u8 noLock);

#endif
