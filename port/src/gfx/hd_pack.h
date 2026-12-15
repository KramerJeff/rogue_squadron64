#ifndef RS64_HD_PACK_H
#define RS64_HD_PACK_H

#include <stddef.h>
#include <PR/ultratypes.h>

#define RS64_VK_FORMAT_R8G8B8A8_UNORM 37u
#define RS64_VK_FORMAT_ASTC_4x4_UNORM_BLOCK 157u
#define RS64_GL_COMPRESSED_RGBA_ASTC_4x4_KHR 0x93B0u

typedef struct {
    u32 vk_format;
    u32 width;
    u32 height;
    u32 level_count;
} Rs64Ktx2Info;

typedef struct {
    u32 width;
    u32 height;
    u64 offset;
    u64 length;
} Rs64Ktx2Level;

int rs64_ktx2_parse(const u8 *data, size_t size, Rs64Ktx2Info *info);
int rs64_ktx2_level(const u8 *data, size_t size, const Rs64Ktx2Info *info, u32 level, Rs64Ktx2Level *out);

int rs64_hd_pack_open(const char *zip_path);
int rs64_hd_pack_mount(const char *zip_path);
int rs64_hd_pack_mount_dir(const char *dir_path);
void rs64_hd_pack_close(void);
int rs64_hd_pack_is_open(void);
u32 rs64_hd_pack_entry_count(void);
int rs64_hd_pack_load(const char *key, u8 **out_ktx2, u32 *out_size, u16 *out_n64_w, u16 *out_n64_h);

#endif
