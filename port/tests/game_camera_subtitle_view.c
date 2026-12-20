#include "main/voice_subtitles.c"

#include <stddef.h>

void rs64t_camera_subtitle_view(size_t *o) {
    o[0] = offsetof(struct subtitle_owner, head);
    o[1] = offsetof(struct subtitle_owner, viewWidth);
    o[2] = offsetof(struct subtitle_owner, viewHeight);
}
