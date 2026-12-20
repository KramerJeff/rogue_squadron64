#include "app_pause.h"

static int pending;

void rs64_app_pause_request(void) {
    __atomic_store_n(&pending, 1, __ATOMIC_SEQ_CST);
}

void rs64_app_pause_mission_start(void) {
    __atomic_store_n(&pending, 0, __ATOMIC_SEQ_CST);
}

int rs64_app_pause_take(int playing) {
    if (!__atomic_load_n(&pending, __ATOMIC_SEQ_CST)) {
        return 0;
    }
    return __atomic_exchange_n(&pending, 0, __ATOMIC_SEQ_CST) && playing;
}
