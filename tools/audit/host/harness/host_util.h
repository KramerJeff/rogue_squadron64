#ifndef HOST_UTIL_H
#define HOST_UTIL_H

void host_fatal(const char *what);
void host_note(const char *what, unsigned long a, unsigned long b);
unsigned char *host_read_file(const char *path, unsigned long *len);
void host_write_file(const char *path, const void *data, unsigned long len);
unsigned long host_rng(unsigned long *state);

extern unsigned long host_heap_live;
extern unsigned long host_heap_allocs;

#endif
