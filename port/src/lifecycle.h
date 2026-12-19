#ifndef RS64_LIFECYCLE_H
#define RS64_LIFECYCLE_H

void rs64_game_pause(void);
void rs64_game_resume(void);
int rs64_game_paused(void);
void rs64_game_request_pause(int pause);

#endif
