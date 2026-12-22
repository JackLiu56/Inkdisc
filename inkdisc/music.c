#include "button.h"
#include <time.h>
#include "music.h"
#include "reader.h"
#include "audio.h"
#include "paint.h"
#include "engine.h"
#include "storage.h"
#include "player_ui.h"

/* Music browser and transport. Only the UI thread accesses the file lists. */
enum View music_origin;
Entry *tracks, *playlist;
int ntracks, offset_song, truncated_list, position_song, list_count;
char music_dir[CAP] = ROOT "/Music", album_dir[CAP];
static const char *browser_warning;
int toast_ms, scrub_x = -1, scrub_track = -1;
int audio_saved = 1, settings_due;
void load_audio_settings(void) {
    unsigned v, packed;
    play_mode = dac_choice = high_gain = 0;
    int step = START_LIMIT, limit_code = 104;
    int current = read_setting("sound_v2", &v, &packed);
    if ((current || read_setting("sound_v1", &v, &packed)) && v <= VOL_MAX &&
        packed < (current ? 512u : 128u) && ((packed >> 2) & 3) != 3 &&
        ((packed >> 4) & 7) <= 6) {
        play_mode = (int)packed & 3;
        dac_choice = (int)(packed >> 2) & 31;
        high_gain = (packed >> 7) & 1;
        /* Ignore the retired jack bit in 1.4.3 settings. */
        step = v > START_LIMIT ? START_LIMIT : (int)v;
        /* A legacy step may have been much quieter. Never round up on upgrade. */
        if (!current && v > 0 && v < 48)
            limit_code = 152 - (int)v;
    }
    publish_volume(startup_step(step, limit_code));
    audio_saved = 1;
    settings_due = 0;
}
void mark_audio_settings(void) { settings_due = 800; }
void save_audio_settings(void) {
    if (!settings_due && audio_saved)
        return;
    int was = audio_saved;
    unsigned packed = (unsigned)(READ_AUDIO(dac_choice) * 4 + READ_AUDIO(play_mode));
    packed |= (unsigned)(high_gain << 7);
    audio_saved = write_setting("sound_v2", (unsigned)READ_AUDIO(volume_step), packed);
    if (was != audio_saved)
        update = 1;
    settings_due = 0;
}
int seek_second(int x, int length_sec) {
    if (x <= 55 || length_sec <= 1)
        return 0;
    if (x >= 305)
        return length_sec - 1;
    return (int)((int64_t)(x - 55) * length_sec / 250);
}
int scrub_begin(int x, int y) {
    int state = audio_state();
    if (view != PLAYER || y < 126 || y > 162 || x < 33 || x > 327 ||
        (state != A_PLAY && state != A_PAUSE) || READ_AUDIO(duration_sec) <= 0)
        return 0;
    scrub_x = x;
    scrub_track = position_song;
    update = 1;
    return 1;
}
void scrub_end(int x, int commit) {
    if (scrub_x < 0)
        return;
    scrub_x = -1;
    int d = READ_AUDIO(duration_sec);
    if (commit && view == PLAYER && audio_live(audio_state()) && d > 0 &&
        scrub_track == position_song && scrub_track == READ_AUDIO(playing_index))
        audio_start(position_song, seek_second(x, d), READ_AUDIO(pause_track));
    update = 1;
}
TEST_LINK int song_file(const char *name) {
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
void music_open(void) {
    music_origin = view;
    if (playlist)
        view = PLAYER;
    else
        browse_songs();
    update = 1;
}
void song_page(int step) {
    int next = offset_song + step * SHOWN;
    if (next >= 0 && next < ntracks) {
        offset_song = next;
        update = 1;
    }
}
void play_index(int index) {
    if (index < 0 || index >= list_count)
        return;
    position_song = index;
    scrub_x = -1;
    audio_start(index, 0, 0);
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
    audio_stop(); /* Join before replacing the immutable queue snapshot. */
    free(playlist);
    playlist = next;
    list_count = count;
    strcpy(album_dir, music_dir);
    view = PLAYER;
    play_index(k - start);
}
static void shift_song(int delta) {
    if (!list_count)
        return;
    if (delta > 0 && READ_AUDIO(play_mode) == RANDOM_TRACK) {
        static uint32_t seed = 0;
        if (!seed)
            seed = (uint32_t)time(NULL);
        play_index(next_song(position_song, list_count, RANDOM_TRACK, &seed));
    } else
        play_index((position_song + delta + list_count) % list_count);
}
void change_volume(int delta) {
    int v = READ_AUDIO(volume_step) + delta;
    publish_volume(v);
    mark_audio_settings();
    toast_ms = (view == PLAYER || view == GAIN) ? 0 : 1100;
    update = 1;
}
void music_poll(int elapsed) {
    static int old_state, old_sec;
    int st = audio_state(), sec = READ_AUDIO(clock_sec);
    if (settings_due && (settings_due -= elapsed) <= 0) {
        settings_due = 1;
        save_audio_settings();
    }
    int playing = READ_AUDIO(playing_index);
    if (playing >= 0 && playing < list_count && position_song != playing) {
        position_song = playing;
        update = 1;
    }
    if (st == A_REQUEUE) {
        play_index(READ_AUDIO(redirect_index));
        st = audio_state();
    }
    if (st != old_state || (view == PLAYER && sec != old_sec))
        update = 1;
    old_state = st;
    old_sec = sec;
    if (toast_ms > 0 && (toast_ms -= elapsed) <= 0)
        update = 1;
}
void music_exit(void) {
    audio_stop();
    save_audio_settings();
    audio_stop(); /* Join before replacing the immutable queue snapshot. */
    free(playlist);
    free(tracks);
    tracks = playlist = NULL;
    ntracks = list_count = offset_song = position_song = toast_ms = 0;
}
void song_tap(int x, int y) {
    if (view == SOUND || view == FILTERS || view == GAIN) {
        sound_tap(x, y);
        return;
    }
    if (scrub_begin(x, y)) {
        scrub_end(x, 1);
        return;
    }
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
    if (y >= 163 && y <= 218 && x > 33 && x < 327) {
        if (x < 128)
            shift_song(-1);
        else if (x > 232)
            shift_song(1);
        else if (audio_live(audio_state()))
            audio_toggle();
        else
            play_index(position_song);
    } else if (y >= 220 && y <= 273) {
        if (x >= 42 && x <= 119)
            change_volume(-1);
        if (x >= 241 && x <= 318)
            change_volume(1);
    } else if (y >= 276 && y <= 334 && x >= 182 && x <= 284) {
        view = SOUND;
    } else if (y >= 276 && y <= 334 && x >= 76 && x <= 179) {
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
void music_button(int x, int y, int w, int h) {
    int active = audio_live(audio_state());
    Color ink = active ? t.bg : t.accent;
    button_box(x - w / 2, y - h / 2, w, h, h / 2, active ? t.accent : t.tile);
    music_note(x - 24, y - 1, ink);
    label(UI("音乐", "Music"), x + 11, y, 16, w - 26, 1, ink);
}
void music_header(const char *right) {
    button_box(86, 26, 89, 38, 19, t.tile);
    label(music_origin == SHELF ? UI("‹ 书架", "‹ Library") : UI("‹ 菜单", "‹ Menu"), 131, 45, 16,
          80, 1, t.accent);
    button_box(185, 26, 89, 38, 19, t.tile);
    label(right, 229, 45, 16, 81, 1, t.accent);
}
void paint_songs(void) {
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
        button_area(left - 6, y - 20, 372 - 2 * left, 40);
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
    if (offset_song) {
        button_area(70, 272, 32, 26);
        arrow(86, 285, -1, t.accent);
    }
    if (offset_song + SHOWN < ntracks) {
        button_area(258, 272, 32, 26);
        arrow(274, 285, 1, t.accent);
    }
    button_box(120, 305, 120, 35, 17, t.tile);
    middle(!strcmp(music_dir, ROOT) ? UI("刷新", "Refresh") : UI("上级目录", "Up"), 322, 16, 108,
           t.accent);
}
const char *play_status(int state) {
    switch (state) {
    case A_SEEK:
        return UI("正在定位", "Seeking");
    case A_CONFIG:
        return UI("请恢复 DAC 默认设置", "Reset DAC defaults");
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
void paint_volume(void) {
    if (toast_ms <= 0 || view == PLAYER || view == GAIN)
        return;
    char s[42];
    int vol = READ_AUDIO(volume_step);
    if (vol > OLD_CEILING_STEP)
        snprintf(s, sizeof s, UI("高音量  %d / %d", "High  %d / %d"), vol, VOL_MAX);
    else
        snprintf(s, sizeof s, UI("音量  %d / %d", "Vol  %d / %d"), vol, VOL_MAX);
    box(95, 154, 170, 52, 26, t.accent);
    middle(s, 180, 19, 150, t.bg);
}
