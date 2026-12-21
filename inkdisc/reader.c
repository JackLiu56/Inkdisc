/* Inkdisc | TXT reader and music player for SNOWSKY DISC */
#include "text.h"
#include "paint.h"
#include <errno.h>
#ifdef _WIN32
#include <direct.h>
#define NEWDIR(p) _mkdir(p)
#define ROOT "Books"
#else
#include <dirent.h>
#include <fcntl.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>
#define NEWDIR(p) mkdir((p), 0755)
#define ROOT "/tmp/sdcard"
#endif
#define CAP 4096
#define LIMIT 4096
#define SHOWN 4
typedef struct {
    char name[256];
    int folder;
} Entry;
static Entry *items;
static int total, first, limited;
static char dir[CAP] = ROOT, store[CAP], bookid[64], title[256];
static Byte *book;
static Pos length, *pages, used, room, current, target;
static int locating, failed, dirty, delay_save, update = 1, quit, theme, scale = 1;
static const int sizes[] = {16, 19, 22, 25, 28};
enum View { SHELF, TEXT, MENU, NOTICE, TIMEOUT, SONGS, PLAYER, SOUND, FILTERS, GAIN,
            SETTINGS, BRIGHTNESS, ABOUT };
static enum View settings_origin;
static const unsigned delays[] = {30, 60, 120, 300, 600, 0};
static unsigned timeout_sec = 120;
static int timeout_saved = 1;
static enum View view;
static const char *notice;
static int saved = 1;
static int english;
#define UI(zh, en) (english ? (en) : (zh))

static const char *duration_name(unsigned seconds) {
    switch (seconds) {
    case 30:
        return UI("30 秒", "30 sec");
    case 60:
        return UI("1 分钟", "1 min");
    case 120:
        return UI("2 分钟", "2 min");
    case 300:
        return UI("5 分钟", "5 min");
    case 600:
        return UI("10 分钟", "10 min");
    default:
        return UI("常亮", "Never");
    }
}

