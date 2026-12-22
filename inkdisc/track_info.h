#ifndef INK_TRACK_INFO_H
#define INK_TRACK_INFO_H

#include "app.h"
#include "engine.h"
#ifdef INK_TEST
int header_seconds(FILE *f, int rate, int *bits);
#endif
void complete_info(SongInfo *m, int64_t bytes, int raw_time, int raw_rate, FILE *f);

#endif
