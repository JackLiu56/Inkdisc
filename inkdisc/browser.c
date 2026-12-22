#include "browser.h"
#include "animation.h"
#include "button.h"
#include "paint.h"

/* The list owns a gesture from press to release, even outside its viewport.
 * The first visible row belongs to the browser; pixels between rows are transient. */
enum Gesture { IDLE, PRESSED, CAUGHT, DRAG, IGNORE, COAST, SNAP };
static struct {
    enum Gesture phase;
    enum View owner;
    int *top, count, pos, origin, x, y, last_y, velocity;
    int from, to;
    uint32_t last_time, start, duration;
} list;

int browser_limit(int count) { return count > SHOWN ? count - SHOWN : 0; }
static int bound(int px) {
    int max = browser_limit(list.count) * LIST_ROW;
    return px < 0 ? 0 : px > max ? max : px;
}
static void position(int px) {
    px = bound(px);
    if (px != list.pos)
        update = 1;
    list.pos = px;
    *list.top = (px + LIST_ROW / 2) / LIST_ROW;
}
static void align_row(void) {
    position(*list.top * LIST_ROW);
    list.phase = IDLE;
    update = 1;
}
void browser_reset(void) {
    if (list.phase != IDLE) {
        button_cancel();
        align_row();
    }
    list.top = NULL;
}
void browser_step(int *top, int count, int direction) {
    if (!direction)
        return;
    browser_reset();
    button_cancel();
    int next = *top + direction * SHOWN;
    int max = browser_limit(count);
    *top = next < 0 ? 0 : next > max ? max : next;
    update = 1;
}

/* A child always adds a slash and at least one byte. Parent lengths therefore
 * map to distinct slots along a path, without retaining copies of long names. */
static uint16_t history[2][CAP / 2];
void browser_enter(char *path, const char *child, int *top) {
    browser_reset();
    history[view == SONGS][strlen(path) / 2] = (uint16_t)*top;
    strcpy(path, child);
    *top = 0;
    motion_folder(1);
}
void browser_parent(char *path, int *top) {
    browser_reset();
    char *slash = strrchr(path, '/');
    *top = 0;
    if (slash && slash >= path + strlen(ROOT)) {
        *slash = 0;
        *top = history[view == SONGS][strlen(path) / 2];
        motion_folder(-1);
    }
}

