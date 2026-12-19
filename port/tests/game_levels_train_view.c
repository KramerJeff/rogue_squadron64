#include "mission_overlay/npc_train_car.c"

int rs64t_train_link_index(void) {
    static u32 word = 0x00070123;
    return datLinkIndex((struct DatLink *)&word) == 0x0123;
}

int rs64t_train_car_template(void) {
    static struct dat_file_header dat;
    static u32 items[3];
    static u32 list[3];
    int i;

    for (i = 0; i < 3; i++) {
        list[i] = (u32)(uintptr_t)&items[i];
    }
    dat.type0_count = 3;
    dat.type0_ptrs = (u32)(uintptr_t)list;
    dat.type1_count = 0x55;
    dat.type1_ptrs = 0x66;
    return (void *)trainCarTemplate(&dat, 2) == (void *)&items[2] && (void *)trainCarTemplate(&dat, 0) == (void *)&items[0];
}

int rs64t_train_guided_gun_fits(void) {
    return sizeof(((struct AttachState *)0)->guidedGun) == sizeof(struct ActorGun);
}
