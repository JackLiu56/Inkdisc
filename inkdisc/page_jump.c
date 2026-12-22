#include "button.h"
#include "page_jump.h"
#include "reader.h"
#include "paint.h"

/* Keep the current byte offset until the requested page has been laid out. */
static Pos number;
static int waiting, invalid;
enum { FIRST_X = 92, FIRST_Y = 121, DX = 88, DY = 46 };

void jump_open(void) {
    number = 0;
    waiting = invalid = 0;
    view = PAGE_JUMP;
    update = 1;
}

void jump_poll(void) {
    if (view != PAGE_JUMP || !waiting)
        return;
    if (number > reader_ready_pages() && reader_indexing())
        return;
    waiting = 0;
    if (!reader_jump(number))
        invalid = update = 1;
}

void jump_tap(int x, int y) {
    if (abs(y - 310) <= 23 && abs(x - 180) <= 99) {
        if (x < 177) {
            waiting = 0;
            view = MENU;
        } else if (x > 183 && !waiting) {
            invalid = !number;
            waiting = !!number;
            jump_poll();
        }
        update = 1;
        return;
    }
    if (waiting)
        return;
    for (int i = 0; i < 12; ++i) {
        int cx = FIRST_X + DX * (i % 3), cy = FIRST_Y + DY * (i / 3);
        if (abs(x - cx) > 42 || abs(y - cy) > 22)
            continue;
        update = 1;
        invalid = 0;
        if (i == 9)
            reader_jump(1);
        else if (i == 11)
            number /= 10;
        else {
            unsigned digit = i == 10 ? 0u : (unsigned)i + 1;
            /* Eight digits cover even one page per input byte. */
            if (number < 10000000u)
                number = number * 10 + digit;
            invalid = !number;
        }
        return;
    }
}

void jump_paint(void) {
    char buf[80];
    int indexing = reader_indexing();
    int bad = invalid || (number && !indexing && number > reader_ready_pages());
    const char *heading = waiting ? UI("正在排版…", "Finding page…")
                        : bad ? UI("页码超出范围", "Out of range")
                        : UI("输入页码", "Go to page");
    middle(heading, 43, 19, 190, bad ? t.accent : t.fg);
    Pos shown = number ? number : reader_page();
    const char *prefix = number ? "" : UI("当前 ", "Now ");
    if (indexing)
        snprintf(buf, sizeof buf, "%s%u / …", prefix, shown);
    else
        snprintf(buf, sizeof buf, "%s%u / %u", prefix, shown, reader_ready_pages());
    middle(buf, 76, strlen(buf) > 16 ? 17 : 22, 248, number ? t.accent : t.muted);
    for (int i = 0; i < 12; ++i) {
        int x = FIRST_X + DX * (i % 3), y = FIRST_Y + DY * (i / 3);
        Color ink = waiting ? t.muted : i == 9 || i == 11 ? t.accent : t.fg;
        button_box(x - 39, y - 20, 78, 40, 19, t.tile);
        if (i == 11) {
            stroke(x - 13, y, x - 5, y - 8, 2, ink);
            stroke(x - 13, y, x - 5, y + 8, 2, ink);
            stroke(x - 5, y - 8, x + 12, y - 8, 2, ink);
            stroke(x - 5, y + 8, x + 12, y + 8, 2, ink);
            stroke(x + 12, y - 8, x + 12, y + 8, 2, ink);
            stroke(x, y - 3, x + 6, y + 3, 2, ink);
            stroke(x, y + 3, x + 6, y - 3, 2, ink);
        } else if (i == 9)
            label(UI("首页", "First"), x, y, 17, 68, 1, ink);
        else {
            char digit[] = {(char)(i == 10 ? '0' : '1' + i), 0};
            label(digit, x, y, 21, 60, 1, ink);
        }
    }
    int ready = number && !bad && !waiting;
    button_box(87, 290, 89, 40, 20, t.tile);
    button_box(184, 290, 89, 40, 20, ready ? t.accent : t.tile);
    label(UI("取消", "Cancel"), 132, 310, 17, 80, 1, t.accent);
    label(UI("跳转", "Go"), 228, 310, 17, 80, 1, ready ? t.bg : t.muted);
}
