#ifndef MAIN_STRING_UTILS_H
#define MAIN_STRING_UTILS_H

#include "PR/ultratypes.h"

char *rs_strcpy(char *, char *);
char *rs_strncpy(char *, char *, s32);
char *rs_strcat(char *, char *);
u8  *rs_strncat(u8*, u8*, s32);
s32  rs_strcmp(char *, char *);
s32  rs_strncmp(char *, char *, s32);
u8   rs_tolower(u8);
void rs_memset(void *, u8, u32);

/* Definitions in main/string_utils.c. */
s32 rs_strcasecmp(char *left, char *right);
s32 rs_strncasecmp(u8 *arg0, u8 *arg1, s32 arg2);

#endif
