#ifndef RS64_NATIVE_H
#define RS64_NATIVE_H

#include <stdint.h>

unsigned char *rs64_rdram_base(void);
unsigned char *rs64_rdram_end(void);
void rs64_milestone(const char *name);
void rs64_os_idle(void);
void rs64_swap32(void *p, unsigned long nwords);
void rs64_swap16(void *p, unsigned long nhalves);
void rs64_swap_manifest_entries(void *entries, unsigned long count);

#endif
