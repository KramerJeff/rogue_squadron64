#include "PR/ultratypes.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../src/assets/dat_load.h"

void *rs_malloc(u32 size, u16 flags) {
    return calloc(1, size);
}

static int failures;

static void check(int ok, const char *what) {
    if (!ok) {
        fprintf(stderr, "FAIL %s\n", what);
        failures++;
    }
}

static void put32(u8 *p, u32 v) {
    p[0] = v >> 24;
    p[1] = v >> 16;
    p[2] = v >> 8;
    p[3] = v;
}

static void put16(u8 *p, u16 v) {
    p[0] = v >> 8;
    p[1] = v;
}

static void putf(u8 *p, f32 f) {
    union { f32 f; u32 u; } v;
    v.f = f;
    put32(p, v.u);
}

static u32 rd32(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}

static u16 rd16(const u8 *p) {
    u16 v;
    memcpy(&v, p, 2);
    return v;
}

static f32 rdf(const u8 *p) {
    f32 v;
    memcpy(&v, p, 4);
    return v;
}

#define LIST0 0x48
#define ITEM0 0x50
#define ITEM0_SIZE 0x78
#define LIST3 (ITEM0 + ITEM0_SIZE)
#define ITEM3 (LIST3 + 4)
#define ITEM3_SIZE 0x40
#define LIST7 (ITEM3 + ITEM3_SIZE)
#define ITEM7 (LIST7 + 4)
#define ITEM7_SIZE 0x70
#define HASH (ITEM7 + ITEM7_SIZE)
#define BUCKET (HASH + 0x400)
#define FILE_SIZE (BUCKET + 0x18)

static void build(u8 *f) {
    memset(f, 0, FILE_SIZE);
    put32(f + 0x00, 1);
    put32(f + 0x04, LIST0);
    put32(f + 0x18, 1);
    put32(f + 0x1C, LIST3);
    put32(f + 0x38, 1);
    put32(f + 0x3C, LIST7);
    put32(f + 0x40, 0x418);
    put32(f + 0x44, HASH);
    put32(f + LIST0, ITEM0 - LIST0);
    put16(f + ITEM0, 0x26);
    f[ITEM0 + 2] = 0;
    f[ITEM0 + 3] = 1;
    put16(f + ITEM0 + 4, 0x1234);
    put16(f + ITEM0 + 6, 0x5678);
    put32(f + ITEM0 + 8, ITEM0_SIZE);
    put32(f + ITEM0 + 0xC, 0x60);
    putf(f + ITEM0 + 0x10, 1.5f);
    putf(f + ITEM0 + 0x18, -2.0f);
    put32(f + ITEM0 + 0x4C, 4);
    put32(f + ITEM0 + 0x5C, 0x6C);
    memcpy(f + ITEM0 + 0x60, "camera_01", 10);
    memcpy(f + ITEM0 + 0x6C, "mesh_ab", 8);
    put32(f + LIST3, ITEM3 - LIST3);
    put16(f + ITEM3, 3);
    put32(f + ITEM3 + 8, ITEM3_SIZE);
    put32(f + ITEM3 + 0xC, 0x30);
    put32(f + ITEM3 + 0x20, 0x38);
    memcpy(f + ITEM3 + 0x30, "path", 5);
    putf(f + ITEM3 + 0x38, 7.25f);
    putf(f + ITEM3 + 0x3C, 8.5f);
    put32(f + LIST7, ITEM7 - LIST7);
    put16(f + ITEM7, 0x18);
    put32(f + ITEM7 + 8, ITEM7_SIZE);
    putf(f + ITEM7 + 0x1C, 30.0f);
    put32(f + ITEM7 + 0x58, 0x60);
    memcpy(f + ITEM7 + 0x60, "a|ply", 6);
    put32(f + ITEM7 + 0x68, 0xAABBCCDD);
    put32(f + HASH + 4 * 0x2A, BUCKET - HASH);
    put32(f + BUCKET, 0);
    put32(f + BUCKET + 4, 0);
    put32(f + BUCKET + 8, 7);
    put32(f + BUCKET + 0xC, 0);
    put32(f + BUCKET + 0x10, 0xFFFFFFFF);
    put32(f + BUCKET + 0x14, 0xFFFFFFFF);
}

