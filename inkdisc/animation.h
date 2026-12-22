#ifndef INK_ANIMATION_H
#define INK_ANIMATION_H
#include "app.h"

enum PageEffect { PAGE_OFF, PAGE_SLIDE, PAGE_COVER, PAGE_FADE };
typedef struct { int buttons, menus, page, speed; } MotionOptions;
extern MotionOptions motion;
void motion_load(void);
void motion_save(void);
void motion_retry(void);
int motion_unsaved(void);
void motion_reset(void);
void motion_turn(int direction);
void motion_folder(int direction);
void motion_preview(void);
int motion_frame(uint32_t now);
int motion_busy(void);
int motion_skip_menu(void);
#endif
