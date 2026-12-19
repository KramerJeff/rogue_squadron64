#ifndef RS64_MISSION_HOOKS_H
#define RS64_MISSION_HOOKS_H

int rs64_complete_mission_parse(const char *arg);
int rs64_complete_mission_due(int frame);
void rs64_fixed_step_set(int on);
int rs64_fixed_step(void);

#endif
