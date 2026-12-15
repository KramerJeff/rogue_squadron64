#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "capture.h"

extern void (*rs64_audio_task_hook)(OSTask *task);

typedef struct CaptureField {
    u16 offset;
    u8 width;
} CaptureField;

#define SOURCE_WIDTH 9

static const CaptureField header_fields[] = {{0x00, 2}, {0x02, 2}, {0x04, 4}, {0x08, 4}, {0x0C, 4}};

static const CaptureField record_fields[] = {
    {0x00, 4}, {0x04, 4}, {0x08, 4}, {0x0C, 4}, {0x10, 4}, {0x14, 4}, {0x18, 4}, {0x1C, 4},
    {0x20, 2}, {0x22, 2}, {0x24, 4}, {0x28, 4}, {0x2C, 2}, {0x2E, 2}, {0x30, 4}, {0x34, 4},
    {0x38, 2}, {0x3A, 2}, {0x3C, 1}, {0x3D, 1}, {0x3E, 1}, {0x3F, 1}, {0x40, SOURCE_WIDTH}, {0x44, 4},
    {0x48, 2}, {0x4A, 2}, {0x4C, 2}, {0x4E, 2},
};

static const CaptureField echo_fields[] = {
    {0x00, 4}, {0x04, 4}, {0x08, 2}, {0x0A, 2}, {0x0C, 4}, {0x10, 4}, {0x14, 4}, {0x18, 4},
    {0x1C, 4}, {0x20, 4}, {0x24, 4}, {0x28, 4}, {0x2C, 2}, {0x2E, 2}, {0x30, 2}, {0x32, 2},
    {0x34, 2}, {0x36, 2}, {0x38, 2}, {0x3A, 2}, {0x3C, 2}, {0x3E, 2}, {0x40, 2}, {0x42, 2},
    {0x44, 2}, {0x46, 2},
};

#define COUNT(a) (sizeof(a) / sizeof((a)[0]))
#define BLOCK_SIZE 0xA10
#define BLOCK_HEADER 0x10
#define RECORD_SIZE 0x50
#define RECORDS 32
#define ECHO_SIZE 0x48

static RS64CaptureLister capture_lister;
static void (*capture_previous)(OSTask *task);
static char capture_dir[512];
static u32 capture_index;

void rs64_capture_add(RS64CaptureList *list, const void *data, u32 size, u32 kind) {
    RS64CaptureRegion *r;
    if (list->count >= RS64_CAPTURE_MAX_REGIONS || data == NULL || size == 0) {
        return;
    }
    r = &list->regions[list->count++];
    r->data = data;
    r->size = size;
    r->kind = kind;
}

static void put_be(u8 *dst, const u8 *src, u32 width) {
    u32 v32;
    u16 v16;
    if (width == 4) {
        memcpy(&v32, src, 4);
        dst[0] = (u8)(v32 >> 24);
        dst[1] = (u8)(v32 >> 16);
        dst[2] = (u8)(v32 >> 8);
        dst[3] = (u8)v32;
    } else if (width == 2) {
        memcpy(&v16, src, 2);
        dst[0] = (u8)(v16 >> 8);
        dst[1] = (u8)v16;
    } else {
        dst[0] = src[0];
    }
}

static void convert_fields(u8 *dst, const u8 *src, u32 size, const CaptureField *fields, u32 count) {
    u32 i;
    for (i = 0; i < count; i++) {
        const CaptureField *f = &fields[i];
        if (f->width == SOURCE_WIDTH) {
            if (f->offset + 4u > size) {
                continue;
            }
            if (src[0x3C] != 0) {
                put_be(dst + f->offset, src + f->offset, 4);
            } else {
                put_be(dst + f->offset, src + f->offset, 2);
                put_be(dst + f->offset + 2, src + f->offset + 2, 2);
            }
        } else if (f->offset + (u32)f->width <= size) {
            put_be(dst + f->offset, src + f->offset, f->width);
        }
    }
}

