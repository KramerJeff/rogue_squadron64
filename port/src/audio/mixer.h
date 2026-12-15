#ifndef RS64_AUDIO_MIXER_H
#define RS64_AUDIO_MIXER_H

#include "PR/ultratypes.h"
#include <PR/sptask.h>

#define RS64_MIXER_DATA_SIZE 0x320
#define RS64_MIXER_DATA_ROM 0xA5A00

int rs64_mixer_run(const OSTask *task);
void rs64_mixer_set_data(const u8 *data);
void rs64_mixer_set_write_hook(void (*hook)(u32 addr, u32 size));
void rs64_mixer_install(void);

#endif
