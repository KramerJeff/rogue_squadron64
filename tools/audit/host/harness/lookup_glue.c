/* Game-side glue for the manifest lookup harness: installs a ROM manifest in gManifestTable the way
 * findManifestEntryByName does, then calls the real lookup functions of src/main/asset_dma_manifest.c.
 *
 * Endianness: the ROM manifest is big-endian. The game reads its u32/u16 fields natively, so the glue byte-swaps
 * those fields (data_offset, decompressed_size, compressed_size, directory_size) into host order once, here. The
 * name bytes and the flag bytes are left as they are. */
#include "common.h"
#include "PR/os.h"
#include "common_types.h"
#include "main/asset_dma_manifest.h"

void *host_malloc_exact(u32 n);

static u32 be32(u8 *p) {
    return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3];
}

void glue_install_manifest(s32 seg, u8 *raw, u32 len) {
    struct manifest_entry *m;
    u32 n = len / 32;
    u32 i;
    u32 k;

    m = host_malloc_exact(n * sizeof(struct manifest_entry));
    for (i = 0; i < n; i++) {
        u8 *e = raw + i * 32;

        m[i].data_offset = be32(e + 0);
        m[i].decompressed_size = be32(e + 4);
        m[i].compressed_size = be32(e + 8);
        m[i].flags = e[12];
        m[i].unk0D = e[13];
        m[i].directory_size = (u16)((e[14] << 8) | e[15]);
        for (k = 0; k < 16; k++) {
            m[i].name[k] = e[16 + k];
        }
    }
    gManifestTable[seg].manifest = m;
    gManifestTable[seg].entry_count = n;
    gManifestTable[seg].one = 1;
    gManifestTable[seg].unk20[0] = 0;
    gManifestTable[seg].unk4C = 0;
}

s32 glue_size_simple(s32 seg, char *name) {
    return get_asset_size_simple(seg, name);
}

s32 glue_size_extra(s32 seg, char *name) {
    return get_asset_size_extra(seg, name);
}

s32 glue_entry_type(s32 seg, char *name) {
    return get_manifest_entry_type(seg, (u8 *)name);
}
