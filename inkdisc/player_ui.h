#ifndef INK_PLAYER_UI_H
#define INK_PLAYER_UI_H

#include "app.h"
#ifdef INK_TEST
const char *filter_name(int f);
#endif
void sound_tap(int x, int y);
void paint_sound(void);
void paint_player(void);

#endif
