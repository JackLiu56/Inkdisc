#ifndef INK_BUTTON_H
#define INK_BUTTON_H
#include "paint.h"

void buttons_begin(void);
void button_area(int x, int y, int w, int h);
void button_box(int x, int y, int w, int h, int r, Color color);
void button_down(int x, int y, uint32_t now);
void button_move(int x, int y, uint32_t now);
void button_up(int x, int y, int tap_allowed, uint32_t now);
void button_cancel(void);
void button_pulse(int x, int y, uint32_t now);
int button_frame(const Color *clean, uint32_t now, int force);
#endif