static void test_header(void) {
    u8 f[FILE_SIZE];
    build(f);
    check(rs64_dat_swap(f, FILE_SIZE) == 0, "swap ok");
    check(rd32(f) == 1 && rd32(f + 4) == LIST0 && rd32(f + 0x3C) == LIST7 && rd32(f + 0x44) == HASH, "header");
    check(rd32(f + LIST0) == ITEM0 - LIST0 && rd32(f + LIST7) == ITEM7 - LIST7, "offset lists");
}

static void test_item_header(void) {
    u8 f[FILE_SIZE];
    build(f);
    rs64_dat_swap(f, FILE_SIZE);
    check(rd16(f + ITEM0) == 0x26 && f[ITEM0 + 2] == 0 && f[ITEM0 + 3] == 1, "subtype and type bytes");
    check(rd16(f + ITEM0 + 4) == 0x1234 && rd16(f + ITEM0 + 6) == 0x5678, "item halves");
    check(rd32(f + ITEM0 + 8) == ITEM0_SIZE && rd32(f + ITEM0 + 0xC) == 0x60, "item size and name");
}

static void test_item_body(void) {
    u8 f[FILE_SIZE];
    build(f);
    rs64_dat_swap(f, FILE_SIZE);
    check(rdf(f + ITEM0 + 0x10) == 1.5f && rdf(f + ITEM0 + 0x18) == -2.0f, "position");
    check(rd32(f + ITEM0 + 0x4C) == 4 && rd32(f + ITEM0 + 0x5C) == 0x6C, "flags and mesh name");
    check(strcmp((char *)f + ITEM0 + 0x60, "camera_01") == 0, "name kept");
    check(strcmp((char *)f + ITEM0 + 0x6C, "mesh_ab") == 0, "mesh name kept");
}

static void test_data_after_strings(void) {
    u8 f[FILE_SIZE];
    build(f);
    rs64_dat_swap(f, FILE_SIZE);
    check(strcmp((char *)f + ITEM3 + 0x30, "path") == 0, "spline name kept");
    check(rd32(f + ITEM3 + 0x20) == 0x38, "spline offset");
    check(rdf(f + ITEM3 + 0x38) == 7.25f && rdf(f + ITEM3 + 0x3C) == 8.5f, "spline data");
    check(strcmp((char *)f + ITEM7 + 0x60, "a|ply") == 0, "trigger targets kept");
    check(rdf(f + ITEM7 + 0x1C) == 30.0f && rd32(f + ITEM7 + 0x68) == 0xAABBCCDD, "trigger data");
}

static void test_hash(void) {
    u8 f[FILE_SIZE];
    build(f);
    rs64_dat_swap(f, FILE_SIZE);
    check(rd32(f + HASH + 4 * 0x2A) == BUCKET - HASH && rd32(f + HASH) == 0, "hash list");
    check(rd32(f + BUCKET + 8) == 7 && rd32(f + BUCKET + 0x10) == 0xFFFFFFFF, "bucket entries");
}

static void test_bad_offset(void) {
    u8 f[FILE_SIZE];
    build(f);
    put32(f + 0x04, FILE_SIZE);
    check(rs64_dat_swap(f, FILE_SIZE) != 0, "list past the end");
    build(f);
    put32(f + LIST0, FILE_SIZE);
    check(rs64_dat_swap(f, FILE_SIZE) != 0, "item past the end");
    build(f);
    put32(f + ITEM0 + 8, FILE_SIZE);
    check(rs64_dat_swap(f, FILE_SIZE) != 0, "item size past the end");
    build(f);
    put32(f + BUCKET + 0x10, 0);
    put32(f + BUCKET + 0x14, 0);
    check(rs64_dat_swap(f, FILE_SIZE) != 0, "bucket without an end");
}

static void test_arena_string(void) {
    char src[] = "tie_fighter";
    char *copy = rs64_arena_string(src);
    check(copy != NULL && copy != src && strcmp(copy, "tie_fighter") == 0, "arena string");
    check(rs64_arena_string(NULL) == NULL, "arena string of NULL");
}

int main(void) {
    test_arena_string();
    test_header();
    test_item_header();
    test_item_body();
    test_data_after_strings();
    test_hash();
    test_bad_offset();
    return failures != 0;
}
