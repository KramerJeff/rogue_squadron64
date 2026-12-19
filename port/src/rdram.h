#ifndef RS64_RDRAM_H
#define RS64_RDRAM_H

#include "PR/ultratypes.h"

u8 *rs64_rdram_base(void);
u8 *rs64_rdram_end(void);
int rs64_rdram_try_map(void);
void *rs64_low_alloc(unsigned int size);
void rs64_guard_low_memory(void);
void rs64_install_crash_handler(void);
void rs64_stop_core_dumps(void);
int rs64_range_aliases(unsigned long long lo, unsigned long long hi);

#endif
