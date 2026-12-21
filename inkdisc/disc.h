#include <glob.h>
#include <linux/input.h>
#include <linux/fb.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <time.h>
#include "disc_hw.h"
#include "lvgl/lvgl.h"
#include "fbdev.h"
#include "evdev.h"
static volatile sig_atomic_t stopping;
static lv_color_t frame[360 * 360];

static uint32_t now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint32_t)ts.tv_sec * 1000u + (uint32_t)ts.tv_nsec / 1000000u;
}
#include "screen.h"
static void on_stop(int signum) {
    (void)signum;
    stopping = 1;
}
static int find_touch(void) {
    glob_t files = {0};
    int ok = 0;
    if (!glob("/dev/input/event*", 0, NULL, &files)) {
        for (size_t i = 0; i < files.gl_pathc && !ok; i++) {
            char name[128] = {0};
            int f = open(files.gl_pathv[i], O_RDONLY | O_CLOEXEC);
            if (f < 0)
                continue;
            if (ioctl(f, EVIOCGNAME(sizeof name - 1), name) > 0 && !strcmp(name, "cst816t"))
                ok = evdev_set_file(files.gl_pathv[i]);
            close(f);
        }
    }
    globfree(&files);
    return ok;
}
static void touch_read(lv_indev_drv_t *d, lv_indev_data_t *data) {
    data->continue_reading = evdev_read(d, data);
    if (!accept_touch(data->state == LV_INDEV_STATE_PRESSED))
        data->state = LV_INDEV_STATE_RELEASED;
}
static void touch_event(lv_event_t *ev) {
    static lv_point_t start;
    lv_point_t pt;
    lv_indev_t *dev = lv_indev_get_act();
    if (!dev || asleep || wake_guard)
        return;
    lv_indev_get_point(dev, &pt);
    lv_event_code_t code = lv_event_get_code(ev);
    if (code == LV_EVENT_PRESSED) {
        start = pt;
        touch_down = 1;
        if (!brightness_begin(pt.x, pt.y))
            scrub_begin(pt.x, pt.y);
    }
    if (code == LV_EVENT_PRESSING && touch_down && brightness_drag)
        brightness_move(pt.x);
    if (code == LV_EVENT_PRESSING && touch_down && scrub_x >= 0 && scrub_x != pt.x) {
        scrub_x = pt.x < 0 ? 0 : pt.x;
        update = 1;
    }
    if (code == LV_EVENT_PRESS_LOST) {
        brightness_end();
        scrub_end(0, 0);
        touch_down = 0;
    }
    if (code == LV_EVENT_RELEASED && touch_down) {
        touch_down = 0;
        activity();
        if (brightness_drag) {
            brightness_move(pt.x);
            brightness_end();
            return;
        }
        if (scrub_x >= 0) {
            scrub_end(pt.x, 1);
            return;
        }
        int dx = pt.x - start.x, dy = pt.y - start.y;
        if (abs(dx) > 44 && abs(dx) > abs(dy))
            turn(dx < 0 ? 1 : -1);
        else if (abs(dx) < 36 && abs(dy) < 36)
            tap(start.x, start.y);
        activity();
    }
}
static int keys(int fd) {
    if (fd < 0)
        return 0;
    for (int i = 0; i < 24; i++) {
        unsigned code;
        int v;
        int rc = disc_hw_keys_read(fd, &code, &v);
        if (rc != 1) {
            if (rc == 0 || rc == -EAGAIN || rc == -EINTR)
                return 1;
            if (asleep)
                wake_screen();
            return 0;
        }
        handle_key(disc_hw_key_from_code(code), v);
    }
    return 1;
}
int main(int argc, char **argv) {
    if (argc > 1 && !strcmp(argv[1], "--help")) {
        puts("Inkdisc " INK_VERSION " | TXT + music | /tmp/sdcard/Books and Music");
        return 0;
    }
    char path[CAP], home[CAP];
    ssize_t n = readlink("/proc/self/exe", home, CAP - 1);
    if (n < 0 || n >= CAP - 1)
        return 1;
    home[n] = 0;
    char *end = strrchr(home, '/');
    if (!end)
        return 1;
    *end = 0;
    if (!(join(path, home, "font.ttf") && font_open(path)) &&
        !font_open("/usr/project/config/fonts/SourceHanSans-Regular.ttc")) {
        fprintf(stderr, "Missing system font. Add font.ttf to the app folder.\n");
        return 1;
    }
    if (!start_reader(home)) {
        finish();
        return 1;
    }
    struct sigaction sa = {0};
    sa.sa_handler = on_stop;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
    int fb = open("/dev/fb0", O_RDWR | O_CLOEXEC), key = -1, rc = 1;
    struct fb_var_screeninfo original;
    if (fb < 0 || ioctl(fb, FBIOGET_VSCREENINFO, &original) < 0 || original.xres != 360 ||
        original.yres != 360 || original.bits_per_pixel != 32 || original.yres_virtual < 720)
        goto done;
    lv_init();
    fbdev_init();
    if (!fbdev_is_ready())
        goto release;
    lv_disp_draw_buf_t db;
    lv_disp_draw_buf_init(&db, frame, NULL, 360 * 360);
    lv_disp_drv_t display;
    lv_disp_drv_init(&display);
    display.hor_res = 360;
    display.ver_res = 360;
    display.draw_buf = &db;
    display.flush_cb = fbdev_flush;
    display.rotated = LV_DISP_ROT_180;
    display.sw_rotate = 1;
    if (!lv_disp_drv_register(&display) || !find_touch())
        goto release;
    lv_indev_drv_t input;
    lv_indev_drv_init(&input);
    input.type = LV_INDEV_TYPE_POINTER;
    input.read_cb = touch_read;
    if (!lv_indev_drv_register(&input))
        goto release;
    lv_obj_t *scr = lv_scr_act();
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *canvas = lv_canvas_create(scr);
    if (!canvas)
        goto release;
    lv_canvas_set_buffer(canvas, image, 360, 360, LV_IMG_CF_TRUE_COLOR);
    lv_obj_set_pos(canvas, 0, 0);
    lv_obj_add_flag(canvas, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(canvas, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(canvas, touch_event, LV_EVENT_ALL, NULL);
    load_brightness();
    key = disc_hw_keys_open();
    uint32_t prev = now_ms();
    activity();
    while (!quit && !stopping && fbdev_is_ready()) {
        uint32_t now = now_ms(), dt = now - prev;
        prev = now;
        lv_tick_inc(dt);
        int key_available = keys(key);
        music_poll(dt > 5000 ? 5000 : (int)dt);
        poll_battery(now, asleep);
        if (!asleep) {
            int loading = locating;
            tick(dt > 5000 ? 5000 : (int)dt);
            if (update) {
                paint();
                lv_obj_invalidate(canvas);
            }
            lv_timer_handler();
            if (loading && !locating)
                activity();
            if (!stopping)
                check_idle(key_available);
        }
        usleep(asleep ? 45000 : (book && used && pages[used - 1] < length) ? 3000 : 11000);
    }
    rc = fbdev_is_ready() ? 0 : 1;
release:
    persist();
    wake_screen();
    restore_brightness();
    if (key >= 0)
        close(key);
    evdev_close();
    fbdev_exit();
    if (ioctl(fb, FBIOPAN_DISPLAY, &original) < 0)
        rc = 1;
done:
    if (fb >= 0)
        close(fb);
    finish();
    return rc;
}
