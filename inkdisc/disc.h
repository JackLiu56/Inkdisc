#ifndef INK_DISC_H
#define INK_DISC_H

#include "app.h"
#ifdef _WIN32
typedef enum {
    DISC_HW_KEY_POWER = 1, DISC_HW_KEY_PLAY,
    DISC_HW_KEY_VOLUME_DOWN, DISC_HW_KEY_VOLUME_UP
} disc_hw_key;
int disc_hw_backlight_get(unsigned *level);
int disc_hw_backlight_set(unsigned level);
int disc_hw_screen_set(unsigned level);
int disc_hw_touch_set_awake(int value);
#else
#include "disc_hw.h"
#endif
int disc_run(void);
uint32_t now_ms(void);

#endif
