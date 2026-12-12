// The game's own C string helpers, comparing bytes as unsigned: rs_strcpy / rs_strncpy / rs_strcat / rs_strncat,
// rs_strcmp / rs_strncmp, the ASCII case-insensitive rs_strcasecmp / rs_strncasecmp / rs_tolower, and rs_memset.
#include "common.h"

#include "compiler/gcc/string.h"
#include "main/string_utils.h"

// Same operation as asciiToLower below, but rs_strcasecmp only matches with this u8-argument form.
static __inline__ u8 lowerChar(u8 c) {
    if ((u8)(c - 'A') < 26) {
        c += 0x20;
    }
    return c;
}

s32 rs_strcasecmp(char *left, char *right) {
    s32 leftLen;
    s32 rightLen;
    s32 checkLen;
    u8 *tempLeft;
    u8 *tempRight;

    leftLen = strlen(left);
    rightLen = strlen(right);
    if (rightLen < leftLen) {
        rightLen = leftLen;
    }
    tempLeft = (u8 *)left;
    checkLen = rightLen;
    tempRight = (u8 *)right;
    while (checkLen > 0) {
        if ((*tempLeft == 0) && (*tempRight == 0)) return 0;
        if (lowerChar(*tempLeft) > lowerChar(*tempRight)) return 1;
        if (lowerChar(*tempLeft) < lowerChar(*tempRight)) return -1;
        tempLeft++;
        tempRight++;
        checkLen--;
    }
    return 0;
}

char *rs_strcpy(char *dest, char *src) {
    u8 c;
    u8 *s = (u8 *)src;
    u8 *d = (u8 *)dest;

    do {
        c = *s++;
        *d++ = c;
    } while (c);
    return dest;
}

char *rs_strncpy(char *dest, char *src, s32 size) {
    u8 c;
    u8 *s = (u8 *)src;
    u8 *d = (u8 *)dest;
    u8 *out;

    while (size > 0) {
        out = d++;
        if (*s != 0) {
            c = *s++;
        } else {
            c = 0;
        }
        *out = c;
        size--;
    }
    return dest;
}

char *rs_strcat(char *dest, char *src) {
    u8 c;
    u8 *s = (u8 *)src;
    u8 *d = (u8 *)dest;

    while (*d != 0) {
        d++;
    }
    do {
        c = *s++;
        *d++ = c;
    } while (c);
    return dest;
}

// This function is broken, it doesn't actually count the number of bytes that have been copied
u8 *rs_strncat(u8 *dest, u8 *src, s32 size) {
    u8 *d = dest;

    while (*d != 0) {
        d++;
    }

    do {
        *d++ = *src;
    } while ((size > 0) && *src++);
    return dest;
}

s32 rs_strcmp(char *left, char *right) {
    s32 leftLen;
    s32 rightLen;
    s32 checkLen;
    u8 *tempLeft;
    u8 *tempRight;
    u32 leftChar;
    u32 rightChar;

    leftLen  = strlen(left);
    rightLen = strlen(right);
    if (rightLen < leftLen) { 
        rightLen = leftLen;
    }

    tempLeft = (u8 *)left;
    checkLen = rightLen;
    tempRight = (u8 *)right;
    while (checkLen > 0) {
        if ((*tempLeft == 0) && (*tempRight == 0)) break;
        leftChar = *tempLeft;
        rightChar = *tempRight;
        if (rightChar < leftChar) return 1;
        if (leftChar < rightChar) return -1;
        tempLeft++;
        tempRight++;
        checkLen--;
    }
    return 0;
}

s32 rs_strncmp(char *left, char *right, s32 count) {
    u32 unused0;
    u8 *tempLeft;
    u8 *tempRight;
    u32 leftChar;
    u32 rightChar;
    u8 unused1;
    u8 unused2;

    tempLeft = (u8 *)left;
    tempRight = (u8 *)right;
    while (count > 0) {
        if ((*tempLeft == 0) && (*tempRight == 0)) return 0;
        leftChar = *tempLeft;
        rightChar = *tempRight;
        if (rightChar < leftChar) return 1;
        if (leftChar < rightChar) return -1;
        tempLeft++;
        tempRight++;
        count--;
    }
    return 0;
}

static inline u8 asciiToLower(u32 c) {
    u32 r;

    if (c - 'A' < 26) {
        r = c + 0x20;
    } else {
        r = c;
    }
    return r;
}

s32 rs_strncasecmp(u8 *left, u8 *right, s32 count) {
    u32 leftLower;
    u16 leftLower16;

    for (; count > 0; count--) {
        if (*left == 0 && *right == 0) {
            return 0;
        }
        leftLower = asciiToLower(*left);
        if (leftLower > asciiToLower(*right)) {
            return 1;
        }
        leftLower16 = asciiToLower(*left);
        if (leftLower16 < asciiToLower(*right)) {
            return -1;
        }
        left++;
        right++;
    }
    return 0;
}

u8 rs_tolower(u8 c) {
    u8 diff;

    diff = c - 0x41;
    if (diff < 0x1A) {
        c = c + 0x20;
    } else {
        c = c;
    }
    return c;
}

void rs_memset(void *dest, u8 value, u32 size) {
    u8 *d = dest;
    u32 i;

    for (i = 0; i < size; i++) {
        d[i] = value;
    }
}

INCLUDE_ASM("asm/nonmatchings/main/string_utils", fake_func_80007908);
