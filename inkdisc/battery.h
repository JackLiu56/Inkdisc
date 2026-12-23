#ifndef INK_BATTERY_H
#define INK_BATTERY_H

#include "app.h"

void poll_battery(uint32_t now, int sleeping);
enum { STATUS_HEIGHT = 26 };
void poll_clock(uint32_t now, int sleeping);
void paint_status(void);
#ifdef INK_TEST
#include <time.h>
extern time_t test_wall_time;
extern char clock_text[6];
extern int battery_percent, battery_charging, battery_valid_time;
#endif

#endif
