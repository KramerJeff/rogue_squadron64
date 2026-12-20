#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "recomp_runtime.h"
#include "recomp_funcs.h"
#include "hob.h"
#include "../src/lit_faces.h"

#define TABLE_VRAM 0x800186E0u
#define TABLE_SIZE 0x34u
#define MASK_VRAM 0x80114300u
#define CACHE_VRAM 0x8011DC68u
#define MAT 0x80200000u
#define RCTX 0x80200010u
#define MESH 0x80200040u
#define LIGHTS 0x80201000u
#define VERTS 0x80202000u
#define NORMALS 0x80204000u
#define IDX 0x80208000u
#define NIDX 0x80208010u
#define COL 0x80208020u
#define DST 0x80208040u
#define SP 0x807F0000u
#define MAX_LIGHTS 5
#define NV 16
#define NN 0x410
#define FR_BIT 0x04000000u

u32 gLightCacheValidMask[0x20];
u8 D_main_bss_8011DC68[0xB000];

struct scene_light {
    u8 type;
    f32 color[3];
    f32 range;
    f32 viewPos[3];
    f32 viewDir[3];
    f32 viewRange;
};

struct scene {
    u32 flags;
    u32 meshFlags;
    f32 mat[3];
    u8 shininess;
    int count[2];
    struct scene_light lights[2][MAX_LIGHTS];
    f32 pos[NV][3];
    s16 spos[NV][3];
    u16 idx[4];
    u16 nidx[4];
    u8 col[4][4];
};

static f32 normals[NN][3];
static s16 snormals[NN][3];
static struct Rs64Light nlights[2][MAX_LIGHTS];

static f32 frand(f32 lo, f32 hi) {
    return lo + (hi - lo) * ((f32)rand() / (f32)RAND_MAX);
}

static void unit(f32 v[3], f32 scale) {
    f32 len;
    do {
        v[0] = frand(-1.0f, 1.0f);
        v[1] = frand(-1.0f, 1.0f);
        v[2] = frand(-1.0f, 1.0f);
        len = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    } while (len < 0.1f || len > 1.0f);
    v[0] = v[0] / len * scale;
    v[1] = v[1] / len * scale;
    v[2] = v[2] / len * scale;
}

static void make_normals(void) {
    int i, k;
    for (i = 0; i < NN; i++) {
        unit(normals[i], frand(0.3f, 0.99f));
        for (k = 0; k < 3; k++) {
            snormals[i][k] = (s16)(normals[i][k] * 256.0f);
        }
    }
}

static void write_normals_n64(void) {
    int i, k;
    for (i = 0; i < NN; i++) {
        for (k = 0; k < 3; k++) {
            rs64_recomp_storef(NORMALS + i * 12 + k * 4, normals[i][k]);
        }
    }
}

static void write_snormals_n64(void) {
    int i, k;
    for (i = 0; i < NN; i++) {
        for (k = 0; k < 3; k++) {
            rs64_recomp_store16(NORMALS + i * 8 + k * 2, (u16)snormals[i][k]);
        }
        rs64_recomp_store16(NORMALS + i * 8 + 6, 0);
    }
}