static void convert_halves(u8 *dst, const u8 *src, u32 size) {
    u32 i;
    for (i = 0; i + 2 <= size; i += 2) {
        put_be(dst + i, src + i, 2);
    }
    if (size & 1) {
        dst[size - 1] = src[size - 1];
    }
}

static void convert_blocks(u8 *dst, const u8 *src, u32 size) {
    u32 at;
    for (at = 0; at < size; at += BLOCK_SIZE) {
        u32 left = size - at < BLOCK_SIZE ? size - at : BLOCK_SIZE;
        u32 r;
        convert_fields(dst + at, src + at, left, header_fields, COUNT(header_fields));
        for (r = 0; r < RECORDS; r++) {
            u32 off = BLOCK_HEADER + r * RECORD_SIZE;
            if (off >= left) {
                break;
            }
            convert_fields(dst + at + off, src + at + off, left - off, record_fields, COUNT(record_fields));
        }
    }
}

static u8 *convert(const RS64CaptureRegion *r) {
    u8 *out = malloc(r->size);
    const u8 *src = r->data;
    if (out == NULL) {
        return NULL;
    }
    memcpy(out, src, r->size);
    switch (r->kind) {
    case RS64_CAPTURE_U16:
    case RS64_CAPTURE_S16:
        convert_halves(out, src, r->size);
        break;
    case RS64_CAPTURE_TASK_BLOCKS:
        convert_blocks(out, src, r->size);
        break;
    case RS64_CAPTURE_ECHO:
        convert_fields(out, src, r->size < ECHO_SIZE ? r->size : ECHO_SIZE, echo_fields, COUNT(echo_fields));
        break;
    }
    return out;
}

static void put_u32(u8 *dst, u32 v) {
    dst[0] = (u8)(v >> 24);
    dst[1] = (u8)(v >> 16);
    dst[2] = (u8)(v >> 8);
    dst[3] = (u8)v;
}

static u32 addr32(const void *p) {
    return (u32)(uintptr_t)p;
}

static u8 *capture_image(const OSTask *task, const RS64CaptureList *list, size_t *size) {
    u32 fields[16];
    size_t total = 8 + 16 * 4 + 4;
    size_t at;
    u8 *out;
    u32 i;
    for (i = 0; i < list->count; i++) {
        total += 8 + list->regions[i].size;
    }
    out = malloc(total);
    if (out == NULL) {
        return NULL;
    }
    fields[0] = task->t.type;
    fields[1] = task->t.flags;
    fields[2] = addr32(task->t.ucode_boot);
    fields[3] = task->t.ucode_boot_size;
    fields[4] = addr32(task->t.ucode);
    fields[5] = task->t.ucode_size;
    fields[6] = addr32(task->t.ucode_data);
    fields[7] = task->t.ucode_data_size;
    fields[8] = addr32(task->t.dram_stack);
    fields[9] = task->t.dram_stack_size;
    fields[10] = addr32(task->t.output_buff);
    fields[11] = addr32(task->t.output_buff_size);
    fields[12] = addr32(task->t.data_ptr);
    fields[13] = task->t.data_size;
    fields[14] = addr32(task->t.yield_data_ptr);
    fields[15] = task->t.yield_data_size;
    memcpy(out, "RS64AUD1", 8);
    at = 8;
    for (i = 0; i < 16; i++) {
        put_u32(out + at, fields[i]);
        at += 4;
    }
    put_u32(out + at, list->count);
    at += 4;
    for (i = 0; i < list->count; i++) {
        const RS64CaptureRegion *r = &list->regions[i];
        u8 *bytes = convert(r);
        if (bytes == NULL) {
            free(out);
            return NULL;
        }
        put_u32(out + at, addr32(r->data));
        put_u32(out + at + 4, r->size);
        memcpy(out + at + 8, bytes, r->size);
        at += 8 + r->size;
        free(bytes);
    }
    *size = total;
    return out;
}

