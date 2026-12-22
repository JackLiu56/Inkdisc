#ifndef INK_GAIN_CHECK_H
#define INK_GAIN_CHECK_H

#include "app.h"

void prepare_observation(const char *home);
FILE *begin_observation(int rate, int config);
void finish_observation(FILE *log, int status);
#ifdef INK_TEST
extern int observation_attempted;
#endif

#endif
