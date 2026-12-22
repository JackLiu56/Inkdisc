#include "animation.h"
#include "button.h"
#include "settings.h"
#include "disc.h"
#include "paint.h"
#include "reader.h"
#include "storage.h"

/* Settings shared by the library and reading menu. The backlight is global
 * hardware. Capture a restorable value before changing it. */
unsigned light = 60;
TEST_LINK unsigned original_light, brightness_pref;
int brightness_drag;
TEST_LINK int brightness_dirty, brightness_error, last_drag_x;
void save_brightness(void) {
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
void load_brightness(void) {
    unsigned value, format;
    capture_brightness();
    if (read_setting("brightness", &value, &format) && format == 1 &&
        value >= 5 && value <= 100) {
        apply_brightness(value);
        brightness_dirty = 0;
    }
}
void restore_brightness(void) {
    if (original_light && (light != original_light || brightness_error) &&
        disc_hw_backlight_set(original_light) != 0)
        fprintf(stderr, "Inkdisc: could not restore brightness\n");
}
void brightness_move(int x) {
    if (x < 66) x = 66;
    if (x > 294) x = 294;
    int step = (x - 66 + 6) / 12;
    if (step != last_drag_x) {
        last_drag_x = step;
        apply_brightness((unsigned)(step + 1) * 5);
    }
}
int brightness_begin(int x, int y) {
    if (view != BRIGHTNESS || x < 42 || x > 318 || y < 145 || y > 202)
        return 0;
    brightness_drag = 1;
    last_drag_x = -1;
    brightness_move(x);
    return 1;
}
void brightness_end(void) {
    if (brightness_drag) {
        brightness_drag = 0;
        save_brightness();
        update = 1;
    }
}
int settings_view(void) {
    return view == SETTINGS || view == ABOUT || view == BRIGHTNESS ||
           view == ANIMATIONS || view == PAGE_STYLE || view == MOTION_SPEED;
}
static int sample;
void settings_back(void) {
    brightness_end();
    save_brightness();
    motion_retry();
    view = view == SETTINGS ? settings_origin :
           (view == PAGE_STYLE || view == MOTION_SPEED) ? ANIMATIONS : SETTINGS;
    update = 1;
}
void settings_tap(int x, int y) {
    if (x >= 108 && x <= 252 && y >= 277 && y <= 337) {
        settings_back();
        return;
    }
    if (view == PAGE_STYLE) {
        if (x >= 44 && x <= 316 && y >= 158 && y < 266) {
            motion.page = 2 * ((y - 158) / 54) + (x >= 180);
            sample ^= 1;
            motion_save();
            motion_preview();
        }
        return;
    }
    if (view == MOTION_SPEED) {
        if (x >= 58 && x <= 302 && y >= 77 && y < 263) {
            motion.speed = (y - 77) / 62;
            motion_save();
        }
        return;
    }
    if ((view == SETTINGS || view == ANIMATIONS) && x >= 43 && x <= 317 && y >= 66 && y < 270) {
        int row = (y - 66) / 51;
        if (view == ANIMATIONS) {
            if (row == 0) motion.buttons ^= 1;
            else if (row == 1) motion.menus ^= 1;
            else view = row == 2 ? PAGE_STYLE : MOTION_SPEED;
            if (row < 2) motion_save();
            update = 1;
            return;
        }
        const enum View dest[] = {BRIGHTNESS, TIMEOUT, ANIMATIONS, ABOUT};
        view = dest[row];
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
void paint_settings(void) {
    char percent[12] = "--";
    if (original_light)
        snprintf(percent, sizeof percent, "%u%%", light);
    const char *effects[] = {UI("关闭", "Off"), UI("平移", "Slide"),
                             UI("覆盖", "Cover"), UI("渐变", "Fade")};
    const char *speeds[] = {UI("快速", "Fast"), UI("标准", "Normal"), UI("舒缓", "Slow")};
    if (view == SETTINGS || view == ANIMATIONS) {
        int sub = view == ANIMATIONS;
        middle(sub ? UI("动画效果", "Animations") : UI("设置", "Settings"), 45, 21, 180, t.fg);
        const char *main_rows[] = {UI("屏幕亮度", "Brightness"), UI("自动息屏", "Screen timeout"),
                                   UI("动画效果", "Animations"), UI("关于墨页", "About")};
        const char *rows[] = {UI("按键动画", "Buttons"), UI("菜单动画", "Menus"),
                              UI("翻页动画", "Page turn"), UI("动画速度", "Speed")};
        const char *on = UI("开启", "On"), *off = UI("关闭", "Off");
        const char *values[] = {percent, duration_name(timeout_sec),
                                motion.buttons || motion.menus || motion.page ? on : off, ""};
        for (int i = 0; i < 4; i++) {
            int y = 91 + i * 51;
            button_box(49, y - 22, 262, 44, 22, t.tile);
            if (!sub) {
                if (i == 0)
                    sun_icon(75, y, t.accent, t.tile);
                else if (i == 1) {
                    box(63, y - 12, 25, 25, 12, t.accent);
                    box(65, y - 10, 21, 21, 10, t.tile);
                    stroke(75, y - 6, 75, y, 2, t.accent);
                    stroke(75, y, 80, y + 3, 2, t.accent);
                } else if (i == 2) {
                    arrow(69, y, 1, t.accent);
                    arrow(79, y, 1, t.accent);
                } else
                    book_icon(75, y, 24, t.accent, t.tile);
                label(main_rows[i], 96, y, 16, 126, 0, t.fg);
                label(values[i], 253, y, 14, 54, 1, t.muted);
            } else {
                label(rows[i], 74, y, 18, 125, 0, t.fg);
                if (i < 2) {
                    int active = i ? motion.menus : motion.buttons;
                    box(237, y - 13, 49, 26, 13, active ? t.accent : t.rule);
                    box(active ? 263 : 240, y - 10, 20, 20, 10, active ? t.bg : t.muted);
                    continue;
                }
                label(i == 2 ? effects[motion.page] : speeds[motion.speed],
                      242, y, 16, 80, 1, t.accent);
            }
            arrow(289, y, 1, t.accent);
        }
    } else if (view == PAGE_STYLE) {
        middle(UI("翻页动画", "Page turn"), 46, 21, 188, t.fg);
        box(60, 74, 240, 78, 14, t.tile);
        book_icon(94, 112, 32, t.accent, t.tile);
        label(sample ? UI("第二页", "Page two") : UI("第一页", "Page one"),
              127, 96, 17, 156, 0, t.fg);
        for (int i = 0; i < 3; i++)
            box(127, 113 + 9 * i, 141 - (i == 2 ? (sample ? 69 : 35) : i * 8), 3, 1, t.muted);
        for (int i = 0; i < 4; i++) {
            int x = 112 + (i % 2) * 136, y = 185 + (i / 2) * 54;
            int active = motion.page == i;
            button_box(x - 63, y - 22, 126, 44, 22, active ? t.accent : t.tile);
            label(effects[i], x, y, 18, 112, 1, active ? t.bg : t.accent);
        }
    } else if (view == MOTION_SPEED) {
        middle(UI("动画速度", "Speed"), 46, 21, 186, t.fg);
        const char *ms[] = {"120 ms", "180 ms", "250 ms"};
        for (int i = 0; i < 3; ++i) {
            int y = 108 + 62 * i, active = motion.speed == i;
            button_box(64, y - 24, 232, 48, 24, active ? t.accent : t.tile);
            label(speeds[i], 88, y, 18, 112, 0, active ? t.bg : t.fg);
            label(ms[i], 241, y, 15, 81, 1, active ? t.bg : t.muted);
        }
    } else if (view == BRIGHTNESS) {
        middle(UI("屏幕亮度", "Brightness"), 48, 22, 204, t.fg);
        for (int i = 0; i < 2; ++i) {
            int x = i ? 280 : 80;
            button_box(x - 29, 82, 58, 48, 24, t.tile);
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
        button_box(89, 215, 182, 43, 21, system ? t.accent : t.tile);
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
    if (motion_unsaved() && (view == ANIMATIONS || view == PAGE_STYLE || view == MOTION_SPEED))
        middle(UI("设置未保存", "Not saved"), 276, 14, 176, t.accent);
    button_box(122, 288, 116, 40, 20, t.tile);
    middle(UI("返回", "Back"), 308, 17, 108, t.accent);
}
