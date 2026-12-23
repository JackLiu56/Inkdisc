/* Windows host test. Link FreeType, build with /utf-8, run in tests directory. */
#include <assert.h>
#define INK_GAUGE "test-gauge"
#include "test_common.h"
uint32_t sim_time;
static int panel = 47, awake = 1, fail_screen, fail_touch;
uint32_t now_ms(void) { return sim_time; }
static int fail_read, fail_write;
int disc_hw_backlight_set(unsigned level) {
    assert(level > 0 && level <= 100 && awake);
    if (fail_write)
        return -1;
    panel = (int)level;
    return 0;
}
int disc_hw_backlight_get(unsigned *level) {
    if (fail_read)
        return -1;
    *level = (unsigned)panel;
    return 0;
}
int disc_hw_screen_set(unsigned brightness) {
    if (fail_screen)
        return -1;
    if (!brightness)
        assert(!awake);
    panel = (int)brightness;
    return 0;
}
int disc_hw_touch_set_awake(int value) {
    if (fail_touch)
        return -1;
    if (value)
        assert(panel != 0);
    awake = value;
    return 0;
}

static void check_screen(void) {
    assert(view == TEXT && current == 1);
    Pos kept = pages[current];
    timeout_sec = 30;
    sim_time = 0xfffff000u;
    activity();
    sim_time += 29999;
    check_idle(1);
    assert(!asleep);
    assert(accept_touch(1));
    touch_down = 1;
    sim_time += 32000;
    check_idle(1);
    assert(!asleep);
    assert(accept_touch(0));
    touch_down = 0;
    sim_time += 29990;
    check_idle(1);
    assert(!asleep);
    handle_key(DISC_HW_KEY_VOLUME_UP, 1);
    assert(current == 0 && dirty);
    sim_time += 20000;
    handle_key(DISC_HW_KEY_VOLUME_DOWN, 1);
    assert(current == 1);
    sim_time += 29999;
    check_idle(1);
    assert(!asleep);
    sim_time++;
    check_idle(0);
    assert(!asleep);
    locating = 1;
    check_idle(1);
    assert(!asleep);
    locating = 0;
    check_idle(1);
    assert(asleep && !panel && !awake && !dirty && saved);
    unsigned offset, len;
    assert(read_setting(bookid, &offset, &len) && offset == kept && len == length);
    handle_key(DISC_HW_KEY_VOLUME_DOWN, 1);
    assert(current == 1);
    assert(!accept_touch(1));
    sim_time += 240000;
    handle_key(DISC_HW_KEY_POWER, 1);
    assert(panel == 47 && awake && !asleep && current == 1 && view == TEXT);
    assert(!accept_touch(1));
    sim_time += 200;
    assert(!accept_touch(1));
    assert(!accept_touch(0));
    assert(!wake_guard);
    assert(accept_touch(0));
    check_idle(1);
    assert(!asleep);
    timeout_sec = 0;
    sim_time += 3600000;
    check_idle(1);
    assert(!asleep);
    handle_key(DISC_HW_KEY_POWER, 1);
    assert(asleep);
    handle_key(DISC_HW_KEY_POWER, 2);
    assert(asleep);
    handle_key(DISC_HW_KEY_POWER, 1);
    assert(!asleep);
    sim_time += 200;
    accept_touch(0);
    timeout_sec = 120;
    fail_screen = 1;
    power();
    assert(awake && !asleep && panel == 47);
    fail_screen = 0;
    fail_touch = 1;
    power();
    assert(awake && !asleep && panel == 47);
    fail_touch = 0;
    for (unsigned i = 0; i < 5; i++) {
        timeout_sec = delays[i];
        activity();
        sim_time += delays[i] * 1000u - 1;
        check_idle(1);
        assert(!asleep);
        sim_time++;
        check_idle(1);
        assert(asleep);
        wake_screen();
        sim_time += 200;
        accept_touch(0);
        assert(!asleep && awake && panel == 47 && current == 1);
    }
    timeout_sec = 120;
    puts("PASS: deadlines, rollover, wake guard, progress, key availability, brightness, manual "
         "power and faults");
}
void render(const char *path) {
    paint();
    FILE *f = fopen(path, "wb");
    assert(f);
    assert(fwrite(image, 4, 360 * 360, f) == 360 * 360);
    fclose(f);
}
static void check_settings(void) {
    unsigned value, format;
    assert(view == SHELF);
    assert(write_setting("brightness", 101, 1));
    load_brightness();
    assert(original_light == 47 && light == 47 && !brightness_pref);
    tap(140, 317);
    assert(view == SETTINGS);
    for (int lang = 0; lang <= 1; lang++) {
        english = lang;
        render(lang ? "settings-en.raw" : "settings.raw");
        tap(180, 235);
        assert(view == ABOUT);
        render(lang ? "about-en.raw" : "about.raw");
        tap(180, 308);
        assert(view == SETTINGS);
        tap(180, 107);
        assert(view == BRIGHTNESS);
        render(lang ? "brightness-en.raw" : "brightness.raw");
        tap(180, 308);
    }
    english = 0;
    tap(180, 107);
    tap(280, 106);
    assert(panel == 52 && !brightness_dirty);
    tap(80, 106);
    assert(panel == 47);
    assert(brightness_begin(180, 170));
    brightness_move(-20);
    assert(panel == 5 && brightness_dirty);
    brightness_move(360);
    assert(panel == 100 && brightness_dirty);
    assert(read_setting("brightness", &value, &format) && value == 47);
    brightness_end();
    assert(read_setting("brightness", &value, &format) && value == 100 && format == 1);
    tap(280, 106);
    assert(panel == 100);
    tap(66, 170);
    tap(80, 106);
    assert(panel == 5);
    tap(198, 170);
    assert(panel == 60);
    render("brightness-manual.raw");
    fail_write = 1;
    tap(280, 106);
    assert(panel == 60 && brightness_pref == 60 && brightness_error);
    render("brightness-error.raw");
    fail_write = 0;
    tap(280, 106);
    assert(!brightness_error && panel == 65);
    assert(brightness_begin(198, 175));
    power();
    assert(!brightness_drag && !brightness_dirty && asleep && !panel);
    power();
    sim_time += 200;
    accept_touch(0);
    assert(panel == 60 && view == BRIGHTNESS);
    restore_brightness();
    assert(panel == 47);
    original_light = brightness_pref = 0;
    load_brightness();
    assert(panel == 60 && original_light == 47);
    tap(180, 236);
    assert(!brightness_pref && panel == 47);
    assert(read_setting("brightness", &value, &format) && !value);
    original_light = 0;
    fail_read = 1;
    tap(80, 106);
    assert(panel == 47 && brightness_error);
    fail_read = 0;
    char previous[CAP];
    strcpy(previous, store);
    strcpy(store, "missing-parent/data");
    tap(80, 106);
    assert(panel == 42 && brightness_dirty && !brightness_error);
    strcpy(store, previous);
    tap(180, 236);
    assert(!brightness_dirty && panel == 47);
    handle_key(DISC_HW_KEY_PLAY, 1);
    assert(view == SETTINGS);
    tap(180, 308);
    assert(view == SHELF);
    puts("PASS: settings, About, brightness bounds, slider, wake, restore and faults");
}
static void open_timeout(int x, int y) {
    tap(x, y);
    assert(view == SETTINGS);
    tap(180, 142);
    assert(view == TIMEOUT);
}
static void leave_settings(void) {
    assert(view == SETTINGS);
    tap(180, 308);
}
static void check_text(const Byte *data, Pos n, const char *expect) {
    Pos len = 0;
    Byte *s = decode(data, n, &len);
    assert(s && len == strlen(expect) && !memcmp(s, expect, len));
    free(s);
}
static void check_layout(const Byte *s, Pos n) {
    for (int i = 0; i < 5; i++) {
        reading_size = sizes[i];
        size_set(reading_size);
        reset_width_cache();
        Pos p = 0;
        while (p < n) {
            Page pg = layout(s, n, p, reading_size);
            assert(pg.next > p && pg.next <= n && pg.count <= 16);
            for (int j = 0; j < pg.count; j++) {
                Line l = pg.lines[j];
                assert(l.start == p && l.end >= p && l.end <= n);
                int w = 0;
                while (p < l.end) {
                    unsigned c = utf8(s, n, &p);
                    assert(c < 0x110000);
                    w += advance(c);
                }
                assert(p == l.end && w <= 360 - 2 * l.x);
                Pos q = j + 1 < pg.count ? pg.lines[j + 1].start : pg.next;
                while (p < q) {
                    assert(s[p] == ' ' || s[p] == '\n');
                    p++;
                }
                assert(p == q);
            }
            assert(p == pg.next && (p == n || (s[p] & 192) != 128));
        }
    }
}

