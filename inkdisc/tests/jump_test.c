#include "test_common.h"

static void begin_jump(void) {
    assert(view == TEXT && !locating);
    tap(180, 180);
    assert(view == MENU);
    tap(180, 250);
    assert(view == PAGE_JUMP);
}

static void digits(unsigned page) {
    if (page >= 10)
        digits(page / 10);
    int key = page % 10 ? (int)(page % 10) - 1 : 10;
    tap(92 + 88 * (key % 3), 121 + 46 * (key / 3));
}

static void go(void) { tap(228, 310); }

static void cancel_jump(void) {
    tap(132, 310);
    assert(view == MENU);
    toggle_menu();
    assert(view == TEXT);
}

void check_jump(void) {
    assert(current == 1);
    while (reader_indexing()) tick(5);
    Pos count = reader_ready_pages();
    assert(count > 42);
    begin_jump();
    go();
    assert(view == PAGE_JUMP && current == 1);
    digits(0);
    go();
    assert(view == PAGE_JUMP && current == 1);
    digits(count + 1);
    go();
    assert(view == PAGE_JUMP && current == 1);
    cancel_jump();
    begin_jump();
    digits(42);
    render("jump-zh.raw");
    english = theme = 1;
    render("jump-en.raw");
    english = theme = 0;
    tap(268, 259);
    digits(0);
    go();
    assert(view == TEXT && reader_page() == 40 && dirty);
    tick(2000);
    unsigned saved_offset, bytes;
    assert(read_setting(bookid, &saved_offset, &bytes));
    assert(saved_offset == pages[39] && bytes == length);
    shelf();
    open_book("../assets/sample.txt", "Please-Hold.txt");
    while (reader_indexing()) tick(5);
    assert(reader_page() == 40);
    begin_jump();
    digits(count);
    go();
    assert(view == TEXT && reader_page() == count);
    turn(1);
    assert(reader_page() == count);
    begin_jump();
    tap(92, 259);
    assert(view == TEXT && reader_page() == 1);
    reflow(0);
    tick(5);
    assert(reader_indexing() && reader_ready_pages() < count);
    begin_jump();
    digits(count);
    go();
    assert(view == PAGE_JUMP && !current);
    cancel_jump();
    while (reader_indexing()) tick(5);
    assert(!current);
    reflow(0);
    tick(5);
    begin_jump();
    digits(count);
    go();
    while (reader_indexing()) tick(5);
    assert(view == TEXT && reader_page() == count);
    reflow(0);
    tick(5);
    begin_jump();
    digits(99999999);
    digits(99);
    go();
    while (reader_indexing()) tick(5);
    assert(view == PAGE_JUMP && !current);
    handle_key(DISC_HW_KEY_PLAY, 1);
    assert(view == MENU);
    tap(180, 245);
    digits(2);
    go();
    assert(view == TEXT && reader_page() == 2);
    persist();
    for (int sz = 0; sz < 5; ++sz) {
        scale = sz;
        reflow(0);
        while (reader_indexing()) tick(5);
        Pos last = reader_ready_pages();
        begin_jump();
        digits(last);
        go();
        assert(view == TEXT && reader_page() == last && pages[current + 1] == length);
    }
    scale = 1;
    reflow(0);
    while (reader_indexing()) tick(5);
    assert(reader_jump(2));
    persist();
    puts("PASS: numbered jump, edit, bounds, first/last, pending request, cancel and reopen");
}