static void snap(uint32_t now) {
    list.from = list.pos;
    list.to = *list.top * LIST_ROW;
    if (list.from == list.to || !motion.menus) {
        align_row();
        return;
    }
    list.phase = SNAP;
    list.start = now;
    list.duration = 95 + 4 * abs(list.from - list.to);
}
void browser_tick(uint32_t now) {
    if (!list.top)
        return;
    if (list.owner != view) {
        browser_reset();
        return;
    }
    if (list.phase != COAST && list.phase != SNAP)
        return;
    uint32_t elapsed = now - list.start;
    if (elapsed >= list.duration) {
        position(list.to);
        if (list.phase == COAST)
            snap(now);
        else
            align_row();
        return;
    }
    /* Cubic ease-out. Absolute time keeps the release distance independent of fps. */
    int rest = (int)((list.duration - elapsed) * 1024u / list.duration);
    int remaining = ((rest * rest >> 10) * rest) >> 10;
    position(list.from + (list.to - list.from) * (1024 - remaining) / 1024);
}
int browser_down(int x, int y, uint32_t now) {
    if (!list.top || view != list.owner)
        return 0;
    int moving = list.phase == COAST || list.phase == SNAP;
    if (y < LIST_TOP || y >= LIST_BOTTOM) {
        if (moving)
            align_row();
        return 0;
    }
    int empty = *list.top + (y - LIST_TOP) / LIST_ROW >= list.count;
    list.phase = moving || empty ? CAUGHT : PRESSED;
    list.x = x;
    list.y = list.last_y = y;
    list.last_time = now;
    list.velocity = 0;
    list.origin = list.pos;
    if (list.phase == CAUGHT)
        button_cancel();
    else
        button_down(x, y, now);
    return 1;
}
int browser_move(int x, int y, uint32_t now) {
    if (list.phase == IDLE || list.phase == COAST || list.phase == SNAP)
        return 0;
    if (list.owner != view) {
        browser_reset();
        return 1;
    }
    int dy = list.y - y, dx = abs(x - list.x);
    if (list.phase == PRESSED || list.phase == CAUGHT) {
        if (abs(dy) < 8 && dx < 12)
            return 1;
        button_cancel();
        list.phase = abs(dy) >= 8 && abs(dy) >= dx ? DRAG : IGNORE;
    }
    if (list.phase == DRAG) {
        uint32_t dt = now - list.last_time;
        if (dt && y != list.last_y) {
            int v = (list.last_y - y) * 1000 / (int)(dt > 1000 ? 1000 : dt);
            if (v > 2600) v = 2600;
            if (v < -2600) v = -2600;
            if (dt > 100 || (v < 0) != (list.velocity < 0) || !list.velocity)
                list.velocity = v;
            else
                list.velocity = (list.velocity * 2 + v * 3) / 5;
            list.last_y = y;
            list.last_time = now;
        }
        /* Discard overshoot so a reversal moves away from the edge immediately. */
        int wanted = list.origin + dy;
        position(wanted);
        list.origin += list.pos - wanted;
    }
    return 1;
}
int browser_up(int x, int y, uint32_t now) {
    if (!browser_move(x, y, now))
        return 0;
    if (list.phase == IDLE)
        return 1;
    if (list.phase == PRESSED) {
        list.phase = IDLE;
        button_up(x, y, 1, now);
        return 1;
    }
    /* A touch during deceleration only brakes. A pause before lifting removes momentum. */
    int v = list.velocity;
    uint32_t age = now - list.last_time;
    if (age > 35 && age < 105)
        v = v * (105 - (int)age) / 70;
    if (list.phase == DRAG && motion.menus && age < 105 && abs(v) >= 145) {
        int ms = 205 + abs(v) / 2;
        if (ms > 760) ms = 760;
        list.from = list.pos;
        list.to = bound(list.pos + v * ms / 3000);
        if (list.to != list.from) {
            list.start = now;
            list.duration = (uint32_t)(3000 * abs(list.to - list.from) / abs(v));
            list.phase = COAST;
            return 1;
        }
    }
    snap(now);
    return 1;
}

#ifdef INK_TEST
int browser_motion_stage(void) { return list.phase == COAST ? 2 : list.phase == SNAP ? 3 : 4; }
int browser_offset(void) { return list.pos; }
int browser_moving(void) { return list.phase != IDLE; }
#endif

/* Render each name once as it enters the viewport. Six strips cover the
 * four rows, a partially visible row and one spare when direction reverses.
 * The top 32 pixels are scratch until the header and battery are painted. */
enum { STRIP_W = 246, STRIP_H = 32, SLOTS = SHOWN + 2 };
typedef struct {
    Color pixels[STRIP_H][STRIP_W];
    char name[256];
    int ready, palette, music, folder, active;
} RowStrip;
static RowStrip cache[SLOTS];

