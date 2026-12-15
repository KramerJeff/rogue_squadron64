#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hd_pack.h"

#define KTX2_HEADER_SIZE 80u
#define KTX2_LEVEL_SIZE 24u
#define ZIP_EOCD_SIG 0x06054B50u
#define ZIP_CD_SIG 0x02014B50u
#define ZIP_LFH_SIG 0x04034B50u

static const u8 ktx2_magic[12] = {0xAB, 'K', 'T', 'X', ' ', '2', '0', 0xBB, '\r', '\n', 0x1A, '\n'};

static u16 rd16(const u8 *p) {
    return (u16)p[0] | ((u16)p[1] << 8);
}

static u32 rd32(const u8 *p) {
    return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24);
}

static u64 rd64(const u8 *p) {
    return (u64)rd32(p) | ((u64)rd32(p + 4) << 32);
}

int rs64_ktx2_parse(const u8 *data, size_t size, Rs64Ktx2Info *info) {
    u32 depth;
    u32 layers;
    u32 faces;
    u32 supercomp;
    if (data == NULL || info == NULL || size < KTX2_HEADER_SIZE) {
        return 0;
    }
    if (memcmp(data, ktx2_magic, sizeof(ktx2_magic)) != 0) {
        return 0;
    }
    info->vk_format = rd32(data + 12);
    info->width = rd32(data + 20);
    info->height = rd32(data + 24);
    depth = rd32(data + 28);
    layers = rd32(data + 32);
    faces = rd32(data + 36);
    info->level_count = rd32(data + 40);
    supercomp = rd32(data + 44);
    if (info->width == 0 || info->height == 0 || depth != 0 || layers != 0 || faces != 1 || supercomp != 0) {
        return 0;
    }
    if (info->level_count == 0 || size < KTX2_HEADER_SIZE + (size_t)info->level_count * KTX2_LEVEL_SIZE) {
        return 0;
    }
    return 1;
}

int rs64_ktx2_level(const u8 *data, size_t size, const Rs64Ktx2Info *info, u32 level, Rs64Ktx2Level *out) {
    size_t idx_off;
    u64 off;
    u64 len;
    u64 ulen;
    u32 w;
    u32 h;

    if (data == NULL || info == NULL || out == NULL || level >= info->level_count) {
        return 0;
    }
    idx_off = KTX2_HEADER_SIZE + (size_t)level * KTX2_LEVEL_SIZE;
    off = rd64(data + idx_off);
    len = rd64(data + idx_off + 8);
    ulen = rd64(data + idx_off + 16);
    if (len != ulen || off > size || len > size - off) {
        return 0;
    }
    w = info->width >> level;
    h = info->height >> level;
    out->width = w > 0 ? w : 1;
    out->height = h > 0 ? h : 1;
    out->offset = off;
    out->length = len;
    return 1;
}

typedef struct {
    char *name;
    u64 local_header_off;
    u32 size;
} ZipFileEntry;

typedef struct {
    char *key;
    char *ktx2_path;
    u16 n64_w;
    u16 n64_h;
    int zip_index;
} PackEntry;

static struct {
    FILE *fp;
    ZipFileEntry *zip_files;
    u32 zip_count;
    PackEntry *entries;
    u32 entry_count;
} g_pack;

static int find_zip_file(const char *name) {
    u32 i;
    for (i = 0; i < g_pack.zip_count; i++) {
        if (strcmp(g_pack.zip_files[i].name, name) == 0) {
            return (int)i;
        }
    }
    return -1;
}