static int write_file(const char *path, const u8 *bytes, size_t size) {
    FILE *f = fopen(path, "wb");
    int err = 0;
    if (f == NULL) {
        return -1;
    }
    if (fwrite(bytes, 1, size, f) != size) {
        err = -1;
    }
    if (fclose(f) != 0) {
        err = -1;
    }
    return err;
}

int rs64_capture_write(const char *path, const OSTask *task, const RS64CaptureList *list) {
    size_t size = 0;
    u8 *bytes = capture_image(task, list, &size);
    int err;
    if (bytes == NULL) {
        return -1;
    }
    err = write_file(path, bytes, size);
    free(bytes);
    return err;
}

typedef struct PendingFile {
    struct PendingFile *next;
    u32 index;
    size_t size;
    u8 *bytes;
} PendingFile;

static pthread_mutex_t pending_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t pending_cond = PTHREAD_COND_INITIALIZER;
static PendingFile *pending_head;
static PendingFile *pending_tail;
static int writer_busy;
static int writer_started;

static void *writer_main(void *arg) {
    char path[600];
    for (;;) {
        PendingFile *p;
        pthread_mutex_lock(&pending_lock);
        while (pending_head == NULL) {
            writer_busy = 0;
            pthread_cond_broadcast(&pending_cond);
            pthread_cond_wait(&pending_cond, &pending_lock);
        }
        p = pending_head;
        pending_head = p->next;
        if (pending_head == NULL) {
            pending_tail = NULL;
        }
        writer_busy = 1;
        pthread_mutex_unlock(&pending_lock);
        snprintf(path, sizeof(path), "%s/task_%05u.bin", capture_dir, p->index);
        if (write_file(path, p->bytes, p->size) != 0) {
            fprintf(stderr, "audio capture: cannot write %s\n", path);
        }
        free(p->bytes);
        free(p);
    }
    return NULL;
}

static void start_writer(void) {
    pthread_t t;
    if (writer_started) {
        return;
    }
    if (pthread_create(&t, NULL, writer_main, NULL) == 0) {
        pthread_detach(t);
        writer_started = 1;
    }
}

void rs64_audio_capture_flush(void) {
    pthread_mutex_lock(&pending_lock);
    while (writer_started && (pending_head != NULL || writer_busy)) {
        pthread_cond_wait(&pending_cond, &pending_lock);
    }
    pthread_mutex_unlock(&pending_lock);
}

static void capture_hook(OSTask *task) {
    RS64CaptureList list;
    PendingFile *p = malloc(sizeof(PendingFile));
    list.count = 0;
    capture_lister(task, &list);
    if (p != NULL) {
        p->next = NULL;
        p->index = capture_index;
        p->bytes = capture_image(task, &list, &p->size);
    }
    if (p == NULL || p->bytes == NULL) {
        fprintf(stderr, "audio capture: out of memory at task %u\n", capture_index);
        free(p);
    } else {
        pthread_mutex_lock(&pending_lock);
        if (pending_tail != NULL) {
            pending_tail->next = p;
        } else {
            pending_head = p;
        }
        pending_tail = p;
        writer_busy = 1;
        pthread_cond_broadcast(&pending_cond);
        pthread_mutex_unlock(&pending_lock);
    }
    capture_index++;
    if (capture_previous != NULL) {
        capture_previous(task);
    }
}

void rs64_audio_capture_install(RS64CaptureLister lister) {
    const char *dir = getenv("RS64_AUDIO_CAPTURE");
    if (dir == NULL || dir[0] == '\0' || rs64_audio_task_hook == capture_hook) {
        return;
    }
    snprintf(capture_dir, sizeof(capture_dir), "%s", dir);
    mkdir(capture_dir, 0777);
    capture_lister = lister;
    capture_index = 0;
    capture_previous = rs64_audio_task_hook;
    rs64_audio_task_hook = capture_hook;
    start_writer();
    atexit(rs64_audio_capture_flush);
}
