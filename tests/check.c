/* Windows host test. Link FreeType, build with /utf-8, run in tests directory. */
#include <assert.h>
#include "../reader.c"
static void render(const char *path) {
    paint();
    FILE *f = fopen(path, "wb");
    assert(f);
    assert(fwrite(image, 4, 360 * 360, f) == 360 * 360);
    fclose(f);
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
        memset(widths, 0, sizeof widths);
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
int main(void) {
    assert(font_open("C:/Windows/Fonts/msyh.ttc"));
    assert(start_reader("../assets"));
    assert(have_gbk);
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
    strcpy(dir, ROOT "/Books");
    english = 0;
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

    open_book("../assets/sample.txt", "海边的旧唱片店.txt");
    assert(view == TEXT);
    locate(0);
    tick(10);
    tick(10);
    assert(current == 0 && used > 3);
    render("page.raw");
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
    open_book("../assets/sample.txt", "海边的旧唱片店.txt");
    tick(10);
    tick(10);
    assert(current == 1 && pages[current] == pos);
    tap(180, 177);
    assert(view == MENU);
    render("menu.raw");
    Pos saved_page = current;
    tap(228, 45);
    assert(view == MENU && english && current == saved_page && theme == 0 && scale == 1);
    render("menu-en.raw");
    tap(180, 299);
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
    tap(180, 320);
    assert(quit);
    finish();
    puts("PASS: encodings, 5 sizes, wrap, round margins, gestures, position, themes, exit, EN/ZH "
         "toggle, persistence, navigation");
    return 0;
}
