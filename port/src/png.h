#ifndef RS64_PNG_H
#define RS64_PNG_H

#include <PR/ultratypes.h>

int rs64_png_write(const char *path, const u8 *rgba, int width, int height);
int rs64_png_read(const char *path, u8 **rgba, int *width, int *height);

#endif
