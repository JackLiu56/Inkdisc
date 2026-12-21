/* Music browser and transport. Only the UI thread accesses the file lists. */
#ifndef INK_MUSIC_H
#define INK_MUSIC_H
#include "audio.h"
static enum View music_origin;
static Entry *tracks, *playlist;
static int ntracks, offset_song, truncated_list, position_song, list_count;
static char music_dir[CAP] = ROOT "/Music", album_dir[CAP];
static const char *browser_warning;
static int toast_ms;
static int song_file(const char *name) {
    const char *ext = strrchr(name, '.');
    if (!ext)
        return 0;
#ifdef _WIN32
    return !_stricmp(ext, ".mp3") || !_stricmp(ext, ".flac") || !_stricmp(ext, ".wav");
#else
    return !strcasecmp(ext, ".mp3") || !strcasecmp(ext, ".flac") || !strcasecmp(ext, ".wav");
#endif
}
static void browse_songs(void) {
    view = SONGS;
    update = 1;
    browser_warning = NULL;
    ntracks = truncated_list = 0;
    if (!tracks)
        tracks = calloc(LIMIT, sizeof *tracks);
    if (!tracks) {
        browser_warning = UI("内存不足", "Out of memory");
        return;
    }
#ifndef _WIN32
    struct stat st;
    DIR *d = NULL;
    if (!lstat(music_dir, &st) && S_ISDIR(st.st_mode))
        d = opendir(music_dir);
    if (!d && strcmp(music_dir, ROOT)) {
        strcpy(music_dir, ROOT);
        d = opendir(music_dir);
        offset_song = 0;
    }
    if (!d) {
        browser_warning = UI("无法读取存储卡", "Cannot read card");
        return;
    }
    struct dirent *e;
    while ((e = readdir(d))) {
        char path[CAP];
        const char *n = e->d_name;
        if (*n == '.' || strlen(n) >= sizeof tracks[0].name || !join(path, music_dir, n) ||
            lstat(path, &st))
            continue;
        int folder = S_ISDIR(st.st_mode);
        if (!folder && (!S_ISREG(st.st_mode) || !song_file(n)))
            continue;
        if (ntracks == LIMIT) {
            truncated_list = 1;
            break;
        }
        tracks[ntracks].folder = folder;
        strcpy(tracks[ntracks++].name, n);
    }
    closedir(d);
#else
    Entry examples[] = {{"Albums", 1},
                        {"01. Silver Lake.flac", 0},
                        {"02. Last Train.mp3", 0},
                        {"03. Evening Tide.wav", 0},
                        {"04. Home.flac", 0}};
    memcpy(tracks, examples, sizeof examples);
    ntracks = sizeof examples / sizeof *examples;
#endif
    qsort(tracks, ntracks, sizeof *tracks, cmp_entry);
    if (offset_song >= ntracks)
        offset_song = 0;
}
static void music_open(void) {
    music_origin = view;
    if (playlist)
        view = PLAYER;
    else
        browse_songs();
    update = 1;
}
static void song_page(int step) {
    int next = offset_song + step * SHOWN;
    if (next >= 0 && next < ntracks) {
        offset_song = next;
        update = 1;
    }
}
static void play_index(int index) {
    char file[CAP];
    if (index < 0 || index >= list_count)
        return;
    position_song = index;
    if (join(file, album_dir, playlist[index].name))
        audio_start(file);
    else {
        audio_stop();
        SEND_AUDIO(transport, A_FILE);
    }
    update = 1;
}
static void choose_song(int k) {
    if (k < 0 || k >= ntracks)
        return;
    char path[CAP];
    if (!join(path, music_dir, tracks[k].name)) {
        browser_warning = UI("路径太长", "Path too long");
        update = 1;
        return;
    }
    if (tracks[k].folder) {
        strcpy(music_dir, path);
        offset_song = 0;
        browse_songs();
        return;
    }
    /* Snapshot this folder so browsing another one does not alter playback. */
    int start = 0;
    while (start < ntracks && tracks[start].folder)
        start++;
    int count = ntracks - start;
    Entry *next = malloc(sizeof *next * (size_t)count);
    if (!next) {
        browser_warning = UI("内存不足", "Out of memory");
        update = 1;
        return;
    }
    memcpy(next, tracks + start, sizeof *next * (size_t)count);
    free(playlist);
    playlist = next;
    list_count = count;
    strcpy(album_dir, music_dir);
    view = PLAYER;
    play_index(k - start);
}
static void shift_song(int delta) {
    if (list_count)
        play_index((position_song + delta + list_count) % list_count);
}
static void change_volume(int delta) {
    int v = READ_AUDIO(volume_step) + delta;
    SEND_AUDIO(volume_step, v < 0 ? 0 : v > VOL_MAX ? VOL_MAX : v);
    toast_ms = view == PLAYER ? 0 : 1100;
    update = 1;
}
static void music_poll(int elapsed) {
    static int old_state, old_sec;
    int st = audio_state(), sec = READ_AUDIO(clock_sec);
    if (st == A_END && position_song + 1 < list_count) {
        play_index(position_song + 1);
        st = audio_state();
    }
    if (st != old_state || (view == PLAYER && sec != old_sec))
        update = 1;
    old_state = st;
    old_sec = sec;
    if (toast_ms > 0 && (toast_ms -= elapsed) <= 0)
        update = 1;
}
static void music_exit(void) {
    audio_stop();
    free(playlist);
    free(tracks);
    tracks = playlist = NULL;
    ntracks = list_count = offset_song = position_song = toast_ms = 0;
}
static void song_tap(int x, int y) {
    update = 1;
    if (y < 70) {
        if (y < 17 || x < 75 || x > 285)
            return;
        if (x < 180)
            view = music_origin;
        else if (view == PLAYER)
            browse_songs();
        else if (playlist)
            view = PLAYER;
        else
            browse_songs();
        return;
    }
    if (view == SONGS) {
        if (y >= 96 && y < 272)
            choose_song(offset_song + (y - 96) / 44);
        else if (y >= 272 && y < 307)
            song_page(x < 127 ? -1 : x > 233 ? 1 : 0);
        else if (y >= 307 && y <= 349 && x > 100 && x < 260) {
            char *p = strrchr(music_dir, '/');
            if (p && p >= music_dir + strlen(ROOT))
                *p = 0;
            offset_song = 0;
            browse_songs();
        }
        return;
    }
    if (y >= 157 && y <= 218 && x > 33 && x < 327) {
        if (x < 128)
            shift_song(-1);
        else if (x > 232)
            shift_song(1);
        else if (audio_live(audio_state()))
            audio_toggle();
        else
            play_index(position_song);
    } else if (y >= 227 && y <= 279) {
        if (x >= 42 && x <= 119)
            change_volume(-1);
        if (x >= 241 && x <= 318)
            change_volume(1);
    } else if (y >= 286 && y <= 336 && x >= 111 && x <= 249) {
        audio_stop();
        toast_ms = 0;
    }
}
static void music_note(int x, int y, Color color) {
    box(x - 8, y + 2, 10, 8, 4, color);
    box(x - 1, y - 9, 3, 15, 1, color);
    stroke(x, y - 8, x + 8, y - 10, 3, color);
    box(x + 6, y - 10, 3, 6, 1, color);
}
static void music_button(int x, int y, int w, int h) {
    int active = audio_live(audio_state());
    Color ink = active ? t.bg : t.accent;
    box(x - w / 2, y - h / 2, w, h, h / 2, active ? t.accent : t.tile);
    music_note(x - 24, y - 1, ink);
    label(UI("音乐", "Music"), x + 11, y, 16, w - 26, 1, ink);
}
static void music_header(const char *right) {
    box(86, 26, 89, 38, 19, t.tile);
    label(music_origin == SHELF ? UI("‹ 书架", "‹ Library") : UI("‹ 菜单", "‹ Menu"), 131, 45, 16,
          80, 1, t.accent);
    box(185, 26, 89, 38, 19, t.tile);
    label(right, 229, 45, 16, 81, 1, t.accent);
}
static void paint_songs(void) {
    music_header(playlist ? UI("播放页", "Player") : UI("刷新", "Refresh"));
    const char *folder = strrchr(music_dir, '/');
    middle(browser_warning            ? browser_warning
           : !strcmp(music_dir, ROOT) ? UI("存储卡", "Memory card")
           : folder                   ? folder + 1
                                      : music_dir,
           80, 18, 232, t.fg);
    if (!ntracks) {
        music_note(180, 139, t.accent);
        middle(UI("没有找到歌曲", "No tracks here"), 180, 21, 280, t.fg);
        middle("MP3  /  FLAC  /  WAV", 214, 15, 260, t.muted);
        middle(UI("将歌曲放入 Music 文件夹", "Add songs to Music"), 243, 16, 256, t.muted);
    }
    for (int i = 0; i < SHOWN && offset_song + i < ntracks; i++) {
        int y = 118 + i * 44, left = (i == 0 || i == 3) ? 52 : 34;
        Entry *e = &tracks[offset_song + i];
        if (i)
            box(58, y - 22, 244, 1, 0, t.rule);
        if (e->folder) {
            box(left, y - 8, 12, 5, 2, t.accent);
            box(left, y - 5, 21, 14, 2, t.accent);
        } else
            music_note(left + 10, y, t.accent);
        int on = playlist && !strcmp(music_dir, album_dir) &&
                 !strcmp(e->name, playlist[position_song].name);
        label(e->name, left + 32, y, 18, 360 - 2 * left - 43, 0, on ? t.accent : t.fg);
    }
    char s[52];
    snprintf(s, sizeof s, "%d / %d%s", ntracks ? offset_song / SHOWN + 1 : 0,
             (ntracks + SHOWN - 1) / SHOWN, truncated_list ? "+" : "");
    middle(s, 287, 15, 110, t.muted);
    if (offset_song)
        arrow(86, 285, -1, t.accent);
    if (offset_song + SHOWN < ntracks)
        arrow(274, 285, 1, t.accent);
    box(120, 305, 120, 35, 17, t.tile);
    middle(!strcmp(music_dir, ROOT) ? UI("刷新", "Refresh") : UI("上级目录", "Up"), 322, 16, 108,
           t.accent);
}
static const char *play_status(int state) {
    switch (state) {
    case A_PLAY:
        return UI("播放中", "Playing");
    case A_OPEN:
        return UI("正在打开", "Opening");
    case A_PAUSE:
        return UI("已暂停", "Paused");
    case A_END:
        return UI("播放完毕", "Finished");
    case A_CODEC:
        return UI("固件解码库不可用", "Decoder unavailable");
    case A_FILE:
        return UI("文件读取或解码失败", "Cannot decode track");
    case A_OUTPUT:
        return UI("音频输出失败", "Output unavailable");
    case A_THREAD:
        return UI("无法启动播放器", "Cannot start player");
    default:
        return UI("已停止", "Stopped");
    }
}
static void paint_player(void) {
    char s[96], name[256];
    music_header(UI("选歌", "Files"));
    int state = audio_state(), sec = READ_AUDIO(clock_sec), rate = READ_AUDIO(sample_rate),
        vol = READ_AUDIO(volume_step);
    strcpy(name, playlist[position_song].name);
    char *ext = strrchr(name, '.');
    if (ext)
        *ext++ = 0;
    middle(name, 88, 21, 256, t.fg);
    if (rate)
        snprintf(s, sizeof s, "%s  /  %d Hz   ·   %02d:%02d", ext ? ext : "", rate, sec / 60,
                 sec % 60);
    else
        snprintf(s, sizeof s, "%s   ·   %d / %d", ext ? ext : "", position_song + 1, list_count);
    middle(s, 115, 15, 274, t.muted);
    middle(play_status(state), 140, 16, 286, t.accent);
    int show_pause = audio_live(state) && !READ_AUDIO(pause_track);
    box(40, 165, 82, 46, 23, t.tile);
    box(130, 161, 100, 54, 27, t.accent);
    box(238, 165, 82, 46, 23, t.tile);
    label(UI("上一首", "Prev"), 81, 188, 17, 72, 1, t.accent);
    label(show_pause ? UI("暂停", "Pause") : UI("播放", "Play"), 180, 188, 19, 90, 1, t.bg);
    label(UI("下一首", "Next"), 279, 188, 17, 72, 1, t.accent);
    box(54, 230, 57, 44, 22, t.tile);
    box(249, 230, 57, 44, 22, t.tile);
    label("−", 82, 252, 25, 48, 1, t.accent);
    label("+", 277, 252, 25, 48, 1, t.accent);
    snprintf(s, sizeof s, UI("音量  %d / %d", "Vol  %d / %d"), vol, VOL_MAX);
    middle(s, 242, 16, 126, t.fg);
    box(122, 262, 116, 5, 2, t.rule);
    if (vol)
        box(122, 262, 116 * vol / VOL_MAX, 5, 2, t.accent);
    box(123, 289, 114, 41, 20, t.tile);
    middle(UI("停止", "Stop"), 309, 17, 99, audio_live(state) ? t.accent : t.muted);
}
static void paint_volume(void) {
    if (toast_ms <= 0 || view == PLAYER)
        return;
    char s[42];
    snprintf(s, sizeof s, UI("音量  %d / %d", "Vol  %d / %d"), READ_AUDIO(volume_step), VOL_MAX);
    box(95, 154, 170, 52, 26, t.accent);
    middle(s, 180, 19, 150, t.bg);
}
#endif