static void make_scene(struct scene *s) {
    static const u8 types[] = { 0, 1, 1, 2, 2, 2, 3, 9 };
    int l, i, k;
    s->flags = (rand() % 4 == 0 ? 0 : (rand() % 3 + 1) << 4) | (rand() % 2 ? 8 : 0) | (rand() % 2 ? 0x40 : 0);
    s->meshFlags = (u32)(rand() % 4) | (rand() % 2 ? 0x20 : 0);
    s->mat[0] = frand(0.0f, 1.5f);
    s->mat[1] = frand(0.0f, 1.5f);
    s->mat[2] = rand() % 2 ? 0.0f : frand(0.0f, 1.0f);
    s->shininess = rand() % 4 == 0 ? 0 : (u8)rand();
    for (l = 0; l < 2; l++) {
        s->count[l] = rand() % (MAX_LIGHTS + 1);
        for (i = 0; i < s->count[l]; i++) {
            struct scene_light *L = &s->lights[l][i];
            L->type = types[rand() % sizeof(types)];
            for (k = 0; k < 3; k++) {
                L->color[k] = frand(0.0f, 2.0f);
                L->viewPos[k] = frand(-40.0f, 40.0f);
            }
            unit(L->viewDir, 1.0f);
            L->range = rand() % 3 == 0 ? 0.0f : frand(1.0f, 100.0f);
            L->viewRange = frand(5.0f, 80.0f);
        }
    }
    for (i = 0; i < NV; i++) {
        for (k = 0; k < 3; k++) {
            s->pos[i][k] = frand(-30.0f, 30.0f);
            s->spos[i][k] = (s16)(s->pos[i][k] * 256.0f);
        }
    }
    for (i = 0; i < 4; i++) {
        s->idx[i] = (u16)(rand() % NV);
        s->nidx[i] = (u16)(rand() % 8 + (rand() % 3 == 0 ? 0x400 : 0));
        for (k = 0; k < 4; k++) {
            s->col[i][k] = (u8)rand();
        }
    }
}

static void write_n64(const struct scene *s) {
    int l, i, k;
    uint32_t addr = LIGHTS;
    uint32_t heads[2];
    for (k = 0; k < 3; k++) {
        rs64_recomp_storef(MAT + k * 4, s->mat[k]);
    }
    rs64_recomp_store32(MAT + 0xC, (uint32_t)s->shininess << 24 | 0x00ABCDEFu);
    for (l = 0; l < 2; l++) {
        heads[l] = s->count[l] ? addr : 0;
        for (i = 0; i < s->count[l]; i++, addr += 0x58) {
            const struct scene_light *L = &s->lights[l][i];
            rs64_recomp_store32(addr, i + 1 < s->count[l] ? addr + 0x58 : 0);
            rs64_recomp_store32(addr + 4, 0);
            rs64_recomp_store32(addr + 8, (uint32_t)L->type << 24 | 0x00777777u);
            for (k = 0; k < 3; k++) {
                rs64_recomp_storef(addr + 0x24 + k * 4, L->color[k]);
                rs64_recomp_storef(addr + 0x38 + k * 4, L->viewPos[k]);
                rs64_recomp_storef(addr + 0x44 + k * 4, L->viewDir[k]);
            }
            rs64_recomp_storef(addr + 0x30, L->range);
            rs64_recomp_storef(addr + 0x50, L->viewRange);
        }
    }
    rs64_recomp_store32(RCTX + 4, heads[0]);
    rs64_recomp_store32(MESH + 0xC, s->meshFlags);
    rs64_recomp_store32(MESH + 0x10, heads[1]);
    rs64_recomp_store32(MESH + 0x24, VERTS);
    rs64_recomp_store32(MESH + 0x28, NORMALS);
    for (i = 0; i < NV; i++) {
        for (k = 0; k < 3; k++) {
            if (s->meshFlags & 1) {
                rs64_recomp_storef(VERTS + i * 12 + k * 4, s->pos[i][k]);
            } else {
                rs64_recomp_store16(VERTS + i * 8 + k * 2, (u16)s->spos[i][k]);
            }
        }
    }
    for (i = 0; i < 4; i++) {
        rs64_recomp_store16(IDX + i * 2, s->idx[i]);
        rs64_recomp_store16(NIDX + i * 2, s->nidx[i]);
        for (k = 0; k < 4; k++) {
            rs64_recomp_store8(COL + i * 4 + k, s->col[i][k]);
        }
    }
    for (i = 0; i < 16; i++) {
        rs64_recomp_store8(DST + i, 0x5A);
    }
}

