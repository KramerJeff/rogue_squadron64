#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include <PR/ultratypes.h>
#include <PR/mbi.h>

#include "rs64_native.h"
#include "../src/gfx/gfx.h"
#include "../src/gfx/hd_pack.h"

static int failures;

static void check(int ok, const char *what) {
    if (!ok) {
        fprintf(stderr, "FAIL %s\n", what);
        failures++;
    }
}

static void wr16(u8 *p, u16 v) {
    p[0] = (u8)v;
    p[1] = (u8)(v >> 8);
}

static void wr32(u8 *p, u32 v) {
    p[0] = (u8)v;
    p[1] = (u8)(v >> 8);
    p[2] = (u8)(v >> 16);
    p[3] = (u8)(v >> 24);
}

static void wr64(u8 *p, u64 v) {
    wr32(p, (u32)v);
    wr32(p + 4, (u32)(v >> 32));
}

typedef struct {
    char name[128];
    u8 *data;
    u32 size;
    u32 lfh_off;
} MemZipEntry;

static int write_zip_stored(const char *path, MemZipEntry *entries, int count) {
    FILE *fp = fopen(path, "wb");
    u8 *cd = malloc((size_t)count * 256);
    u32 cd_pos = 0;
    u32 off = 0;
    int i;
    u8 eocd[22];

    if (fp == NULL || cd == NULL) {
        free(cd);
        if (fp != NULL) {
            fclose(fp);
        }
        return 0;
    }
    for (i = 0; i < count; i++) {
        u8 lfh[30];
        u16 nlen = (u16)strlen(entries[i].name);
        entries[i].lfh_off = off;
        memset(lfh, 0, sizeof(lfh));
        wr32(lfh, 0x04034B50u);
        wr16(lfh + 4, 20);
        wr32(lfh + 18, entries[i].size);
        wr32(lfh + 22, entries[i].size);
        wr16(lfh + 26, nlen);
        fwrite(lfh, 1, 30, fp);
        fwrite(entries[i].name, 1, nlen, fp);
        fwrite(entries[i].data, 1, entries[i].size, fp);
        off += 30u + nlen + entries[i].size;

        memset(cd + cd_pos, 0, 46);
        wr32(cd + cd_pos, 0x02014B50u);
        wr16(cd + cd_pos + 4, 20);
        wr16(cd + cd_pos + 6, 20);
        wr32(cd + cd_pos + 20, entries[i].size);
        wr32(cd + cd_pos + 24, entries[i].size);
        wr16(cd + cd_pos + 28, nlen);
        wr32(cd + cd_pos + 42, entries[i].lfh_off);
        memcpy(cd + cd_pos + 46, entries[i].name, nlen);
        cd_pos += 46u + nlen;
    }
    fwrite(cd, 1, cd_pos, fp);
    memset(eocd, 0, sizeof(eocd));
    wr32(eocd, 0x06054B50u);
    wr16(eocd + 8, (u16)count);
    wr16(eocd + 10, (u16)count);
    wr32(eocd + 12, cd_pos);
    wr32(eocd + 16, off);
    fwrite(eocd, 1, 22, fp);
    free(cd);
    fclose(fp);
    return 1;
}

static u8 *make_test_ktx2(u32 w, u32 h, u32 *out_size) {
    static const u8 magic[12] = {0xAB, 'K', 'T', 'X', ' ', '2', '0', 0xBB, '\r', '\n', 0x1A, '\n'};
    u32 body_off = 80 + 24 + 4;
    u32 body_len = w * h * 4;
    u8 *ktx = calloc(1, body_off + body_len);

    memcpy(ktx, magic, 12);
    wr32(ktx + 12, RS64_VK_FORMAT_R8G8B8A8_UNORM);
    wr32(ktx + 16, 1);
    wr32(ktx + 20, w);
    wr32(ktx + 24, h);
    wr32(ktx + 36, 1);
    wr32(ktx + 40, 1);
    wr32(ktx + 48, 80 + 24);
    wr32(ktx + 52, 4);
    wr64(ktx + 80, body_off);
    wr64(ktx + 88, body_len);
    wr64(ktx + 96, body_len);
    wr32(ktx + 80 + 24, 4);
    memset(ktx + body_off, 0xCD, body_len);
    *out_size = body_off + body_len;
    return ktx;
}

