#include "mission_overlay/music_zones.c"

void rs64t_music_zone_fields(const u8 *item, u32 *out) {
    const TcSrc *src = (const TcSrc *)item;
    out[0] = (u16)src->enterSong;
    out[1] = (u16)src->h42;
    out[2] = (u16)src->h46;
    out[3] = (u16)src->exitSong;
    out[4] = (u8)src->b77;
    out[5] = (u8)src->b97;
    out[6] = (u8)src->b9B;
    out[7] = (u8)src->b9F;
}
