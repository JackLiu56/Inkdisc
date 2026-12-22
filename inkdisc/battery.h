#ifndef INK_BATTERY_H
#define INK_BATTERY_H

#include "app.h"

void poll_battery(uint32_t now, int sleeping);
void paint_battery(void);
#ifdef INK_TEST
extern int battery_percent, battery_charging, battery_valid_time;
#endif

#endif
