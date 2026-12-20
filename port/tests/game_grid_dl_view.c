#include "main/display_list_builder.c"

#include <stddef.h>
#include <string.h>

void rs64t_grid_dl_view(size_t *o) {
    o[0] = offsetof(struct UnlitMat, u08);
    o[1] = offsetof(struct UnlitMat, b10);
    o[2] = offsetof(struct UnlitMat, u16_);
    o[3] = offsetof(struct UnlitMat, u20);
    o[4] = offsetof(struct UnlitMat, p24);
    o[5] = offsetof(struct UnlitMat, p28);
    o[6] = offsetof(struct UnlitMat, matIdx);
    o[7] = offsetof(struct UnlitMat, flags);
}

u32 rs64t_unlit_first_word(const u8 *lods) {
    static struct UnlitMat m;
    static u32 cmd[10];
    static struct DisplayListBuffer chunk;
    static s8 heights[0x20];
    static u8 colors[0x70];
    static struct gMaterialSlots slot0;
    struct UnlitMesh mesh;

    gMaterialSlots = &slot0;
    memset(&m, 0, sizeof(m));
    memset(cmd, 0, sizeof(cmd));
    memset(&mesh, 0, sizeof(mesh));
    memset(&chunk, 0, sizeof(chunk));
    m.b10 = lods[0];
    m.b11 = lods[1];
    m.b12 = lods[2];
    m.b13 = lods[3];
    m.b14 = lods[4];
    m.u20 = 3;
    m.flags = 2;
    m.p24 = heights;
    m.p28 = colors;
    ((Gfx **)chunk.displayList)[0] = (Gfx *)cmd;
    ((Gfx **)chunk.displayList)[1] = NULL;
    mesh.dl = &chunk;
    mesh.mats = &m;
    renderUnlitMeshFaces(0, 0, &mesh);
    return cmd[0];
}

Gfx *gColorImageCmds[0x20];
u16 gColorImageCmdCount;

u32 rs64t_frame_clear_depth_image(u32 depth) {
    static Gfx dl[64];
    Gfx *g;

    memset(dl, 0, sizeof(dl));
    gDisplayListHead = dl;
    gDLChunkEnd = &dl[63];
    gClearRectList = NULL;
    gColorImageCmdCount = 0;
    gDepthBuffer = (s32)depth;
    gScreenWidth = 320;
    gViewportX0 = 0;
    gViewportY0 = 0;
    gViewportX1 = 319;
    gViewportY1 = 239;
    emitFrameClearDl(1, 1);
    for (g = dl; g < gDisplayListHead; g++) {
        if ((g->words.w0 >> 24) == (u8)G_SETZIMG) {
            return g->words.w1;
        }
    }
    return 0;
}
