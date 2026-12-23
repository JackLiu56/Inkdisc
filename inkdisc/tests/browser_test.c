#include "test_common.h"
#include "browser.h"
#include "button.h"
#include "animation.h"

static void folders(void) {
    static const char *names[] = {
        "中国古典文学", "外国文学", "历史与传记", "旅行随笔", "诗歌选集",
        "推理小说", "短篇小说", "人物传记", "科幻小说", "自然与地理",
        "电影随笔", "音乐故事", "世界名著", "艺术与设计", "哲学入门",
        "散文精选", "技术手册", "摄影笔记", "随身听收藏", "待读书单"
    };
    if (strcmp(dir, ROOT "/Books")) {
        const char *novels[] = {"三体.txt", "银河帝国.txt", "时间机器.txt", "海底两万里.txt"};
        for (int i = 0; i < 4; ++i) {
            items[i].folder = 0;
            strcpy(items[i].name, novels[i]);
        }
        total = 4;
        return;
    }
    total = 20;
    for (int i = 0; i < total; ++i) {
        items[i].folder = 1;
        strcpy(items[i].name, names[i]);
    }
    update = 1;
}
static void stop_at(uint32_t now) {
    motion_frame(now);
    motion_frame(now + 250);
    assert(!browser_moving());
}
static void snapshot(const char *path) {
    FILE *f = fopen(path, "wb");
    assert(f && fwrite(image, 1, sizeof image, f) == sizeof image);
    fclose(f);
}

/* The optional preview records real touch samples and composed frames.
 * Only the folder contents and the input clock are simulated. */
static double unit(double x) { return x < 0 ? 0 : x > 1 ? 1 : x; }
static void demo(void) {
    const char *file = getenv("INK_BROWSER_CAPTURE");
    FILE *out = file ? fopen(file, "wb") : NULL;
    FILE *log = file ? fopen("gesture.csv", "w") : NULL;
    if (file) assert(out && log);
    first = 0;
    theme = 2;
    shelf_fixture = folders;
    folders();
    motion_reset();
    int parent_top = -1;
    for (int i = 0; i < 465; i++) {
        int part = i < 126 ? 0 : i < 243 ? 1 : i < 354 ? 2 : 3;
        const int down[] = {28, 144, 261, 375}, up[] = {80, 157, 289, 383};
        int a = down[part], b = up[part], x = part == 3 ? 193 : 240;
        uint32_t now = (uint32_t)(i * 1000 / 30);
        double u = unit((i - 34) / 42.0), v = unit((i - 151) / 6.0);
        double w = unit((i - 267) / 22.0);
        int y = part == 0 ? 223 - (int)round(71 * u * u * (3 - 2*u)) :
                part == 1 ? 244 - (int)round(112 * v * v) :
                part == 2 ? 135 + (int)round(68 * w * w * (2 - w)) : 160;
        if (i == a) assert(browser_down(x, y, now));
        if (i > a && i < b) assert(browser_move(x, y, now));
        if (i == b) assert(browser_up(x, y, now));
        motion_frame(now);
        if (i == 103 || i == 215 || i == 350)
            printf("Scroll sample %d, first index %d\n", i, first);
        if (i == 350) { parent_top = first; snapshot("browser-books.raw"); }
        if (log) {
            double alpha = unit((i-a+1)/3.0) * unit((b+3-i)/3.0);
            int state = i < a ? 0 : i < b ? (part == 3 ? 5 : 1) :
                        part == 3 ? 6 : browser_motion_stage();
            fprintf(log,"%d,%d,%d,%d,%.4f,%d\n",part,state,x,y,alpha,browser_offset());
            assert(fwrite(image, 1, sizeof image, out) == sizeof image);
        }
    }
    if (log) { fclose(log); fclose(out); }
    assert(view == SHELF && !strcmp(dir, ROOT "/Books/科幻小说") && first == 0);
    snapshot("browser-child.raw");
    tap(132, 45);
    shelf_fixture = NULL;
    motion_frame(16000);
    assert(motion_busy());
    motion_frame(16400);
    assert(view == SHELF && !strcmp(dir, ROOT "/Books") && first == parent_top && first == 7);
}
/* Sample the middle of the curved track on the actual rendered screen. */
static Color arc_color(int y) {
    double dy = y - 179.5;
    int x = (int)round(179.5 + sqrt(168 * 168 - dy * dy));
    return image[y * 360 + x] & 0xffffffu;
}
static void check_arc(void) {
    int original = theme;
    for (theme = 0; theme < 3; ++theme) {
        total = SHOWN;
        first = 0;
        paint();
        assert(arc_color(180) == t.bg);
        total = 20;
        paint();
        assert(arc_color(98) == t.accent && arc_color(180) == t.rule);
        assert(arc_color(261) == t.rule && (image[180 * 360 + 329] & 0xffffffu) == t.bg);
        first = 8;
        paint();
        assert(arc_color(98) == t.rule && arc_color(180) == t.accent && arc_color(261) == t.rule);
        first = 16;
        paint();
        assert(arc_color(98) == t.rule && arc_color(261) == t.accent);
    }
    theme = original;
    first = 0;
    puts("PASS: hidden, top, middle and bottom arc positions across three themes");
}
void check_browser(void) {
    int orig_theme = theme;
    MotionOptions saved_motion = motion;
    motion = (MotionOptions){1, 1, PAGE_COVER, 1};
    folders();
    check_arc();
    motion_reset();
    motion_frame(0);
    assert(!browser_down(100, 75, 0));
    assert(!browser_down(100, 298, 0));
    assert(browser_down(175, 130, 10));
    assert(browser_move(175, 190, 40) && browser_offset() == 0);
    assert(browser_move(175, 180, 60) && browser_offset() == 10);
    motion_reset();
    first = 0;
    motion_frame(80);
    assert(browser_down(180, 232, 100));
    assert(browser_move(181, 161, 220));
    motion_frame(221);
    assert(browser_offset() == 71);
    assert(browser_up(181, 161, 400));
    stop_at(600);
    assert(first == 2 && browser_offset() == 88);
    assert(browser_down(200, 204, 890));
    assert(browser_move(201, 105, 990));
    assert(browser_up(201, 94, 1000));
    motion_frame(1120);
    assert(browser_moving() && browser_offset() > 198);
    int stopped = first;
    assert(browser_down(157, 166, 1120));
    assert(browser_up(157, 166, 1160));
    stop_at(1400);
    assert(first == stopped && !strcmp(dir, ROOT "/Books"));
    assert(browser_down(142, 156, 1800));
    assert(browser_move(223, 159, 1860));
    assert(browser_up(142, 156, 1920));
    stop_at(2100);
    assert(first == stopped && !strcmp(dir, ROOT "/Books"));
    puts("PASS: pixel drag, inertial motion, braking without opening a folder and horizontal cancellation");

    first = 0;
    update = 1;
    motion_frame(2300);
    assert(browser_down(180, 210, UINT32_MAX-60));
    assert(browser_up(180, 113, 19));
    stop_at(1000);
    assert(first > 2 && first <= 16);
    turn(1);
    turn(1);
    turn(1);
    turn(1);
    motion_frame(1500);
    assert(first == 16);
    assert(browser_down(154, 145, 1650));
    assert(browser_up(154, 3, 1690));
    assert(first == 16 && !browser_moving() && view == SHELF);
    motion.menus = 0;
    assert(browser_down(146, 102, 1800));
    assert(browser_up(147, 192, 1870));
    assert(first == 14 && !browser_moving());
    motion.menus = 1;
    assert(browser_down(150, 170, 2000));
    browser_move(150, 240, 2100);
    motion_reset();
    motion_frame(2200);
    assert(!browser_moving() && browser_offset() == first*LIST_ROW);
    for (int i = 0; i < LIMIT; i++) {
        snprintf(items[i].name, sizeof items[i].name, "Long filename %04d with a very long subtitle.txt", i+1);
        items[i].folder = 0;
    }
    total = LIMIT;
    limited = 1;
    first = LIMIT - 1;
    render("browser-limit.raw");
    assert(first == LIMIT - SHOWN);
    assert(arc_color(261) == t.accent && arc_color(250) == t.accent && arc_color(235) == t.rule);
    limited = first = 0;
    total = 2;
    render("browser-two.raw");
    assert(browser_down(180, 269, 2900) && browser_up(180, 269, 2950));
    assert(view == SHELF && !first);
    assert(browser_down(170, 176, 3000));
    assert(browser_up(170, 121, 3070));
    stop_at(3200);
    assert(!first && view == SHELF);
    total = 0;
    render("browser-empty.raw");
    assert(browser_down(180, 240, 3500) && browser_up(180, 50, 3550));
    assert(!first && view == SHELF);
    puts("PASS: timer rollover, bounds, reduced motion, reset, zero, two and 4096 entries");

    demo();
    const char *books[] = {"Biography", "Science Fiction", "Travel", "World Classics"};
    english = 1;
    for (int i = 0; i < 4; ++i)
        strcpy(items[first + i].name, books[i]);
    render("browser-books-en.raw");
    english = 0;
    theme = orig_theme;
    first = 0;
    motion = saved_motion;
    shelf();
    motion_reset();
    puts("PASS: four-row folder navigation, slide transition and parent return");
}

