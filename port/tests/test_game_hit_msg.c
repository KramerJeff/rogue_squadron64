#include <stdio.h>

int rs64t_hit_objective(void);
int rs64t_hit_slot_action(void);
int rs64t_hit_radius(void);
int rs64t_hit_anchored(void);
int rs64t_hit_probe(void);
int rs64t_hit_shuttle(void);
int rs64t_hit_devastator(void);
int rs64t_hit_wingman(void);

static int failures;

static void check(int ok, const char *what) {
    if (!ok) {
        fprintf(stderr, "FAIL %s\n", what);
        failures++;
    }
}

int main(void) {
    check(rs64t_hit_objective(), "dealDamagetoDatItem's hit message has a pointer at 8");
    check(rs64t_hit_slot_action(), "dispatchSlotAction5IfActive's hit message has a pointer at 8");
    check(rs64t_hit_radius(), "damageNpcsInRadius's hit message has a pointer at 8");
    check(rs64t_hit_anchored(), "the scripted actor hit messages have a pointer at 8");
    check(rs64t_hit_probe(), "the probe droid's hit message has a pointer at 8");
    check(rs64t_hit_shuttle(), "the shuttle's hit message to itself has a pointer at 8");
    check(rs64t_hit_devastator(), "the devastator's kill message has a pointer at 8");
    check(rs64t_hit_wingman(), "the TIE variant's hit message to itself has a pointer at 8");
    if (failures != 0) {
        return 1;
    }
    printf("test_game_hit_msg: ok\n");
    return 0;
}