static void message(const char *s) {
    notice = s;
    view = NOTICE;
    update = 1;
}
static int join(char *dst, const char *parent, const char *child) {
    int n = snprintf(dst, CAP, "%s/%s", parent, child);
    return n > 0 && n < CAP;
}
static int read_setting(const char *key, unsigned *a, unsigned *b) {
    char path[CAP];
    if (!join(path, store, key))
        return 0;
    FILE *f = fopen(path, "rb");
    if (!f)
        return 0;
    int ok = fscanf(f, "%u %u", a, b) == 2;
    fclose(f);
    return ok;
}
static int write_setting(const char *key, unsigned a, unsigned b) {
    char path[CAP], tmp[CAP];
    if (!join(path, store, key) || !join(tmp, store, ".pending"))
        return 0;
    if (NEWDIR(store) && errno != EEXIST)
        return 0;
#ifdef _WIN32
    FILE *f = fopen(tmp, "wb");
#else
    struct stat info;
    if (lstat(store, &info) || !S_ISDIR(info.st_mode))
        return 0;
    int fd = open(tmp, O_WRONLY | O_CREAT | O_TRUNC | O_NOFOLLOW | O_CLOEXEC, 0600);
    if (fd < 0)
        return 0;
    FILE *f = fdopen(fd, "wb");
    if (!f)
        close(fd);
#endif
    if (!f)
        return 0;
    int ok = fprintf(f, "%u %u\n", a, b) > 0;
    if (fclose(f))
        ok = 0;
#ifdef _WIN32
    if (ok)
        remove(path);
#endif
    return ok && !rename(tmp, path);
}
/* Keep the v1.0 style file and per-book offset format unchanged. */
static void load_language(void) {
    unsigned lang, version;
    english = read_setting("language", &lang, &version) && version == 1 && lang == 1;
}
static int lang_saved = 1;
static void switch_language(void) {
    english = !english;
    lang_saved = write_setting("language", (unsigned)english, 1);
    update = 1;
}
static void load_timeout(void) {
    unsigned secs, version;
    timeout_sec = 120;
    if (read_setting("screen_timeout", &secs, &version) && version == 1)
        for (unsigned i = 0; i < sizeof delays / sizeof *delays; i++)
            if (secs == delays[i]) {
                timeout_sec = secs;
                break;
            }
    timeout_saved = 1;
}
static void settings_open(void) {
    settings_origin = view;
    view = SETTINGS;
    update = 1;
}
static void timeout_tap(int x, int y) {
    if (y >= 274 && y <= 335 && x >= 108 && x <= 252) {
        view = SETTINGS;
        update = 1;
        return;
    }
    for (int i = 0; i < 6; i++) {
        int cx = 110 + 140 * (i % 2), cy = 117 + 56 * (i / 2);
        if (abs(x - cx) > 66 || abs(y - cy) > 26)
            continue;
        timeout_sec = delays[i];
        timeout_saved = write_setting("screen_timeout", timeout_sec, 1);
        if (timeout_saved)
            view = SETTINGS;
        update = 1;
        break;
    }
}
static int style_dirty;
static void save_brightness(void);
static void persist(void) {
    save_brightness();
    if (!timeout_saved)
        timeout_saved = write_setting("screen_timeout", timeout_sec, 1);
    if (!lang_saved)
        lang_saved = write_setting("language", (unsigned)english, 1);
    if (!dirty)
        return;
    int ok = !style_dirty || write_setting("style", scale, theme);
    if (ok)
        style_dirty = 0;
    if (book && pages && used && !locating && !failed) {
        if (!write_setting(bookid, pages[current], length))
            ok = 0;
    }
    if (saved != ok)
        update = 1;
    saved = ok;
    dirty = 0;
}
static void changed(void) {
    dirty = update = 1;
    delay_save = 1800;
}
static void close_book(void) {
    persist();
    free(book);
    book = NULL;
    free(pages);
    pages = NULL;
    used = room = current = length = target = 0;
    failed = locating = 0;
}
static int cmp_entry(const void *a, const void *b) {
    const Entry *u = (const Entry *)a, *v = (const Entry *)b;
    return u->folder != v->folder ? v->folder - u->folder : strcmp(u->name, v->name);
}
#include "music.h"
#include "settings.h"
static void shelf(void) {
    close_book();
    view = SHELF;
    update = 1;
    total = limited = 0;
#ifndef _WIN32
    DIR *d = opendir(dir);
    if (!d) {
        if (strcmp(dir, ROOT)) {
            strcpy(dir, ROOT);
            d = opendir(dir);
        }
        if (!d) {
            first = 0;
            message(UI("无法读取存储卡", "Cannot read card"));
            return;
        }
    }
    struct dirent *e;
    while ((e = readdir(d))) {
        const char *name = e->d_name;
        if (*name == '.' || strlen(name) >= sizeof items[0].name)
            continue;
        char path[CAP];
        struct stat st;
        if (!join(path, dir, name) || lstat(path, &st))
            continue;
        int folder = S_ISDIR(st.st_mode);
        const char *ext = strrchr(name, '.');
        if (!folder && (!S_ISREG(st.st_mode) || !ext || strcasecmp(ext, ".txt")))
            continue;
        if (total == LIMIT) {
            limited = 1;
            break;
        }
        items[total].folder = folder;
        strcpy(items[total++].name, name);
    }
    closedir(d);
#else
    strcpy(items[0].name, "海边的旧唱片店.txt");
    strcpy(items[1].name, "瓦尔登湖.txt");
    strcpy(items[2].name, "月光下的信.txt");
    strcpy(items[3].name, "A Room of One's Own.txt");
    total = 4;
#endif
    if (total > 1)
        qsort(items, total, sizeof *items, cmp_entry);
    if (first >= total)
        first = 0;
}
static int start_reader(const char *home) {
    items = (Entry *)calloc(LIMIT, sizeof *items);
    if (!items || !join(store, home, "data"))
        return 0;
    unsigned a, b;
    load_language();
    load_timeout();
    load_audio_settings();
#ifndef _WIN32
    prepare_observation(home);
#endif
    if (read_setting("style", &a, &b)) {
        if (a < 5)
            scale = (int)a;
        if (b < 3)
            theme = (int)b;
    }
    char path[CAP];
    if (join(path, home, "gbk.dat"))
        read_gbk(path);
#ifndef _WIN32
    struct stat st;
    if (!lstat(ROOT "/Books", &st) && S_ISDIR(st.st_mode))
        strcpy(dir, ROOT "/Books");
#endif
    shelf();
    return 1;
}
static int add_pos(Pos p) {
    if (used == room) {
        Pos cap = room ? room * 2 : 512;
        Pos *v = (Pos *)realloc(pages, sizeof(Pos) * cap);
        if (!v) {
            failed = 1;
            locating = 0;
            message(UI("内存不足", "Out of memory"));
            return 0;
        }
        pages = v;
        room = cap;
    }
    pages[used++] = p;
    return 1;
}
static void locate(Pos offset) {
    if (!used || failed)
        return;
    target = offset < length ? offset : length - 1;
    locating = pages[used - 1] <= target;
    if (!locating) {
        Pos a = 0, b = used - 1;
        while (b - a > 1) {
            Pos m = a + (b - a) / 2;
            if (pages[m] <= target)
                a = m;
            else
                b = m;
        }
        current = a;
    }
    update = 1;
}
static void reflow(Pos offset) {
    reading_size = sizes[scale];
    memset(widths, 0, sizeof widths);
    used = current = 0;
    if (add_pos(0))
        locate(offset);
}
static void open_book(const char *path, const char *name) {
#ifndef _WIN32
    int fd = open(path, O_RDONLY | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK);
    struct stat info;
    if (fd < 0 || fstat(fd, &info) || !S_ISREG(info.st_mode)) {
        if (fd >= 0)
            close(fd);
        message(UI("文件无法打开", "Cannot open file"));
        return;
    }
    FILE *f = fdopen(fd, "rb");
    if (!f)
        close(fd);
#else
    FILE *f = fopen(path, "rb");
#endif
    if (!f) {
        message(UI("文件无法打开", "Cannot open file"));
        return;
    }
    long bytes = fseek(f, 0, SEEK_END) ? -1 : ftell(f);
    if (bytes <= 0 || bytes > (long)MAX_BYTES) {
        fclose(f);
        message(bytes == 0  ? UI("这是一本空书", "Empty book")
                : bytes < 0 ? UI("读取失败", "Read failed")
                            : UI("文件超过 12 MiB", "File exceeds 12 MiB"));
        return;
    }
    rewind(f);
    Byte *raw = (Byte *)malloc((size_t)bytes);
    int ok = raw && fread(raw, 1, (size_t)bytes, f) == (size_t)bytes;
    fclose(f);
    if (!ok) {
        free(raw);
        message(UI("无法载入文件", "Cannot load book"));
        return;
    }
    book = decode(raw, (Pos)bytes, &length);
    free(raw);
    if (!book) {
        message(UI("无正文或编码不支持", "Empty or unsupported"));
        return;
    }
    snprintf(title, sizeof title, "%s", name);
    char *dot = strrchr(title, '.');
    if (dot)
        *dot = 0;
    uint32_t h = 2166136261u;
    for (Pos i = 0; i < length; i++)
        h = (h ^ book[i]) * 16777619u;
    snprintf(bookid, sizeof bookid, "%08x-%u.pos", h, length);
    unsigned offset = 0, n = 0;
    if (!read_setting(bookid, &offset, &n) || n != length || offset >= length)
        offset = 0;
    view = TEXT;
    reflow(offset);
}
/* Incremental index: keep the hardware keys and GUI responsive on large books. */
static void index_chunk(void) {
    if (!book || failed || !used || pages[used - 1] >= length)
        return;
    size_set(reading_size);
    for (int i = 0; i < 28 && pages[used - 1] < length; i++) {
        Pos start = pages[used - 1];
        Page p = layout(book, length, start, reading_size);
        if (p.next <= start) {
            failed = 1;
            message(UI("无法排版", "Cannot format text"));
            return;
        }
        if (!add_pos(p.next))
            return;
        if (locating && p.next > target) {
            locate(target);
            break;
        }
    }
    if (pages[used - 1] == length)
        update = 1;
}
static void turn(int dirn) {
    if (view == SONGS) { song_page(dirn); return; }
    if (view == SHELF) {
        int f = first + dirn * SHOWN;
        if (f >= 0 && f < total) {
            first = f;
            update = 1;
        }
    } else if (view == TEXT && !locating) {
        if (dirn < 0 && current) {
            current--;
            changed();
        }
        if (dirn > 0 && pages[current + 1] < length) {
            locate(pages[current + 1]);
            changed();
        }
    }
}
static void toggle_menu(void) {
    if (view == SETTINGS || view == BRIGHTNESS || view == ABOUT || view == TIMEOUT)
        settings_back();
    else if (view == MENU)
        view = TEXT;
    else if (view == TEXT && !locating)
        view = MENU;
    else if (view == NOTICE)
        shelf();
    else
        return;
    update = 1;
}
static void tap(int x, int y) {
    if (view == PLAYER || view == SONGS || view == SOUND || view == FILTERS || view == GAIN) { song_tap(x, y); return; }
    if ((view == SHELF && y >= 269 && y < 299 && x >= 126 && x <= 234) ||
        (view == MENU && y >= 269 && y <= 324 && x >= 144 && x <= 219)) {
        music_open();
        return;
    }
    if (view == SETTINGS || view == ABOUT || view == BRIGHTNESS) {
        settings_tap(x, y);
        return;
    }
    if (view == TIMEOUT) {
        timeout_tap(x, y);
        return;
    }
    if (view == NOTICE) {
        shelf();
        return;
    }
    if ((view == SHELF || view == MENU) && y < 70 && x >= 180) {
        if (y >= 16 && x >= 184 && x <= 285)
            switch_language();
        return;
    }
    if (view == SHELF) {
        if (y < 70 && x >= 75 && x <= 176 && y >= 16) {
            if (strcmp(dir, ROOT)) {
                char *p = strrchr(dir, '/');
                if (p && p >= dir + strlen(ROOT))
                    *p = 0;
            }
            first = 0;
            shelf();
            return;
        }
        if (y >= 274) {
            if (y >= 298 && y <= 341 && x >= 76 && x < 191)
                settings_open();
            else if (y >= 298 && y <= 341 && x >= 194 && x <= 278)
                quit = 1;
            else if (y <= 310 && x < 100)
                turn(-1);
            else if (y <= 310 && x > 260)
                turn(1);
            return;
        }
        if (y < 96 || y >= 272)
            return;
        int k = first + (y - 96) / 44;
        if (k >= total)
            return;
        char path[CAP];
        if (!join(path, dir, items[k].name)) {
            message(UI("路径太长", "Path too long"));
            return;
        }
        if (items[k].folder) {
            strcpy(dir, path);
            first = 0;
            shelf();
        } else
            open_book(path, items[k].name);
    } else if (view == TEXT) {
        if (locating) {
            shelf();
            return;
        }
        if (x < 128)
            turn(-1);
        else if (x > 232)
            turn(1);
        else
            toggle_menu();
    } else {
        if (y < 81) {
            if (y >= 16 && y < 70 && x >= 75 && x <= 176)
                shelf();
            return;
        }
        if (y < 142) {
            int newsize = scale + (x < 142 ? -1 : x > 218 ? 1 : 0);
            if (newsize >= 0 && newsize < 5 && newsize != scale) {
                Pos old = pages[current];
                scale = newsize;
                style_dirty = 1;
                view = TEXT;
                reflow(old);
                changed();
            }
        } else if (y < 204) {
            theme = x < 127 ? 0 : x < 233 ? 1 : 2;
            style_dirty = 1;
            changed();
        } else if (y < 269) {
            Pos jump = 0, step = length / 10 + 1, here = pages[current];
            if (x < 142)
                jump = here > step ? here - step : 0;
            if (x > 218) {
                jump = here + step;
                if (jump < pages[current + 1])
                    jump = pages[current + 1];
            }
            view = TEXT;
            locate(jump);
            changed();
        } else if (y <= 335 && x >= 50 && x < 144)
            settings_open();
        else if (y <= 335 && x >= 220 && x <= 310)
            toggle_menu();
    }
}
#include "battery.h"
static void header(const char *left) {
    /* Both controls avoid the curved upper edge of the display. */
    box(89, 27, 86, 36, 18, t.tile);
    label(left, 132, 45, 16, 78, 1, t.accent);
    box(185, 27, 86, 36, 18, t.tile);
    label(UI("English", "中文"), 228, 45, 16, 78, 1, t.accent);
}
static void paint_shelf(void) {
    int top = !strcmp(dir, ROOT);
    const char *folder = strrchr(dir, '/');
    char num[48];
    header(top ? UI("刷新", "Refresh") : UI("‹ 上级", "‹ Up"));
    const char *caption = top                           ? UI("存储卡", "Memory card")
                          : !strcmp(dir, ROOT "/Books") ? UI("我的书架", "Library")
                          : folder                      ? folder + 1
                                                        : dir;
    label(lang_saved ? caption : UI("语言未保存", "Language not saved"), 147, 80, 19, 166, 1, t.fg);
    if (!total) {
        book_icon(180, 136, 65, t.accent, t.bg);
        middle(UI("书架还是空的", "No books here"), 197, 22, 300, t.fg);
        middle(UI("将 TXT 放入 Books 文件夹", "Add TXT files to Books"), 234, 16, 300, t.muted);
        middle(UI("轻触顶部返回或刷新", "Tap Up or Refresh above"), 261, 15, 250, t.muted);
    }
    for (int i = 0; i < SHOWN && first + i < total; i++) {
        int y = 118 + i * 44;
        Entry *e = &items[first + i];
        int left = (i == 0 || i == 3) ? 53 : 33;
        if (i)
            box(57, y - 22, 246, 1, 0, t.rule);
        if (e->folder) {
            box(left, y - 8, 13, 6, 2, t.accent);
            box(left, y - 5, 23, 14, 2, t.accent);
        } else
            book_icon(left + 11, y, 22, t.accent, t.bg);
        char name[256];
        strcpy(name, e->name);
        char *p = strrchr(name, '.');
        if (!e->folder && p)
            *p = 0;
        label(name, left + 35, y, 19, 360 - 2 * left - 56, 0, t.fg);
        arrow(350 - left, y, 1, t.muted);
    }
    if (first)
        arrow(80, 285, -1, t.accent);
    if (first + SHOWN < total)
        arrow(280, 285, 1, t.accent);
    snprintf(num, sizeof num, "%d / %d%s", total ? first / SHOWN + 1 : 0,
             (total + SHOWN - 1) / SHOWN, limited ? "+" : "");
    label(num, 263, 80, 14, 75, 1, t.muted);
    music_button(180, 281, 100, 31);
    box(91, 299, 98, 36, 18, t.tile);
    label(UI("设置", "Settings"), 140, 317, 16, 92, 1, t.accent);
    box(197, 299, 70, 36, 18, t.tile);
    label(UI("退出", "Exit"), 232, 317, 16, 62, 1, t.accent);
}
static void paint_text(void) {
    if (locating) {
        middle(UI("正在排版", "Formatting book"), 164, 24, 280, t.fg);
        middle(UI("轻触返回书架", "Tap to return to library"), 206, 16, 250, t.muted);
        return;
    }
    middle(title, 35, 14, 135, t.muted);
    size_set(reading_size);
    Page p = layout(book, length, pages[current], reading_size);
    for (int i = 0; i < p.count; i++) {
        Line l = p.lines[i];
        span(book, l.start, l.end, l.x, l.y, t.fg);
    }
    char s[64];
    if (!saved)
        strcpy(s, UI("进度未保存", "Not saved"));
    else if (p.next == length)
        snprintf(s, sizeof s, UI("%u / %u   完", "%u / %u   End"), current + 1, current + 1);
    else if (pages[used - 1] == length)
        snprintf(s, sizeof s, "%u / %u", current + 1, used - 1);
    else
        snprintf(s, sizeof s, UI("第 %u 页", "Page %u"), current + 1);
    middle(s, 327, 14, 155, t.muted);
    box(131, 342, 98, 3, 1, t.rule);
    box(131, 342, 1 + (int)(97.0 * p.next / length), 3, 1, t.accent);
}
static void paint_menu(void) {
    char buf[48];
    header(UI("‹ 书架", "‹ Library"));
    if (lang_saved)
        box(63, 77, 234, 1, 0, t.rule);
    else
        middle(UI("语言未保存", "Language not saved"), 77, 14, 218, t.accent);
    box(52, 91, 65, 43, 20, t.tile);
    box(243, 91, 65, 43, 20, t.tile);
    label("−", 84, 111, 27, 50, 1, t.accent);
    label("+", 275, 111, 27, 50, 1, t.accent);
    snprintf(buf, sizeof buf, UI("字号  %d", "Size  %d"), reading_size);
    middle(buf, 112, 19, 120, t.fg);
    const char *names[] = {UI("米白", "Paper"), UI("夜读", "Night"), UI("松青", "Jade")};
    for (int i = 0; i < 3; i++) {
        int x = 74 + i * 106;
        box(x - 47, 150, 94, 46, 21, i == theme ? t.accent : t.tile);
        label(names[i], x, 173, 18, 85, 1, i == theme ? t.bg : t.fg);
    }
    label("-10%", 82, 232, 18, 78, 1, t.accent);
    label("+10%", 278, 232, 18, 78, 1, t.accent);
    snprintf(buf, sizeof buf, "%.1f%%", 100.0 * pages[current] / length);
    middle(buf, 223, 18, 110, t.fg);
    middle(UI("回到开头", "Start over"), 247, 14, 120, t.muted);
    box(60, 270, 81, 40, 20, t.tile);
    label(UI("设置", "Settings"), 100, 290, 16, 74, 1, t.accent);
    music_button(181, 290, 76, 40);
    box(221, 270, 79, 40, 20, t.accent);
    label(UI("继续", "Resume"), 260, 290, 16, 73, 1, t.bg);
}
static void paint_timeout(void) {
    middle(UI("自动息屏", "Screen timeout"), 44, 21, 182, t.fg);
    middle(timeout_saved ? UI("无操作后关闭屏幕", "Turn off after inactivity")
                         : UI("设置未保存", "Setting not saved"),
           73, 15, 238, timeout_saved ? t.muted : t.accent);
    for (int i = 0; i < 6; i++) {
        int x = 110 + (i % 2) * 140, y = 117 + 56 * (i / 2);
        int on = delays[i] == timeout_sec;
        box(x - 64, y - 23, 128, 46, 22, on ? t.accent : t.tile);
        if (on) {
            stroke(x - 47, y, x - 43, y + 4, 3, t.bg);
            stroke(x - 43, y + 4, x - 35, y - 5, 3, t.bg);
        }
        label(duration_name(delays[i]), x + (on ? 7 : 0), y, 18, on ? 89 : 114, 1,
              on ? t.bg : t.fg);
    }
    middle(UI("短按电源键唤醒", "Press Power to wake"), 269, 15, 232, t.muted);
    box(122, 288, 116, 40, 20, t.tile);
    middle(UI("返回", "Back"), 308, 17, 108, t.accent);
}
static void paint(void) {
    t = themes[theme];
    box(0, 0, 360, 360, 0, t.bg);
    if (view == SOUND || view == FILTERS || view == GAIN)
        paint_sound();
    else if (view == PLAYER)
        paint_player();
    else if (view == SONGS)
        paint_songs();
    else if (view == SHELF)
        paint_shelf();
    else if (view == TEXT)
        paint_text();
    else if (view == MENU)
        paint_menu();
    else if (view == TIMEOUT)
        paint_timeout();
    else if (view == SETTINGS || view == BRIGHTNESS || view == ABOUT)
        paint_settings();
    else {
        middle(notice, 162, 20, 310, t.fg);
        middle(UI("轻触返回", "Tap to return"), 205, 17, 210, t.accent);
    }
    paint_volume();
    paint_battery();
    update = 0;
}
static void tick(int elapsed) {
    index_chunk();
    if (dirty && (delay_save -= elapsed) <= 0 && !locating)
        persist();
}
static void finish(void) {
    music_exit();
    close_book();
    free(items);
    items = NULL;
    font_close();
}
#ifndef _WIN32
#include "disc.h"
#endif