static int read_zip_entry_bytes(int zip_idx, u8 **out_buf, u32 *out_size) {
    const ZipFileEntry *ze;
    u8 lfh[30];
    u32 sig;
    u16 name_len;
    u16 extra_len;
    u64 data_off;
    u8 *buf;

    if (zip_idx < 0 || (u32)zip_idx >= g_pack.zip_count || g_pack.fp == NULL) {
        return 0;
    }
    ze = &g_pack.zip_files[zip_idx];
    if (fseek(g_pack.fp, (long)ze->local_header_off, SEEK_SET) != 0 || fread(lfh, 1, 30, g_pack.fp) != 30) {
        return 0;
    }
    sig = rd32(lfh);
    if (sig != ZIP_LFH_SIG) {
        return 0;
    }
    name_len = rd16(lfh + 26);
    extra_len = rd16(lfh + 28);
    data_off = ze->local_header_off + 30u + name_len + extra_len;
    buf = malloc(ze->size > 0 ? ze->size : 1);
    if (buf == NULL) {
        return 0;
    }
    if (ze->size > 0 && (fseek(g_pack.fp, (long)data_off, SEEK_SET) != 0 || fread(buf, 1, ze->size, g_pack.fp) != ze->size)) {
        free(buf);
        return 0;
    }
    *out_buf = buf;
    *out_size = ze->size;
    return 1;
}

static const char *skip_ws(const char *p, const char *end) {
    while (p < end && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) {
        p++;
    }
    return p;
}

static const char *parse_json_string(const char *p, const char *end, char **out) {
    const char *start;
    size_t len;
    char *s;

    p = skip_ws(p, end);
    if (p >= end || *p != '"') {
        return NULL;
    }
    p++;
    start = p;
    while (p < end && *p != '"') {
        if (*p == '\\' && p + 1 < end) {
            p += 2;
        } else {
            p++;
        }
    }
    if (p >= end) {
        return NULL;
    }
    len = (size_t)(p - start);
    s = malloc(len + 1);
    if (s == NULL) {
        return NULL;
    }
    memcpy(s, start, len);
    s[len] = '\0';
    *out = s;
    return p + 1;
}

static const char *skip_json_value(const char *p, const char *end) {
    int depth = 0;
    int in_str = 0;
    p = skip_ws(p, end);
    if (p >= end) {
        return NULL;
    }
    if (*p != '{' && *p != '[' && *p != '"') {
        while (p < end && *p != ',' && *p != '}' && *p != ']' && *p != ' ' && *p != '\n' && *p != '\r' && *p != '\t') {
            p++;
        }
        return p;
    }
    while (p < end) {
        char c = *p++;
        if (in_str) {
            if (c == '\\' && p < end) {
                p++;
            } else if (c == '"') {
                in_str = 0;
                if (depth == 0) {
                    return p;
                }
            }
        } else if (c == '"') {
            in_str = 1;
        } else if (c == '{' || c == '[') {
            depth++;
        } else if (c == '}' || c == ']') {
            depth--;
            if (depth <= 0) {
                return p;
            }
        }
    }
    return NULL;
}

static const char *parse_json_u16(const char *p, const char *end, u16 *out) {
    u32 v = 0;
    p = skip_ws(p, end);
    if (p >= end || *p < '0' || *p > '9') {
        return NULL;
    }
    while (p < end && *p >= '0' && *p <= '9') {
        v = v * 10u + (u32)(*p - '0');
        p++;
    }
    *out = (u16)v;
    return p;
}

