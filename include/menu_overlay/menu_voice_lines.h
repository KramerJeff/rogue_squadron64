#ifndef MENU_MENU_VOICE_LINES_H
#define MENU_MENU_VOICE_LINES_H

#include "PR/ultratypes.h"

struct VoiceLineSequence;
u8   tickMultiPartVoiceLine(struct VoiceLineSequence *, f32);


struct VoiceLineSequence *mallocVoiceLineStruct(u16 *, f32, u8);
void requestVoiceLineFadeOut(struct VoiceLineSequence *line);

#endif
