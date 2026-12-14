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
struct partial_image_header;
void rs64_image_fix_partial(struct partial_image_header *img);
void *rs64_image_file_replace(void *file, unsigned int size, unsigned int *native_size);
void *rs64_image_single_replace(void *file);
void *rs64_hmt_load(const unsigned char *file, unsigned int size, unsigned short heap_flags);
void *rs64_hob_load(const unsigned char *file, unsigned int size, unsigned short heap_flags);

#endif
