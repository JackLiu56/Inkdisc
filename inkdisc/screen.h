#ifndef INK_SCREEN_H
#define INK_SCREEN_H

#include "app.h"
#include "disc.h"

void activity(void);
int accept_touch(int pressed);
void wake_screen(void);
#ifdef INK_TEST
void power(void);
#endif
void check_idle(int key_available);
void handle_key(disc_hw_key key, int value);
extern int asleep, touch_down, wake_guard;

#endif
