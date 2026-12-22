#ifndef INK_MUSIC_H
#define INK_MUSIC_H

#include "app.h"

void load_audio_settings(void);
void mark_audio_settings(void);
void save_audio_settings(void);
int seek_second(int x, int length_sec);
int scrub_begin(int x, int y);
void scrub_end(int x, int commit);
#ifdef INK_TEST
int song_file(const char *name);
#endif
void music_open(void);
void song_page(int step);
void play_index(int index);
void change_volume(int delta);
void music_poll(int elapsed);
void music_exit(void);
void song_tap(int x, int y);
void music_button(int x, int y, int w, int h);
void music_header(const char *right);
void paint_songs(void);
const char *play_status(int state);
void paint_volume(void);
extern enum View music_origin;
extern Entry *tracks, *playlist;
extern int ntracks, offset_song, truncated_list, position_song, list_count;
extern char music_dir[CAP], album_dir[CAP];
extern int toast_ms, scrub_x, scrub_track;
extern int audio_saved, settings_due;

#endif
