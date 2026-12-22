#include "animation.h"
#include "button.h"
#include "screen.h"
#include "settings.h"
#include "reader.h"
#include "engine.h"
#include "music.h"
#include "disc.h"
#include "battery.h"

/* Shared screen policy, used by the device and by the simulated hardware tests.
 * Include after the DISC hardware API (or test doubles) and now_ms(). */
int asleep, touch_down, wake_guard;
static uint32_t last_input, woke_at;
void activity(void) { last_input = now_ms(); }

/* An unsigned difference also works across the 32-bit millisecond wrap. */
int accept_touch(int pressed) {
    if (asleep)
        return 0;
    if (wake_guard) {
        if (!pressed && now_ms() - woke_at >= 180u)
            wake_guard = 0;
        return 0;
    }
    if (pressed || touch_down)
        activity();
    return 1;
}
void wake_screen(void) {
    if (!asleep)
        return;
    if (disc_hw_screen_set(light) != 0)
        return;
    if (disc_hw_touch_set_awake(1) != 0) {
        /* One retry, then leave the LCD lit so power and exit remain usable. */
        if (disc_hw_touch_set_awake(1) != 0)
            fprintf(stderr, "Inkdisc: touch wake failed\n");
    }
    asleep = 0;
    touch_down = 0;
    update = 1;
    woke_at = now_ms();
    last_input = woke_at;
    wake_guard = 1;
}
static void sleep_screen(void) {
    if (asleep)
        return;
    brightness_end();
    scrub_end(0, 0);
    save_audio_settings();
    persist();
    activity(); /* Back off on failure instead of retrying every frame. */
    unsigned n = 0;
    if (!disc_hw_backlight_get(&n) && n > 0 && n <= 100)
        light = n;
    if (disc_hw_touch_set_awake(0) != 0)
        return;
    if (disc_hw_screen_set(0) != 0) {
        disc_hw_touch_set_awake(1);
        return;
    }
    touch_down = 0;
    motion_reset();
    asleep = 1;
}
TEST_LINK void power(void) {
    if (asleep)
        wake_screen();
    else
        sleep_screen();
}
void check_idle(int key_available) {
    if (asleep || !key_available || touch_down || !timeout_sec || locating || quit)
        return;
    if (now_ms() - last_input >= timeout_sec * 1000u)
        sleep_screen();
}
void handle_key(disc_hw_key key, int value) {
    if (value != 1 && value != 2)
        return;
    int listening = audio_live(audio_state());
    if (!asleep && view == PLAYER && value == 1) {
        if (key == DISC_HW_KEY_PLAY)
            button_pulse(180, 190, now_ms());
        if (key == DISC_HW_KEY_VOLUME_DOWN || key == DISC_HW_KEY_VOLUME_UP)
            button_pulse(key == DISC_HW_KEY_VOLUME_DOWN ? 82 : 278, 246, now_ms());
    }
    if (value == 2 && (listening || (!asleep && view == PLAYER)) &&
        (key == DISC_HW_KEY_VOLUME_UP || key == DISC_HW_KEY_VOLUME_DOWN)) {
        if (!asleep)
            activity();
        /* Above the previous ceiling require individual presses, including in sleep. */
        if (key == DISC_HW_KEY_VOLUME_UP && READ_AUDIO(volume_step) >= OLD_CEILING_STEP)
            return;
        change_volume(key == DISC_HW_KEY_VOLUME_UP ? 1 : -1);
        return;
    }
    if (listening && key != DISC_HW_KEY_POWER) {
        if (value == 1) {
            if (key == DISC_HW_KEY_VOLUME_UP)
                change_volume(1);
            if (key == DISC_HW_KEY_VOLUME_DOWN)
                change_volume(-1);
            if (key == DISC_HW_KEY_PLAY)
                audio_toggle();
            if (!asleep)
                activity();
            update = 1;
        }
        return;
    }
    if (asleep && key != DISC_HW_KEY_POWER)
        return;
    activity();
    if (value != 1)
        return;
    if (key == DISC_HW_KEY_POWER)
        power();
    else if (view == PLAYER && key == DISC_HW_KEY_PLAY)
        play_index(position_song);
    else if (view == PLAYER && key == DISC_HW_KEY_VOLUME_UP)
        change_volume(1);
    else if (view == PLAYER && key == DISC_HW_KEY_VOLUME_DOWN)
        change_volume(-1);
    else if (view == SONGS && key == DISC_HW_KEY_PLAY) {
        view = music_origin;
        update = 1;
    } else if (key == DISC_HW_KEY_VOLUME_UP)
        turn(-1);
    else if (key == DISC_HW_KEY_VOLUME_DOWN)
        turn(1);
    else if (key == DISC_HW_KEY_PLAY)
        toggle_menu();
}
