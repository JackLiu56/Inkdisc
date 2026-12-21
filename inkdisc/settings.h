/* Settings shared by the library and reading menu. The backlight is global
 * hardware. Capture a restorable value before changing it. */
#ifndef INK_SETTINGS_H
#define INK_SETTINGS_H
#ifndef INK_VERSION
#define INK_VERSION "dev"
#endif
#ifdef _WIN32
static int disc_hw_backlight_get(unsigned *level);
static int disc_hw_backlight_set(unsigned level);
#endif
static unsigned light = 60, original_light, brightness_pref;
static int brightness_dirty, brightness_error, brightness_drag, last_drag_x;
static void save_brightness(void) {
    if (brightness_dirty && !brightness_drag &&
        write_setting("brightness", brightness_pref, 1)) {
        brightness_dirty = 0;
        update = 1;
    }
}
static int capture_brightness(void) {
    unsigned level;
    if (!original_light && !disc_hw_backlight_get(&level) && level && level <= 100)
        original_light = light = level;
    return original_light != 0;
}
/* Zero is a preference sentinel only. Never send it to the backlight. */
static void apply_brightness(unsigned pref) {
    update = 1;
    if (!capture_brightness() || (pref && (pref < 5 || pref > 100))) {
        brightness_error = 1;
        return;
    }
    unsigned next = pref ? pref : original_light;
    if ((next != light || brightness_error) && disc_hw_backlight_set(next) != 0) {
        brightness_error = 1;
        return;
    }
    brightness_error = 0;
    light = next;
    if (pref != brightness_pref) {
        brightness_pref = pref;
        brightness_dirty = 1;
    }
}
static void load_brightness(void) {
    unsigned value, format;
    capture_brightness();
    if (read_setting("brightness", &value, &format) && format == 1 &&
        value >= 5 && value <= 100) {
        apply_brightness(value);
        brightness_dirty = 0;
    }
}
static void restore_brightness(void) {
    if (original_light && (light != original_light || brightness_error) &&
        disc_hw_backlight_set(original_light) != 0)
        fprintf(stderr, "Inkdisc: could not restore brightness\n");
}
static void brightness_move(int x) {
    if (x < 66) x = 66;
    if (x > 294) x = 294;
    int step = (x - 66 + 6) / 12;
    if (step != last_drag_x) {
        last_drag_x = step;
        apply_brightness((unsigned)(step + 1) * 5);
    }
}
static int brightness_begin(int x, int y) {
    if (view != BRIGHTNESS || x < 42 || x > 318 || y < 145 || y > 202)
        return 0;
    brightness_drag = 1;
    last_drag_x = -1;
    brightness_move(x);
    return 1;
}
static void brightness_end(void) {
    if (brightness_drag) {
        brightness_drag = 0;
        save_brightness();
        update = 1;
    }
}
static void settings_back(void) {
    brightness_end();
    save_brightness();
    view = view == SETTINGS ? settings_origin : SETTINGS;
    update = 1;
}
static void settings_tap(int x, int y) {
    if (x >= 108 && x <= 252 && y >= 277 && y <= 337) {
        settings_back();
        return;
    }
    if (view == SETTINGS && x >= 43 && x <= 317 && y >= 75 && y < 267) {
        int row = (y - 75) / 64;
        view = row == 0 ? BRIGHTNESS : row == 1 ? TIMEOUT : ABOUT;
        if (view == BRIGHTNESS && !original_light)
            capture_brightness();
        update = 1;
    } else if (view == BRIGHTNESS) {
        if (brightness_begin(x, y)) {
            brightness_end();
            return;
        }
        if (x >= 75 && x <= 285 && y >= 210 && y <= 268)
            apply_brightness(0);
        else if (y >= 71 && y <= 141 && x >= 35 && x <= 325 &&
                 (x <= 120 || x >= 240)) {
            if (!capture_brightness()) {
                brightness_error = update = 1;
                return;
            }
            int next = (int)light + (x <= 120 ? -5 : 5);
            apply_brightness(next < 5 ? 5u : next > 100 ? 100u : (unsigned)next);
        } else
            return;
        save_brightness();
    }
}
static void sun_icon(int x, int y, Color color, Color bg) {
    box(x - 7, y - 7, 15, 15, 7, color);
    box(x - 4, y - 4, 9, 9, 4, bg);
    for (int sign = -1; sign <= 1; sign += 2) {
        stroke(x, y + sign * 10, x, y + sign * 13, 3, color);
        stroke(x + sign * 10, y, x + sign * 13, y, 3, color);
        for (int dir = -1; dir <= 1; dir += 2)
            stroke(x + sign * 7, y + dir * 7, x + sign * 9, y + dir * 9, 2, color);
    }
}
static void paint_settings(void) {
    char percent[12] = "--";
    if (original_light)
        snprintf(percent, sizeof percent, "%u%%", light);
    if (view == SETTINGS) {
        middle(UI("设置", "Settings"), 48, 22, 180, t.fg);
        const char *rows[] = {UI("屏幕亮度", "Brightness"), UI("自动息屏", "Screen timeout"),
                              UI("关于墨页", "About")};
        for (int i = 0; i < 3; i++) {
            int y = 107 + i * 64;
            box(46, y - 27, 268, 54, 25, t.tile);
            if (i == 0)
                sun_icon(74, y, t.accent, t.tile);
            else if (i == 1) {
                box(62, y - 12, 25, 25, 12, t.accent);
                box(64, y - 10, 21, 21, 10, t.tile);
                stroke(74, y - 6, 74, y, 3, t.accent);
                stroke(74, y, 79, y + 3, 3, t.accent);
            } else
                book_icon(74, y, 26, t.accent, t.tile);
            label(rows[i], 98, y, 17, 135, 0, t.fg);
            if (i != 2)
                label(i ? duration_name(timeout_sec) : percent, 258, y, 14, 57, 1, t.muted);
            arrow(292, y, 1, t.accent);
        }
    } else if (view == BRIGHTNESS) {
        middle(UI("屏幕亮度", "Brightness"), 48, 22, 204, t.fg);
        for (int i = 0; i < 2; ++i) {
            int x = i ? 280 : 80;
            box(x - 29, 82, 58, 48, 24, t.tile);
            stroke(x - 9, 106, x + 9, 106, 3, t.accent);
            if (i)
                stroke(x, 97, x, 115, 3, t.accent);
        }
        middle(percent, 104, 34, 126, t.fg);
        int knob = 66 + (int)((light > 5 ? light - 5 : 0) * 228 + 47) / 95;
        box(66, 168, 228, 10, 5, t.rule);
        if (original_light) {
            box(66, 168, knob - 66, 10, 5, t.accent);
            box(knob - 15, 158, 31, 31, 15, t.accent);
            box(knob - 8, 165, 17, 17, 8, t.bg);
        }
        int system = !brightness_pref && original_light && !brightness_error;
        box(89, 215, 182, 43, 21, system ? t.accent : t.tile);
        middle(UI("跟随系统", "Follow system"), 236, 17, 169, system ? t.bg : t.accent);
        if (!original_light || brightness_error || (brightness_dirty && !brightness_drag))
            middle(!original_light ? UI("无法读取亮度", "Brightness unavailable")
                   : brightness_error ? UI("亮度调节失败", "Could not set brightness")
                                      : UI("设置未保存", "Setting not saved"),
                   272, 14, 246, t.accent);
    } else {
        middle(UI("关于墨页", "About"), 48, 21, 180, t.fg);
        box(143, 77, 74, 74, 26, t.accent);
        book_icon(180, 112, 46, t.bg, t.accent);
        middle(UI("墨页 · Inkdisc", "Inkdisc"), 175, 25, 260, t.fg);
        middle(UI("版本 " INK_VERSION, "Version " INK_VERSION), 208, 18, 256, t.accent);
        box(124, 228, 112, 1, 0, t.rule);
        middle("SNOWSKY DISC", 249, 15, 240, t.muted);
        middle("JackLiu56", 270, 14, 215, t.muted);
    }
    box(122, 288, 116, 40, 20, t.tile);
    middle(UI("返回", "Back"), 308, 17, 108, t.accent);
}
#endif
