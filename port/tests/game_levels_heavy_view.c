#include "main/heavy_mech_effects.c"

unsigned long rs64t_heavy_node_parent(void) {
    return offsetof(HmNode, parent);
}

unsigned long rs64t_heavy_node_mtx(void) {
    return offsetof(HmNode, m);
}

unsigned long rs64t_heavy_chain_parent(void) {
    return offsetof(struct MeshParentNode, parent);
}

unsigned long rs64t_heavy_chain_mtx(void) {
    return offsetof(struct MeshParentNode, mtx);
}