static void gauge_sample(const char *path, const char *text) {
    FILE *f = fopen(path, "wb");
    assert(f && fputs(text, f) >= 0);
    assert(!fclose(f));
}
static time_t local_stamp(int hour, int minute, int second) {
    struct tm local = {0};
    local.tm_year = 126;
    local.tm_mon = 0;
    local.tm_mday = 14;
    local.tm_hour = hour;
    local.tm_min = minute;
    local.tm_sec = second;
    local.tm_isdst = -1;
    time_t stamp = mktime(&local);
    assert(stamp != (time_t)-1);
    return stamp;
}
static void check_clock(void) {
    test_wall_time = local_stamp(23, 59, 59);
    update = 0;
    poll_clock(UINT32_MAX - 499, 0);
    assert(update && !strcmp(clock_text, "23:59"));
    ++test_wall_time;
    update = 0;
    poll_clock(499, 0);
    assert(!update && !strcmp(clock_text, "23:59"));
    poll_clock(500, 0);
    assert(update && !strcmp(clock_text, "00:00"));
    update = 0;
    test_wall_time += 36;
    poll_clock(1500, 0);
    assert(!update);
    test_wall_time = local_stamp(8, 7, 0);
    poll_clock(2700, 1);
    assert(!update && !strcmp(clock_text, "00:00"));
    poll_clock(2701, 0);
    assert(update && !strcmp(clock_text, "08:07"));
    test_wall_time -= 3600;
    poll_clock(3701, 0);
    assert(!strcmp(clock_text, "07:07"));
    test_wall_time = (time_t)-1;
    poll_clock(4701, 0);
    assert(!strcmp(clock_text, "--:--"));
    update = 0;
    poll_clock(5701, 0);
    assert(!update);
    test_wall_time = local_stamp(14, 35, 0);
    poll_clock(6701, 0);
    assert(update && !strcmp(clock_text, "14:35"));
    puts("PASS: local clock, midnight, rollover, minute refresh, sleep, time change and recovery");
}