static void run_original(const struct scene *s, uint32_t *bad_restore) {
    recomp_context ctx;
    rs64_recomp_init(&ctx);
    ctx.status_reg = 0x20000000u;
    ctx.r29 = rs64_recomp_addr(SP);
    ctx.r4 = rs64_recomp_addr(DST);
    ctx.r5 = rs64_recomp_addr(IDX);
    ctx.r6 = rs64_recomp_addr(COL);
    ctx.r7 = rs64_recomp_addr(NIDX);
    rs64_recomp_store32(SP + 0x10, s->flags);
    rs64_recomp_store32(SP + 0x14, MAT);
    rs64_recomp_store32(SP + 0x18, RCTX);
    rs64_recomp_store32(SP + 0x1C, MESH);
    ctx.f20.u64 = 0x0102030405060708ull;
    ctx.f22.u64 = 0x1112131415161718ull;
    ctx.f24.u64 = 0x2122232425262728ull;
    ctx.f26.u64 = 0x3132333435363738ull;
    ctx.f28.u64 = 0x4142434445464748ull;
    ctx.f30.u64 = 0x5152535455565758ull;
    recomp_transformAndEmitFaceVertices(rs64_recomp_rdram, &ctx);
    if (ctx.status_reg != 0x20000000u || ctx.mips3_float_mode != 0 || ctx.f20.u64 != 0x0102030405060708ull ||
        ctx.f22.u64 != 0x1112131415161718ull || ctx.f24.u64 != 0x2122232425262728ull ||
        ctx.f26.u64 != 0x3132333435363738ull || ctx.f28.u64 != 0x4142434445464748ull ||
        ctx.f30.u64 != 0x5152535455565758ull || (uint32_t)ctx.r29 != SP) {
        (*bad_restore)++;
    }
}

static void run_native(const struct scene *s, u8 dst[16]) {
    static f32 pos[NV][3];
    static struct vertex spos[NV];
    static struct vertex snrm[NN];
    struct Rs64LitMaterial mat;
    struct Rs64LitRenderCtx rctx;
    struct meshdef1 mesh;
    struct Rs64Light *heads[2];
    u8 col[16];
    int l, i, k;
    memset(&mat, 0xEE, sizeof(mat));
    mat.ambient = s->mat[0];
    mat.diffuse = s->mat[1];
    mat.specular = s->mat[2];
    mat.shininess = s->shininess;
    for (l = 0; l < 2; l++) {
        heads[l] = s->count[l] ? &nlights[l][0] : NULL;
        for (i = 0; i < s->count[l]; i++) {
            const struct scene_light *L = &s->lights[l][i];
            struct Rs64Light *n = &nlights[l][i];
            memset(n, 0xCC, sizeof(*n));
            n->next = i + 1 < s->count[l] ? &nlights[l][i + 1] : NULL;
            n->prev = NULL;
            n->type = L->type;
            for (k = 0; k < 3; k++) {
                n->color[k] = L->color[k];
                n->viewPos[k] = L->viewPos[k];
                n->viewDir[k] = L->viewDir[k];
            }
            n->range = L->range;
            n->viewRange = L->viewRange;
        }
    }
    rctx.pad00 = NULL;
    rctx.lights = heads[0];
    memset(&mesh, 0, sizeof(mesh));
    mesh.flags = s->meshFlags;
    mesh.unk10 = (uintptr_t)heads[1];
    for (i = 0; i < NV; i++) {
        for (k = 0; k < 3; k++) {
            pos[i][k] = s->pos[i][k];
        }
        spos[i].x = s->spos[i][0];
        spos[i].y = s->spos[i][1];
        spos[i].z = s->spos[i][2];
        spos[i].pad = 0;
    }
    for (i = 0; i < NN; i++) {
        snrm[i].x = snormals[i][0];
        snrm[i].y = snormals[i][1];
        snrm[i].z = snormals[i][2];
        snrm[i].pad = 0;
    }
    mesh.vertex_pointers[0] = (s->meshFlags & 1) ? (struct vertex *)pos : spos;
    mesh.vertex_pointers[1] = (s->meshFlags & 2) ? (struct vertex *)normals : snrm;
    memcpy(col, s->col, 16);
    memset(dst, 0x5A, 16);
    transformAndEmitFaceVertices((u32 *)dst, (u16 *)s->idx, (u32 *)col, (void *)s->nidx, s->flags, &mat,
                                 (intptr_t)&rctx, &mesh);
}

