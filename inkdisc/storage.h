#ifndef INK_STORAGE_H
#define INK_STORAGE_H

#include "app.h"

extern char store[CAP];
int join(char *dst, const char *parent, const char *child);
int read_setting(const char *key, unsigned *a, unsigned *b);
int write_setting(const char *key, unsigned a, unsigned b);

#endif
