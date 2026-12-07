#ifndef MENU_MENU_VOICE_LINES_H
#define MENU_MENU_VOICE_LINES_H

#include "PR/ultratypes.h"

struct UnkVoiceLine;
u8   tickMultiPartVoiceLine(struct UnkVoiceLine *, f32);


struct UnkVoiceLine *mallocVoiceLineStruct(u16 *, f32, u8);
void setVoiceLineLoopFlag(u8 *arg0);

#endif
