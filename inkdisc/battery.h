/* The DISC fuel gauge exposes capacity and signed current, but no status. */
#ifndef INK_BATTERY_H
#define INK_BATTERY_H
#ifndef INK_GAUGE
#define INK_GAUGE "/sys/class/power_supply/cw221X-bat"
#endif
static int battery_percent = -1, battery_charging, battery_valid_time;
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
static void poll_battery(uint32_t now, int sleeping) {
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
static void paint_battery(void) {
    int pct = battery_percent;
    Color ink = t.muted;
    if (battery_charging)
        ink = theme == 1 ? 0x77dca4 : 0x087049;
    else if (pct >= 0 && pct <= 15)
        ink = theme == 1 ? 0xff897b : 0xb12625;
    char text[12] = "--";
    if (pct >= 0)
        snprintf(text, sizeof text, "%d%%", pct);
    size_set(13);
    int width = 0;
    for (int i = 0; text[i]; i++)
        width += advance((unsigned char)text[i]);
    int x = 180 - (width + 25 + (battery_charging ? 11 : 0)) / 2;
    if (battery_charging) {
        stroke(x + 6, 9, x + 1, 16, 2, ink);
        stroke(x + 1, 16, x + 6, 15, 2, ink);
        stroke(x + 6, 15, x + 2, 22, 2, ink);
        x += 11;
    }
    box(x, 10, 18, 11, 2, ink);
    box(x + 1, 11, 16, 9, 1, t.bg);
    box(x + 19, 13, 2, 5, 1, ink);
    if (pct > 0)
        box(x + 2, 12, (14 * pct + 99) / 100, 7, 1, ink);
    label(text, x + 25, 15, 13, 48, 0, ink);
}
#endif
