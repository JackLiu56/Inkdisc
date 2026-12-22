#ifndef INK_SETTINGS_H
#define INK_SETTINGS_H

#include "app.h"

void save_brightness(void);
void load_brightness(void);
void restore_brightness(void);
void brightness_move(int x);
int brightness_begin(int x, int y);
void brightness_end(void);
int settings_view(void);
void settings_back(void);
void settings_tap(int x, int y);
void paint_settings(void);
extern unsigned light;
extern int brightness_drag;
#ifdef INK_TEST
extern unsigned original_light, brightness_pref;
extern int brightness_dirty, brightness_error, last_drag_x;
#endif

#endif
