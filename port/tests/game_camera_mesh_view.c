#include "main/mesh_objects.c"

#include <stddef.h>

void rs64t_camera_mesh_view(size_t *o) {
    o[0] = offsetof(struct UnkRenderCtx, farDistance);
}

int rs64t_named_child_node(void) {
    static struct object_entry entry;
    static struct MeshInstance inst;
    static struct {
        void *mesh;
        u8 name[8];
    } table[3];
    static u8 meshA[8];
    static u8 meshB[8];
    table[0].mesh = meshA;
    __builtin_memcpy(table[0].name, "glw_a", 6);
    table[1].mesh = meshB;
    __builtin_memcpy(table[1].name, "glw_b", 6);
    entry.offs.hdr.namedEntryTables[1] = (uintptr_t)table;
    inst.object_entry = &entry;
    return (void *)findModelChildNodeByName(&inst, (u8 *)"glw_b") == (void *)&table[1];
}

int rs64t_mesh_entry_scale(void) {
    static struct object_entry entry;
    struct object_entry *p = &entry;

    entry.afloat = 2.5f;
    return getNpcContextFloatAt34((struct UnkFloatAt34 **)&p) == 2.5f;
}
