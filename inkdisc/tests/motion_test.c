#include "test_common.h"
#include "animation.h"
#include "button.h"

/* Exercise the same touch and compositor path used by the device. Optional
 * captures are raw 360x360 BGRA frames sampled at 30 fps on a simulated clock. */
static uint32_t stamp;
static FILE *record;
static Color reference[360 * 360];
static void frames(int n) {
    for (int i = 0; i < n; i++) {
        motion_frame(stamp);
        if (record)
            assert(fwrite(image, 1, sizeof image, record) == sizeof image);
        stamp += 33;
    }
}
static void press(int x, int y) {
    button_down(x, y, stamp);
    frames(4);
    button_up(x, y, 1, stamp);
    frames(12);
}
static void snapshot(const char *name) {
    FILE *out = fopen(name, "wb");
    assert(out && fwrite(image, 1, sizeof image, out) == sizeof image);
    fclose(out);
}

void check_motion(void) {
    assert(view == TEXT && reader_page() == 2 && !locating);
    while (reader_indexing()) tick(5);
    assert(write_setting("motion", 99, 1));
    motion_load();
    assert(motion.buttons && motion.menus && motion.page == PAGE_COVER && motion.speed == 1);
    motion_reset();
    stamp = UINT32_MAX - 72;
    frames(1);
    assert(!motion_frame(stamp));
    for (int style = PAGE_OFF; style <= PAGE_FADE; ++style) {
        motion.page = style;
        for (int speed = 0; speed < 3; speed++) {
            motion.speed = speed;
            for (int dir = 1; dir >= -1; dir -= 2) {
                const unsigned ms[] = {120, 180, 250};
                memcpy(reference, image, sizeof image);
                turn(dir);
                assert(motion_frame(stamp));
                assert(motion_busy() == (style != PAGE_OFF));
                if (style != PAGE_OFF) {
                    assert(motion_frame(stamp + ms[speed] / 2));
                    assert(memcmp(reference, image, sizeof image));
                    assert(!memcmp(reference, image, STATUS_HEIGHT * 360 * sizeof(Color)));
                    memcpy(reference, image, sizeof image);
                    assert(motion_frame(stamp + ms[speed]));
                    assert(memcmp(reference, image, sizeof image));
                }
                stamp += 300;
                assert(!motion_busy());
                memcpy(reference, image, sizeof image);
                paint();
                assert(!memcmp(reference, image, sizeof image));
            }
        }
    }
    turn(1);
    frames(1);
    turn(1);
    frames(1);
    assert(!motion_busy() && reader_page() == 4);
    turn(-1);
    turn(-1);
    frames(1);
    assert(!motion_busy() && reader_page() == 2);
    puts("PASS: four page modes, three speeds, both directions, rollover and rapid turns");

    motion = (MotionOptions){1, 1, PAGE_COVER, 1};
    int pct = battery_percent, charging = battery_charging;
    battery_percent = 100;
    battery_charging = 1;
    update = 1;
    frames(1);
    snapshot("clock-full.raw");
    memcpy(reference, image, STATUS_HEIGHT * 360 * sizeof(Color));
    toggle_menu();
    frames(3);
    assert(!memcmp(reference, image, STATUS_HEIGHT * 360 * sizeof(Color)));
    assert(motion_skip_menu());
    battery_percent = pct;
    battery_charging = charging;
    update = 1;
    frames(1);
    assert(!motion_busy() && view == MENU);
    for (int i = 0; i < 3; i++) {
        theme = i;
        update = 1;
        frames(1);
        memcpy(reference, image, sizeof image);
        button_down(100, 290, stamp);
        frames(4);
        int pos = 290 * 360 + 76;
        assert((i == 1) ? image[pos] > reference[pos] : image[pos] < reference[pos]);
        assert(!motion_frame(stamp));
        button_move(180, 290, stamp);
        button_up(100, 290, 1, stamp);
        frames(5);
        assert(view == MENU && !memcmp(image, reference, sizeof image));
    }
    theme = 0;
    update = 1;
    frames(1);
    button_down(100, 290, stamp);
    button_cancel();
    button_up(100, 290, 1, stamp);
    assert(view == MENU);
    press(100, 290);
    press(180, 193);
    assert(view == ANIMATIONS);
    press(185, 91);
    assert(!motion.buttons);
    button_down(180, 142, stamp);
    assert(!motion_frame(stamp));
    button_up(180, 142, 1, stamp);
    frames(2);
    assert(!motion.menus);
    motion_load();
    assert(!motion.buttons && !motion.menus);
    press(180, 91);
    press(180, 142);
    press(180, 244);
    assert(view == MOTION_SPEED);
    press(180, 232);
    assert(motion.speed == 2);
    motion_load();
    assert(motion.speed == 2);
    press(180, 170);
    assert(motion.speed == 1);
    settings_back();
    frames(10);
    press(180, 193);
    assert(view == PAGE_STYLE);
    char prior[CAP];
    strcpy(prior, store);
    strcpy(store, "missing-parent/data");
    motion_save();
    assert(motion_unsaved());
    strcpy(store, prior);
    motion_retry();
    assert(!motion_unsaved());
    press(248, 239);
    motion_load();
    assert(motion.page == PAGE_FADE);
    press(112, 185);
    assert(motion.page == PAGE_OFF);
    press(112, 239);
    assert(motion.page == PAGE_COVER);
    for (int i = 0; i < 3; i++)
        press(180, 308);
    press(260, 290);
    assert(view == TEXT);
    puts("PASS: press, hold, cancel, exit and re-enter, night tint and preference persistence");

    const char *capture = getenv("INK_CAPTURE");
    if (capture) {
        record = fopen(capture, "wb");
        assert(record);
    }
    frames(15);
    press(286, 175);
    assert(reader_page() == 3);
    press(73, 175);
    assert(reader_page() == 2);
    press(180, 180);
    press(100, 290);
    snapshot("motion-settings.raw");
    press(180, 193);
    snapshot("motion-options.raw");
    press(180, 193);
    snapshot("motion-preview.raw");
    press(248, 185);
    press(248, 239);
    press(112, 239);
    press(180, 308);
    press(180, 244);
    snapshot("motion-speed.raw");
    press(180, 108);
    press(180, 170);
    press(180, 308);
    press(180, 308);
    press(180, 308);
    press(260, 290);
    frames(12);
    if (record) {
        fclose(record);
        record = NULL;
    }
    assert(view == TEXT && reader_page() == 2);
    for (int i = 1; i <= 2; i++) {
        theme = i;
        english = 1;
        update = 1;
        frames(1);
        press(180, 180);
        press(100, 290);
        snapshot(i == 1 ? "motion-settings-en.raw" : "motion-settings-jade.raw");
        press(180, 193);
        snapshot(i == 1 ? "motion-options-en.raw" : "motion-options-jade.raw");
        press(180, 193);
        snapshot(i == 1 ? "motion-preview-en.raw" : "motion-preview-jade.raw");
        for (int j = 0; j < 3; j++)
            press(180, 308);
        press(260, 290);
    }
    theme = english = 0;
    motion_reset();
    persist();
    puts("PASS: reading, settings, inline preview and return in English and Chinese");
}
