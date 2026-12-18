#include "menu_overlay/menu_screens.c"

#include <stdio.h>

static int failures;
static struct MeshInstance medal;
static struct meshdef0 layers[5];
static int nextLayer;

static void check(int ok, const char *what) {
    if (!ok) {
        fprintf(stderr, "FAIL %s\n", what);
        failures++;
    }
}

void *findMeshInstanceNodeByName(struct UnkHmtOwner *owner, char *name, s32 *out) {
    return &layers[nextLayer++ % 5];
}

static int linked_in_order(void *head, int count) {
    struct meshdef0_inner *n = head;
    int i;

    for (i = 0; i < count; i++) {
        if (n != &layers[count - 1 - i].inner || n->mtx[0][0] == 0.0f) {
            return 0;
        }
        if (n->prev_meshdef0_pointer != (i == 0 ? NULL : (struct meshdef0 *)&layers[count - i].inner)) {
            return 0;
        }
        n = (struct meshdef0_inner *)n->next_meshdef0_pointer;
    }
    return n == NULL && layers[0].flags == 0x5A5A && layers[count - 1].inner.meshdef1_pointer == NULL;
}

static void controller_layers_link_by_name(void) {
    void *list[8];

    memset(layers, 0, sizeof(layers));
    memset(list, 0, sizeof(list));
    layers[0].flags = 0x5A5A;
    nextLayer = 0;
    drawControllerModel(list, 1.0f, 0.0f, 0.0f);
    check(linked_in_order(list[0], 5), "controller layers are posed and linked through the node fields");
}

static void helmet_layers_link_by_name(void) {
    void *list[8];

    memset(layers, 0, sizeof(layers));
    memset(list, 0, sizeof(list));
    layers[2].flags = 0x5A5A;
    nextLayer = 2;
    drawHelmetModel(list, 1.0f);
    check(layers[3].inner.next_meshdef0_pointer == &layers[2] && layers[2].inner.prev_meshdef0_pointer == &layers[3] &&
              layers[3].inner.prev_meshdef0_pointer == NULL && layers[2].inner.mtx[0][0] != 0.0f && layers[2].flags == 0x5A5A &&
              list[0] == &layers[0].inner && layers[0].inner.next_meshdef0_pointer == &layers[4] &&
              layers[4].inner.prev_meshdef0_pointer == &layers[0] && layers[0].inner.mtx[0][0] != 0.0f,
          "helmet layers are posed and linked through the node fields");
}

static void medal_matrix_is_the_root_node(void) {
    gMedalModel = &medal;
    check((void *)MEDAL_MAT == (void *)medal.meshdef0[0].mtx, "medal env map uses the instance's root matrix");
}

int main(void) {
    controller_layers_link_by_name();
    helmet_layers_link_by_name();
    medal_matrix_is_the_root_node();
    if (failures == 0) {
        printf("test_game_menu_models: ok\n");
    }
    return failures != 0;
}
