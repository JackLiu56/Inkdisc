#include "browser.h"
#include "animation.h"
#include "button.h"
#include "battery.h"
#include "reader.h"
#include "storage.h"

MotionOptions motion = {1, 1, PAGE_COVER, 1};
static int unsaved;
void motion_load(void) {
    unsigned bits, version;
    motion = (MotionOptions){1, 1, PAGE_COVER, 1};
    unsaved = 0;
    if (read_setting("motion", &bits, &version) && version == 1 && bits < 48) {
        motion.buttons = bits & 1;
        motion.menus = (bits >> 1) & 1;
        motion.page = (bits >> 2) & 3;
        motion.speed = bits >> 4;
    }
}
void motion_save(void) {
    unsigned bits = motion.buttons | (motion.menus << 1) | (motion.page << 2) | (motion.speed << 4);
    unsaved = !write_setting("motion", bits, 1);
    update = 1;
}
void motion_retry(void) { if (unsaved) motion_save(); }
int motion_unsaved(void) { return unsaved; }

/* Two fixed-size snapshots. No allocation, font calls or waiting in the compositor. */
static Color previous[360 * 360], clean[360 * 360];
enum { MENU_UP = 4, MENU_DOWN };
static enum View shown;
static int folder_direction;
static int valid, pending, preview, effect, direction, demo, navigating;
static uint32_t start, duration, last;
static const unsigned times[] = {120, 180, 250};

void motion_reset(void) {
    browser_reset();
    valid = pending = preview = effect = folder_direction = 0;
    button_cancel();
    update = 1;
}
int motion_busy(void) { return effect != 0; }
int motion_skip_menu(void) {
    if (!effect || !navigating)
        return 0;
    /* A tap on a moving menu must never activate an unseen destination control. */
    effect = 0;
    update = 1;
    return 1;
}
void motion_turn(int dir) {
    /* Consecutive turns update the real page immediately, without an animation queue. */
    pending = (pending || effect) ? 2 : dir;
}
void motion_folder(int dir) {
    folder_direction = dir;
    update = 1;
}
void motion_preview(void) { preview = 1; }

static Color blend(Color a, Color b, unsigned mix) {
    unsigned inv = 256 - mix;
    return 0xff000000u | ((((a & 0xff00ff) * inv + (b & 0xff00ff) * mix) >> 8) & 0xff00ff)
                       | ((((a & 0xff00) * inv + (b & 0xff00) * mix) >> 8) & 0xff00);
}
static void composite(unsigned p) {
    /* Keep the clock and battery fixed. A style preview moves only the sample card. */
    int x = demo ? 60 : 0, y = demo ? 74 : STATUS_HEIGHT;
    int w = demo ? 240 : 360, h = demo ? 78 : 360 - y;
    if (effect == MENU_UP || effect == MENU_DOWN) {
        int n = (int)p * h / 256;
        Color *dst = image + y * 360;
        const Color *a = previous + y * 360, *b = clean + y * 360;
        if (effect == MENU_UP) {
            memcpy(dst, a, (h - n) * 360 * sizeof(Color));
            memcpy(dst + (h - n) * 360, b, n * 360 * sizeof(Color));
        } else {
            memcpy(dst, b, n * 360 * sizeof(Color));
            memcpy(dst + n * 360, a, (h - n) * 360 * sizeof(Color));
        }
        return;
    }
    int n = (int)p * w / 256, left = direction > 0 ? w - n : n;
    for (int j = y; j < y + h; j++) {
        int offset = j * 360 + x;
        Color *dst = image + offset;
        const Color *a = previous + offset, *b = clean + offset;
        if (effect == PAGE_FADE) {
            for (int i = 0; i < w; ++i)
                dst[i] = blend(a[i], b[i], p);
        } else if (effect == PAGE_SLIDE) {
            const Color *l = direction > 0 ? a : b;
            const Color *r = direction > 0 ? b : a;
            memcpy(dst, l + w - left, left * sizeof(Color));
            memcpy(dst + left, r, (w - left) * sizeof(Color));
        } else {
            if (direction > 0) {
                memcpy(dst, a, left * sizeof(Color));
                memcpy(dst + left, b, n * sizeof(Color));
            } else {
                memcpy(dst, b + w - n, n * sizeof(Color));
                memcpy(dst + n, a + n, (w - n) * sizeof(Color));
            }
            int edge = direction > 0 ? w - n : n;
            if (n && n < w)
                for (int i = 0; i < 8; ++i) {
                    int k = direction > 0 ? edge - 1 - i : edge + i;
                    if (k >= 0 && k < w)
                        dst[k] = blend(dst[k], 0, (unsigned)(8 - i) * 5);
                }
        }
    }
}
static int depth(enum View v) {
    switch (v) {
    case SHELF: return 0;
    case TEXT: return 1;
    case MENU: return 2;
    case SETTINGS: case PAGE_JUMP: case SONGS: return 3;
    case PLAYER: case ANIMATIONS: case TIMEOUT: case BRIGHTNESS: case ABOUT: return 4;
    case SOUND: case PAGE_STYLE: case MOTION_SPEED: return 5;
    default: return 6;
    }
}
static void begin(uint32_t now) {
    int change = valid && view != shown;
    navigating = change || folder_direction;
    int interrupted = effect != 0;
    effect = 0;
    demo = preview && view == PAGE_STYLE && !change;
    direction = 1;
    if (folder_direction && valid && !change && motion.menus && !interrupted) {
        direction = folder_direction;
        effect = PAGE_SLIDE;
    } else if (demo)
        effect = motion.page;
    else if (change && motion.menus && !locating && !interrupted && view != NOTICE) {
        direction = depth(view) >= depth(shown) ? 1 : -1;
        effect = shown == TEXT && view == MENU ? MENU_UP :
                 shown == MENU && view == TEXT ? MENU_DOWN : PAGE_SLIDE;
    } else if (valid && !change && view == TEXT && !locating && abs(pending) == 1) {
        direction = pending;
        effect = motion.page;
    }
    if (effect) {
        memcpy(previous, demo ? clean : image, sizeof previous);
        start = last = now;
        duration = times[motion.speed];
    }
    if (change || effect)
        button_cancel();
    pending = preview = folder_direction = 0;
}

int motion_frame(uint32_t now) {
    browser_tick(now);
    int redraw = update || !valid;
    if (redraw) {
        /* Battery and player updates may arrive mid-transition. Refresh the destination
           without restarting the clock or reusing a partially composited source. */
        if (!valid || shown != view || pending || preview || folder_direction)
            begin(now);
        paint();
        memcpy(clean, image, sizeof clean);
        shown = view;
        valid = 1;
    }
    if (effect) {
        uint32_t elapsed = now - start;
        if (elapsed >= duration) {
            effect = 0;
            memcpy(image, clean, sizeof image);
            redraw = 1;
        } else {
            if (!redraw && now - last < 24)
                return 0;
            last = now;
            unsigned t = elapsed * 256u / duration;
            unsigned eased = (t * t * (768 - 2 * t) + 32768) >> 16;
            composite(eased);
            return 1;
        }
    }
    return button_frame(clean, now, redraw) || redraw;
}
