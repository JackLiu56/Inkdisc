#ifndef INK_BROWSER_H
#define INK_BROWSER_H
#include "app.h"

enum { LIST_TOP = 94, LIST_ROW = 44, LIST_BOTTOM = LIST_TOP + SHOWN * LIST_ROW };
void browser_reset(void);
void browser_tick(uint32_t now);
int browser_down(int x, int y, uint32_t now);
int browser_move(int x, int y, uint32_t now);
int browser_up(int x, int y, uint32_t now);
int browser_limit(int count);
void browser_step(int *top, int count, int direction);
void browser_enter(char *path, const char *child, int *top);
void browser_parent(char *path, int *top);
void browser_draw(Entry *entries, int count, int *top, int limited,
                  const char *caption, const char *playing);
#ifdef INK_TEST
int browser_offset(void);
int browser_moving(void);
int browser_motion_stage(void);
#endif
#endif