static void check_gauge(void) {
    assert(!_mkdir(INK_GAUGE));
    poll_battery(0, 0);
    assert(battery_percent == -1 && !battery_charging);
    render("battery-unavailable.raw");
    gauge_sample(INK_GAUGE "/capacity", "100\n");
    gauge_sample(INK_GAUGE "/current_now", "23400\n");
    poll_battery(2999, 0);
    assert(battery_percent == -1);
    poll_battery(3000, 0);
    assert(battery_percent == 100 && battery_charging);
    render("battery-charging.raw");
    update = 0;
    poll_battery(6000, 0);
    assert(!update);
    gauge_sample(INK_GAUGE "/capacity", "15\n");
    gauge_sample(INK_GAUGE "/current_now", "-10500\n");
    poll_battery(6100, 1);
    assert(battery_percent == 100 && !update);
    poll_battery(6200, 0);
    assert(battery_percent == 15 && !battery_charging && update);
    render("battery-low.raw");
    const char *bad[] = {"101", "-1", "42x", "", "bad"};
    for (unsigned i = 0; i < sizeof bad / sizeof *bad; ++i) {
        gauge_sample(INK_GAUGE "/capacity", bad[i]);
        poll_battery(10000 + i * 3000, 0);
        assert(battery_percent == -1 && !battery_charging);
    }
    assert(!remove(INK_GAUGE "/current_now"));
    gauge_sample(INK_GAUGE "/capacity", "0");
    poll_battery(UINT32_MAX - 1000, 0);
    assert(battery_percent == 0 && !battery_charging);
    gauge_sample(INK_GAUGE "/capacity", "83\n");
    poll_battery(1999, 0);
    assert(battery_percent == 83 && !battery_charging);
    assert(!remove(INK_GAUGE "/capacity"));
    assert(!_rmdir(INK_GAUGE));
    puts("PASS: battery validation, charging, timer wrap, sleep and immediate wake refresh");
}
int main(void) {
    check_audio();
    check_migration();
    assert(font_open("C:/Windows/Fonts/msyh.ttc"));
    assert(start_reader("../assets"));
    assert(have_gbk);
    check_clock();
    check_gauge();
    assert(!quit);
    scale = 1;
    theme = 0;
    check_text((const Byte *)"\xef\xbb\xbf"
                             "hi\r\nthere",
               12, "hi\nthere");
    check_text((const Byte *)"\xd6\xd0\xce\xc4", 4, "中文");
    check_text((const Byte *)"\xff\xfe\x2d\x4e\x87\x65", 6, "中文");
    check_text((const Byte *)"\xfe\xff\x4e\x2d\x65\x87", 6, "中文");
    check_text((const Byte *)"\xff\xfe\x3d\xd8\x00\xde", 6, "😀");
    Pos n = 0;
    assert(!decode((const Byte *)"", 0, &n));
    assert(!decode((const Byte *)"\r\n ", 3, &n));
    static const Byte mix[] = "Hello，world! ABCD 昨夜雨疏风骤，浓睡不消残酒。\n\n emoji 😀  "
                              "123456789012345678901234567890ABCDEFGHIJKLMNOPQRSTUVWXYZ。 \n";
    Byte *longtext = (Byte *)malloc(10000 * (sizeof mix - 1));
    for (int i = 0; i < 10000; i++)
        memcpy(longtext + i * (sizeof mix - 1), mix, sizeof mix - 1);
    check_layout(longtext, 10000 * (sizeof mix - 1));
    free(longtext);
    open_book("../assets/sample.txt", "Please-Hold.txt");
    assert(book && length && valid_utf8(book, length));
    check_layout(book, length);
    for (int sz = 0; sz < 5; ++sz) {
        scale = sz;
        reflow(0);
        while (!failed && pages[used - 1] < length)
            tick(10);
        assert(!failed && used > 1 && pages[used - 1] == length);
        printf("Please Hold, %d px, %u pages\n", reading_size, used - 1);
    }
    shelf();
    scale = 1;
    strcpy(dir, ROOT "/Books");
    english = 0;
    check_settings();
    check_browser();
    assert(write_setting("screen_timeout", 42, 1));
    load_timeout();
    assert(timeout_sec == 120);
    for (int i = 0; i < 6; i++) {
        open_timeout(140, 317);
        assert(view == TIMEOUT);
        tap(110 + (i % 2) * 140, 117 + (i / 2) * 56);
        leave_settings();
        assert(view == SHELF && timeout_saved && timeout_sec == delays[i]);
        timeout_sec = 999;
        load_timeout();
        assert(timeout_sec == delays[i]);
    }
    open_timeout(140, 317);
    tap(110, 173);
    leave_settings();
    assert(timeout_sec == 120);
    open_timeout(140, 317);
    tap(180, 308);
    leave_settings();
    assert(view == SHELF && timeout_sec == 120);
    render("shelf.raw");
    tap(229, 45);
    assert(view == SHELF && english && lang_saved);
    render("shelf-en.raw");
    english = 0;
    load_language();
    assert(english);
    tap(229, 45);
    assert(!english && view == SHELF);
    english = 1;
    load_language();
    assert(!english);
    int prev_total = total;
    total = 0;
    tap(229, 45);
    render("empty-en.raw");
    tap(229, 45);
    total = prev_total;
    assert(!english);

    open_book("../assets/sample.txt", "Please-Hold.txt");
    assert(view == TEXT);
    locate(0);
    tick(10);
    tick(10);
    assert(current == 0 && used > 3);
    render("page.raw");
    static Color before[360 * 360];
    memcpy(before, image, sizeof before);
    test_wall_time = local_stamp(22, 8, 0);
    poll_clock(8000, 0);
    paint();
    assert(memcmp(before, image, 360 * STATUS_HEIGHT * sizeof(Color)));
    const int start = STATUS_HEIGHT * 360;
    assert(!memcmp(before + start, image + start, sizeof before - start * sizeof(Color)));
    assert(current == 0 && reader_page() == 1);
    test_wall_time = local_stamp(14, 35, 0);
    poll_clock(9000, 0);
    paint();
    assert(!memcmp(before, image, sizeof before));
    puts("PASS: clock repaint leaves the title, text, page number and position unchanged");
    tap(289, 133);
    tick(20);
    assert(current == 1);
    tap(46, 172);
    assert(current == 0);
    turn(1);
    Pos pos = pages[current];
    tick(2500);
    assert(saved);
    shelf();
    open_book("../assets/sample.txt", "Please-Hold.txt");
    tick(10);
    tick(10);
    assert(current == 1 && pages[current] == pos);
    check_jump();
    check_motion();
    check_screen();
    check_music();
    tap(180, 177);
    assert(view == MENU);
    render("menu.raw");
    for (theme = 1; theme < 3; theme++) {
        render(theme == 1 ? "menu-night.raw" : "menu-jade.raw");
        english = 1;
        render(theme == 1 ? "menu-night-en.raw" : "menu-jade-en.raw");
        english = 0;
    }
    theme = 0;
    open_timeout(122, 295);
    assert(view == TIMEOUT);
    render("timeout.raw");
    tap(250, 117);
    leave_settings();
    assert(view == MENU && timeout_sec == 60);
    open_timeout(122, 295);
    handle_key(DISC_HW_KEY_PLAY, 1);
    leave_settings();
    assert(view == MENU);
    open_timeout(122, 295);
    tap(110, 173);
    leave_settings();
    assert(view == MENU && timeout_sec == 120);
    Pos saved_page = current;
    tap(228, 45);
    assert(view == MENU && english && current == saved_page && theme == 0 && scale == 1);
    render("menu-en.raw");
    open_timeout(122, 295);
    assert(view == TIMEOUT);
    render("timeout-en.raw");
    tap(180, 308);
    leave_settings();
    assert(view == MENU && current == saved_page);
    tap(239, 295);
    assert(view == TEXT && english && current == saved_page);
    toggle_menu();
    tap(228, 45);
    assert(!english && view == MENU && pages[current] == pos && lang_saved);
    tap(170, 172);
    assert(theme == 1);
    tap(270, 109);
    tick(20);
    tick(20);
    assert(reading_size == 22 && pages[current] <= pos && pages[current + 1] > pos);
    render("night.raw");
    toggle_menu();
    tap(274, 170);
    tap(180, 232);
    assert(view == PAGE_JUMP);
    tap(92, 259);
    tick(20);
    assert(theme == 2 && current == 0);
    render("jade.raw");
    toggle_menu();
    tap(273, 224);
    tick(10);
    assert(current >= 1);
    toggle_menu();
    tap(89, 224);
    tick(10);
    assert(current == 0);
    toggle_menu();
    tap(132, 44);
    assert(view == SHELF);
    tap(132, 45);
    assert(!strcmp(dir, ROOT));
    tap(228, 45);
    assert(english);
    render("root-en.raw");
    tap(132, 45);
    assert(!strcmp(dir, ROOT) && english);
    tap(228, 45);
    assert(!english);
    tap(180, 282);
    assert(view == SONGS);
    tap(140, 162);
    assert(view == PLAYER);
    tap(130, 45);
    assert(view == SHELF && audio_live(audio_state()));
    tap(233, 317);
    assert(quit);
    finish();
    assert(audio_state() == A_IDLE && !playlist && !tracks);
    puts("PASS: encodings, 5 sizes, wrap, round margins, gestures, position, themes, exit, EN/ZH "
         "toggle, persistence, navigation");
    return 0;
}