static int parse_pack_json(const u8 *json, u32 size) {
    const char *p = (const char *)json;
    const char *end = p + size;
    u32 cap = 0;

    p = skip_ws(p, end);
    if (p >= end || *p != '{') {
        return 0;
    }
    p++;
    while (p < end) {
        char *top_key = NULL;
        p = skip_ws(p, end);
        if (p < end && *p == '}') {
            break;
        }
        p = parse_json_string(p, end, &top_key);
        if (p == NULL) {
            return 0;
        }
        p = skip_ws(p, end);
        if (p >= end || *p != ':') {
            free(top_key);
            return 0;
        }
        p++;
        if (strcmp(top_key, "entries") == 0) {
            free(top_key);
            p = skip_ws(p, end);
            if (p >= end || *p != '{') {
                return 0;
            }
            p++;
            while (p < end) {
                char *ekey = NULL;
                PackEntry pe;
                memset(&pe, 0, sizeof(pe));
                p = skip_ws(p, end);
                if (p < end && *p == '}') {
                    p++;
                    break;
                }
                p = parse_json_string(p, end, &ekey);
                if (p == NULL) {
                    return 0;
                }
                pe.key = ekey;
                p = skip_ws(p, end);
                if (p >= end || *p != ':') {
                    free(pe.key);
                    return 0;
                }
                p = skip_ws(p + 1, end);
                if (p >= end || *p != '{') {
                    free(pe.key);
                    return 0;
                }
                p++;
                while (p < end) {
                    char *fk = NULL;
                    p = skip_ws(p, end);
                    if (p < end && *p == '}') {
                        p++;
                        break;
                    }
                    p = parse_json_string(p, end, &fk);
                    if (p == NULL) {
                        free(pe.key);
                        free(pe.ktx2_path);
                        return 0;
                    }
                    p = skip_ws(p, end);
                    if (p >= end || *p != ':') {
                        free(fk);
                        free(pe.key);
                        free(pe.ktx2_path);
                        return 0;
                    }
                    p++;
                    if (strcmp(fk, "ktx2") == 0) {
                        p = parse_json_string(p, end, &pe.ktx2_path);
                    } else if (strcmp(fk, "n64_width") == 0) {
                        p = parse_json_u16(p, end, &pe.n64_w);
                    } else if (strcmp(fk, "n64_height") == 0) {
                        p = parse_json_u16(p, end, &pe.n64_h);
                    } else {
                        p = skip_json_value(p, end);
                    }
                    free(fk);
                    if (p == NULL) {
                        free(pe.key);
                        free(pe.ktx2_path);
                        return 0;
                    }
                    p = skip_ws(p, end);
                    if (p < end && *p == ',') {
                        p++;
                    }
                }
                if (pe.ktx2_path != NULL) {
                    pe.zip_index = find_zip_file(pe.ktx2_path);
                    if (pe.zip_index >= 0) {
                        if (g_pack.entry_count == cap) {
                            u32 ncap = cap ? cap * 2u : 256u;
                            PackEntry *grown = realloc(g_pack.entries, ncap * sizeof(*grown));
                            if (grown == NULL) {
                                free(pe.key);
                                free(pe.ktx2_path);
                                return 0;
                            }
                            g_pack.entries = grown;
                            cap = ncap;
                        }
                        g_pack.entries[g_pack.entry_count++] = pe;
                    } else {
                        free(pe.key);
                        free(pe.ktx2_path);
                    }
                } else {
                    free(pe.key);
                }
                p = skip_ws(p, end);
                if (p < end && *p == ',') {
                    p++;
                }
            }
        } else {
            free(top_key);
            p = skip_json_value(p, end);
            if (p == NULL) {
                return 0;
            }
        }
        p = skip_ws(p, end);
        if (p < end && *p == ',') {
            p++;
        }
    }
    return 1;
}

