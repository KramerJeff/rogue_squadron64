#ifndef RS64_WAV_H
#define RS64_WAV_H

typedef struct Rs64Wav Rs64Wav;

Rs64Wav *rs64_wav_open(const char *path, unsigned rate);
void rs64_wav_append_n64(Rs64Wav *w, const unsigned char *bytes, unsigned size);
void rs64_wav_close(Rs64Wav *w);

#endif