int main(void) {
    const char *zip_path = "/tmp/rs64_test_hd_pack.zip";
    const char *json =
        "{\"version\":1,\"entries\":{\"data/pl_crafts/xwing_HMT/00_xnose\":"
        "{\"ktx2\":\"data/pl_crafts/xwing_HMT/00_xnose.ktx2\",\"n64_width\":4,\"n64_height\":2}}}";
    u32 ktx_size = 0;
    u8 *ktx = make_test_ktx2(16, 8, &ktx_size);
    MemZipEntry entries[2];
    u8 *loaded = NULL;
    u32 loaded_size = 0;
    u16 nw = 0, nh = 0;
    u8 *img = rs64_rdram_base() + 0x420000;
    Gfx *list = (Gfx *)(rs64_rdram_base() + 0x430000);
    Gfx *p = list + 1;
    static Rs64GfxFrame frame;
    int tidx;

    memset(entries, 0, sizeof(entries));
    strcpy(entries[0].name, "data/pl_crafts/xwing_HMT/00_xnose.ktx2");
    entries[0].data = ktx;
    entries[0].size = ktx_size;
    strcpy(entries[1].name, "pack.json");
    entries[1].data = (u8 *)json;
    entries[1].size = (u32)strlen(json);

    check(write_zip_stored(zip_path, entries, 2), "write test zip");
    check(rs64_hd_pack_open(zip_path), "open hd pack");
    check(rs64_hd_pack_entry_count() == 1, "entry count == 1");
    check(rs64_hd_pack_load("data/pl_crafts/xwing_HMT/00_xnose", &loaded, &loaded_size, &nw, &nh), "load entry");
    check(loaded_size == ktx_size && nw == 4 && nh == 2 && memcmp(loaded, ktx, ktx_size) == 0, "ktx2 bytes & n64 dims");
    free(loaded);

    memset(img, 0xFF, 16);
    rs64_gfx_tag_texture_addr((u32)(uintptr_t)img, "data/pl_crafts/xwing_HMT/00_xnose");
    gDPSetTextureImage(p++, G_IM_FMT_RGBA, G_IM_SIZ_16b, 4, (u32)(uintptr_t)img);
    gDPSetTile(p++, G_IM_FMT_RGBA, G_IM_SIZ_16b, 1, 0, G_TX_LOADTILE, 0, 0, 0, 0, 0, 0, 0);
    gDPLoadBlock(p++, G_TX_LOADTILE, 0, 0, 7, 0);
    gDPSetTile(p++, G_IM_FMT_RGBA, G_IM_SIZ_16b, 1, 0, G_TX_RENDERTILE, 0, 0, 0, 0, 0, 0, 0);
    gDPSetTileSize(p++, G_TX_RENDERTILE, 0, 0, 3 << G_TEXTURE_IMAGE_FRAC, 1 << G_TEXTURE_IMAGE_FRAC);
    gSPEndDisplayList(p++);

    rs64_gfx_frame_reset(&frame);
    rs64_gfx_interpret((u32)(uintptr_t)list, &frame);
    tidx = rs64_gfx_texture_for_tile(&frame, G_TX_RENDERTILE);
    check(tidx >= 0 && (u32)tidx < frame.texture_count, "resolved tagged texture");
    if (tidx >= 0 && (u32)tidx < frame.texture_count) {
        const Rs64GfxTexture *t = &frame.textures[tidx];
        check(t->ktx2 != NULL && t->rgba == NULL, "attached ktx2 without cpu rgba decode");
        check(t->width == 16 && t->height == 8, "gpu size 16x8");
        check(t->n64_width == 4 && t->n64_height == 2, "n64 size 4x2");
    }

    rs64_gfx_frame_reset(&frame);
    rs64_hd_pack_close();
    remove(zip_path);

    {
        const char *dir = "/tmp/rs64_test_texture_packs";
        const char *z1 = "/tmp/rs64_test_texture_packs/01_base.zip";
        const char *z2 = "/tmp/rs64_test_texture_packs/02_over.zip";
        const char *m2 =
            "{\"version\":1,\"entries\":{\"data/pl_crafts/xwing_HMT/00_xnose\":"
            "{\"ktx2\":\"data/pl_crafts/xwing_HMT/00_xnose.ktx2\",\"n64_width\":8,\"n64_height\":4}}}";
        u32 k2_size = 0;
        u8 *k2 = make_test_ktx2(32, 16, &k2_size);
        MemZipEntry e2[2];
        mkdir(dir, 0755);
        memset(e2, 0, sizeof(e2));
        strcpy(e2[0].name, "data/pl_crafts/xwing_HMT/00_xnose.ktx2");
        e2[0].data = k2;
        e2[0].size = k2_size;
        strcpy(e2[1].name, "manifest.json");
        e2[1].data = (u8 *)m2;
        e2[1].size = (u32)strlen(m2);
        check(write_zip_stored(z1, entries, 2), "write dir base zip");
        free(ktx);
        check(write_zip_stored(z2, e2, 2), "write dir override zip");
        check(rs64_hd_pack_mount_dir(dir) == 2, "mount_dir mounted 2 packs");
        check(rs64_hd_pack_entry_count() == 2, "combined entry count == 2");
        loaded = NULL;
        loaded_size = 0;
        nw = 0;
        nh = 0;
        check(rs64_hd_pack_load("data/pl_crafts/xwing_HMT/00_xnose", &loaded, &loaded_size, &nw, &nh), "load overridden entry");
        check(loaded_size == k2_size && nw == 8 && nh == 4, "override zip wins");
        free(loaded);
        rs64_hd_pack_close();
        free(k2);
        remove(z1);
        remove(z2);
        rmdir(dir);
    }
    return failures != 0;
}
