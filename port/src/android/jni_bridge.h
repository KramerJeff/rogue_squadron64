#ifndef RS64_JNI_BRIDGE_H
#define RS64_JNI_BRIDGE_H

void rs64_android_request_relaunch(void);
void rs64_android_fatal(const char *message);
void rs64_android_rom_rejected(const char *message);

#endif
