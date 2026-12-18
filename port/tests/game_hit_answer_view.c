#include "main/craft_npc_spawning.c"

#include <stddef.h>

unsigned long rs64t_answer_end(void) {
    return offsetof(struct DebrisInfoMsg, health) + sizeof(((struct DebrisInfoMsg *)0)->health);
}