int main(void) {
    static struct scene s;
    unsigned char table[TABLE_SIZE];
    u8 dst[16] __attribute__((aligned(4)));
    int it, i, k, calls = 0, byte_checks = 0, bad_bytes = 0, cache_checks = 0, bad_cache = 0, first = 1;
    int lit_bytes = 0, hits = 0;
    uint32_t bad_restore = 0;
    srand(4242);
    if (rs64_recomp_rom_words(TABLE_VRAM, TABLE_SIZE, table) != 0) {
        printf("SKIP: cannot read %s\n", RS64_TYLER_ROM);
        return 77;
    }
    make_normals();
    for (it = 0; it < 20000; it++) {
        if (it % 2000 == 0) {
            make_normals();
        }
        make_scene(&s);
        if (s.meshFlags & 2) {
            write_normals_n64();
        } else {
            write_snormals_n64();
        }
        if (rand() % 4 == 0) {
            memset(gLightCacheValidMask, 0, sizeof(gLightCacheValidMask));
            for (i = 0; i < 0x20; i++) {
                rs64_recomp_store32(MASK_VRAM + i * 4, 0);
            }
        }
        {
            u32 before = 0;
            for (i = 0; i < 4; i++) {
                u32 slot = s.nidx[i] & 0x3FF;
                before += (gLightCacheValidMask[slot >> 5] >> (slot & 31)) & 1;
            }
            hits += before != 0;
        }
        write_n64(&s);
        run_original(&s, &bad_restore);
        run_native(&s, dst);
        calls++;
        for (i = 0; i < 16; i++) {
            u8 want = rs64_recomp_load8(DST + i);
            byte_checks++;
            lit_bytes += want != 0x5A;
            if (want != dst[i]) {
                bad_bytes++;
                if (first) {
                    first = 0;
                    fprintf(stderr, "first mismatch: call %d flags 0x%X mesh 0x%X byte %d want 0x%02X got 0x%02X\n", it,
                            s.flags, s.meshFlags, i, want, dst[i]);
                }
            }
        }
        for (i = 0; i < 0x20; i++) {
            cache_checks++;
            if (rs64_recomp_load32(MASK_VRAM + i * 4) != gLightCacheValidMask[i]) {
                bad_cache++;
            }
        }
        for (i = 0; i < 4; i++) {
            u32 slot = s.nidx[i] & 0x3FF;
            u8 *e = D_main_bss_8011DC68 + slot * RS64_LIGHT_CACHE_ENTRY_SIZE;
            u16 key;
            for (k = 0; k < 10; k++) {
                u32 w;
                memcpy(&w, e + k * 4, 4);
                cache_checks++;
                if (w != rs64_recomp_load32(CACHE_VRAM + slot * RS64_LIGHT_CACHE_ENTRY_SIZE + k * 4)) {
                    bad_cache++;
                    if (first) {
                        first = 0;
                        fprintf(stderr, "first cache mismatch: call %d slot %u word %d want 0x%08X got 0x%08X\n", it,
                                slot, k,
                                rs64_recomp_load32(CACHE_VRAM + slot * RS64_LIGHT_CACHE_ENTRY_SIZE + k * 4), w);
                    }
                }
            }
            memcpy(&key, e + 0x28, 2);
            cache_checks++;
            if (key != rs64_recomp_load16(CACHE_VRAM + slot * RS64_LIGHT_CACHE_ENTRY_SIZE + 0x28)) {
                bad_cache++;
            }
        }
    }
    printf("transformAndEmitFaceVertices: %d calls, %d bytes compared (%d written), %d differ; %d cache words "
           "compared, %d differ; %d calls met a valid cache slot; %d bad restores\n",
           calls, byte_checks, lit_bytes, bad_bytes, cache_checks, bad_cache, hits, bad_restore);
    if (bad_restore != 0) {
        fprintf(stderr, "FAIL the original did not restore FR, the stack and the saved registers\n");
        return 1;
    }
    if (bad_bytes != 0 || bad_cache != 0) {
        fprintf(stderr, "FAIL transformAndEmitFaceVertices differs from the original\n");
        return 1;
    }
    return 0;
}
