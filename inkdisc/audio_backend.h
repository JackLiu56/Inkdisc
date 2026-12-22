#ifndef INK_AUDIO_BACKEND_H
#define INK_AUDIO_BACKEND_H

#include "engine.h"

int open_device(Output *out, int rate, int config);
int close_device(Output *out, int drain);
int set_level(void *dac, int code);
int send_block(void *pcm, const int32_t *data, unsigned frames);
void wait_audio(void);

#endif