int rs64_hd_pack_open(const char *zip_path) {
    long file_len;
    size_t tail_len;
    u8 *tail;
    long eocd_off = -1;
    u16 cd_count;
    u32 cd_size;
    u32 cd_off;
    u8 *cd;
    u32 pos;
    u32 i;
    int json_idx;
    u8 *json_buf = NULL;
    u32 json_size = 0;

    rs64_hd_pack_close();
    if (zip_path == NULL) {
        return 0;
    }
    g_pack.fp = fopen(zip_path, "rb");
    if (g_pack.fp == NULL) {
        return 0;
    }
    if (fseek(g_pack.fp, 0, SEEK_END) != 0 || (file_len = ftell(g_pack.fp)) < 22) {
        rs64_hd_pack_close();
        return 0;
    }
    tail_len = (size_t)(file_len > 65558 ? 65558 : file_len);
    tail = malloc(tail_len);
    if (tail == NULL || fseek(g_pack.fp, file_len - (long)tail_len, SEEK_SET) != 0 ||
        fread(tail, 1, tail_len, g_pack.fp) != tail_len) {
        free(tail);
        rs64_hd_pack_close();
        return 0;
    }
    for (pos = (u32)(tail_len - 22); ; pos--) {
        if (rd32(tail + pos) == ZIP_EOCD_SIG) {
            eocd_off = (long)pos;
            break;
        }
        if (pos == 0) {
            break;
        }
    }
    if (eocd_off < 0) {
        free(tail);
        rs64_hd_pack_close();
        return 0;
    }
    cd_count = rd16(tail + eocd_off + 10);
    cd_size = rd32(tail + eocd_off + 12);
    cd_off = rd32(tail + eocd_off + 16);
    free(tail);
    if ((u64)cd_off + cd_size > (u64)file_len) {
        rs64_hd_pack_close();
        return 0;
    }
    cd = malloc(cd_size > 0 ? cd_size : 1);
    if (cd == NULL || fseek(g_pack.fp, (long)cd_off, SEEK_SET) != 0 || fread(cd, 1, cd_size, g_pack.fp) != cd_size) {
        free(cd);
        rs64_hd_pack_close();
        return 0;
    }
    g_pack.zip_files = calloc(cd_count > 0 ? cd_count : 1, sizeof(*g_pack.zip_files));
    if (g_pack.zip_files == NULL) {
        free(cd);
        rs64_hd_pack_close();
        return 0;
    }
    pos = 0;
    for (i = 0; i < cd_count && pos + 46 <= cd_size; i++) {
        u16 method = rd16(cd + pos + 10);
        u32 usize = rd32(cd + pos + 24);
        u16 nlen = rd16(cd + pos + 28);
        u16 xlen = rd16(cd + pos + 30);
        u16 clen = rd16(cd + pos + 32);
        u32 lhoff = rd32(cd + pos + 42);
        if (rd32(cd + pos) != ZIP_CD_SIG || pos + 46u + nlen + xlen + clen > cd_size) {
            break;
        }
        if (method == 0) {
            char *nm = malloc(nlen + 1);
            if (nm == NULL) {
                break;
            }
            memcpy(nm, cd + pos + 46, nlen);
            nm[nlen] = '\0';
            g_pack.zip_files[g_pack.zip_count].name = nm;
            g_pack.zip_files[g_pack.zip_count].local_header_off = lhoff;
            g_pack.zip_files[g_pack.zip_count].size = usize;
            g_pack.zip_count++;
        }
        pos += 46u + nlen + xlen + clen;
    }
    free(cd);

    json_idx = find_zip_file("pack.json");
    if (json_idx < 0 || !read_zip_entry_bytes(json_idx, &json_buf, &json_size) || !parse_pack_json(json_buf, json_size)) {
        free(json_buf);
        rs64_hd_pack_close();
        return 0;
    }
    free(json_buf);
    return 1;
}

void rs64_hd_pack_close(void) {
    u32 i;
    if (g_pack.fp != NULL) {
        fclose(g_pack.fp);
        g_pack.fp = NULL;
    }
    for (i = 0; i < g_pack.zip_count; i++) {
        free(g_pack.zip_files[i].name);
    }
    free(g_pack.zip_files);
    g_pack.zip_files = NULL;
    g_pack.zip_count = 0;
    for (i = 0; i < g_pack.entry_count; i++) {
        free(g_pack.entries[i].key);
        free(g_pack.entries[i].ktx2_path);
    }
    free(g_pack.entries);
    g_pack.entries = NULL;
    g_pack.entry_count = 0;
}

int rs64_hd_pack_is_open(void) {
    return g_pack.fp != NULL;
}

u32 rs64_hd_pack_entry_count(void) {
    return g_pack.entry_count;
}

int rs64_hd_pack_load(const char *key, u8 **out_ktx2, u32 *out_size, u16 *out_n64_w, u16 *out_n64_h) {
    u32 i;
    if (key == NULL || g_pack.fp == NULL || out_ktx2 == NULL || out_size == NULL) {
        return 0;
    }
    for (i = 0; i < g_pack.entry_count; i++) {
        if (strcmp(g_pack.entries[i].key, key) == 0) {
            if (!read_zip_entry_bytes(g_pack.entries[i].zip_index, out_ktx2, out_size)) {
                return 0;
            }
            if (out_n64_w != NULL) {
                *out_n64_w = g_pack.entries[i].n64_w;
            }
            if (out_n64_h != NULL) {
                *out_n64_h = g_pack.entries[i].n64_h;
            }
            return 1;
        }
    }
    return 0;
}
