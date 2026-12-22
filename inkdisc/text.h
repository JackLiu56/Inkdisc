#ifndef INK_TEXT_H
#define INK_TEXT_H

#include "app.h"
#define MAX_BYTES (12u * 1024u * 1024u)
typedef unsigned char Byte;
typedef uint32_t Pos;
typedef struct {
    Pos start, end;
    int x, y;
} Line;
typedef struct {
    Line lines[16];
    int count;
    Pos next;
} Page;
unsigned utf8(const Byte *s, Pos end, Pos *p);
#ifdef INK_TEST
int valid_utf8(const Byte *s, Pos n);
#endif
int read_gbk(const char *path);
Byte *decode(const Byte *raw, Pos n, Pos *length);
Page layout(const Byte *s, Pos n, Pos p, int px);
#ifdef INK_TEST
extern int have_gbk;
#endif

#endif
