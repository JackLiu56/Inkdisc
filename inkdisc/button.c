#include "button.h"
#include "animation.h"
#include "reader.h"

/* Register the same rectangles we draw. Bare labels and list rows have no tile. */
typedef struct { int x, y, w, h, bare; } Target;
static Target targets[24], pressed;
static int count, tracking, canceled, origin_x, origin_y;
static enum View owner, painted;
static int phase, amount, start_level, restore;
static uint32_t started;
enum { REST, DOWN, HELD, UP, PULSE };

void buttons_begin(void) {
    count = 0;
    painted = view;
}
static void add(int x, int y, int w, int h, int bare) {
    if (count < (int)(sizeof targets / sizeof *targets) && x >= 0 && y >= 0 &&
        w > 0 && h > 0 && x + w <= 360 && y + h <= 360)
        targets[count++] = (Target){x, y, w, h, bare};
}
void button_area(int x, int y, int w, int h) { add(x, y, w, h, 1); }
void button_box(int x, int y, int w, int h, int r, Color color) {
    add(x, y, w, h, 0);
    box(x, y, w, h, r, color);
}

static int hit(int x, int y) {
    int best = -1, distance = 101;
    for (int i = 0; i < count; ++i) {
        Target b = targets[i];
        int dx = abs(2 * (x - b.x) - b.w) - b.w;
        int dy = abs(2 * (y - b.y) - b.h) - b.h;
        dx = dx > 0 ? (dx + 1) / 2 : 0;
        dy = dy > 0 ? (dy + 1) / 2 : 0;
        if (dx * dx + dy * dy < distance) {
            distance = dx * dx + dy * dy;
            best = i;
        }
    }
    return best;
}

void button_cancel(void) {
    if (phase || amount)
        restore = 1;
    phase = amount = tracking = 0;
    canceled = 1;
}
void button_down(int x, int y, uint32_t now) {
    button_cancel();
    owner = view;
    if (owner != painted)
        return;
    origin_x = x;
    origin_y = y;
    canceled = 0;
    int i = hit(x, y);
    if (i < 0)
        return;
    tracking = 1;
    pressed = targets[i];
    if (motion.buttons) {
        phase = DOWN;
        started = now;
    }
}

static void release(uint32_t now) {
    if (phase == DOWN || phase == HELD) {
        start_level = amount < 160 ? 160 : amount;
        phase = UP;
        started = now;
    }
}
void button_move(int x, int y, uint32_t now) {
    if (!tracking || canceled)
        return;
    int i = hit(x, y);
    if (view != owner || i < 0 || targets[i].x != pressed.x || targets[i].y != pressed.y) {
        canceled = 1;
        release(now);
    }
}
void button_up(int x, int y, int tap_allowed, uint32_t now) {
    button_move(x, y, now);
    release(now);
    if (tap_allowed && !canceled && view == owner) {
        if (tracking)
            tap(pressed.x + pressed.w / 2, pressed.y + pressed.h / 2);
        else if (view == TEXT || view == NOTICE)
            tap(origin_x, origin_y);
    }
    tracking = 0;
    canceled = 1;
}
void button_pulse(int x, int y, uint32_t now) {
    if (!motion.buttons || tracking || view != painted)
        return;
    int i = hit(x, y);
    if (i >= 0) {
        button_cancel();
        owner = view;
        pressed = targets[i];
        started = now;
        phase = PULSE;
    }
}

static Color tint(Color c, Color to, unsigned weight) {
    unsigned a = 256 - weight;
    return 0xff000000u | (((c & 0xff00ff) * a + (to & 0xff00ff) * weight) >> 8 & 0xff00ff)
                       | (((c & 0xff00) * a + (to & 0xff00) * weight) >> 8 & 0xff00);
}
/* Resample only this control from a pristine snapshot, never from a previous frame. */
static void draw_pressed(const Color *clean, int level) {
    Target b = pressed;
    Color bg = 0xff000000u | t.bg;
    int w = b.w - (b.w * level + 2560) / 5120;
    int h = b.h - (b.h * level + 2560) / 5120;
    int ox = (b.w - w) / 2, oy = (b.h - h) / 2;
    int map[360];
    for (int x = 0; x < w; ++x)
        map[x] = ((2 * x + 1) * b.w) / (2 * w);
    for (int y = 0; y < b.h; ++y) {
        Color *dst = image + (b.y + y) * 360 + b.x;
        for (int x = 0; x < b.w; ++x)
            dst[x] = bg;
        if (y < oy || y >= oy + h)
            continue;
        int sy = ((2 * (y - oy) + 1) * b.h) / (2 * h);
        const Color *src = clean + (b.y + sy) * 360 + b.x;
        for (int x = 0; x < w; ++x) {
            Color c = src[map[x]];
            if (b.bare && c == bg) {
                int dx = w - 2 * x - 1, dy = h - 2 * (y - oy) - 1;
                dx = abs(dx) - (w - h);
                if (dx > 0 && dx * dx + dy * dy > h * h)
                    continue;
            }
            if (c != bg || b.bare)
                dst[ox + x] = tint(c, theme == 1 ? 0xffffffu : 0, (unsigned)level * 31 / 256);
        }
    }
}
int button_frame(const Color *clean, uint32_t now, int force) {
    if (phase && (!motion.buttons || owner != view))
        button_cancel();
    int dirty = restore;
    if (restore) {
        memcpy(image, clean, sizeof image);
        restore = 0;
    }
    if (!phase)
        return dirty;
    uint32_t dt = now - started;
    int level = 256;
    if (phase == PULSE && dt >= 60) {
        phase = UP;
        start_level = 256;
        started += 60;
        dt -= 60;
    }
    if (phase == UP) {
        level = dt >= 100 ? 0 : start_level * (100 - (int)dt) * (100 - (int)dt) / 10000;
        if (!level) {
            phase = REST;
            amount = 0;
            memcpy(image, clean, sizeof image);
            return 1;
        }
    } else if (dt < 60)
        level = 64 + (int)dt * 192 / 60;
    else if (phase == DOWN)
        phase = HELD;
    if (!force && !dirty && level == amount)
        return 0;
    amount = level;
    draw_pressed(clean, level);
    return 1;
}