static RowStrip *strip(const Entry *entry, int index, int active) {
    int music = view == SONGS;
    RowStrip *row = &cache[index % SLOTS];
    if (row->ready && row->palette == theme && row->music == music &&
        row->folder == entry->folder && row->active == active && !strcmp(row->name, entry->name))
        return row;
    row->ready = 1;
    row->music = music;
    row->palette = theme;
    row->folder = entry->folder;
    row->active = active;
    strcpy(row->name, entry->name);
    char name[256];
    strcpy(name, entry->name);
    if (!entry->folder && !music) {
        char *ext = strrchr(name, '.');
        if (ext) *ext = 0;
    }
    box(0, 0, STRIP_W, STRIP_H, 0, t.bg);
    if (entry->folder) {
        box(0, 8, 14, 6, 2, t.accent);
        box(0, 11, 23, 15, 3, t.accent);
    } else if (music) {
        box(2, 18, 10, 8, 4, t.accent);
        box(9, 7, 3, 15, 1, t.accent);
        stroke(10, 8, 18, 6, 3, t.accent);
        box(16, 6, 3, 6, 1, t.accent);
    } else
        book_icon(12, 16, 22, t.accent, t.bg);
    label(name, 35, 16, music ? 18 : 19, STRIP_W - 38, 0, active ? t.accent : t.fg);
    for (int r = 0; r < STRIP_H; ++r)
        memcpy(row->pixels[r], image + r * 360, sizeof row->pixels[r]);
    return row;
}
static void chevron(int x, int dir) {
    button_area(x - 18, 272, 36, 28);
    stroke(x - 6, 286 - dir * 2, x, 286 + dir * 4, 2, t.accent);
    stroke(x, 286 + dir * 4, x + 6, 286 - dir * 2, 2, t.accent);
}
void browser_draw(Entry *entries, int count, int *top, int limited,
                  const char *caption, const char *playing) {
    if (list.top != top || list.owner != view || count != list.count)
        browser_reset();
    list.top = top;
    list.owner = view;
    list.count = count;
    int max = browser_limit(count);
    if (*top > max) *top = max;
    if (list.phase == IDLE)
        list.pos = *top * LIST_ROW;

    int start = list.pos / LIST_ROW;
    for (int i = start; i <= start + SHOWN && i < count; ++i) {
        int y = LIST_TOP + LIST_ROW / 2 + i * LIST_ROW - list.pos;
        if (y - LIST_ROW / 2 >= LIST_BOTTOM)
            break;
        int dy = y - 182;
        int left = 34 + (16 * dy * dy + 2178) / 4356;
        int active = playing && !entries[i].folder && !strcmp(entries[i].name, playing);
        RowStrip *row = strip(&entries[i], i, active);
        if (i > start)
            box(57, y - LIST_ROW / 2, 246, 1, 0, t.rule);
        for (int r = 0; r < STRIP_H; ++r) {
            int line = y + r - STRIP_H / 2;
            if (line >= LIST_TOP && line < LIST_BOTTOM)
                memcpy(image + line * 360 + left, row->pixels[r], sizeof row->pixels[r]);
        }
        if (view == SHELF || entries[i].folder)
            arrow(350 - left, y, 1, t.muted);
        if (list.phase == IDLE || list.phase == PRESSED)
            button_area(left - 6, y - 20, 372 - 2 * left, 40);
    }
    box(0, 0, 360, LIST_TOP, 0, t.bg);
    box(0, LIST_BOTTOM, 360, 360 - LIST_BOTTOM, 0, t.bg);
    box(62, LIST_TOP, 236, 1, 0, t.rule);
    if (max) {
        int h = 116 * SHOWN / count;
        if (h < 16) h = 16;
        int y = 125 + list.pos * (116 - h) / (max * LIST_ROW);
        box(328, 125, 3, 116, 1, t.rule);
        box(328, y, 3, h, 1, t.accent);
    }
    if (list.pos > 0)
        chevron(78, -1);
    if (list.pos < max * LIST_ROW)
        chevron(282, 1);

    char range[48];
    int end = *top + SHOWN;
    if (end > count) end = count;
    if (count)
        snprintf(range, sizeof range, "%d–%d / %d%s", *top + 1, end, count, limited ? "+" : "");
    else
        strcpy(range, "0 / 0");
    int wide = count >= 1000;
    label(caption, wide ? 121 : 138, 79, 18, wide ? 112 : 145, 1, t.fg);
    label(range, wide ? 245 : 255, 79, wide ? 12 : 14, wide ? 121 : 102, 1, t.muted);
}
