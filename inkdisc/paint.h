#ifndef INK_PAINT_H
#define INK_PAINT_H

#include "app.h"
#include "text.h"

typedef uint32_t Color;
typedef struct {
    Color bg, fg, muted, accent, tile, rule;
} Theme;
void reset_width_cache(void);
void box(int x, int y, int w, int h, int r, Color c);
void stroke(int x, int y, int a, int b, int width, Color c);
void arc_scrollbar(int count, int pos, int max_pos);
void arrow(int x, int y, int dir, Color color);
void book_icon(int x, int y, int size, Color ink, Color paper);
int font_open(const char *name);
void font_close(void);
void size_set(int px);
int advance(unsigned c);
void span(const Byte *s, Pos p, Pos end, int x, int y, Color ink);
void label(const char *s, int x, int y, int px, int maxw, int center, Color ink);
void middle(const char *s, int y, int px, int w, Color ink);
extern const Theme themes[];
extern Theme t;
extern Color image[360 * 360];
extern int reading_size;

#endif
