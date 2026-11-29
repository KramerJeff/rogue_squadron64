#ifndef MENU_132FA0_H
#define MENU_132FA0_H

#include "PR/ultratypes.h"

struct UnkVoiceLine;
u8   tickMultiPartVoiceLine(struct UnkVoiceLine *, f32);


struct UnkVoiceLine *mallocVoiceLineStruct(u16 *, f32, u8);

#endif
