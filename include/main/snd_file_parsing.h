#ifndef MAIN_SND_FILE_PARSING_H
#define MAIN_SND_FILE_PARSING_H

#include "PR/ultratypes.h"

void dataInitStack(void);

/* Definitions in main/snd_file_parsing.c. */
struct SNG_file_header;
struct SongStartOpts;
s32 sndPushGroup(u8 *prjData, u16 gid, u8 *samples, u8 *sdir, u8 *pool);
s32 sndPopGroup(void);
s32 returnZeroAudioStub(void);
s32 sndSeqPlay(u16 gid, u16 sid, struct SNG_file_header *arrFile, struct SongStartOpts *para);
s32 seqPlaySong(u16 gid, u16 sid, struct SNG_file_header *arrFile, struct SongStartOpts *para, u8 irqCall);

#endif