void check_song_scroll(void) {
    assert(view == SONGS && ntracks == 5 && playlist);
    int state = audio_state(), current_song = position_song, count = list_count;
    Entry *queue = playlist;
    offset_song = 0;
    motion_reset();
    motion_frame(1000);
    assert(browser_down(117, 224, 1040));
    assert(browser_move(117, 167, 1100));
    assert(browser_up(117, 123, 1150));
    stop_at(1400);
    assert(view == SONGS && offset_song == 1);
    assert(playlist == queue && list_count == count && position_song == current_song);
    assert(audio_state() == state);
    snapshot("browser-songs.raw");
    assert(arc_color(98) == t.rule && arc_color(261) == t.accent);
    assert(browser_down(120, 128, 1700));
    assert(browser_up(120, 212, 1740));
    stop_at(2000);
    assert(offset_song == 0 && view == SONGS && playlist == queue);
    char source[CAP];
    strcpy(source, album_dir);
    english = 0;
    render("browser-songs-zh.raw");
    english = 1;
    for (int i = 5; i < 24; ++i) {
        tracks[i].folder = 0;
        snprintf(tracks[i].name, sizeof tracks[i].name, "%02d. Song.flac", i);
    }
    ntracks = 24;
    update = 1;
    motion_frame(2250);
    assert(browser_down(183, 236, 2300));
    assert(browser_up(183, 117, 2410));
    motion_frame(2520);
    assert(browser_moving() && offset_song > 2);
    assert(browser_down(123, 160, 2521) && browser_up(123, 160, 2570));
    stop_at(2800);
    assert(view == SONGS && playlist == queue && list_count == count);
    assert(position_song == current_song && audio_state() == state && !strcmp(source, album_dir));
    ntracks = 5;
    offset_song = 0;
    update = 1;
    motion_frame(3200);
    puts("PASS: music list drags preserve playback, queue, current track and source folder");
}
