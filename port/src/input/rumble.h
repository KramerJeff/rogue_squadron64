#ifndef RS64_RUMBLE_H
#define RS64_RUMBLE_H

extern void (*rs64_rumble_sink)(int on);
void rs64_rumble_set(int on);
void rs64_rumble_pause(int paused);
void rs64_rumble_route(int on, int (*pad)(int on), void (*device)(int on));

#endif
