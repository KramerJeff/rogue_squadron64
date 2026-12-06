#ifndef MAIN_STRING_UTILS_H
#define MAIN_STRING_UTILS_H

#include "PR/ultratypes.h"

u8  *rs_strcpy(u8*, u8*);
u8  *rs_strncpy(u8*, u8*, s32);
u8  *rs_strcat(u8*, u8*);
u8  *rs_strncat(u8*, u8*, s32);
s32  rs_strcmp(u8*, u8*);
s32  rs_strncmp(u8*left, u8*, s32);
u8   rs_tolower(u8);
void rs_memset(u8*, u8, u32);

/* Definitions in main/string_utils.c. */
s32 rs_strcasecmp(u8 *left, u8 *right);
s32 rs_strncasecmp(u8 *arg0, u8 *arg1, s32 arg2);

#endif
