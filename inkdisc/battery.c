#include "battery.h"
#include "paint.h"
#include <time.h>

#ifndef INK_GAUGE
#define INK_GAUGE "/sys/class/power_supply/cw221X-bat"
#endif
TEST_LINK int battery_percent = -1, battery_charging, battery_valid_time;
static uint32_t battery_last;
static int read_gauge(const char *path, long *value) {
    FILE *f = fopen(path, "r");
    if (!f)
        return 0;
    char buf[48], *end;
    int ok = fgets(buf, sizeof buf, f) != NULL;
    fclose(f);
    if (!ok)
        return 0;
    errno = 0;
    long n = strtol(buf, &end, 10);
    if (errno || end == buf || end[strspn(end, " \t\r\n")])
        return 0;
    *value = n;
    return 1;
}
void poll_battery(uint32_t now, int sleeping) {
    if (sleeping) {
        battery_valid_time = 0;
        return;
    }
    if (battery_valid_time && now - battery_last < 3000u)
        return;
    battery_last = now;
    battery_valid_time = 1;
    long percent, amps;
    int pct = -1, charging = 0;
    if (read_gauge(INK_GAUGE "/capacity", &percent) && percent >= 0 && percent <= 100) {
        pct = (int)percent;
        charging = read_gauge(INK_GAUGE "/current_now", &amps) && amps > 0;
    }
    if (battery_percent != pct || battery_charging != charging) {
        battery_percent = pct;
        battery_charging = charging;
        update = 1;
    }
}

/* Throttle with monotonic ticks. Use local wall time for the displayed minute
 * so a clock adjustment also takes effect while a book is open. */
TEST_LINK char clock_text[6] = "--:--";
#ifdef INK_TEST
time_t test_wall_time;
#endif
void poll_clock(uint32_t now, int sleeping) {
    static uint32_t last;
    static int sampled;
    if (sleeping) {
        sampled = 0;
        return;
    }
    if (sampled && now - last < 1000u)
        return;
    sampled = 1;
    last = now;
#ifdef INK_TEST
    time_t stamp = test_wall_time;
#else
    time_t stamp = time(NULL);
#endif
    struct tm local;
    char next[6] = "--:--";
#ifdef _WIN32
    int ok = stamp != (time_t)-1 && localtime_s(&local, &stamp) == 0;
#else
    int ok = stamp != (time_t)-1 && localtime_r(&stamp, &local) != NULL;
#endif
    if (ok && local.tm_hour >= 0 && local.tm_hour < 24 &&
        local.tm_min >= 0 && local.tm_min < 60)
        snprintf(next, sizeof next, "%02d:%02d", local.tm_hour, local.tm_min);
    if (strcmp(clock_text, next)) {
        memcpy(clock_text, next, sizeof next);
        update = 1;
    }
}

static int ascii_width(const char *s) {
    int width = 0;
    for (; *s; ++s)
        width += advance((unsigned char)*s);
    return width;
}
void paint_status(void) {
    int pct = battery_percent;
    Color ink = t.muted;
    if (battery_charging)
        ink = theme == 1 ? 0x77dca4 : 0x087049;
    else if (pct >= 0 && pct <= 15)
        ink = theme == 1 ? 0xff897b : 0xb12625;
    char text[12] = "--";
    if (pct >= 0)
        snprintf(text, sizeof text, "%d%%", pct);
    /* Center the 10-pixel battery and the visible digits between rows 16 and 17. */
    const int y = 17, text_y = y + 1, gap = 10;
    int px = 13, clock_width, width;
    /* Leave room at the edges of the circle for wide custom fonts. */
    do {
        size_set(px);
        clock_width = ascii_width(clock_text);
        width = clock_width + gap + 25 + (battery_charging ? 11 : 0) + ascii_width(text);
        if (width <= 120 || px == 10)
            break;
        --px;
    } while (1);
    int x = 180 - width / 2;
    span((const Byte *)clock_text, 0, 5, x, text_y, t.muted);
    x += clock_width + gap;
    if (battery_charging) {
        stroke(x + 6, y - 6, x + 1, y + 1, 2, ink);
        stroke(x + 1, y + 1, x + 6, y, 2, ink);
        stroke(x + 6, y, x + 2, y + 6, 2, ink);
        x += 11;
    }
    box(x, y - 5, 18, 10, 2, ink);
    box(x + 1, y - 4, 16, 8, 1, t.bg);
    box(x + 19, y - 2, 2, 4, 1, ink);
    if (pct > 0)
        box(x + 2, y - 3, (14 * pct + 99) / 100, 6, 1, ink);
    span((const Byte *)text, 0, (Pos)strlen(text), x + 25, text_y, ink);
}
